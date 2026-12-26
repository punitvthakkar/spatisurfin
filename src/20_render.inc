#if defined(__APPLE__)&&!defined(__EMSCRIPTEN__)&&!defined(SPATI_PHONE)
#define RD_MAXH 1440
#define RD_HQ 1
#else
#define RD_MAXH 1080
#endif
int gPass=PS_MAIN; Camera gCam={{0,30,60},{0,10,0},1.0f}; v3 gSunDir={-.748f,.407f,.524f}; Stats gStats={}; int gGfxMode=0;
static GLuint rdRel=0; struct RdMesh{GLuint vao,ivao,vb,ib;int n;bool small;int cn[5];v3 lo,hi,c;float r;size_t bytes;bool used;};
struct RdProg{GLuint p;GLint vp,m,t,eye,sun,time,ss,sd,skp,res,amb,lay,hz,key,wx,wy,lc,sun2,time2,eye2,wb,ortho;};
static std::vector<RdMesh> rdM; static std::vector<int> rdFreeList; static RdProg rdPM[10],rdPS[2]; static float rdSkP[4]={0,1,0,2.6f},rdAmb[18],rdHz[6]={1.05f,.74f,.46f,.50f,.52f,.56f},rdLay=20; static GLuint rdSkyT,rdLeafT,rdPBlob; static GLint rdSkyHz,rdBlobL[3],rdSkyL2[2]; struct RdBlob{v3 c;v2 x;float hx,hz;}; static RdBlob rdBl[48]; static int rdBn=0; static GLuint rdPSky,rdPUI,rdTex[2],rdSh[2],rdShF[2],rdEmptyVao,rdUiVao,rdUiVb,rdInstVb,rdFb,rdFbR,rdCol,rdDep,rdQ[4]; static GLint rdSkyL[4],rdUiL;
static m4 rdVP,rdCur,rdSV,rdDV; static v4 rdPl[6],rdMainPl[6]; static v3 rdShC={1e9f,0,0}; static bool rdDirty=true; static double rdShT=0; static int rdUsing=-1,rdFW=0,rdFH=0,rdSrcW=0,rdSrcH=0,rdInstOff=0,rdQn=0; static bool rdHasQ=false,rdMS=false; static float rdH=1080,rdCap=1080; static std::vector<UiV> rdUiBuf;
const int RD_INST_CAP=4<<20; static uint8_t*rdInstPtr=nullptr; static bool rdExt(const char*e);
#ifdef __ANDROID__
#define RD_HDR "#version 300 es\nprecision highp float;precision highp int;precision mediump sampler2DArray;precision highp sampler2DShadow;\n"
static PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC rdFT2DMS; static PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC rdRBMS; static PFNGLGETQUERYOBJECTUI64VEXTPROC rdGetQ;
#elif defined(__EMSCRIPTEN__)
#define RD_HDR "#version 300 es\nprecision highp float;precision highp int;precision mediump sampler2DArray;precision highp sampler2DShadow;\n"
#elif defined(RD_HQ)
#define RD_HDR "#version 410 core\n#define HQ 1\n"
#else
#define RD_HDR "#version 410 core\n"
#endif
#ifdef RD_HQ
const int RD_SHS=3072,RD_DYS=1536;
#else
const int RD_SHS=2048,RD_DYS=1024;
#endif
static const char*rdVS=R"(
layout(location=0) in vec3 aP; layout(location=1) in vec2 aM; layout(location=2) in vec4 aN; layout(location=3) in vec2 aUV; layout(location=4) in vec4 aC;
#ifdef INST
layout(location=5) in mat4 iM; layout(location=9) in vec4 iT;
#define MM iM
#define TT iT
#else
uniform mat4 uM; uniform vec4 uT;
#define MM uM
#define TT uT
#endif
uniform mat4 uVP; uniform float uTime;
#ifdef SHADOW
out vec3 vLf;
#else
uniform vec3 uEye; out vec3 vR; out vec3 vN; out vec2 vUV; out mediump vec4 vC; out mediump float vAO; flat out int vMat;
#endif
void main(){ vec4 w=MM*vec4(aP/64.,1.); int fl=int(aN.w); if((fl&1)!=0){float k=int(aM.x+.5)==44?.22*min(aUV.y/256.,1.5):.05;w.xz+=k*vec2(sin(uTime*1.7+w.x*.7+w.y),cos(uTime*1.3+w.z*.8+w.y*.6));}
#ifdef SHADOW
  gl_Position=uVP*w;
#else
  gl_Position=uVP*vec4(w.xyz-uEye,1.); { int q=int(aM.x+.5); gl_Position.z-=gl_Position.w*(q==42||q==43?2.4e-6:q==32||q==33||q==19||q==29||q==30?1.6e-6:q==15||q==18||q==26?1.2e-6:q==22||q==24||q==25?.8e-6:q<6||q==20||q==27||q==41?0.:.4e-6); }
#endif
#ifndef SHADOW
  vR=w.xyz-uEye; vN=mat3(MM)*aN.xyz; vMat=int(aM.x+.5); vAO=aM.y/255.; vUV=aUV/(vMat==19||vMat==31||vMat==40||vMat==47?65535.:256.); vC=aC*TT;
#else
  vLf=vec3(aUV/65535.,abs(aM.x-40.)<.5?1.:0.);
#endif
})";
static const char*rdFSh="in vec3 vLf;uniform mediump sampler2D uLeaf;void main(){if(vLf.z>.5&&texture(uLeaf,vLf.xy).a<.4)discard;}";
static const char*rdToneFn=R"(
mediump float lum(mediump vec3 c){return dot(c,vec3(.2126,.7152,.0722));}
float h21(vec2 p){ vec3 q=fract(p.xyx*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
vec3 grade(vec3 c,float dark){
  float bright=smoothstep(1.1,9.,lum(c));
  c=mat3(.842479,.0423282,.0423757,.0784336,.8784686,.0784336,.0792237,.0791661,.879143)*c;
  c=(clamp(log2(max(c,vec3(1e-5))),-12.47393,4.026069)+12.47393)/16.5;
  vec3 x2=c*c,x4=x2*x2;
  c=15.5*x4*x2-40.14*x4*c+31.96*x4-6.868*x2*c+.4298*x2+.1191*c-.00232;
  c=pow(max(c,vec3(0)),vec3(mix(1.40,1.46,dark)));
  float l=lum(c);
  c=l+(c-l)*1.10;
  c=clamp(mat3(1.196879,-.0528969,-.0529716,-.0980209,1.1519031,-.0980435,-.0990297,-.0989612,1.1510737)*c,0.,1.);
  l=lum(c); c=mix(c,c*c*(3.-2.*c),.42);
  c+=mix(vec3(-.010,.004,.012),vec3(.030,.010,-.028),smoothstep(.06,.62,l))*(1.-.30*dark); { float hue=c.g-max(c.r,c.b); c=mix(c,vec3(l)+(c-l)*vec3(1.05,.86,.92),clamp(hue*5.,0.,.8)); float blue=c.b-max(c.r,c.g); c=mix(c,vec3(l)+(c-l)*vec3(.80,.92,.74),clamp(blue*3.,0.,.75)); }
  c=clamp(c,0.,1.)*.985+vec3(.011,.013,.020);
  float grain=h21(gl_FragCoord.xy)-.5;
#ifdef PQ
  return outS(c*mix(1.,1.88,bright))+grain*.0015;
#else
  return clamp(c*mix(1.,1./HK,bright)*HK+grain*(HK<1.?.0015:.007),0.,1.);
#endif
}
#ifdef HQ
vec3 shown(vec3 c,float dark){ return sqrt(max(c,vec3(0.))/(1.+max(c.r,max(c.g,c.b))))+(h21(gl_FragCoord.xy)-.5)*.001; }
#else
uniform vec2 uRes;
vec3 shown(vec3 c,float dark){ vec2 q=gl_FragCoord.xy/uRes-.5; return grade(c*(1.-dot(q,q)*.56),dark); }
#endif
)";
static const char*rdSkyFn=R"(
#ifdef HQ
#define AIRK .62
#else
#define AIRK 1.
#endif
uniform vec3 uSun,uKey; uniform float uTime; uniform vec4 uSkP,uWx,uWy;
mediump vec3 lin(mediump vec3 c){return c*c*(c*.3+.7);}

#ifdef HQ
uniform vec2 uRes;
#endif
uniform mediump sampler2D uNoise; uniform mediump vec3 uHz[2];
mediump vec4 vn4(vec2 p){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); return textureLod(uNoise,(i+f+.5)*(1./128.),0.); }
mediump float vn(vec2 p){ return vn4(p).x; }
mediump vec3 hazeC(vec3 d){ return mix(uHz[1],uHz[0],pow(clamp(dot(normalize(d.xz),normalize(uSun.xz))*.5+.5,0.,1.),2.)); }
vec3 skyL(vec3 d,float lod){ return skyLow(d); }
uniform vec3 uWb;
vec3 tone(vec3 c){ return shown(c*uSkP.w*uWb,uSkP.y); }
vec3 aerial(vec3 c,vec3 V,float dist,float y){
  float mist=clamp(uWx.z*300.-.15,0.,1.); vec3 hue=mix(vec3(.60,.84,1.20),vec3(1),mist);
  vec3 through=exp(-max(dist-mix(22.,8.,mist),0.)*uWx.z*mix(AIRK*(.52+.72*exp(-max(y,0.)*.016)),1.,mist)*hue);
  float hg=.75/pow(1.25-dot(V,uSun),1.5);
  return mix(hazeC(V)*mix(vec3(.84,.97,1.14),vec3(1),mist)*(.88+.05*hg)+uKey*vec3(1.,.84,.62)*.011*hg,c,through); }
uniform mediump sampler2D uOrtho; uniform vec4 uOr;
mediump vec3 photo(vec2 xz){ mediump vec3 c=lin(texture(uOrtho,(xz-uOr.xy)*uOr.zw).rgb); c=mix(vec3(lum(c)),c,.78); return c*(1.+1.3*exp(-lum(c)*24.)); }
bool photoAt(vec2 xz){ vec2 u=abs((xz-uOr.xy)*uOr.zw-.5); return uOr.z>0.&&max(u.x,u.y)<.498; }
)";
static const char*rdFS=R"(
in vec3 vR; in vec3 vN; in vec2 vUV; in mediump vec4 vC; in mediump float vAO; flat in int vMat; out mediump vec4 oC;
uniform vec3 uEye; uniform mat4 uSS,uSD; uniform sampler2DArray uTex,uTexN; uniform mediump sampler2D uLeaf; uniform sampler2DShadow uShS,uShD; uniform vec3 uAmb[6]; uniform float uLay; uniform highp sampler2D uLm,uLt,uRf; uniform vec4 uLc; uniform mediump sampler2D uRel;
#ifdef HQ
uniform sampler2D uShR;
#endif
vec3 lamps(vec3 w,vec3 n,float f){ if(uSkP.y<.01)return vec3(0); vec2 q=w.xz+n.xz*f; vec2 a=(q-uLc.xy)/256.+.5,b=(q-uLc.zw)/96.+.5; vec2 e=abs(a-.5); float ed=smoothstep(.495,.44,max(e.x,e.y)); vec4 lm=texture(uLm,a); float tall=clamp(lm.a/(lum(lm.rgb)+.02),0.,1.); vec3 c=lm.rgb*ed+(1.-ed)*uSkP.z*((n.y>.7&&(vMat==5||vMat==4||w.y>1.5))?.08:1.)*vec3(1.25,.60,.22)*(.12+1.1*smoothstep(.62,.92,vn(w.xz*.055)))*exp(-max(w.y,0.)*.22); e=abs(b-.5); if(max(e.x,e.y)<.49)c+=texture(uLt,b).rgb; float h=max(w.y-3.2,0.)*mix(.42,.062,tall); c*=mix(1.,.62,tall); c*=uWy.x/(1.+h*h)*(1.-.45*(1.-abs(n.y))); c*=vec3(1.12,.94,.72); float pool=lum(c); c*=pool/(pool+.55); return c*1.05/(1.+.95*lum(c)); }
const float TS[32]=float[32](4.,2.4,2.,2.,2.2,3.,3.,3.4,2.,2.,3.,3.,2.4,4.,3.2,2.,2.4,1.,1.6,1., 4.,3.,2.4,3.,2.,1.,2.4,2.4,1.5,9.,9.,1.);
const int FB[12]=int[12](0,7,11,14,15,7,18,4,3,6,6,19);
#ifdef HQ
#define RMF 60.
#else
#define RMF 20.
#endif
vec3 gI; float gG;
float pcf4(sampler2DShadow s,vec3 p,float e){ return .25*(texture(s,p+vec3(-e,-e*.4,0))+texture(s,p+vec3(e*.4,-e,0))+texture(s,p+vec3(e,e*.4,0))+texture(s,p+vec3(-e*.4,e,0))); }
float pcfR(sampler2DShadow s,vec3 p,float e){ float a=gG*6.2832; vec2 u=vec2(cos(a),sin(a))*e,v=vec2(-u.y,u.x); 
#ifdef HQ
  { float r=0.; for(int i=0;i<16;i++){ float t=a+float(i)*2.39996; r+=texture(s,vec3(p.xy+vec2(cos(t),sin(t))*e*sqrt((float(i)+.5)/16.),p.z)); } return r/16.; }
#endif
  return .25*(texture(s,vec3(p.xy+u*.45,p.z))+texture(s,vec3(p.xy-u*.85,p.z))+texture(s,vec3(p.xy+v*.65,p.z))+texture(s,vec3(p.xy-v,p.z))); }
mediump float shadow(vec3 w,vec3 n,float d){ mediump float r=1.; vec3 p=(uSS*vec4(w+n*mix(.09,.22,smoothstep(12.,60.,d)),1.)).xyz; vec2 q=abs(p.xy-.5)*2.; float f=smoothstep(1.,.88,max(q.x,q.y)); if(f>0.){ float e=mix(.0009,.0026,smoothstep(4.,80.,d));
#ifdef HQ
    if(d<160.){ float a=gG*6.2832,s=0.,k=0.; for(int i=0;i<6;i++){ float t=a+float(i)*2.39996,z=texture(uShR,p.xy+vec2(cos(t),sin(t))*.0058*sqrt((float(i)+.5)/6.)).r; if(z<p.z-.0006){s+=p.z-z;k++;} } e=k>0.?clamp(s/k*.095,.0004,.0046):.0006; }
#endif
    r=mix(1.,d<RMF*1.5+60.?pcfR(uShS,p,e):texture(uShS,p),f); }
  if(d<45.){ p=(uSD*vec4(w+n*.05,1.)).xyz; q=abs(p.xy-.5)*2.; if(max(q.x,q.y)<.98)r=min(r,pcfR(uShD,p,.0011)); } return r; }
mediump vec3 ambient(mediump vec3 n){ mediump vec3 q=n*n; return q.x*(n.x>0.?uAmb[0]:uAmb[1])+q.y*(n.y>0.?uAmb[2]:uAmb[3])+q.z*(n.z>0.?uAmb[4]:uAmb[5]); }
vec3 refl(vec3 r,float rough){ vec3 s=skyL(normalize(vec3(r.x,max(r.y,.03),r.z)),rough*6.5+.5); float a=atan(r.x,r.z)*9.; float roof=.22+.26*vn(vec2(a,3.)); vec3 b=(uAmb[3]*.45+uKey*.045)*(.6+.6*vn(vec2(a*3.,r.y*30.))); s=mix(vec3(lum(s)),s,.62); return mix(b,s,smoothstep(roof-.03-rough*.4,roof+.03+rough*.4,r.y)); }
vec3 shelf(vec2 f,vec2 id){ if(f.y>2.5)return vec3(.45,.42,.38); float g=fract(f.y*2.6); vec3 c; if(uLay>31.5)c=lin(texture(uTex,vec3(fract(f*vec2(.42,.42)+id*.25)*vec2(.98)+.01,31.)).rgb)*1.3; else { vec2 k=floor(vec2(f.x*9.,f.y*2.6)); float b=h21(k+id); c=lin(.25+.5*vec3(b,fract(b*7.3),fract(b*3.7))); c=mix(vec3(lum(c)),c,.6); } return c*(.35+.65*smoothstep(1.,.5,g)); }
vec3 room(vec3 V,vec3 n,vec3 T,vec2 uv,float shop,out vec2 tilt){
  vec3 o=uEye+vR-T*uv.x-vec3(0,uv.y,0); vec3 R=shop>.5?vec3(5.,6.,5.):vec3(3.4,3.1,3.8); vec2 a=uv+vec2(.9,shop>.5?.2:.8),cell=floor(a/R.xy); vec2 id=floor(vec2(o.x+o.z*1.7,o.y*.9+o.z*.3)*1.3+.5)+cell*7.; float h=h21(id),h2=h21(id+19.7),h3=h21(id+5.3);
  float pane=floor(uv.x/.58); tilt=vec2(h21(id+pane*3.1)-.5,h21(id+pane*5.7+2.)-.5)*(shop>.5?.012:.05);
  float lit=shop>.5?1.:step(1.-uWy.y,h); vec3 p=vec3(a-cell*R.xy,0.),d=vec3(dot(V,T),V.y,max(-dot(V,n),.03)); vec3 t=vec3((d.x>0.?R.x-p.x:-p.x)/(abs(d.x)<1e-4?1e-4:d.x),(d.y>0.?R.y-p.y:-p.y)/(abs(d.y)<1e-4?1e-4:d.y),R.z/d.z);
  float k=min(t.x,min(t.y,t.z)); vec3 q=p+d*k,c; vec3 wall=mix(mix(vec3(.50,.44,.36),vec3(.30,.37,.38),h2),vec3(.42,.20,.14),step(.8,h3)); bool bk=k==t.z;
  if(k==t.y)c=d.y>0.?vec3(.62,.60,.56):(shop>.5?vec3(.24,.21,.18)*(.8+.2*step(.04,fract(q.x*2.))):vec3(.20,.12,.07));
  else if(shop>.5)c=shelf(bk?q.xy:q.zy,id);
  else { c=wall; vec2 f=bk?q.xy:q.zy; float paper=step(.55,h2)*(.5+.5*sin(f.x*22.))*.10; c*=1.-paper; c=mix(c,c*.55,step(f.y,.12)+.35*step(f.y,.95)*step(.5,h));
    vec2 b=vec2(f.x-.35-h3*.9,f.y); if(b.x>0.&&b.x<1.15&&b.y<2.15){ float row=floor(b.y/.36),k=floor(b.x*24.+row*7.),bh=h21(vec2(k,row)+id); vec3 book=mix(vec3(.32,.10,.07),vec3(.10,.17,.20),h21(vec2(k*1.7,row+3.)+id)); book=mix(book,vec3(.42,.33,.18),step(.7,bh)); c=fract(b.y/.36)<.10?vec3(.13,.075,.04):fract(b.y/.36)<.55+.35*bh?book*(.6+.6*fract(b.x*24.)):vec3(.045,.03,.02); }
    vec2 g=abs(f-vec2(2.35+.3*h,1.75)); if(max(g.x-.36,g.y-.27)<0.)c=max(g.x-.31,g.y-.22)<0.?mix(vec3(.16,.24,.24),vec3(.48,.36,.22),smoothstep(-.12,.14,f.y-1.75+.07*sin(f.x*17.+h*30.))):vec3(.30,.20,.08);
    if(f.x>1.75&&f.x<3.1&&f.y<.80&&bk)c=mix(vec3(.24,.09,.07),vec3(.10,.15,.12),step(.5,h3))*(f.y<.42?.7:1.)*(.8+.2*cos((f.x-1.75)*9.3)); }
  vec3 lp=q-vec3(R.x*.5,R.y*.8,R.z*.5); vec3 e=lit>.5?(shop>.5?vec3(1.15,1.,.80):(h3<.16?vec3(.35,.60,1.25)*(.7+.3*smoothstep(45.,18.,length(vR))*sin(uTime*7.+h*40.)*sin(uTime*3.1+h2*9.)):h3>.975?vec3(1.3,.42,.50):mix(vec3(1.8,1.0,.42),vec3(1.7,1.25,.8),h2)))*(uWy.z*1.7)/(1.+dot(lp,lp)*.25):(uAmb[2]*.42+uKey*.020)*exp(-q.z*.45)+.012; c*=e;
  if(shop<.5&&lit>.5){ vec3 L=vec3(R.x*.5,R.y-.95,R.z*.42)-p; float a=dot(L,normalize(d)),m2=dot(L,L)-a*a; if(a>0.)c+=vec3(1.7,1.05,.45)*uWy.z*(smoothstep(.040,.022,m2)*1.6+.05/(m2*9.+.22)); if(abs(p.x+d.x*(R.z*.42/d.z)-R.x*.5)<.012&&p.y+d.y*(R.z*.42/d.z)>R.y-.8)c*=.4;
    if(h3>.62&&h3<.80){ vec2 w=(p+d*(1.7/d.z)).xy-vec2(1.1+h*1.3+.12*sin(uTime*.4+h*20.),0.); float body=max(abs(w.x)-.20+.05*w.y,abs(w.y-.72)-.70),head=length(w-vec2(.03,1.60))-.13; if(min(body,head)<0.&&k*d.z>1.7)c*=.16; } }
  if(shop<.5){ float u=uv.x,fold=.72+.28*sin(uv.x*(38.+h*20.)+sin(uv.y*2.)); vec3 cc=mix(vec3(.60,.58,.53),h3>.5?vec3(.42,.33,.22):vec3(.30,.33,.36),step(.55,h3))*fold; cc*=.62; float cu=h2>.85?.72:h2>.55?max(smoothstep(.30,.27,u),smoothstep(.78,.81,u)*step(u,1.6)):0.; if(h2>.9&&uv.y>.9)cu=.95; c=mix(c,cc*(lit>.5?vec3(.62,.38,.17)*uWy.z*1.3:uAmb[2]*.45+uKey*.02),cu); } return c; }
void main(){
  float dist=length(vR); vec3 V=vR/dist,N=normalize(vN),T; vec3 W=vR+uEye; int m=vMat; T=abs(N.y)>.7?vec3(1,0,0):normalize(cross(vec3(0,1,0),N)); gG=fract(52.98292*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  mediump vec3 tint=lin(vC.rgb); if(m!=42)tint=mix(vec3(lum(tint)),tint,m<32?.80:m==34?.86:.90); tint=max(tint,vec3(0.)); mediump vec3 alb=tint,emi=vec3(0); vec3 n=N; mediump float rough=.8,F0=.04,env=0.,trans=0.,ao=vAO,met=0.;
  vec3 d1=dFdx(vR),d2=dFdy(vR); vec2 u1=dFdx(vUV),u2=dFdy(vUV);
#if CLS==0
  if(m<32){ int L=float(m)<uLay?m:FB[m-20]; vec2 uv=vUV/TS[m]; float l=float(L); 
#ifdef HQ
    if(dist<16.&&(m<4||m==20||m==22||m==26||m==28)&&N.y>.7){ vec2 e=vec2(V.x,V.z)/max(-V.y,.18)*.022*smoothstep(16.,7.,dist)/TS[m]; for(int k=0;k<3;k++)uv-=e*(lum(textureLod(uTex,vec3(uv,l),1.5).rgb)-.42)*.6; }
#endif
    mediump vec3 c=mix(textureLod(uTex,vec3(uv,l),9.).rgb,texture(uTex,vec3(uv,l)).rgb,m==6||m==21?.80:1.); bool gr=N.y>.7; mediump vec4 A=vn4(W.xz*.11+W.y*vec2(.09,.13)),M=vn4(W.xz*.43+W.y*vec2(.5,.31)); mediump float big=A.x,mid=M.x;
#ifdef HQ
    if(gr&&dist<13.&&(m<1||(m>=4&&m<=7)||m==20||m==27||m==14)){ mediump vec3 c2=texture(uTex,vec3(uv.yx*vec2(.83,-.83)+.37,l)).rgb; c=mix(c,c2,smoothstep(.35,.65,M.y)*smoothstep(13.,8.,dist)); }
#endif
    bool mapped=gr&&W.y<.6&&photoAt(W.xz); mediump vec3 raw=vec3(1),mean=vec3(1); if(m==5||mapped){ raw=lin(c); mean=lin(textureLod(uTex,vec3(uv,l),9.).rgb); }
    if(m>=8&&m<=11)c*=clamp(.45+lum(c)*1.25,.62,1.22); alb=lin(c)*tint; alb*=.84+.20*big+.14*mid;
    if(dist<70.){ mediump vec3 q=texture(uTexN,vec3(uv,l)).rgb; rough=clamp(q.z,.2,1.); mediump vec2 b=(q.xy*2.-1.)*smoothstep(70.,30.,dist)*(1.9+.9*smoothstep(16.,3.,dist)); vec3 a=cross(d2,N),e=cross(N,d1),t=a*u1.x+e*u2.x,bt=a*u1.y+e*u2.y; float im=max(dot(t,t),dot(bt,bt)); if(im>1e-14)n=normalize(N+(t*b.x+bt*b.y)*inversesqrt(im)); }
    if(abs(N.y)<.45&&dist<160.&&((m>=6&&m<=11)||m==14||(m>=21&&m<=23)||m>=29)){ float hx=dot(W,T); mediump vec4 S=vn4(vec2(hx*3.1,W.y*.19)); mediump float foot=exp(-max(W.y-.1,0.)*1.5)*(.55+.6*S.z); alb*=1.-(m==6||m==7||m==21?.20:.13)*smoothstep(.30,.75,S.x*(.4+S.y*.8))-.07*smoothstep(.55,.85,A.z); if((m==11||m==10)&&dist<60.){ vec2 bk=vec2(hx/1.35+floor(W.y/.62)*.5,W.y/.62),bf=abs(fract(bk)-.5); float jw=max(fwidth(bk.y),.02); alb*=1.-.30*(1.-smoothstep(0.,jw*1.5,.5-bf.y))*(1.-smoothstep(30.,60.,dist))-.18*(1.-smoothstep(0.,jw,.5-bf.x))*(1.-smoothstep(30.,60.,dist)); alb*=mix(1.,.87+.24*h21(floor(bk)),1.-smoothstep(30.,60.,dist)); } alb=mix(alb,alb*vec3(.42,.38,.33),clamp(foot,0.,.85)*.45); }
    if(m==29||m==30){ vec2 fi=floor(vUV/vec2(1.5,3.))+floor(W.xz*.02); if(h21(fi+3.)>1.-uWy.y)emi=mix(vec3(.75,.42,.16),vec3(.62,.50,.34),h21(fi+9.))*uWy.z*(1.-smoothstep(.05,.22,lum(lin(c)))); }
    if(m==5){ mediump float field=vn(W.xz*.021+7.),detail=mix(1.,clamp(lum(raw)/lum(mean),.40,1.9),.85); mediump vec3 fresh=mix(vec3(.042,.062,.024),vec3(.078,.092,.036),field*.6+big*.4),straw=vec3(.190,.158,.082);
      alb=mix(fresh,straw,smoothstep(.50,.82,field*.5+big*.25+M.z*.3)*.62)*detail*(.78+.44*mid)*mix(vec3(1),tint/(lum(tint)+.02),.25); alb=mix(alb,vec3(lum(alb)),.35*uSkP.y); trans=.35; rough=1.; F0=.012; }
    if(mapped){ mediump vec3 real=photo(W.xz),grain=clamp(raw/max(mean,vec3(.01)),.4,1.9); alb=mix(mix(alb,real*grain,.58),real*mix(vec3(1),grain,.25),smoothstep(12.,70.,dist)); }
    if((m==0||m==20)&&gr){ alb=mix(vec3(lum(alb)),alb,.4)*1.28; if(tint.r>tint.g*1.3)alb=lum(alb)*vec3(1.75,.80,.55); if(dist<90.){ vec2 g=W.xz*vec2(.17,.11),gc=floor(g),gf=g-gc; float h=h21(gc+3.); if(h>.80){ vec2 z=smoothstep(vec2(.10),vec2(.11),gf)*smoothstep(vec2(.37+h*.3),vec2(.36+h*.3),gf); alb*=mix(1.,.66,z.x*z.y); } }
      if(dist<35.){ mediump float cr=abs(vn(W.xz*.55)+.5*vn(W.xz*2.9)-.72); alb*=mix(mix(1.,.74,smoothstep(.60,.85,A.y)),1.,smoothstep(.0,.005+dist*.0008,cr)); }
      alb*=1.-.30*smoothstep(.80,.94,M.w); mediump float damp=smoothstep(.72,.86,A.w+.12*(mid-.5))*min(uWx.x*3.,1.); alb*=1.-.45*damp; rough=mix(rough,.18,damp*.85); env=damp*.8; n=normalize(mix(n,N,damp*.8)); }
    if(m==10||m==9)alb=mix(vec3(lum(alb)),alb,.62); if(m==16)alb=mix(vec3(lum(alb)),alb,.55)*vec3(.92,1.,.97); if(m==15||m==16||m==24){F0=.12;env=.35;} if(!gr){ float up=smoothstep(0.,14.,W.y); alb*=mix(vec3(.74,.70,.67),vec3(1.03,1.02,1.),up); float soot=smoothstep(.35,.9,vn4(vec2(dot(W,T)*.35,W.y*.22)).x*.6+vn(vec2(dot(W,T)*2.3,W.y*.5))*.5); alb*=1.-.22*soot*(1.-.5*up); } alb=clamp(alb,vec3(.022),vec3(.84)); }
#elif CLS==2
  if(m==47){ vec4 q=texture(uRel,vUV); if(q.a<.45)discard; vec2 b=(q.xy*2.-1.)*1.9; vec3 a=cross(d2,N),e=cross(N,d1),t=a*u1.x+e*u2.x,bt=a*u1.y+e*u2.y; float im=max(dot(t,t),dot(bt,bt)); if(im>1e-20)n=normalize(N+(t*b.x+bt*b.y)*inversesqrt(im)); float cav=smoothstep(.0,.75,q.z); alb=tint*mix(vec3(.34,.29,.25),vec3(1.06),cav)*(.90+.16*vn(W.xz*1.7+W.y*2.3)); ao*=mix(.45,1.,cav); rough=.72; F0=.04; }
  else { vec3 c=texture(uTex,vec3(vUV,float(m)<uLay?float(m):19.)).rgb; if(m==19&&max(c.r,max(c.g,c.b))<.06)discard; c=lin(c); alb=mix(vec3(lum(c)),c,.85)*tint*.85; rough=.5; emi=alb*(m==31?.5:.12)*uWy.z; }
#elif CLS==1
  { float shop=m==33?1.:0.; vec2 tl=vec2(0); vec3 c=vec3(.028,.031,.035),far=mix(vec3(.030,.033,.037),vec3(.17,.14,.10),shop); vec3 oo=W-T*vUV.x-vec3(0,vUV.y,0); vec2 fi=floor(vec2(oo.x+oo.z*1.7,oo.y*.9+oo.z*.3)*1.3+.5)+floor((vUV+vec2(.9,shop>.5?.2:.8))/(shop>.5?vec2(5.,3.4):vec2(3.4,3.1)))*7.; float fh=h21(fi),fh2=h21(fi+19.7); far=shop>.5?vec3(.60,.48,.33)*uWy.z:fh>1.-uWy.y?mix(vec3(.62,.34,.13),vec3(.55,.42,.27),fh2)*uWy.z*.9:vec3(lum(uAmb[2]))*vec3(.060,.062,.064)+uKey*.003; { float px=max(abs(u1.x)+abs(u2.x),abs(u1.y)+abs(u2.y)); if(shop<.5)far=mix(far,mix(vec3(lum(uAmb[2]))*vec3(.060,.062,.064)+uKey*.003,vec3(.58,.38,.20)*uWy.z*.9,clamp(uWy.y,0.,1.)),.8*smoothstep(.12,.55,px)); }
    if(dist<RMF){ c=room(V,N,T,vUV,shop,tl); c=mix(c,far,smoothstep(RMF*.6,RMF,dist)); }
    else c=far; if(dist>=RMF)tl=vec2(h21(floor(W.xz*.7+W.y*.31))-.5,h21(floor(W.zx*.7+W.y*.31)+5.)-.5)*.05; vec2 w=tl+(vec2(vn(vUV*1.7+tl*90.),vn(vUV*1.9+9.+tl*70.))-.5)*.022; n=normalize(N+T*w.x+vec3(0,w.y,0)); emi=c*mix(vec3(1),tint,.4)*mix(.72,1.,uSkP.y); alb=vec3(.0); rough=.05; env=1.; F0=.085; }
#endif
#if CLS==0
  else if(m==34){ env=1.; F0=.05; rough=.12; alb*=.85; if(dist<14.){ float f=h21(floor(vUV*500.)); alb*=.97+.09*f*step(.6,f); } alb=mix(alb,vec3(.16,.14,.11),.12*vn(W.xz*3.+W.y*5.)+.25*smoothstep(.55,.2,W.y)); }
  else if(m==35){ alb=mix(vec3(.010,.013,.014),tint,.10); env=1.; F0=.08; rough=.05; }
  else if(m==36){ F0=.62; env=1.; met=1.; alb*=.12; rough=.18; }
  else if(m==37){ alb=min(alb*.7,vec3(.05))+.01; rough=.85; }
  else if(m==38){ rough=.46; trans=.22; F0=.028; if(dist<9.)alb*=.95+.09*vn(vUV*210.)*smoothstep(9.,3.,dist); }
  else if(m==39){ rough=.92; F0=.03; alb*=.88+.22*vn(vUV*9.); if(dist<14.){ float k=smoothstep(14.,4.,dist); vec2 q=vUV*560.; float w=sin(q.x+q.y)*.5+.5,h=sin(q.x-q.y*2.)*.5+.5; alb*=mix(1.,.87+.16*w+.09*h,k*smoothstep(1.6,.5,max(length(dFdx(q)),length(dFdy(q))))); } }
  else if(m==41){ float t=uTime; vec2 p=W.xz; float fd=1./(1.+dist*.016); vec2 g=vec2(cos(p.x*.9+t*1.1+p.y*.4)+.6*cos(p.x*2.3-t*1.7+p.y*1.9),cos(p.y*1.1-t*.9+p.x*.3)+.6*cos(p.y*2.9+t*1.9-p.x*1.4))*.020+(vec2(vn(p*2.7+t*.6),vn(p*2.7-t*.5+9.))-.5)*.10+(vec2(vn(p*7.+t),vn(p*7.-t+4.))-.5)*.05; n=normalize(vec3(g.x*fd,1.,g.y*fd)); alb=mix(vec3(.050,.058,.030),vec3(.016,.032,.025),clamp(-V.y*1.3,0.,1.)); if(uSkP.y>.05){ vec2 rd=normalize(V.xz+1e-4)+n.xz*2.2,a=(W.xz+rd*3.-uLc.xy)/256.+.5,b=(W.xz+rd*10.-uLc.xy)/256.+.5,e=abs(b-.5); vec3 g=(texture(uLm,a).rgb+texture(uLm,b).rgb*1.2)*smoothstep(.495,.44,max(e.x,e.y)); emi=g*uWy.x*uSkP.y*(.008+.10*pow(1.-clamp(-V.y,0.,1.),2.))*(.25+.75*smoothstep(.40,.90,vn(p*vec2(2.6,2.2)+vec2(t*.7,-t*.5))*.45+vn(p*6.7-t*.9)*.55)*fd)*vec3(1.,.80,.52); } env=1.; F0=.025; rough=.07+.1*(1.-fd); }
  else if(m==42){ emi=tint*1.9*uWy.z; alb=tint*.3; }
  else if(m==46){ rough=.55; F0=.05; alb*=.8+.4*vn(vec2(dot(W,T)*160.,W.y*6.)); }
  else if(m==48){ float up=N.y*.5+.5,w=vn4(vec2(W.x+W.z,W.y)*.9).x,run=vn(vec2(dot(W,T)*5.,W.y*.7)); float cav=1.-smoothstep(.25,.95,vAO); alb*=mix(vec3(1),vec3(.40,.36,.31),cav*.85); alb*=.90+.16*w; alb*=1.-.26*smoothstep(.45,.9,run)*(1.-up)-.10*smoothstep(.6,1.,up)*w; if(dist<16.){ float g=vn(W.xz*46.+W.y*31.); alb*=.95+.10*g; n=normalize(n+(vec3(g,vn(W.zy*51.),vn(W.xy*48.))-.5)*.16*smoothstep(16.,5.,dist)); } rough=.62; F0=.045; trans=.10; }
  else if(m==49){ float cav=1.-smoothstep(.3,.95,vAO),w=vn4(W.xz*.8+W.y*vec2(.7,.5)).x*.6+vn(vec2(dot(W,T)*6.,W.y*.9))*.5; float green=smoothstep(.42,.80,w+.35*cav+.18*N.y); vec3 br=mix(vec3(.105,.070,.040),vec3(.060,.052,.040),w); alb=mix(br,vec3(.155,.300,.235),green*.85)*mix(vec3(1),tint*1.15,.6)*mix(1.,.45,cav); rough=mix(.36,.72,green); F0=mix(.30,.05,green); env=.55*(1.-green*.7); }
  else if(m==43){ rough=.8; if(dist<60.)alb*=.88+.24*vn(W.xz*1.3+W.y*1.7); }
#endif
  float wetR=0.,pud=0.;
#if CLS==0
  bool grd=N.y>.7&&W.y<.6&&m<32; if(uWx.x>.01&&m!=41&&m!=42){ float w=uWx.x*(N.y>.3?1.:.45)*(m==5||m==4||m==27?.30:1.); if(grd){ float z=vn(W.xz*.16+5.)*.7+vn(W.xz*.9)*.3; pud=smoothstep(.70-.24*uWx.x,.78-.22*uWx.x,z)*uWx.x*(m==5||m==4?.3:1.); wetR=w; }
    if(m<34||m==43){ alb*=1.-.45*w; rough=mix(rough,.34,w); } if(pud>0.){ rough=mix(rough,.04,pud); n=normalize(mix(n,N+vec3(vn(W.xz*5.+uTime*1.6)-.5,0.,vn(W.xz*5.-uTime*1.4)-.5)*.05*uWx.w,pud)); alb*=1.-.4*pud; } }
  if(uWx.y>.01&&N.y>.3&&m!=41&&m!=42&&m!=38&&m!=39&&m!=35){ float nz=vn(W.xz*.8)*.55+vn(W.xz*4.)*.3+vn(W.xz*.13)*.15,cv=uWx.y; bool rd=(m==0||m==20||m==1)&&W.y<.4; if(rd)cv*=.62-.25*smoothstep(.45,.6,vn(vec2(W.x*.9,W.z*.9)*.7)); float sn=smoothstep(-.10,.16,cv*1.2-nz)*smoothstep(.35,.75,N.y); alb=mix(alb,(rd?vec3(.52,.54,.57):vec3(.80,.83,.88))*(1.-.45*uSkP.y),sn); rough=mix(rough,.75,sn); n=normalize(mix(n,N+vec3(vn(W.xz*2.3)-.5,0.,vn(W.zx*2.3)-.5)*.25,sn)); F0=mix(F0,.03,sn); env*=1.-sn; wetR*=1.-sn; if(dist<25.&&sn>.5&&h21(floor(W.xz*70.)+floor(uEye.xz*4.))>.992)emi+=(uKey*.5+lamps(W,N,0.))*.9; }
#endif
  float nl=dot(n,uSun),nv=max(-dot(n,V),.03),sh=1.; if(nl>-.1||trans>0.)sh=dot(N,uSun)>-.05||trans>0.?shadow(W,N,dist):0.;
  bool who=m==38||m==39||m==46; if(m==46){ sh=mix(.10,1.,sh); ao=mix(.40,1.,ao); n=normalize(mix(n,normalize(N+vec3(0.,.35,0.)),.5)); nl=dot(n,uSun); }
  vec3 sunC=uKey; vec3 amb=ambient(n)*ao*ao; amb+=uKey*max(uSun.y,0.)*vec3(.150,.112,.072)*(.62-.38*n.y)*exp(-max(W.y,0.)*.045)*ao; amb*=mix(1.,.55,(1.-smoothstep(0.,2.2,W.y))*(1.-abs(N.y)));
  vec3 lm=lamps(W,N,1.1); if(who)lm*=mix(.62,1.,n.y*.5+.5)*.62; amb+=lm*(.55+.45*ao); vec3 dif=sunC*max(nl,0.)*sh; if(m==38){ vec3 w=vec3(.34,.13,.07); dif=sunC*clamp((nl+w)/(1.+w),0.,1.)*pow(vec3(sh),vec3(.62,1.,1.12))+sunC*vec3(.95,.20,.09)*sh*.30*pow(max(dot(V,uSun),0.),3.)*(1.-nv); } else if(trans>0.)dif+=sunC*vec3(1.05,1.,.38)*trans*sh*ao*(.22*max(-nl,0.)+.50*pow(max(dot(V,uSun),0.),5.)+.06);
  vec3 H=normalize(uSun-V),f0=mix(vec3(F0),tint*F0+.08,met); float nh=max(dot(n,H),0.),lh=max(dot(uSun,H),0.),al=max(rough*rough,.004),a2=al*al,dd=nh*nh*(a2-1.)+1.,sp=min(a2/(4.*dd*dd*max(lh*lh,.1)*(rough+.5)),40.)*(m==5||m==4||m==27?.2:1.);
  vec3 col=alb*(dif+amb)*(1.-met*.8)+sunC*sh*max(nl,0.)*sp*f0; vec3 F=f0+(max(vec3(1.-rough),f0)-f0)*pow(1.-nv,5.);
#if CLS==0
  if(m==46){ vec3 strand=normalize(vec3(0,1,0)-n*n.y+T*.12); float th=dot(strand,H); float hl=sqrt(max(1.-th*th,0.)),t2=dot(normalize(strand+n*.16),H),h2=sqrt(max(1.-t2*t2,0.)); vec3 many=sqrt(max(tint,vec3(.002))); col+=sunC*sh*max(nl+.35,0.)*(.10*pow(hl,130.)+tint*.38*pow(h2,20.))+many*tint*(sunC*sh*(.05+.22*pow(max(dot(V,uSun),0.),4.))+amb*.26); }
#endif
#if CLS==0
  if(who||m==34||m==43){ float edge=pow(1.-nv,3.2); vec3 back=uKey*sh*pow(max(dot(V,uSun)*.5+.5,0.),3.)*.55; if(who)col+=edge*(uAmb[2]*mix(vec3(.80,.97,1.20)*.70,vec3(.34,.36,.38),uSkP.y)+lm*.45+back)*ao*mix(vec3(.75),tint+.18,.5); else col+=edge*back*.25*ao;
    if(m==38){ float a3=.0046,d3=nh*nh*(a3-1.)+1.; col+=sunC*sh*max(nl,0.)*.0048*min(a3/(d3*d3),60.)+(amb*.030+lm*.05)*pow(max(n.y*.6+.4,0.),6.); }
    if(m==39)col+=alb*(dif+amb)*.30*pow(1.-nv,2.)+(dif+amb)*.045*edge; }
#endif
  if(env>0.)col=mix(col,col*(1.-F),env)+emi*(1.-F)+refl(reflect(V,n),rough)*F*env*(.4+.6*ao); else col+=emi+ambient(reflect(V,n))*F*ao*ao*(m==5||m==4||m==27?.12:.6);
#if CLS==0
  if(m==41&&uWy.w>1.){ vec2 sc=gl_FragCoord.xy/uRes+vec2(dot(n.xz,normalize(vec2(-V.z,V.x)+1e-4))*.10,dot(n.xz,normalize(V.xz+1e-4))*.34)/(1.+dist*.03); float st=.004+.010/(1.+dist*.03); vec4 q=texture(uRf,sc)*.34+texture(uRf,sc+vec2(0.,st))*.26+texture(uRf,sc-vec2(0.,st))*.26+texture(uRf,sc+vec2(0.,st*2.4))*.14; vec2 e=smoothstep(vec2(0.),vec2(.03),sc)*smoothstep(vec2(1.),vec2(.97),sc); float k=clamp(q.a,0.,1.)*e.x*e.y*(uWy.w-1.); vec3 sky=refl(reflect(V,n),rough); col+=(q.rgb/max(q.a,.05)-sky)*k*F*(.4+.6*ao)+q.rgb*k*.045; }
#endif
  #if CLS==0
  if(uSkP.y>.05&&(m==34||m==35||m==36)){ vec3 r=reflect(V,n); vec3 g=texture(uLm,(W.xz+r.xz*7.-uLc.xy)/256.+.5).rgb; g/=1.+.3*lum(g); col+=g*uWy.x*uSkP.y*(F*.8+.004)*smoothstep(-.3,.35,r.y)*(.10+1.1*smoothstep(.45,.85,vn(r.xz*4.+r.y*7.+W.xz*.6)))+uAmb[2]*F*.18; }
  if(grd&&uSkP.y>.05&&uWx.y<.01&&m!=5&&m!=4&&m!=27&&dist<140.){ vec2 rd=normalize(V.xz+1e-4)+n.xz*1.6,a=(W.xz+rd*4.5-uLc.xy)/256.+.5,e=abs(a-.5); vec3 g=texture(uLm,a).rgb; g/=1.+.35*lum(g); float wet=.35+.65*smoothstep(.35,.75,vn(W.xz*.22+3.)); col+=g*smoothstep(.495,.44,max(e.x,e.y))*uWy.x*uSkP.y*(.008+.34*pow(1.-nv,2.6))*(1.25-rough)*wet; }
  if(wetR>.02){ vec3 R=reflect(V,n); vec2 sc=gl_FragCoord.xy/uRes+(n.xz-N.xz)*vec2(.10,.16)/(1.+dist*.05); float st=(.006+.16*rough)/(1.+dist*.02); vec4 q=(texture(uRf,sc)+texture(uRf,sc-vec2(0.,st))+texture(uRf,sc+vec2(0.,st))+texture(uRf,sc-vec2(0.,st*2.1)))*.25*(uWy.w>1.?0.:uWy.w); vec3 rc=q.rgb+refl(R,rough)*(1.-clamp(q.a,0.,1.)); float f=(.045+.955*pow(1.-nv,5.))*mix(.55,1.,pud)+.05*wetR+.07*pud; col=mix(col,rc,clamp(f*wetR*(.25+.75*max(pud,smoothstep(.35,.75,vn(W.xz*.27+9.)))),0.,.9)); }
#endif
  oC=vec4(tone(aerial(col,V,dist,W.y)),1.); })";
static const char*rdLeafFS=R"(
in vec3 vR; in vec3 vN; in vec2 vUV; in mediump vec4 vC; in mediump float vAO; flat in int vMat; out mediump vec4 oC;
uniform vec3 uEye; uniform mat4 uSS; uniform mediump sampler2D uLeaf; uniform sampler2DShadow uShS; uniform mediump vec3 uAmb[6]; uniform highp sampler2D uLm; uniform vec4 uLc; vec3 lampL(vec3 w){ if(uSkP.y<.01)return vec3(0); float h=max(w.y-6.,0.)*.2; vec2 a=(w.xz-uLc.xy)/256.+.5,e=abs(a-.5); return texture(uLm,a).rgb*smoothstep(.495,.44,max(e.x,e.y))*uWy.x*.34/(1.+h*h); }
float sunlit(vec3 W,vec3 N){ vec3 p=(uSS*vec4(W+N*.25,1.)).xyz; vec2 z=abs(p.xy-.5)*2.; return max(z.x,z.y)<.97?texture(uShS,p):1.; }
void main(){
  float dist=length(vR); vec3 V=vR/dist,N=normalize(vN),W=vR+uEye; mediump vec3 tint=lin(vC.rgb),alb=tint,through; mediump float alpha=1.,wrap,ao=vAO,toSun=pow(max(dot(V,uSun),0.),4.); bool front=dot(N,V)<0.;
  if(vMat==40){
    mediump vec4 q=texture(uLeaf,vUV); mediump float cut=.42-.17*smoothstep(15.,120.,dist),hue=vn(W.xz*.11+3.);
    alpha=clamp((q.a-cut)/max(fwidth(q.a)*.5,.01)+.5,0.,1.); if(alpha<.3)discard;
    alb=lin(q.rgb)*mix(vec3(1),tint/(lum(tint)+.02),.45)*mix(vec3(.78,.88,.70),vec3(1.02,.94,.66),hue); alb=mix(vec3(lum(alb)),alb,.62)*mix(vec3(.44,.50,.48),vec3(.70,.64,.50),smoothstep(.2,.9,ao*.55+N.y*.35+hue*.25));
    alb=mix(alb,vec3(.78,.81,.86),uWx.y*.75*smoothstep(.1,.7,N.y+.4*hue-.1)); through=alb*vec3(1.30,1.22,.55)*(.20+1.05*toSun); wrap=.30;
  } else if(vMat==44){
    N=normalize(mix(front?N:-N,vec3(0,1,0),.55)); alb*=.72+.56*vn(W.xz*.43); if(photoAt(W.xz))alb=mix(alb,photo(W.xz)*1.25,.55);
    ao*=mix(.45,1.,clamp(vUV.y,0.,1.)); through=alb*vec3(1.4,1.5,.6)*(.22+1.3*toSun)*clamp(vUV.y+.2,0.,1.); wrap=.4;
  } else { N=front?N:-N; alb*=.94+.10*vn(vUV*40.); through=alb*(.35*max(-dot(N,uSun),0.)+.9*toSun); wrap=.15; }
  mediump float sh=sunlit(W,vMat==45?vec3(0):N),nl=max((dot(N,uSun)+wrap)/(1.+wrap),0.);
  mediump vec3 col=alb*(mix(uAmb[3],uAmb[2],N.y*.5+.5)*(.30+.95*ao)+lampL(W)+uKey*nl*sh*mix(ao,1.,.5))+through*uKey*sh*ao;
  oC=vec4(tone(aerial(col,V,dist,W.y)),alpha); })";
static const char*rdRfFS=R"(
in vec3 vR; in vec3 vN; in vec2 vUV; in mediump vec4 vC; in mediump float vAO; flat in int vMat; out highp vec4 oC;
uniform vec3 uEye; uniform sampler2DArray uTex; uniform mediump sampler2D uLeaf; uniform vec3 uAmb[6]; uniform float uLay; uniform highp sampler2D uLm; uniform vec4 uLc;
void main(){ vec3 W=vR+uEye; if(W.y<(uWy.w>1.?-2.42:.24))discard; int m=vMat; vec3 N=normalize(vN),t=lin(vC.rgb),e=vec3(0); if(m==40){ vec4 q=texture(uLeaf,vUV); if(q.a<.45)discard; t=lin(q.rgb); } else if(m==19||m==31){ vec3 q=texture(uTex,vec3(vUV,float(m)<uLay?float(m):19.)).rgb; if(m==19&&max(q.r,max(q.g,q.b))<.06)discard; t*=lin(q); e=t*.2*uWy.z; } else if(m<19)t*=lin(texture(uTex,vec3(vUV*.3,float(m))).rgb);
  if(m==42)e=t*2.6*uWy.z; if(m==32||m==33){ float shop=m==33?1.:0.; vec3 T=normalize(cross(vec3(0,1,0),N)),o=W-T*vUV.x-vec3(0,vUV.y,0); vec2 id=floor(vec2(o.x+o.z*1.7,o.y*.9+o.z*.3)*1.3+.5)+floor((vUV+vec2(.9,.8))/vec2(3.4,3.1))*7.; float h=h21(id); e=shop>.5?vec3(.75,.58,.38)*uWy.z:h>1.-uWy.y?vec3(.75,.45,.19)*uWy.z:uAmb[2]*.1; t=vec3(0); }
  float hy=max(W.y-3.5,0.)*.3; vec3 L=texture(uLm,(W.xz+N.xz*1.1-uLc.xy)/256.+.5).rgb*uWy.x/(1.+hy*hy); L/=1.+.42*lum(L); vec3 c=t*(mix(uAmb[3],uAmb[2],N.y*.5+.5)*vAO+uKey*max(dot(N,uSun),0.)*.6+L)+e; oC=vec4(mix(c,hazeC(vR),1.-exp(-length(vR)*uWx.z*.8)),1.); })";
static const char*rdLmVS="layout(location=0) in vec4 aP;layout(location=1) in vec3 aC;uniform vec4 uC;out vec2 vU;out vec3 vC;void main(){vU=aP.zw;vC=aC;gl_Position=vec4((aP.xy-uC.xy)*uC.z,0.,1.);}";
static const char*rdLmFS="in vec2 vU;in vec3 vC;out vec4 oC;void main(){float d=dot(vU,vU);if(d>1.)discard;float a=1.-d;vec3 c=abs(vC)*(a*a/(1.+7.*d));oC=vec4(c,vC.r<0.?dot(c,vec3(.2126,.7152,.0722)):0.);}";
static const char*rdFxVS="layout(location=0) in vec3 aP;layout(location=1) in vec2 aU;layout(location=2) in vec4 aC;uniform mat4 uVP;out vec2 vU;out vec4 vC;void main(){vU=aU;vC=aC;gl_Position=uVP*vec4(aP,1.);}";
static const char*rdFxFS="in vec2 vU;in vec4 vC;out vec4 oC;void main(){float d=length(vU);float a=d<.0001?1.:max(1.-d,0.);a=a*a*(3.-2.*a);\n#ifdef PQ\noC=vec4(outS(vC.rgb),vC.a*a*.7);\n#elif defined(HQ)\nvec3 c=vC.rgb*vC.rgb;oC=vec4(sqrt(c/(1.+max(c.r,max(c.g,c.b))))*1.12,vC.a*a);\n#else\noC=vec4(vC.rgb*HK,vC.a*a);\n#endif\n}";
static const char*rdTxVS="uniform vec4 uQ[2];uniform vec4 uF;out vec2 vU;void main(){vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1);vU=p*uF.xy;gl_Position=vec4(uQ[0].xy+uQ[0].zw*(p.x-.5)+uQ[1].xy*(p.y-.5),0.,1.);}";
static const char*rdTxFS="in vec2 vU;uniform sampler2D uT;uniform vec4 uF;out vec4 oC;void main(){vec3 t=texture(uT,vU).rgb;\n#ifdef PQ\noC=vec4(uF.w>.5?t:outS(t),uF.z);\n#else\noC=vec4(t/(uF.w>.5?HK:1.),uF.z);\n#endif\n}";
#ifndef RD_HQ
static const char*rdGlowFS="in vec2 vU;uniform sampler2D uT;uniform vec4 uF;out vec4 oC;void main(){vec2 d=uF.zw;vec3 c=texture(uT,vU).rgb*4.+(texture(uT,vU+vec2(d.x,0.)).rgb+texture(uT,vU-vec2(d.x,0.)).rgb+texture(uT,vU+vec2(0.,d.y)).rgb+texture(uT,vU-vec2(0.,d.y)).rgb)*2.+texture(uT,vU+d).rgb+texture(uT,vU-d).rgb+texture(uT,vU+vec2(d.x,-d.y)).rgb+texture(uT,vU+vec2(-d.x,d.y)).rgb;c/=16.;float l=max(c.r,max(c.g,c.b));oC=vec4(c*smoothstep(.42,.95,l)*vec3(.40,.35,.28),1.);}";
#endif
static const char*rdCasFS="in vec2 vU;uniform sampler2D uT;uniform vec4 uD;uniform vec3 uK;out vec4 oC;void main(){vec2 u=min(vU,uD.zw);vec3 c=texture(uT,u).rgb,a=texture(uT,u+vec2(uD.x,0.)).rgb,b=texture(uT,u-vec2(uD.x,0.)).rgb,d=texture(uT,min(u+vec2(0.,uD.y),uD.zw)).rgb,e=texture(uT,u-vec2(0.,uD.y)).rgb;float n=min(c.g,min(min(a.g,b.g),min(d.g,e.g))),x=max(c.g,max(max(a.g,b.g),max(d.g,e.g)));float w=-.17*sqrt(clamp(min(n,1.-x)/max(x,.01),0.,1.));vec3 o=(c+(a+b+d+e)*w)/(1.+4.*w);oC=vec4(clamp(o,0.,1.)*uK/HK,1.);}";
static const char*rdOutFS="in vec2 vU;uniform sampler2D uT;uniform vec4 uD;uniform vec3 uK;uniform vec4 uO;out vec4 oC;void main(){vec3 c=texture(uT,min(vU+uO.xy,uD.zw)).rgb*uK/HK;\n#ifdef PQ\nif(uO.z>.5)c=inS(c);\n#endif\noC=vec4(uO.z>.5?min(c,1.):c,1.);}";
static const char*rdSkyVS="out vec2 vP;void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);vP=p;gl_Position=vec4(p,1.,1.);}";
static const char*rdSkyFS=R"(
in vec2 vP; uniform mat4 uInv; out vec4 oC;
void main(){ vec3 d=normalize((uInv*vec4(vP,0.,0.)).xyz+vec3(uInv[3])); vec3 c=skyColor(d); float sg=max(dot(d,uSun),0.); c+=uKey*vec3(1.,.86,.66)*(.035*pow(sg,24.)+.16*pow(sg,400.)); c*=mix(vec3(1),mix(vec3(1.10,1.,.88),vec3(.66,.80,.88),smoothstep(-.02,.62,d.y)),1.-uSkP.y); float k=clamp(uWx.z*650.,0.,1.); c=mix(c,hazeC(d),max(.75*exp(-max(d.y,0.)*mix(24.,5.,k)),k*k*.85)); oC=vec4(tone(c),1.); })";
static const char*rdBlobVS="uniform mat4 uVP;uniform vec4 uC,uX;out vec2 vP;void main(){vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;vP=p;vec2 f=vec2(-uX.y,uX.x);vec2 w=uC.xz+uX.xy*p.x*uX.z+f*p.y*uX.w;gl_Position=uVP*vec4(w.x,uC.y,w.y,1.);}";
static const char*rdBlobFS="in vec2 vP;out vec4 oC;void main(){vec2 q=max(abs(vP)-.45,0.)/.55;float a=1.-smoothstep(0.,1.,length(q));oC=vec4(0.,0.,0.,a*.62);}";
static const char*rdUiVS="layout(location=0) in vec2 aP;layout(location=1) in vec2 aU;layout(location=2) in vec4 aC;uniform vec2 uS;out vec2 vU;out vec4 vC;void main(){vU=aU;vC=aC;gl_Position=vec4(aP.x/uS.x*2.-1.,1.-aP.y/uS.y*2.,0.,1.);}";
static const char*rdUiFS="in vec2 vU;in vec4 vC;out vec4 oC;void main(){float r=length(vU),w=max(fwidth(r),1e-5);oC=vec4(outS(vC.rgb),outA(vC.rgb,vC.a*(1.-smoothstep(1.-w,1.,r))));}";
int gHdr=0;
static const char*rdHdrGL0(){ return gHdr==1?R"(#define HK 1.
#define PQ 1
vec3 outS(vec3 s){ vec3 l=pow(max(s,0.),vec3(2.2))*.0203; l=mat3(.6274,.0691,.0164,.3293,.9195,.0880,.0433,.0114,.8956)*l; l=pow(l,vec3(.1593017578)); return pow((.8359375+18.8515625*l)/(1.+18.6875*l),vec3(78.84375)); }
float outA(vec3 c,float a){ return a*mix(.62,1.,dot(c,vec3(.3333))); }
vec3 inS(vec3 e){ vec3 p=pow(max(e,0.),vec3(1./78.84375)),l=pow(max(p-.8359375,0.)/(18.8515625-18.6875*p),vec3(6.2773946)); l=mat3(1.6605,-.1246,-.0182,-.5876,1.1329,-.1006,-.0728,-.0083,1.1187)*l; return pow(max(l/.0203,0.),vec3(1./2.2)); }
)":gHdr==2?"#define HK (1./1.88)\nvec3 outS(vec3 s){return s;}\nfloat outA(vec3 c,float a){return a;}\n":"#define HK 1.\nvec3 outS(vec3 s){return s;}\nfloat outA(vec3 c,float a){return a;}\n"; }
static const char*rdHdrGL(){ static std::string o; o=rdHdrGL0(); return o.c_str(); }
static GLuint rdProgram(const char*d,const char*vs,const char*fa,const char*fb){ GLuint p=glCreateProgram(); for(int i=0;i<2;i++){ GLuint s=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER); const char*q[5]={RD_HDR,rdHdrGL(),d,i?fa:vs,i?fb:""}; glShaderSource(s,5,q,nullptr);glCompileShader(s); GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok); if(!ok){char b[2000]="";glGetShaderInfoLog(s,2000,nullptr,b);LOGI("shader %s%d: %s",d,i,b);} glAttachShader(p,s);glDeleteShader(s);}
  glLinkProgram(p);GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char b[2000]="";glGetProgramInfoLog(p,2000,nullptr,b);LOGI("link %s: %s",d,b);} return p; }
static RdProg rdLoc(GLuint p){ auto L=[&](const char*n){char b[40];snprintf(b,40,"b_%s",n);int l=glGetUniformLocation(p,b);return l>=0?l:glGetUniformLocation(p,n);}; RdProg r{p,L("uVP"),L("uM"),L("uT"),L("uEye"),L("uSun"),L("uTime"),L("uSS"),L("uSD"),L("uSkP"),L("uRes"),L("uAmb"),L("uLay"),L("uHz"),L("uKey"),L("uWx"),L("uWy"),L("uLc"),-1,glGetUniformLocation(p,"uTime"),glGetUniformLocation(p,"uEye"),glGetUniformLocation(p,"uWb"),glGetUniformLocation(p,"uOr")}; glUseProgram(p); const char*s[16]={"uTex","uTexN","uShS","uShD","uRel","-","uOrtho","uLeaf","-","-","uNoise","uLm","uLt","uRf","-","uShR"}; for(int i=0;i<16;i++)if(L(s[i])>=0)glUniform1i(L(s[i]),i); return r; }
#ifndef __ANDROID__
static void rdEtc(const uint8_t*b,uint32_t*o,int st,int w,int h){ static const int T[8][2]={{2,8},{5,17},{9,29},{13,42},{18,60},{24,80},{33,106},{47,183}}; int c[2][3]; bool df=b[3]&2,fl=b[3]&1;
  for(int i=0;i<3;i++){ if(df){int a=b[i]>>3,e=b[i]&7;if(e>3)e-=8;int q=(a+e)&31;c[0][i]=a<<3|a>>2;c[1][i]=q<<3|q>>2;}else{c[0][i]=(b[i]>>4)*17;c[1][i]=(b[i]&15)*17;} }
  uint32_t ms=b[4]<<8|b[5],ls=b[6]<<8|b[7]; for(int x=0;x<4&&x<w;x++)for(int y=0;y<4&&y<h;y++){int k=x*4+y,s=fl?y>1:x>1,t=s?(b[3]>>2)&7:b[3]>>5,d=T[t][(ls>>k)&1];if((ms>>k)&1)d=-d;auto q=[&](int i){int z=c[s][i]+d;return z<0?0:z>255?255:z;};o[y*st+x]=rgba8(q(0),q(1),q(2),255);} }
#endif
#ifndef __ANDROID__
static void rdBc1(const uint8_t*etc,uint8_t*o){ uint32_t px[16]; rdEtc(etc,px,4,4,4); float P[16][3],m[3]={0,0,0},C[6]={}; for(int i=0;i<16;i++)for(int k=0;k<3;k++){P[i][k]=(float)(px[i]>>(8*k)&255);m[k]+=P[i][k]/16;}
  for(int i=0;i<16;i++){float a=P[i][0]-m[0],b=P[i][1]-m[1],c=P[i][2]-m[2];C[0]+=a*a;C[1]+=a*b;C[2]+=a*c;C[3]+=b*b;C[4]+=b*c;C[5]+=c*c;} float v[3]={C[0]+C[1]+C[2]+.01f,C[1]+C[3]+C[4]+.02f,C[2]+C[4]+C[5]+.01f}; if(C[3]>=C[0]&&C[3]>=C[5]){v[0]=C[1];v[1]=C[3]+.01f;v[2]=C[4];}else if(C[0]>=C[5]){v[0]=C[0]+.01f;v[1]=C[1];v[2]=C[2];}else{v[0]=C[2];v[1]=C[4];v[2]=C[5]+.01f;}
  for(int t=0;t<3;t++){float a=C[0]*v[0]+C[1]*v[1]+C[2]*v[2],b=C[1]*v[0]+C[3]*v[1]+C[4]*v[2],c=C[2]*v[0]+C[4]*v[1]+C[5]*v[2],l=std::max(fabsf(a),std::max(fabsf(b),fabsf(c)));if(l<1e-6f)break;v[0]=a/l;v[1]=b/l;v[2]=c/l;} float L=1/sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]),lo=1e9f,hi=-1e9f; for(float&q:v)q*=L;
  for(int i=0;i<16;i++){float d=0;for(int k=0;k<3;k++)d+=(P[i][k]-m[k])*v[k];lo=std::min(lo,d);hi=std::max(hi,d);} float in=(hi-lo)/32;lo+=in;hi-=in; auto Q=[&](float d){int q[3];for(int k=0;k<3;k++)q[k]=(int)(clampf(m[k]+v[k]*d,0,255)*(k==1?63:31)/255+.5f);return q[0]<<11|q[1]<<5|q[2];}; int c0=Q(hi),c1=Q(lo); if(c0<c1)std::swap(c0,c1);
  uint32_t ix=0; if(c0!=c1){ float E[4][3]; for(int j=0;j<2;j++){int c=j?c1:c0;E[j][0]=(c>>11)*255/31.f;E[j][1]=(c>>5&63)*255/63.f;E[j][2]=(c&31)*255/31.f;} for(int k=0;k<3;k++){E[2][k]=(2*E[0][k]+E[1][k])/3;E[3][k]=(E[0][k]+2*E[1][k])/3;} for(int i=0;i<16;i++){int b=0;float bd=1e9f;for(int j=0;j<4;j++){float d=0;for(int k=0;k<3;k++){float e=P[i][k]-E[j][k];d+=e*e;}if(d<bd){bd=d;b=j;}}ix|=(uint32_t)b<<(2*i);} }
  o[0]=(uint8_t)c0;o[1]=(uint8_t)(c0>>8);o[2]=(uint8_t)c1;o[3]=(uint8_t)(c1>>8);for(int i=0;i<4;i++)o[4+i]=(uint8_t)(ix>>(8*i)); }
#endif
static void rdLoadTex(int k){ std::vector<uint8_t> f; uint32_t h[6]={}; bool ok=plAsset(k?"texn.bin":"tex.bin",f)&&f.size()>24; if(ok){memcpy(h,f.data(),24);ok=h[0]==0x58545053&&(k==0||(float)h[1]==rdLay)&&h[1]>=20&&h[1]<=64&&h[2]&&h[2]<=4096&&h[3]&&h[3]<=4096&&h[4]&&h[4]<=13;}
  size_t need=24; if(ok){for(uint32_t m=0;m<h[4];m++)need+=(size_t)((std::max(1u,h[2]>>m)+3)/4)*((std::max(1u,h[3]>>m)+3)/4)*8*h[1];ok=f.size()>=need;}
  glGenTextures(1,&rdTex[k]);glActiveTexture(GL_TEXTURE0+k);glBindTexture(GL_TEXTURE_2D_ARRAY,rdTex[k]); int mips=1;
  if(ok){ if(!k)rdLay=(float)h[1]; mips=h[4]; size_t o=24; for(int m=0;m<mips;m++){ int w=std::max(1u,h[2]>>m),q=std::max(1u,h[3]>>m),bw=(w+3)/4,bh=(q+3)/4; size_t n=(size_t)bw*bh*8*h[1];
#ifdef __ANDROID__
      glCompressedTexImage3D(GL_TEXTURE_2D_ARRAY,m,h[5],w,q,h[1],0,(GLsizei)n,f.data()+o); gStats.texBytes+=n;
#elif defined(__EMSCRIPTEN__)
      static const bool etc=EM_ASM_INT({return GLctx.getExtension('WEBGL_compressed_texture_etc')?1:0;})!=0;
      if(etc)glCompressedTexImage3D(GL_TEXTURE_2D_ARRAY,m,h[5],w,q,h[1],0,(GLsizei)n,f.data()+o);
      else if(static const bool s3=EM_ASM_INT({return GLctx.getExtension('WEBGL_compressed_texture_s3tc')?1:0;})!=0;s3){ std::vector<uint8_t> d(n);for(size_t b=0;b<n;b+=8)rdBc1(f.data()+o+b,d.data()+b);glCompressedTexImage3D(GL_TEXTURE_2D_ARRAY,m,0x83F0,w,q,h[1],0,(GLsizei)n,d.data()); }
      else { if(!m)glTexStorage3D(GL_TEXTURE_2D_ARRAY,mips,GL_RGBA8,w,q,h[1]); std::vector<uint32_t> d((size_t)w*q); for(int l=0;l<(int)h[1];l++){const uint8_t*b=f.data()+o+(size_t)l*bw*bh*8;for(int y=0;y<bh;y++)for(int x=0;x<bw;x++,b+=8)rdEtc(b,d.data()+(size_t)y*4*w+x*4,w,w-x*4,q-y*4);glTexSubImage3D(GL_TEXTURE_2D_ARRAY,m,0,0,l,w,q,1,GL_RGBA,GL_UNSIGNED_BYTE,d.data());} } gStats.texBytes+=n;
#else
      static int bc=-1; if(bc<0)bc=rdExt("GL_EXT_texture_compression_s3tc"); if(bc){ std::vector<uint8_t> d(n); std::vector<std::thread> tb; size_t per=n/h[1]; std::atomic<int> nx{0}; for(int j=0;j<8;j++)tb.emplace_back([&]{for(int l;(l=nx++)<(int)h[1];)for(size_t b=l*per;b<(l+1)*per;b+=8)rdBc1(f.data()+o+b,d.data()+b);}); for(auto&t:tb)t.join(); glCompressedTexImage3D(GL_TEXTURE_2D_ARRAY,m,0x83F0,w,q,h[1],0,(GLsizei)n,d.data()); if(glGetError()){LOGI("no BC1 arrays, decoding");bc=0;} }
      if(!bc){ std::vector<uint32_t> d((size_t)w*q*h[1]); std::vector<std::thread> th; for(int l=0;l<(int)h[1];l++)th.emplace_back([&,l]{const uint8_t*b=f.data()+o+(size_t)l*bw*bh*8;uint32_t*p=d.data()+(size_t)l*w*q;for(int y=0;y<bh;y++)for(int x=0;x<bw;x++,b+=8)rdEtc(b,p+(size_t)y*4*w+x*4,w,w-x*4,q-y*4);}); for(auto&t:th)t.join();
      glTexImage3D(GL_TEXTURE_2D_ARRAY,m,GL_RGBA8,w,q,h[1],0,GL_RGBA,GL_UNSIGNED_BYTE,d.data()); } gStats.texBytes+=n;
#endif
      o+=n; } }
  else { LOGI("%s missing or damaged, using plain colours",k?"texn.bin":"tex.bin"); static const uint32_t C[20]={rgb(92,92,94),rgb(118,112,106),rgb(150,146,140),rgb(152,150,146),rgb(140,128,110),rgb(84,104,48),rgb(214,204,186),rgb(190,176,154),rgb(140,72,54),rgb(186,152,102),rgb(196,176,140),rgb(168,160,148),rgb(150,76,50),rgb(74,72,72),rgb(158,156,150),rgb(130,132,136),rgb(98,158,138),rgb(92,76,60),rgb(140,100,64),rgb(170,60,50)}; uint32_t d[20*16]; for(int l=0;l<20;l++)for(int i=0;i<16;i++)d[l*16+i]=k?rgb(128,128,200):shade(C[l],.94f+.03f*((i*7+l)%5)); glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,4,4,20,0,GL_RGBA,GL_UNSIGNED_BYTE,d); }
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,mips-1);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,mips>1?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT); if(!k)glTexParameterf(GL_TEXTURE_2D_ARRAY,0x84FE,4.f); while(glGetError()){} }
struct RdOrtho{GLuint tex=0; int mapId=0; v4 map{0,0,0,0};}; static RdOrtho rdOrtho;
static size_t rdEtcBytes(int w,int h){ return (size_t)((w+3)/4)*((h+3)/4)*8; }
static void rdOrthoLevel(int level,int w,int h,const uint8_t*etc){
#if defined(__APPLE__)&&!defined(__EMSCRIPTEN__)
  std::vector<uint8_t> bc(rdEtcBytes(w,h)); std::vector<std::thread> workers; std::atomic<size_t> next{0};
  for(int k=0;k<8;k++)workers.emplace_back([&]{ for(size_t row;(row=next.fetch_add(4096))<bc.size();)for(size_t b=row;b<std::min(row+4096,bc.size());b+=8)rdBc1(etc+b,bc.data()+b); });
  for(auto&t:workers)t.join();
  glCompressedTexImage2D(GL_TEXTURE_2D,level,0x83F0,w,h,0,(GLsizei)bc.size(),bc.data());
#else
#ifdef __EMSCRIPTEN__
  if(!EM_ASM_INT({return GLctx.getExtension('WEBGL_compressed_texture_etc')?1:0;})){
    std::vector<uint32_t> px((size_t)w*h); const uint8_t*b=etc;
    for(int y=0;y<h;y+=4)for(int x=0;x<w;x+=4,b+=8)rdEtc(b,px.data()+(size_t)y*w+x,w,w-x,h-y);
    glTexImage2D(GL_TEXTURE_2D,level,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data()); return; }
#endif
  glCompressedTexImage2D(GL_TEXTURE_2D,level,0x9274,w,h,0,(GLsizei)rdEtcBytes(w,h),etc);
#endif
}
static void rdLoadOrtho(){
  if(rdOrtho.tex&&rdOrtho.mapId==gMapId)return;
  if(rdOrtho.tex)glDeleteTextures(1,&rdOrtho.tex);
  rdOrtho={0,gMapId,{0,0,0,0}}; glGenTextures(1,&rdOrtho.tex); glActiveTexture(GL_TEXTURE6); glBindTexture(GL_TEXTURE_2D,rdOrtho.tex);
  struct Head{uint32_t magic,w,h,mips; float lox,loz,hix,hiz;} head{}; std::vector<uint8_t> file; char name[16]; snprintf(name,16,"ortho%d.bin",gMapId);
  bool ok=plAsset(name,file)&&file.size()>sizeof head; if(ok)memcpy(&head,file.data(),sizeof head);
  ok=ok&&head.magic==0x4F525448&&head.w&&head.w<=8192&&head.h&&head.h<=8192&&head.mips&&head.mips<=14&&head.hix>head.lox&&head.hiz>head.loz;
  size_t need=sizeof head; for(uint32_t m=0;ok&&m<head.mips;m++)need+=rdEtcBytes(std::max(1u,head.w>>m),std::max(1u,head.h>>m));
  if(ok&&file.size()>=need){
    size_t at=sizeof head;
    for(uint32_t m=0;m<head.mips;m++){ int w=std::max(1u,head.w>>m),h=std::max(1u,head.h>>m); rdOrthoLevel(m,w,h,file.data()+at); at+=rdEtcBytes(w,h); }
    rdOrtho.map={head.lox,head.loz,1/(head.hix-head.lox),1/(head.hiz-head.loz)};
    gStats.texBytes+=at; glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,head.mips-1); glTexParameterf(GL_TEXTURE_2D,0x84FE,8.f); while(glGetError()){}
  } else { head.mips=1; uint32_t mid=rgb(128,128,128); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,&mid); }
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,head.mips>1?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE); glActiveTexture(GL_TEXTURE5);
}
static void rdLoadLeaf(){ std::vector<uint8_t> f; uint32_t h[4]={}; bool ok=plAsset("leaf.bin",f)&&f.size()>16; if(ok){memcpy(h,f.data(),16);ok=h[0]==0x4641454C&&h[1]&&h[1]<=4096&&h[2]&&h[2]<=4096&&h[3]&&h[3]<=13;size_t n=16;if(ok){for(uint32_t m=0;m<h[3];m++)n+=(size_t)std::max(1u,h[1]>>m)*std::max(1u,h[2]>>m)*4;ok=f.size()>=n;}}
  glGenTextures(1,&rdLeafT);glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,rdLeafT);
  if(ok){size_t o=16;for(int m=0;m<(int)h[3];m++){int w=std::max(1u,h[1]>>m),e=std::max(1u,h[2]>>m);glTexImage2D(GL_TEXTURE_2D,m,GL_RGBA8,w,e,0,GL_RGBA,GL_UNSIGNED_BYTE,f.data()+o);o+=(size_t)w*e*4;}gStats.texBytes+=o;glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,h[3]-1);}
  else { const int N=512; std::vector<uint32_t> t(N*N,rgba8(70,84,34,0)); Rng g{77}; for(int c=0;c<4;c++)for(int k=0;k<260;k++){ float a=g.f()*2*PI,rr=sqrtf(g.f())*100,cx=(c&1)*256+128+cosf(a)*rr,cy=(c>>1)*256+128+sinf(a)*rr,b=g.f()*2*PI,L=g.r(9,17),B=L*.55f,sh=g.r(.55f,1.1f); for(int y=(int)(cy-L);y<=cy+L;y++)for(int x=(int)(cx-L);x<=cx+L;x++){float dx=x-cx,dy=y-cy,u=(dx*cosf(b)+dy*sinf(b))/L,v=(-dx*sinf(b)+dy*cosf(b))/B;if(x<0||y<0||x>=N||y>=N||fabsf(v)>(1-u*u)*(1-.3f*u))continue;t[y*N+x]=shade(c==2?rgb(168,140,48):rgb(92,110,44),sh*(fabsf(v)<.07f?1.2f:.92f+.1f*v));} } glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,N,N,0,GL_RGBA,GL_UNSIGNED_BYTE,t.data());glGenerateMipmap(GL_TEXTURE_2D);gStats.texBytes+=N*N*5; }
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE); }
struct RdLit{v3 p,c;float r;uint8_t k;}; struct RdLv{float x,z,u,v;v3 c;}; static std::vector<RdLit> rdLits,rdTr[2]; static std::vector<uint64_t> rdLh; static std::mutex rdLm; static std::vector<RdLv> rdLb; static std::vector<FxV> rdFxB[2]; static bool rdLd=true,rdRefl=false; static RdProg rdSkyR;
static GLuint rdPOut,rdPCas,rdPLm,rdPFx,rdPTx,rdLt[2],rdLf[2],rdLvao,rdLvb,rdFvao,rdFvb,rdRt,rdRf,rdRd,rdBt,rdBf,rdPh[8],rdPf[8]; static int rdRw,rdRh; static v4 rdLc={0,0,0,0}; static float rdLk[4]; static uint32_t rdPend=0; struct RdOp{int a,slot;float x,y,w,h,g,al;}; static std::vector<RdOp> rdOps;
float gRdBlur=0,gRdFade=0,gRdShake=0; v3 gRdTint={1,1,1};
void rdLightStatic(v3 p,v3 c,float r,uint8_t k){ uint64_t h=(((uint64_t)(int64_t)lrintf(p.x*8))&0xfffff)|(((uint64_t)(int64_t)lrintf(p.z*8)&0xfffff)<<20)|(((uint64_t)(int64_t)lrintf(p.y*8)&0xfff)<<40)|1ull<<60; std::lock_guard<std::mutex> l(rdLm); if(rdLh.empty())rdLh.assign(1<<16,0); if(rdLits.size()>40000)return; uint32_t i=(uint32_t)((h*0x9E3779B97F4A7C15ull)>>48); while(rdLh[i]){if(rdLh[i]==h)return;i=(i+1)&65535;} rdLh[i]=h; rdLits.push_back({p,c,r,k}); rdLd=true; }
void rdLightClear(){ std::lock_guard<std::mutex> l(rdLm); rdLits.clear();std::fill(rdLh.begin(),rdLh.end(),0);rdLd=true; }
void rdLight(v3 p,v3 c,float r){ if(gPass==PS_MAIN&&!rdRefl&&rdTr[0].size()<400)rdTr[0].push_back({p,c,r,LK_ALWAYS}); }
void rdFx(const FxV*v,int n,bool add){ if(gPass==PS_MAIN&&!rdRefl&&rdFxB[add].size()+n<150000)rdFxB[add].insert(rdFxB[add].end(),v,v+n); }
static void rdTexT(GLuint&t,GLuint&f,int unit,GLenum in,int w,int h,GLenum ty){ glGenTextures(1,&t);glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,in,w,h,0,GL_RGBA,ty,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);gStats.texBytes+=(size_t)w*h*(ty==GL_HALF_FLOAT?8:4); }
static void rdInit3(){ rdTexT(rdLt[0],rdLf[0],11,GL_RGBA16F,512,512,GL_HALF_FLOAT);rdTexT(rdLt[1],rdLf[1],12,GL_RGBA16F,256,256,GL_HALF_FLOAT); rdRh=RD_MAXH>1080?std::min(gH,2000)/2:std::min(gH,1080)/3;rdRw=rdRh*gW/gH; rdTexT(rdRt,rdRf,13,GL_RGBA16F,rdRw,rdRh,GL_HALF_FLOAT); glGenRenderbuffers(1,&rdRd);glBindRenderbuffer(GL_RENDERBUFFER,rdRd);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,rdRw,rdRh);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,rdRd); rdTexT(rdBt,rdBf,14,GL_RGBA8,192,96,GL_UNSIGNED_BYTE);
  rdPLm=rdProgram("",rdLmVS,"",rdLmFS);rdPFx=rdProgram("",rdFxVS,"",rdFxFS);rdPTx=rdProgram("",rdTxVS,"",rdTxFS);rdPCas=rdProgram("",rdTxVS,"",rdCasFS);glUseProgram(rdPCas);glUniform1i(glGetUniformLocation(rdPCas,"uT"),14);rdPOut=rdProgram("",rdTxVS,"",rdOutFS);glUseProgram(rdPOut);glUniform1i(glGetUniformLocation(rdPOut,"uT"),14); glUseProgram(rdPTx);glUniform1i(glGetUniformLocation(rdPTx,"uT"),14);
  glGenVertexArrays(1,&rdLvao);glGenBuffers(1,&rdLvb);glBindVertexArray(rdLvao);glBindBuffer(GL_ARRAY_BUFFER,rdLvb);for(int i=0;i<2;i++)glEnableVertexAttribArray(i);glVertexAttribPointer(0,4,GL_FLOAT,0,28,(void*)0);glVertexAttribPointer(1,3,GL_FLOAT,0,28,(void*)16);
  glGenVertexArrays(1,&rdFvao);glGenBuffers(1,&rdFvb);glBindVertexArray(rdFvao);glBindBuffer(GL_ARRAY_BUFFER,rdFvb);for(int i=0;i<3;i++)glEnableVertexAttribArray(i);glVertexAttribPointer(0,3,GL_FLOAT,0,24,(void*)0);glVertexAttribPointer(1,2,GL_FLOAT,0,24,(void*)12);glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,1,24,(void*)20);glBindVertexArray(0);
  for(int i=0;i<2;i++)rdTr[i].reserve(400);rdLb.reserve(6*2000);rdFxB[0].reserve(20000);rdFxB[1].reserve(20000);rdOps.reserve(32); }
static float rdRfD=90,rdWat=0;
#if !defined(__ANDROID__)&&!defined(__EMSCRIPTEN__)
float rdMeanLum(){ static std::vector<float> b; int w=std::max(1,rdFW>>4),h=std::max(1,rdFH>>4); b.resize((size_t)w*h*4); glActiveTexture(GL_TEXTURE14);glBindTexture(GL_TEXTURE_2D,rdCol);glGenerateMipmap(GL_TEXTURE_2D);glGetTexImage(GL_TEXTURE_2D,4,GL_RGBA,GL_FLOAT,b.data());glActiveTexture(GL_TEXTURE5); double s=0; for(size_t i=0;i<b.size();i+=4)s+=b[i]+b[i+1]+b[i+2]; return (float)(s/(3.0*w*h)); }
#endif
static float rdDark(){ return std::max(gWorld.night,gWorld.lamps); }
static float rdKind(int k){ return k==LK_LAMP?gWorld.lamps:k==LK_SHOP?rdDark():k==LK_XMAS?gWorld.xmas*(.15f+.85f*rdDark()):1.f; }
static void rdSplat(int m,const std::vector<RdLit>&L,v2 c,float size){ rdLb.clear(); for(auto&l:L){ float k=m?1.f:rdKind(l.k); if(k<.02f||fabsf(l.p.x-c.x)>size*.5f+l.r||fabsf(l.p.z-c.y)>size*.5f+l.r)continue; if(rdLb.size()>6*4000)break; for(int i=0;i<6;i++){static const float U[6]={-1,1,1,-1,1,-1},V[6]={-1,-1,1,-1,1,1};rdLb.push_back({l.p.x+U[i]*l.r,l.p.z+V[i]*l.r,U[i],V[i],!m&&l.k==LK_SHOP&&l.r>=9?v3{-l.c.x*k-1e-5f,l.c.y*k,l.c.z*k}:l.c*k});} }
  int n=m?256:512; glBindFramebuffer(GL_FRAMEBUFFER,rdLf[m]);glViewport(0,0,n,n);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT); if(rdLb.empty())return; glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glUseProgram(rdPLm);static GLint u=glGetUniformLocation(rdPLm,"uC");glUniform4f(u,c.x,c.y,2/size,0);glBindVertexArray(rdLvao);glBindBuffer(GL_ARRAY_BUFFER,rdLvb);glBufferData(GL_ARRAY_BUFFER,rdLb.size()*28,rdLb.data(),GL_STREAM_DRAW);glDrawArrays(GL_TRIANGLES,0,(GLsizei)rdLb.size());gStats.draws++; glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST); }
static void rdLights(v3 c){ v2 a={floorf(c.x*2)/2,floorf(c.z*2)/2}; float k[4];for(int i=0;i<4;i++)k[i]=rdKind(i); bool d=rdLd||len(a-v2{rdLc.x,rdLc.y})>12; for(int i=0;i<4;i++)d|=fabsf(k[i]-rdLk[i])>.03f; static double lt=0; double t=plNow(); if(d&&(gShotMode||t-lt>.12)){lt=t;memcpy(rdLk,k,sizeof k);rdLc.x=a.x;rdLc.y=a.y;std::lock_guard<std::mutex> l(rdLm);rdLd=false;rdSplat(0,rdLits,a,256);}
  static bool had=true; std::swap(rdTr[0],rdTr[1]);rdTr[0].clear(); v2 b={floorf(c.x*2.6667f)/2.6667f,floorf(c.z*2.6667f)/2.6667f}; rdLc.z=b.x;rdLc.w=b.y; if(had||!rdTr[1].empty())rdSplat(1,rdTr[1],b,96); had=!rdTr[1].empty(); }
static void rdHalos(v3 r,v3 u){ float fog=clampf(gWorld.fog*1.2f+gWorld.rain*.5f+gWorld.snow*.4f,0,1.4f); std::lock_guard<std::mutex> l(rdLm); static std::vector<float> near; static float R=190; near.clear(); for(auto&q:rdLits){v3 d=q.p-gCam.eye;float D=dot(d,d);if(D<190*190&&rdKind(q.k)>.05f)near.push_back(D);} float R1=190; if(near.size()>900){std::nth_element(near.begin(),near.begin()+900,near.end());R1=sqrtf(near[900]);} R+=(R1-R)*.04f; for(auto&q:rdLits){ v3 d=q.p-gCam.eye; float D=dot(d,d); if(D>R*R)continue; float k=rdKind(q.k)*rdDark(); if(k<.05f||!rdVisible(q.p,2))continue; float D1=sqrtf(D),mx=std::max(q.c.x,std::max(q.c.y,q.c.z))+.001f,fade=smoothstep(R,R*.63f,D1)*smoothstep(1.6f,6.5f,D1);
    v3 e=q.c/mx; v3 p=q.p-d*(.35f/std::max(D1,.5f));
    if(q.k==LK_LAMP&&D1<75&&q.p.y>2.5f&&q.p.y<12){ v3 side=norm(cross(d,{0,1,0})),foot=q.p-v3{0,q.p.y-.05f,0}; float w=q.p.y*.62f,a=(.13f+.20f*fog)*smoothstep(75,40,D1)*smoothstep(2,7,D1)*std::min(k,1.f); uint32_t c=rgba8((int)(255*e.x),(int)(255*e.y),(int)(255*e.z),(int)(255*std::min(a,.5f))); FxV t0{q.p-side*.12f,-1,0,c},t1{q.p+side*.12f,1,0,c},tm{q.p,0,0,c},b0{foot-side*w,-1,1,c},b1{foot+side*w,1,1,c},bm{foot,0,1,c}; rdFxB[1].insert(rdFxB[1].end(),{t0,b0,bm,t0,bm,tm,tm,bm,b1,tm,b1,t1}); }
    for(int j=0;j<2;j++){ float s=(j?.32f:1.25f+2.6f*fog)*clampf(q.r/12,.25f,1.3f)*(1+D1*.004f),a=(j?.55f:.10f+.08f*fog)*fade*std::min(k,1.f); if(q.k==LK_SHOP)a*=.45f; uint32_t c=rgba8((int)(255*std::min(1.f,e.x+j*.3f)),(int)(255*std::min(1.f,e.y+j*.3f)),(int)(255*std::min(1.f,e.z+j*.25f)),(int)(255*std::min(1.f,a))); static const float U[6]={-1,1,1,-1,1,-1},V[6]={-1,-1,1,-1,1,1}; for(int i=0;i<6;i++)rdFxB[1].push_back({p+r*(U[i]*s)+u*(V[i]*s),U[i],V[i],c}); } } }
static void rdFxFlush(const m4&vp){ glUseProgram(rdPFx);static GLint u=glGetUniformLocation(rdPFx,"uVP");glUniformMatrix4fv(u,1,0,vp.m);glBindVertexArray(rdFvao);glEnable(GL_BLEND);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE); for(int a=0;a<2;a++){auto&b=rdFxB[a];if(b.empty())continue;glBlendFuncSeparate(GL_SRC_ALPHA,a?GL_ONE:GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);glBindBuffer(GL_ARRAY_BUFFER,rdFvb);glBufferData(GL_ARRAY_BUFFER,b.size()*24,b.data(),GL_STREAM_DRAW);glDrawArrays(GL_TRIANGLES,0,(GLsizei)b.size());gStats.draws++;gStats.tris+=(int)b.size()/3;b.clear();} glDepthMask(GL_TRUE);glDisable(GL_BLEND); }
static void rdTexQuad(GLuint t,float x,float y,float w,float h,float g,float al,bool flip){ float c=cosf(g),s=sinf(g),X=2.f/gW,Y=2.f/gH; glUseProgram(rdPTx);static GLint q=glGetUniformLocation(rdPTx,"uQ"),f=glGetUniformLocation(rdPTx,"uF"); float Q[8]={(x+w*.5f)*X-1,1-(y+h*.5f)*Y,w*c*X,-w*s*Y,h*s*X,h*c*Y,0,0};(void)flip; glUniform4fv(q,2,Q);glUniform4f(f,1,1,al,t==rdBt?1.f:0.f);glActiveTexture(GL_TEXTURE14);glBindTexture(GL_TEXTURE_2D,t);glActiveTexture(GL_TEXTURE5);glBindVertexArray(rdEmptyVao);glDrawArrays(GL_TRIANGLE_STRIP,0,4);gStats.draws++; }
static bool rdPhMake(int i){ if(i<0||i>7)return false; if(!rdPh[i])rdTexT(rdPh[i],rdPf[i],14,GL_RGBA8,512,384,GL_UNSIGNED_BYTE); return true; }
void rdPhotoTake(int i){ if(i>=0&&i<8)rdPend|=1u<<i; }
void rdPhotoQuad(int i,float x,float y,float w,float h,float g,float al){ if(i>=0&&i<8&&rdPh[i])rdOps.push_back({(int)rdUiBuf.size(),i,x,y,w,h,g,al}); }
bool rdPhotoRead(int i,std::vector<uint8_t>&o){ if(i<0||i>7||!rdPh[i])return false; o.resize(512*384*4);glBindFramebuffer(GL_READ_FRAMEBUFFER,rdPf[i]);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,o.data());glBindFramebuffer(GL_READ_FRAMEBUFFER,rdTarget);return true; }
void rdPhotoLoad(int i,const std::vector<uint8_t>&d){ if(d.size()<512*384*4||!rdPhMake(i))return; glActiveTexture(GL_TEXTURE14);glBindTexture(GL_TEXTURE_2D,rdPh[i]);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,d.data());glBindFramebuffer(GL_FRAMEBUFFER,rdTarget); }
static bool rdExt(const char*e){ GLint n=0;glGetIntegerv(GL_NUM_EXTENSIONS,&n);for(int i=0;i<n;i++){const char*s=(const char*)glGetStringi(GL_EXTENSIONS,i);if(s&&!strcmp(s,e))return true;}return false; }
static void rdWarm(); bool rdInit(){
  LOGI("GL %s | %s",(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION)); rdM.clear();rdM.push_back({});rdM.reserve(4096);rdUiBuf.reserve(120000);
#ifdef __ANDROID__
  if(rdExt("GL_EXT_multisampled_render_to_texture")){rdFT2DMS=(PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC)eglGetProcAddress("glFramebufferTexture2DMultisampleEXT");rdRBMS=(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC)eglGetProcAddress("glRenderbufferStorageMultisampleEXT");rdMS=rdFT2DMS&&rdRBMS;}
  if(rdExt("GL_EXT_disjoint_timer_query")){rdGetQ=(PFNGLGETQUERYOBJECTUI64VEXTPROC)eglGetProcAddress("glGetQueryObjectui64vEXT");rdHasQ=rdGetQ!=nullptr;}
#else
  rdMS=true;
#endif
  LOGI("msaa %d gputimer %d",rdMS,rdHasQ); if(rdHasQ)glGenQueries(4,rdQ);
  const char*D[2]={"","#define INST\n"},*S[2]={"#define SHADOW\n","#define SHADOW\n#define INST\n"}; bool ok=true; std::string pre=std::string(skyGLSL)+"\n"; for(const char*n:{"uSun","uTime","uSkP","uRes","uNoise","uHz","uKey","uWx","uWy","uEye","uAmb","uLay","uLc","lin","vn","vn4","hazeC","skyL","tone","refl","room","shelf","lamps"})pre+=std::string("#define ")+n+" b_"+n+"\n"; pre+=std::string(rdToneFn)+rdSkyFn; const char*F=pre.c_str(); for(int i=0;i<10;i++){char d[64];snprintf(d,64,"%s#define CLS %d\n",D[i&1],i>>1);rdPM[i]=rdLoc(rdProgram(d,rdVS,F,i>7?rdRfFS:i>5?rdLeafFS:rdFS));GLint l;glGetProgramiv(rdPM[i].p,GL_LINK_STATUS,&l);ok&=l!=0;} for(int i=0;i<2;i++){rdPS[i]=rdLoc(rdProgram(S[i],rdVS,"",rdFSh));}
  rdPSky=rdProgram("",rdSkyVS,F,rdSkyFS);rdSkyL[0]=glGetUniformLocation(rdPSky,"uInv");rdSkyL[1]=glGetUniformLocation(rdPSky,"uSun");rdSkyL[2]=glGetUniformLocation(rdPSky,"uTime"); rdPUI=rdProgram("",rdUiVS,"",rdUiFS);rdUiL=glGetUniformLocation(rdPUI,"uS");
  rdLoadTex(0);rdLoadTex(1);rdLoadLeaf();{ std::vector<uint32_t> px; const int rn=1024; reliefBake(px,rn); glGenTextures(1,&rdRel);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,rdRel);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,rn,rn,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,5);glTexParameterf(GL_TEXTURE_2D,0x84FE,8.f);while(glGetError()){} gStats.texBytes+=(size_t)rn*rn*5; }rdInit3(); glUseProgram(rdPSky);rdSkyR=rdLoc(rdPSky); { Rng g{5};std::vector<uint8_t> t(128*128*4);for(auto&b:t)b=(uint8_t)(g.f()*255.99f);GLuint n;glGenTextures(1,&n);glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D,n);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,t.data());glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR); }rdPBlob=rdProgram("",rdBlobVS,"",rdBlobFS);rdBlobL[0]=glGetUniformLocation(rdPBlob,"uVP");rdBlobL[1]=glGetUniformLocation(rdPBlob,"uC");rdBlobL[2]=glGetUniformLocation(rdPBlob,"uX");
  for(int i=0;i<2;i++){ int n=i?RD_DYS:RD_SHS; glGenTextures(1,&rdSh[i]);glActiveTexture(GL_TEXTURE2+i);glBindTexture(GL_TEXTURE_2D,rdSh[i]);glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,n,n,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glGenFramebuffers(1,&rdShF[i]);glBindFramebuffer(GL_FRAMEBUFFER,rdShF[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,rdSh[i],0);GLenum no=GL_NONE;glDrawBuffers(1,&no);glReadBuffer(GL_NONE);gStats.texBytes+=(size_t)n*n*2; }
  glGenVertexArrays(1,&rdEmptyVao); glGenBuffers(1,&rdInstVb);glBindBuffer(GL_ARRAY_BUFFER,rdInstVb);
#ifdef __ANDROID__
  { const char*ex=(const char*)glGetString(GL_EXTENSIONS); auto bs=(void(*)(GLenum,GLsizeiptr,const void*,GLbitfield))eglGetProcAddress("glBufferStorageEXT"); if(ex&&strstr(ex,"GL_EXT_buffer_storage")&&bs){ bs(GL_ARRAY_BUFFER,RD_INST_CAP,nullptr,0xC2); rdInstPtr=(uint8_t*)glMapBufferRange(GL_ARRAY_BUFFER,0,RD_INST_CAP,0xC2); LOGI("persistent instance buffer %d",rdInstPtr!=nullptr); if(!rdInstPtr){glDeleteBuffers(1,&rdInstVb);glGenBuffers(1,&rdInstVb);glBindBuffer(GL_ARRAY_BUFFER,rdInstVb);} } }
#endif
  if(!rdInstPtr)glBufferData(GL_ARRAY_BUFFER,RD_INST_CAP,nullptr,GL_STREAM_DRAW);
#ifdef __EMSCRIPTEN__
  rdInstPtr=(uint8_t*)malloc(RD_INST_CAP);
#endif
  glGenVertexArrays(1,&rdUiVao);glGenBuffers(1,&rdUiVb);glBindVertexArray(rdUiVao);glBindBuffer(GL_ARRAY_BUFFER,rdUiVb);for(int i=0;i<3;i++)glEnableVertexAttribArray(i);glVertexAttribPointer(0,2,GL_FLOAT,0,20,(void*)0);glVertexAttribPointer(1,2,GL_FLOAT,0,20,(void*)8);glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,1,20,(void*)16);glBindVertexArray(0);
  rdWarm(); return ok; }
GpuMesh rdUpload(const Mesh&m){ if(m.v.empty()||m.i.empty())return 0; RdMesh g{}; g.used=true; static std::vector<uint32_t> ix; { auto C=[&](size_t t){int q=m.v[m.i[t]].a.mat;return q==M_LEAF||q==M_BLADE||q==M_SAIL?3:q==M_SIGNS||q==M_PRODUCTS||q==M_RELIEF?2:q==M_WINDOW||q==M_SHOPGLASS?1:0;}; size_t N=m.i.size()/3*3; int o[5]={}; for(size_t t=0;t<N;t+=3)o[C(t)+1]+=3; for(int k=0;k<4;k++)o[k+1]+=o[k]; memcpy(g.cn,o,sizeof o); ix.resize(m.i.size()); for(size_t t=0;t<N;t+=3){int&k=o[C(t)];ix[k]=m.i[t];ix[k+1]=m.i[t+1];ix[k+2]=m.i[t+2];k+=3;} }g.n=(int)(m.i.size()/3*3); v3 lo{1e9f,1e9f,1e9f},hi=-lo; for(auto&q:m.v){float x=q.a.x/64.f,y=q.a.y/64.f,z=q.a.z/64.f;lo={std::min(lo.x,x),std::min(lo.y,y),std::min(lo.z,z)};hi={std::max(hi.x,x),std::max(hi.y,y),std::max(hi.z,z)};} g.lo=lo;g.hi=hi;g.c=(lo+hi)*.5f;g.r=len(hi-lo)*.5f+.1f;
  glGenBuffers(1,&g.vb);glGenBuffers(1,&g.ib);glGenVertexArrays(1,&g.vao);glGenVertexArrays(1,&g.ivao); g.small=m.v.size()<65536; g.bytes=m.v.size()*sizeof(VtxC)+m.i.size()*(g.small?2:4); if(g.small){ uint16_t*o=(uint16_t*)ix.data(); for(size_t t=0;t<ix.size();t++)o[t]=(uint16_t)ix[t]; }
  for(int k=0;k<2;k++){ glBindVertexArray(k?g.ivao:g.vao);glBindBuffer(GL_ARRAY_BUFFER,g.vb);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,g.ib); if(!k){glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(VtxC),m.v.data(),GL_STATIC_DRAW);glBufferData(GL_ELEMENT_ARRAY_BUFFER,m.i.size()*(g.small?2:4),ix.data(),GL_STATIC_DRAW);}
    for(int i=0;i<5;i++)glEnableVertexAttribArray(i); glVertexAttribPointer(0,3,GL_SHORT,0,20,(void*)0);glVertexAttribPointer(1,2,GL_UNSIGNED_BYTE,0,20,(void*)6);glVertexAttribPointer(2,4,GL_BYTE,0,20,(void*)8);glVertexAttribPointer(3,2,GL_UNSIGNED_SHORT,0,20,(void*)12);glVertexAttribPointer(4,4,GL_UNSIGNED_BYTE,1,20,(void*)16);
    if(k)for(int i=5;i<10;i++){glEnableVertexAttribArray(i);glVertexAttribDivisor(i,1);} } glBindVertexArray(0);
  gStats.meshBytes+=g.bytes; if(len(v2{m.org.x-rdShC.x,m.org.z-rdShC.z})<330)rdDirty=true;
  int id; if(!rdFreeList.empty()){id=rdFreeList.back();rdFreeList.pop_back();rdM[id]=g;}else{id=(int)rdM.size();rdM.push_back(g);} return id; }
void rdFree(GpuMesh h){ if(h<=0||h>=(int)rdM.size()||!rdM[h].used)return; RdMesh&g=rdM[h]; glDeleteBuffers(1,&g.vb);glDeleteBuffers(1,&g.ib);glDeleteVertexArrays(1,&g.vao);glDeleteVertexArrays(1,&g.ivao);gStats.meshBytes-=g.bytes;g=RdMesh{};rdFreeList.push_back(h); }
static void rdPlanes(const m4&v,v4*p){ for(int i=0;i<6;i++){float s=i&1?-1.f:1.f;int r=i/2;v4 q={v.m[3]+s*v.m[r],v.m[7]+s*v.m[4+r],v.m[11]+s*v.m[8+r],v.m[15]+s*v.m[12+r]};float l=1/len(v3{q.x,q.y,q.z});p[i]={q.x*l,q.y*l,q.z*l,q.w*l};} }
static bool rdSph(const v4*p,v3 c,float r){ for(int i=0;i<6;i++)if(p[i].x*c.x+p[i].y*c.y+p[i].z*c.z+p[i].w<-r)return false;return true; }
static bool rdBox(const v4*p,v3 lo,v3 hi){ for(int i=0;i<6;i++)if(p[i].x*(p[i].x>0?hi.x:lo.x)+p[i].y*(p[i].y>0?hi.y:lo.y)+p[i].z*(p[i].z>0?hi.z:lo.z)+p[i].w<0)return false;return true; }
bool rdVisible(v3 c,float r){ return rdSph(rdMainPl,c,r); }
static RdProg&rdUse(int inst,int c=0){ if(rdRefl)c=4; int k=gPass==PS_MAIN?c*2+inst:inst; RdProg&p=gPass==PS_MAIN?rdPM[k]:rdPS[k]; if(rdUsing!=k){rdUsing=k;glUseProgram(p.p);} return p; }
static RdMesh*rdGet(GpuMesh h){ return h>0&&h<(int)rdM.size()&&rdM[h].used?&rdM[h]:nullptr; }
static void rdCull(bool on){ static int c=-1; int w=on&&gPass==PS_MAIN; if(c!=w){c=w;if(w)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);} }
static void rdA2C(bool on){ static int c=0; if(c!=on){c=on;if(on)glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);else glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);} }
static void rdCount(int tris){gStats.draws++;gStats.tris+=tris;}
static void rdRanges(RdMesh*g,const m4&m,uint32_t c,bool cull){ bool mp=gPass==PS_MAIN&&!rdRefl; for(int k=0;k<(mp?4:1);k++){ int a=mp?g->cn[k]:0,b=mp?g->cn[k+1]:g->n; if(b<=a)continue; RdProg&p=rdUse(0,k); rdCull(cull&&k<3); if(mp)rdA2C(k==3); glUniformMatrix4fv(p.m,1,0,m.m); if(p.t>=0)glUniform4f(p.t,(c&255)/255.f,(c>>8&255)/255.f,(c>>16&255)/255.f,(c>>24)/255.f); glDrawElements(GL_TRIANGLES,b-a,g->small?GL_UNSIGNED_SHORT:GL_UNSIGNED_INT,(void*)(intptr_t)(a*(g->small?2:4)));rdCount((b-a)/3); } }
void rdDraw(GpuMesh h,v3 o){ RdMesh*g=rdGet(h); if(!g||(rdRefl&&len(v2{g->c.x+o.x-gCam.eye.x,g->c.z+o.z-gCam.eye.z})>g->r+rdRfD)||gPass==PS_SHADOW_DYN||!rdBox(rdPl,g->lo+o,g->hi+o))return; m4 m=translate(o); glBindVertexArray(g->vao); rdRanges(g,m,~0u,true); }
static float rdScale(const m4&m){ return sqrtf(std::max(m.m[0]*m.m[0]+m.m[1]*m.m[1]+m.m[2]*m.m[2],std::max(m.m[4]*m.m[4]+m.m[5]*m.m[5]+m.m[6]*m.m[6],m.m[8]*m.m[8]+m.m[9]*m.m[9]+m.m[10]*m.m[10]))); }
void rdDrawAt(GpuMesh h,const m4&m,uint32_t c){ RdMesh*g=rdGet(h); if(!g||gPass==PS_SHADOW_STATIC||!rdSph(rdPl,mulP(m,g->c),g->r*rdScale(m)))return;
  if(gPass==PS_SHADOW_DYN&&rdBn<48&&!gMap.b.empty()&&m.m[5]>.7f){ v3 e=(g->hi-g->lo)*.5f; float lx=len(v3{m.m[0],m.m[1],m.m[2]}),lz=len(v3{m.m[8],m.m[9],m.m[10]}); float hx=e.x*lx,hz=e.z*lz; v3 q=mulP(m,{g->c.x,g->lo.y,g->c.z}); if(std::max(hx,hz)>.18f&&std::min(hx,hz)>.09f&&rdVisible(q,3)){ float y=mapGround(q.x,q.z,q.y+.2f); if(q.y-y<.55f&&q.y-y>-.5f)rdBl[rdBn++]={{q.x,y+.06f,q.z},norm(v2{m.m[0],m.m[2]}),hx*1.22f+.10f,hz*1.1f+.10f}; } } glBindVertexArray(g->vao); rdRanges(g,m,c,false); }
void rdInst(GpuMesh h,const m4*m,const uint32_t*tint,int n){ RdMesh*g=rdGet(h); if(!g||n<=0||gPass==PS_SHADOW_DYN)return;
  while(n>0){ int k=std::min(n,4096),out=0; if(rdInstOff+k*68>RD_INST_CAP)rdInstOff=0; glBindBuffer(GL_ARRAY_BUFFER,rdInstVb); uint8_t*d=rdInstPtr?rdInstPtr+rdInstOff:(uint8_t*)glMapBufferRange(GL_ARRAY_BUFFER,rdInstOff,k*68,GL_MAP_WRITE_BIT|GL_MAP_INVALIDATE_RANGE_BIT|GL_MAP_UNSYNCHRONIZED_BIT); if(!d)return;
    for(int i=0;i<k;i++)if((!rdRefl||len(v2{m[i].m[12]-gCam.eye.x,m[i].m[14]-gCam.eye.z})<rdRfD)&&rdSph(rdPl,mulP(m[i],g->c),g->r*rdScale(m[i]))){memcpy(d+out*68,m[i].m,64);uint32_t t=tint?tint[i]:0xffffffffu;memcpy(d+out*68+64,&t,4);out++;} if(!rdInstPtr)glUnmapBuffer(GL_ARRAY_BUFFER);
    if(out){ rdCull(false);glBindVertexArray(g->ivao);glBindBuffer(GL_ARRAY_BUFFER,rdInstVb);
#ifdef __EMSCRIPTEN__
      glBufferSubData(GL_ARRAY_BUFFER,rdInstOff,out*68,d);
#endif
      for(int i=0;i<4;i++)glVertexAttribPointer(5+i,4,GL_FLOAT,0,68,(void*)(intptr_t)(rdInstOff+i*16));glVertexAttribPointer(9,4,GL_UNSIGNED_BYTE,1,68,(void*)(intptr_t)(rdInstOff+64)); { bool mp=gPass==PS_MAIN&&!rdRefl; for(int q=0;q<(mp?4:1);q++){ int a=mp?g->cn[q]:0,b=mp?g->cn[q+1]:g->n; if(b<=a)continue; rdUse(1,q); if(mp)rdA2C(q==3); glDrawElementsInstanced(GL_TRIANGLES,b-a,g->small?GL_UNSIGNED_SHORT:GL_UNSIGNED_INT,(void*)(intptr_t)(a*(g->small?2:4)),out);rdCount((b-a)/3*out); } }rdInstOff+=out*68; }
    m+=k;if(tint)tint+=k;n-=k; } }
void rdUI(const UiV*v,int n){ rdUiBuf.insert(rdUiBuf.end(),v,v+n); }
static m4 rdSunM(v3 c,float half,int res){ v3 r=norm(cross(v3{0,1,0},gSunDir)),u=cross(gSunDir,r); float tx=2*half/res,x=floorf(dot(c,r)/tx)*tx,y=floorf(dot(c,u)/tx)*tx,z=dot(c,gSunDir); v3 q=r*x+u*y+gSunDir*z; return ortho(-half,half,-half,half,0,half*2+400)*lookAt(q+gSunDir*(half+200),q,{0,1,0}); }
static void rdShadow(int k,const m4&vp,void(*dw)()){ gPass=k?PS_SHADOW_DYN:PS_SHADOW_STATIC; int n=k?RD_DYS:RD_SHS; glBindFramebuffer(GL_FRAMEBUFFER,rdShF[k]);glViewport(0,0,n,n);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(k?1.1f:1.6f,k?1.5f:2.5f);
  rdCur=vp;rdPlanes(vp,rdPl);rdUsing=-1;for(auto&p:rdPS){glUseProgram(p.p);glUniformMatrix4fv(p.vp,1,0,vp.m);glUniform1f(p.time,gTime);} dw(); glDisable(GL_POLYGON_OFFSET_FILL); }
#ifdef RD_HQ
#define RD_SCENE GL_RGB10_A2
static const char*rdPostHead="in vec2 vU;out vec4 oC;uniform sampler2D uA,uB,uC,uD,uE;uniform vec4 uP,uQ1,uQ2;\n";
static const char*rdPostVS="uniform vec2 uUse;out vec2 vU;void main(){vec2 p=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);vU=p*uUse;gl_Position=vec4(p*2.-1.,0.,1.);}";
static const char*rdDownFS=R"(
vec3 fetch(vec2 u){ vec3 c=texture(uA,min(u,uP.zw)).rgb; if(uQ1.x<.5)return c; c=min(c*c,vec3(.985)); return c/(1.-max(c.r,max(c.g,c.b))); }
void main(){
  vec2 t=uP.xy; vec3 c=fetch(vU)*4.;
  c+=fetch(vU+vec2(-2.,0.)*t)+fetch(vU+vec2(2.,0.)*t)+fetch(vU+vec2(0.,-2.)*t)+fetch(vU+vec2(0.,2.)*t);
  c+=(fetch(vU+vec2(-1.,-1.)*t)+fetch(vU+vec2(1.,-1.)*t)+fetch(vU+vec2(-1.,1.)*t)+fetch(vU+vec2(1.,1.)*t))*2.;
  oC=vec4(min(c/16.,vec3(24.)),1.);
})";
static const char*rdUpFS=R"(
void main(){
  vec2 t=uP.xy; vec3 c=texture(uA,min(vU,uP.zw)).rgb*4.;
  for(int i=0;i<4;i++){ vec2 a=i<2?vec2(i==0?-1.:1.,0.):vec2(0.,i==2?-1.:1.),b=vec2(i<2?-1.:1.,(i&1)==0?-1.:1.); c+=texture(uA,min(vU+a*t,uP.zw)).rgb*2.+texture(uA,min(vU+b*t,uP.zw)).rgb; }
  oC=vec4(c/16.,uQ1.x);
})";
static const char*rdAoFS=R"(
float zAt(vec2 u){ float d=texture(uA,u).r; return 2.*.15*3500./(3500.15-(d*2.-1.)*3499.85); }
vec3 at(vec2 c){ vec2 u=(floor(clamp(c,vec2(0.),uP.zw)/uP.xy+.25)+.5)*uP.xy; float z=zAt(u); return vec3((u/uQ2.xy*2.-1.)*uQ1.xy*z,-z); }
void main(){
  vec3 p=at(vU); float z=-p.z; if(z>140.){ oC=vec4(1.,z,0.,1.); return; }
  vec2 t=uP.xy; vec3 l=p-at(vU-vec2(t.x,0.)),r=at(vU+vec2(t.x,0.))-p,b=p-at(vU-vec2(0.,t.y)),u=at(vU+vec2(0.,t.y))-p;
  vec3 n=normalize(cross(abs(l.z)<abs(r.z)?l:r,abs(b.z)<abs(u.z)?b:u));
  float spin=fract(52.98292*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))))*6.2832,reach=mix(.55,2.2,smoothstep(4.,60.,z)),sum=0.,rim=0.;
  vec2 size=min(reach/(z*uQ1.xy)*.5,vec2(.16))*uQ2.xy;
  for(int i=0;i<12;i++){ float a=spin+float(i)*2.39996,k=sqrt((float(i)+.6)/12.); vec3 v=at(vU+vec2(cos(a),sin(a))*k*size)-p; float d2=dot(v,v); sum+=max(dot(v,n)-.012*z*.12-.015,0.)/(d2+.02)*reach*max(1.-d2/(reach*reach*2.2),0.); rim+=max(-dot(v,n)-.004*z-.03,0.)/(d2+.02)*max(1.-d2/(reach*reach*1.1),0.); }
  oC=vec4(mix(pow(max(1.-sum*.21,0.),1.45)+min(rim*.055,.42)*smoothstep(46.,8.,z),1.,smoothstep(90.,140.,z)),z,0.,1.);
})";
static const char*rdAoBlurFS=R"(
void main(){
  vec2 c=texture(uA,vU).rg,s=vec2(0.);
  for(int y=-2;y<2;y++)for(int x=-2;x<2;x++){ vec2 q=texture(uA,min(vU+(vec2(x,y)+.5)*uP.xy,uP.zw)).rg; float w=exp(-abs(q.g-c.g)/(c.g*.035+.02)); s+=vec2(q.r*w,w); }
  oC=vec4(s.x/max(s.y,1e-3),c.g,0.,1.);
})";
static const char*rdBounceFS=R"(
float zAt(vec2 u){ return texture(uA,min(u,uP.zw)).g; }
vec3 at(vec2 u){ float z=zAt(u); return vec3((u/uQ2.xy*2.-1.)*uQ1.xy*z,-z); }
void main(){
  vec3 p=at(vU); float z=-p.z; if(z>110.){ oC=vec4(0.); return; }
  vec2 t=uP.xy*2.; vec3 l=p-at(vU-vec2(t.x,0.)),r=at(vU+vec2(t.x,0.))-p,b=p-at(vU-vec2(0.,t.y)),u=at(vU+vec2(0.,t.y))-p;
  vec3 n=normalize(cross(abs(l.z)<abs(r.z)?l:r,abs(b.z)<abs(u.z)?b:u)),sum=vec3(0.);
  float spin=fract(52.98292*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))))*6.2832,reach=mix(1.6,7.,smoothstep(2.,50.,z));
  vec2 size=min(reach/(z*uQ1.xy)*.5,vec2(.24))*uQ2.xy;
  for(int i=0;i<14;i++){ float a=spin+float(i)*2.39996,k=(float(i)+.7)/14.; vec2 q=vU+vec2(cos(a),sin(a))*k*size; if(q.x<0.||q.y<0.||q.x>uP.z||q.y>uP.w)continue; vec3 v=at(q)-p; float d2=dot(v,v),c=max(dot(v,n)*inversesqrt(d2+1e-4)-.06,0.); sum+=texture(uB,q).rgb*c/(1.+d2/(reach*reach)*5.)*k; }
  oC=vec4(min(sum*.32,vec3(6.)),1.);
})";
static const char*rdSoftFS=R"(
void main(){ float c=texture(uB,vU).g; vec4 s=vec4(0.); for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){ vec2 o=vU+vec2(x,y)*uP.xy*1.3; float z=texture(uB,min(o,uP.zw)).g,w=exp(-abs(z-c)/(c*.06+.05)); s+=vec4(texture(uA,min(o,uP.zw)).rgb*w,w); } oC=vec4(s.rgb/max(s.a,1e-3),1.); })";
static const char*rdAirFS=R"(
float lum(vec3 c){ return dot(c,vec3(.2126,.7152,.0722)); }
uniform mat4 uSS; uniform vec3 uEy,uFw,uRi,uUp,uSunD,uKeyC,uHazeC; uniform vec4 uLmC,uAirP; uniform sampler2DShadow uSh; uniform sampler2D uLamp;
void main(){
  float z=texture(uA,vU).g; vec2 q=(vU/uQ2.xy*2.-1.)*uQ1.xy; vec3 d=uFw+uRi*q.x+uUp*q.y; float far=min(z,uAirP.y),L=length(d); vec3 dir=d/L; float jit=fract(52.98292*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))));
  float mu=dot(dir,uSunD),g=.70,phase=.10+.26*(1.-g*g)/pow(1.+g*g-2.*g*mu,1.5); vec3 sum=vec3(0.); float through=1.; const int N=22;
  for(int i=0;i<N;i++){ float a=(float(i)+jit)/float(N),t=far*a*a,dt=far*(2.*a)/float(N)*L; vec3 w=uEy+d*t; float den=uAirP.x*(.35+.65*exp(-max(w.y,0.)*.05)); vec3 s=(uSS*vec4(w,1.)).xyz; float lit=max(abs(s.x-.5),abs(s.y-.5))<.495?texture(uSh,s):1.;
    vec2 m=(w.xz-uLmC.xy)/256.+.5; vec3 lamp=max(abs(m.x-.5),abs(m.y-.5))<.48?texture(uLamp,m).rgb:vec3(0.); float h=max(w.y-4.5,0.); lamp*=uAirP.z*exp(-h*.35)/(1.+.8*lum(lamp));
    sum+=through*den*dt*(uKeyC*lit*phase+uHazeC*.10+lamp); through*=exp(-den*dt); }
  oC=vec4(sum,through);
})";
static const char*rdFinalFS=R"(
uniform sampler2D uF,uG,uZ; uniform vec2 uLens; uniform vec2 uLow; vec3 lift(sampler2D t,float z){ vec2 p=vU/uLow-.5,b=floor(p),f=p-b; vec4 s=vec4(0.); for(int y=0;y<2;y++)for(int x=0;x<2;x++){ vec2 u=(b+vec2(x,y)+.5)*uLow; float zi=texture(uC,u).g,w=(x==0?1.-f.x:f.x)*(y==0?1.-f.y:f.y)*exp(-abs(zi-z)/(z*.05+.06))+1e-4; s+=vec4(texture(t,u).rgb*w,w); } return s.rgb/s.a; } float zf(vec2 u){ float d=texture(uZ,u).r; return 2.*.15*3500./(3500.15-(d*2.-1.)*3499.85); }
float lens(float z){ float f=uLens.x; return z>f*2.2?(z-f*2.2)/z*uLens.y:clamp((f*.45-z)/max(z,.3)*uLens.y,0.,uLens.y*1.2); }
void main(){
  vec3 c=texture(uA,vU).rgb; c=min(c*c,vec3(.985)); c/=1.-max(c.r,max(c.g,c.b));
  float ao=texture(uC,vU).r; c*=mix(vec3(1.),pow(vec3(ao),vec3(1.10,1.,.90)),1.-.45*smoothstep(.35,1.6,lum(c)));
  vec2 q=vU/uQ2.xy-.5,s=(vU-uQ1.xy)/uQ2.xy*vec2(uQ2.z,1.);
  float zc=zf(vU),coc=lens(zc); if(coc>.6){ vec3 g=c; float w=1.; float spin=h21(gl_FragCoord.xy)*6.2832; for(int i=0;i<18;i++){ float a=spin+float(i)*2.39996,r=sqrt((float(i)+.5)/18.)*coc; vec2 o=vU+vec2(cos(a),sin(a))*r*uP.w*vec2(1./uQ2.z,1.); float zo=zf(o),k=zo>zc-.5||lens(zo)>r?1.:0.; vec3 e=texture(uA,o).rgb; e=min(e*e,vec3(.985)); e/=1.-max(e.r,max(e.g,e.b)); k*=1.+.35*min(lum(e),4.); g+=e*k; w+=k; } c=mix(c,g/w,smoothstep(.6,1.6,coc)); }
  vec3 gi=lift(uF,zc); c+=gi*mix(vec3(.22),c/(lum(c)+.05),.55)*.55; c+=lift(uG,zc);
  
  c=mix(c,texture(uB,vU).rgb/3.4*vec3(1.08,1.,.90),.13);
  c*=mix(clamp(pow(.38/max(lum(textureLod(uE,vec2(.5),9.).rgb),.01),.36),.80,1.75),1.,uQ1.w);
  oC=vec4(grade(c*(1.-dot(q,q)*.60),uQ1.w),1.);
})";
struct RdPass{GLuint p; GLint use,size,one,two;};
struct RdPost{GLuint scene,depth,fbo; GLuint bloom[6],bloomF[6],ao[2],aoF[2],gi[2],giF[2],air[2],airF[2]; RdPass down,up,occlude,smooth,bounce,soft,mist,final;};
static RdPost rdPost;
static RdPass rdPass(const char*head,const char*body){ GLuint p=rdProgram("",rdPostVS,head,body); glUseProgram(p); const char*n[10]={"uA","uB","uC","uD","uE","uF","uG","uSh","uLamp","uZ"}; const int at[10]={0,1,2,3,4,5,14,2,11,15}; for(int i=0;i<10;i++)if(GLint l=glGetUniformLocation(p,n[i]);l>=0)glUniform1i(l,at[i]); return{p,glGetUniformLocation(p,"uUse"),glGetUniformLocation(p,"uP"),glGetUniformLocation(p,"uQ1"),glGetUniformLocation(p,"uQ2")}; }
static void rdTarget2D(GLuint&tex,GLuint&fbo,GLenum fmt,int w,int h){
  if(!tex){ glGenTextures(1,&tex); glGenFramebuffers(1,&fbo); }
  glActiveTexture(GL_TEXTURE14); glBindTexture(GL_TEXTURE_2D,tex); glTexImage2D(GL_TEXTURE_2D,0,fmt,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
  for(GLenum e:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,e,GL_LINEAR);
  for(GLenum e:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,e,GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo); glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
}
static void rdPostSize(int w,int h){
  RdPost&P=rdPost;
  if(!P.down.p){
    std::string head=std::string(rdPostHead)+rdToneFn;
    P.down=rdPass(rdPostHead,rdDownFS); P.up=rdPass(rdPostHead,rdUpFS); P.occlude=rdPass(rdPostHead,rdAoFS); P.smooth=rdPass(rdPostHead,rdAoBlurFS); P.bounce=rdPass(rdPostHead,rdBounceFS); P.soft=rdPass(rdPostHead,rdSoftFS); P.mist=rdPass(rdPostHead,rdAirFS); P.final=rdPass(head.c_str(),rdFinalFS);
  }
  rdTarget2D(P.scene,P.fbo,RD_SCENE,w,h);
  if(!P.depth)glGenTextures(1,&P.depth);
  glBindTexture(GL_TEXTURE_2D,P.depth); glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
  for(GLenum e:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,e,GL_NEAREST);
  for(GLenum e:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,e,GL_CLAMP_TO_EDGE);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,P.depth,0);
  for(int i=0;i<6;i++)rdTarget2D(P.bloom[i],P.bloomF[i],GL_R11F_G11F_B10F,std::max(1,w>>(i+1)),std::max(1,h>>(i+1)));
  glBindTexture(GL_TEXTURE_2D,P.bloom[5]); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); glGenerateMipmap(GL_TEXTURE_2D);
  for(int i=0;i<2;i++)rdTarget2D(P.ao[i],P.aoF[i],GL_RG16F,w/2,h/2);
  for(int i=0;i<2;i++){ rdTarget2D(P.gi[i],P.giF[i],GL_R11F_G11F_B10F,w/4,h/4); rdTarget2D(P.air[i],P.airF[i],GL_RGBA16F,w/4,h/4); }
}
static void rdRun(const RdPass&pass,GLuint fbo,int shift,int rw,int rh,int srcShift,v4 one,v4 two,std::initializer_list<GLuint> src){
  int unit=0; for(GLuint t:src){ glActiveTexture(GL_TEXTURE0+unit++); glBindTexture(GL_TEXTURE_2D,t); }
  int w=std::max(1,rdFW>>srcShift),h=std::max(1,rdFH>>srcShift); float ux=(float)rw/rdFW,uy=(float)rh/rdFH;
  glBindFramebuffer(GL_FRAMEBUFFER,fbo); glViewport(0,0,std::max(1,rw>>shift),std::max(1,rh>>shift)); glUseProgram(pass.p);
  glUniform2f(pass.use,ux,uy); if(pass.p!=rdPost.final.p)glUniform4f(pass.size,1.f/w,1.f/h,ux-.5f/w,uy-.5f/h); glUniform4fv(pass.one,1,&one.x); glUniform4fv(pass.two,1,&two.x);
  glDrawArrays(GL_TRIANGLES,0,3); rdCount(1);
}
static v3 rdKeyC,rdHazeC; extern bool gSit;
static void rdPostRun(int rw,int rh,float dark){
  RdPost&P=rdPost; float ux=(float)rw/rdFW,uy=(float)rh/rdFH,ty=tanf(gCam.fov*.5f),tx=ty*gW/gH;
  glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFb); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,P.fbo); glBlitFramebuffer(0,0,rw,rh,0,0,rw,rh,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT,GL_NEAREST);
  glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); rdCull(false); glBindVertexArray(rdEmptyVao);
  for(int i=0;i<6;i++)rdRun(P.down,P.bloomF[i],i+1,rw,rh,i,{i?0.f:1.f,0,0,0},{},{i?P.bloom[i-1]:P.scene});
  rdRun(P.occlude,P.aoF[0],1,rw,rh,0,{tx,ty,0,0},{ux,uy,0,0},{P.depth});
  rdRun(P.smooth,P.aoF[1],1,rw,rh,1,{},{},{P.ao[0]});
  rdRun(P.bounce,P.giF[0],2,rw,rh,1,{tx,ty,0,0},{ux,uy,0,0},{P.ao[1],P.bloom[1]});
  rdRun(P.soft,P.giF[1],2,rw,rh,2,{},{},{P.gi[0],P.ao[1]});
  glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE);
  for(int i=4;i>=0;i--)rdRun(P.up,P.bloomF[i],i+1,rw,rh,i+2,{1,0,0,0},{},{P.bloom[i+1]});
  glDisable(GL_BLEND);
  v3 f=norm(gCam.at-gCam.eye),s=norm(cross(f,{0,1,0})),u=cross(s,f); float ahead=dot(gSunDir,f),k=std::max(ahead,.05f);
  v2 sun{(dot(gSunDir,s)/(k*tx)*.5f+.5f)*ux,(dot(gSunDir,u)/(k*ty)*.5f+.5f)*uy};
  { GLuint p=P.mist.p; glUseProgram(p); auto V=[&](const char*n,v3 q){ glUniform3f(glGetUniformLocation(p,n),q.x,q.y,q.z); }; V("uEy",gCam.eye);V("uFw",f);V("uRi",s);V("uUp",u);V("uSunD",gSunDir);V("uKeyC",rdKeyC*rdSkP[3]);V("uHazeC",rdHazeC*rdSkP[3]);
    static const m4 bias={{.5f,0,0,0,0,.5f,0,0,0,0,.5f,0,.5f,.5f,.5f,1}}; m4 ss=bias*rdSV; glUniformMatrix4fv(glGetUniformLocation(p,"uSS"),1,0,ss.m); glUniform4fv(glGetUniformLocation(p,"uLmC"),1,&rdLc.x);
    float low=smoothstep(.55f,.10f,gSunDir.y)*(1-dark); glUniform4f(glGetUniformLocation(p,"uAirP"),.00055f+.0008f*low+.0013f*dark+.016f*clampf(gWorld.fog,0,1)+.003f*clampf(gWorld.rain,0,1),150,rdSkP[3]*.42f*dark/std::max(1.f,powf(std::max(gSky.exposure,.05f),.92f)),0);
    rdRun(P.mist,P.airF[0],2,rw,rh,1,{tx,ty,0,0},{ux,uy,0,0},{P.ao[1]}); rdRun(P.soft,P.airF[1],2,rw,rh,2,{},{},{P.air[0],P.ao[1]}); }
  float power=smoothstep(.05f,.45f,ahead)*rdSkP[3]*(1-.8f*dark); v3 glow=gSky.keyCol*power;
  glActiveTexture(GL_TEXTURE14); glBindTexture(GL_TEXTURE_2D,P.bloom[5]); glGenerateMipmap(GL_TEXTURE_2D);
  glUseProgram(P.final.p); glUniform4f(P.final.size,glow.x,glow.y,glow.z,1.f/rdFH); { static float fd=4,mv=0; const bool hero=gState==GS_PLAY||gState==GS_LOOK; float want=hero&&!(gShotMode&&fabsf(gCam.eye.x-gPl.p.x)+fabsf(gCam.eye.z-gPl.p.z)<.05f)?clampf(len(gCam.eye-gPl.p),1.2f,14.f):14.f; if(gShotMode)fd=want; else fd+=(want-fd)*.12f; mv+=(saturate(len(gPl.v)/9)-mv)*.05f; glUniform2f(glGetUniformLocation(P.final.p,"uLow"),1.f/std::max(1,rdFW>>2),1.f/std::max(1,rdFH>>2)); glUniform2f(glGetUniformLocation(P.final.p,"uLens"),fd,rh/1080.f*(want>13.9f?.7f:gSit?2.4f:gState==GS_LOOK?4.f:lerp(1.2f,.7f,mv))); }
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,P.gi[1]);glActiveTexture(GL_TEXTURE14);glBindTexture(GL_TEXTURE_2D,P.air[1]);glActiveTexture(GL_TEXTURE15);glBindTexture(GL_TEXTURE_2D,P.depth);
  rdRun(P.final,rdFbR,0,rw,rh,0,{sun.x,sun.y,0,dark},{ux,uy,(float)gW/gH,0},{P.scene,P.bloom[0],P.ao[1],P.ao[1],P.bloom[5]});
  glEnable(GL_DEPTH_TEST);
}
#else
#define RD_SCENE (gHdr?GL_RGB10_A2:GL_RGBA8)
#endif
static void rdMakeFbo(){ int h=std::min(gH,RD_MAXH>1080||gShotMode?RD_MAXH:gFun.fast?760:1080),w=((int)((int64_t)h*gW/gH)+7)&~7; if(w==rdFW&&h==rdFH&&rdSrcW==gW&&rdSrcH==gH)return; rdFW=w;rdFH=h;rdSrcW=gW;rdSrcH=gH; if(rdFb){glDeleteFramebuffers(1,&rdFb);glDeleteFramebuffers(1,&rdFbR);glDeleteTextures(1,&rdCol);glDeleteRenderbuffers(1,&rdDep);}
  glGenTextures(1,&rdCol);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,rdCol);glTexImage2D(GL_TEXTURE_2D,0,gHdr?GL_RGB10_A2:GL_RGBA8,w,h,0,GL_RGBA,gHdr?GL_UNSIGNED_INT_2_10_10_10_REV:GL_UNSIGNED_BYTE,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
#ifdef RD_HQ
  rdPostSize(w,h);
#endif
  glGenRenderbuffers(1,&rdDep);glGenFramebuffers(1,&rdFb);glGenFramebuffers(1,&rdFbR); glBindFramebuffer(GL_FRAMEBUFFER,rdFbR);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,rdCol,0); glBindFramebuffer(GL_FRAMEBUFFER,rdFb);glBindRenderbuffer(GL_RENDERBUFFER,rdDep);
#ifdef __ANDROID__
  if(rdMS){rdFT2DMS(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,rdCol,0,4);rdRBMS(GL_RENDERBUFFER,4,GL_DEPTH_COMPONENT24,w,h);}
  else {glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,rdCol,0);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);}
#else
  static GLuint cb; if(!cb)glGenRenderbuffers(1,&cb); glBindRenderbuffer(GL_RENDERBUFFER,cb);glRenderbufferStorageMultisample(GL_RENDERBUFFER,4,RD_SCENE,w,h);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,cb);glBindRenderbuffer(GL_RENDERBUFFER,rdDep);glRenderbufferStorageMultisample(GL_RENDERBUFFER,4,GL_DEPTH_COMPONENT24,w,h);
#endif
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,rdDep); GLenum s=glCheckFramebufferStatus(GL_FRAMEBUFFER); if(s!=GL_FRAMEBUFFER_COMPLETE){LOGI("fbo %x",s);if(rdMS){rdMS=false;rdSrcW=0;
#ifdef __ANDROID__
    rdMakeFbo();
#endif
  }} }
static bool rdHot=false; static void rdAdapt(){ if(gShotMode){rdH=(float)rdFH;return;} static double last=0,therm=0; static int over=0,under=0; double t=plNow(); float ft=last?(float)((t-last)*1000):0;last=t;
#ifdef __ANDROID__
  static AThermalManager*tm=AThermal_acquireManager(); if(tm&&t-therm>12){therm=t;float q=AThermal_getThermalHeadroom(tm,10);rdHot=q>=.98f; rdCap=q>=1.f?640:q>.92f?800:q>.85f?960:1080;}
#endif
  float cap=RD_MAXH>1080?(float)rdFH:std::min((float)rdFH,gGfxMode==2?std::min(rdCap,800.f):rdCap); float ms=rdHasQ?gStats.gpuMs:ft,bud=rdHasQ?plTargetMs*(gFun.fast?.72f:.84f):plTargetMs*1.2f;
  if(ms>bud){over++;under=0;}else if(ms<(rdHasQ?bud*.82f:bud*.88f)){under++;over=0;}else over=under=0; if(over>14){rdH*=.94f;over=0;} if(under>70){rdH*=1.04f;under=0;} rdH=clampf(rdH,std::min(RD_MAXH>1080?900.f:rdHot&&gStats.gpuMs>7.5f?460.f:rdHot||gFun.fast?540.f:680.f,cap),cap); }
void rdFrame(void(*drawWorld)(),void(*drawUI)()){
  Camera cam0=gCam; if(gRdShake>.001f){float a=gRdShake*.12f;v3 d{sinf(gTime*47)*a,sinf(gTime*59+1)*a,sinf(gTime*53+2)*a};gCam.eye+=d;gCam.at+=d*.3f;}
  if(gState==GS_PLAY&&!gTour&&!gShotMode){ static float move=0; move+=(saturate(len(gPl.v)/9)-move)*.02f; float a=lerp(.0011f,.0030f,move)*len(gCam.at-gCam.eye),t=gTime; gCam.at+=v3{sinf(t*.73f)+.5f*sinf(t*1.71f+1),.7f*sinf(t*.91f+2)+.4f*sinf(t*2.13f),cosf(t*.67f)+.5f*sinf(t*1.57f+3)}*a; }
  { v3 k=gSky.keyDir; if(k.y<.10f)k.y=.10f; k=norm(k); if(len(k-gSunDir)>.0087f)gSunDir=k; }
  static float keyY=-9; { static double kt=0; float d=clampf((float)(gTime-kt),0.f,.1f); kt=gTime; if(keyY<-1||(gShotMode&&!gFun.lapse))keyY=gSky.keyDir.y; else keyY+=(gSky.keyDir.y-keyY)*(1-expf(-d*1.3f)); }
  float E=std::max(gSky.exposure,.05f),gl=1/std::max(1.f,powf(E,.92f)),dark=rdDark(),li=gWorld.lightning; rdSkP[3]=lerp(1.66f,1.62f,dark)*E; const v3 warm=lerp(v3{1.20f,1.f,.76f},v3{1,1,1},dark),cool=lerp(v3{.96f,.99f,1.02f},v3{.84f,.98f,1.14f},dark); const v3 keyC=gSky.keyCol*warm; v3 lit=gSky.keyCol*.45f+gSky.amb[2]; float grey=lit.x*.2126f+lit.y*.7152f+lit.z*.0722f; v3 wb=lerp(v3{1,1,1},{grey/std::max(lit.x,1e-4f),grey/std::max(lit.y,1e-4f),grey/std::max(lit.z,1e-4f)},.10f*(1-dark));rdSkP[2]=gWorld.lamps;rdSkP[1]=dark; for(int i=0;i<6;i++){v3 q0=gSky.amb[i];float ql=q0.x*.21f+q0.y*.72f+q0.z*.07f;v3 q=lerp(q0,v3{ql,ql,ql},.46f*(1-dark))*lerp(lerp(1.18f,.82f,smoothstep(.15f,.55f,keyY)),1.75f,dark)+v3{.55f,.65f,.9f}*(li*1.2f*gl); q=q*(i==3?v3{1.06f,1.f,.92f}:cool);memcpy(rdAmb+i*3,&q,12);} v3 hz0=gSky.haze+gSky.keyCol*(.05f+0*li),hz1=gSky.haze;memcpy(rdHz,&hz0,12);memcpy(rdHz+3,&hz1,12);
  
#ifdef RD_HQ
  const float damp=.34f*smoothstep(.35f,.9f,dark)*(1-clampf(gWorld.snowCover*3,0,1));
#else
  const float damp=0;
#endif
  bool reflOn=((gWorld.wet>.25f&&gWorld.rain>.06f)||damp>.12f)&&gGfxMode!=2; { static double nt=0; static bool near=false; static int bad=0;
#ifdef __ANDROID__
    static bool ok=false;
#else
    static bool ok=true;
#endif
    double t=plNow(); if(t-nt>.25||gShotMode){ nt=t; near=false; for(int i=0;i<16&&!near;i++){float a=i*PI/8,R=i&1?14.f:45.f; near=mapWater(gCam.eye.x+cosf(a)*R,gCam.eye.z+sinf(a)*R);}
#ifdef __ANDROID__
      ok=ok?!rdHot&&gStats.gpuMs<6.6f:!rdHot&&gStats.gpuMs<3.9f; if(gStats.fps<104)ok=false;
#elif defined(__EMSCRIPTEN__)
      if(near&&rdWat>0&&gStats.fps<54)bad++; ok=bad<8;
#endif
      (void)bad; } if(gCam.eye.y>90)near=false; rdWat=gShotMode?(near&&!reflOn):clampf(rdWat+(near&&ok&&!reflOn?1.f:-1.f)/90,0.f,1.f); }
  const bool watOn=rdWat>.01f&&!reflOn; rdRfD=watOn?420.f:90.f; float wetN=std::max(gWorld.wet*clampf(gWorld.rain*5,0,1),damp); float wx[4]={wetN,gWorld.snowCover,gSky.hazeDensity,clampf(gWorld.rain*1.5f,0,1)},wy[4]={1.0f*gl,lerp(.04f,.10f+.62f*gWorld.homes,dark),gl,reflOn?1.f:watOn?1+rdWat:0.f};
#ifdef RD_HQ
  rdKeyC=keyC*wb;rdHazeC=gSky.haze*wb;
#endif
  rdLoadOrtho(); rdMakeFbo(); rdAdapt(); gStats.draws=gStats.tris=0; int rh=((int)rdH)&~1,rw=std::min(rdFW,(int)((int64_t)rh*rdFW/rdFH)&~1); gStats.rh=rh;
  m4 view=lookAt(gCam.eye,gCam.at,{0,1,0}),proj=perspective(gCam.fov,(float)gW/gH,.15f,3500.f); rdVP=proj*view; rdPlanes(rdVP,rdMainPl);
#ifdef __ANDROID__
  bool q=false; if(rdHasQ){ GLuint id=rdQ[rdQn&3],av=1; if(rdQn>=4){glGetQueryObjectuiv(id,GL_QUERY_RESULT_AVAILABLE,&av);if(av){GLuint64 ns=0;rdGetQ(id,GL_QUERY_RESULT,&ns);GLint dj=0;glGetIntegerv(GL_GPU_DISJOINT_EXT,&dj);if(!dj&&ns<200000000ull)gStats.gpuMs=lerp(gStats.gpuMs,ns*1e-6f,.15f);}} if(av){glBeginQuery(GL_TIME_ELAPSED_EXT,id);q=true;} }
#endif
  for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D_ARRAY,rdTex[i]);glActiveTexture(GL_TEXTURE2+i);glBindTexture(GL_TEXTURE_2D,0);} glActiveTexture(GL_TEXTURE5); glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glClearDepthf(1.f);
  v3 f=norm(gCam.at-gCam.eye),c=gCam.at; float al=len(gCam.at-gCam.eye); if(al>60)c=gCam.eye+f*60.f; static v3 sun={0,0,0}; double t=plNow(); static float fovC=0;(void)fovC; v3 sc=c+f*50.f; sc.y=0;
  if(len(sc-rdShC)>24||len(sun-gSunDir)>.0035f||(rdDirty&&(t-rdShT>.5||gShotMode))){ rdShC=sc;sun=gSunDir;rdDirty=false;rdShT=t;rdSV=rdSunM(sc,160,RD_SHS);rdShadow(0,rdSV,drawWorld); }
  { static int alt=0; if(!(rdHot||gFun.fast)||(++alt&1)||gShotMode){rdBn=0;rdDV=rdSunM(c,40,RD_DYS);rdShadow(1,rdDV,drawWorld);} }
  if(dark>.15f&&gState==GS_PLAY){ v3 side=norm(cross(f,{0,1,0})); rdTr[0].push_back({gPl.p-f*1.6f-side*1.4f+v3{0,2.4f,0},v3{1.f,.96f,.98f}*(1.7f*dark),7.f,LK_ALWAYS}); }
  rdLights(gPl.mode==MD_VEHICLE||gShotMode?c:gCam.at);
  auto U=[&](RdProg&p,const m4&vp,float w,float h){m4 rel=vp*translate(gCam.eye);glUseProgram(p.p);glUniformMatrix4fv(p.vp,1,0,rel.m);glUniform3f(p.eye,gCam.eye.x,gCam.eye.y,gCam.eye.z);glUniform3f(p.sun,gSunDir.x,gSunDir.y,gSunDir.z);glUniform1f(p.time,gTime);glUniform1f(p.time2,gTime);glUniform3f(p.eye2,gCam.eye.x,gCam.eye.y,gCam.eye.z);glUniform4fv(p.skp,1,rdSkP);glUniform2f(p.res,w,h);glUniform3fv(p.amb,6,rdAmb);glUniform1f(p.lay,rdLay);glUniform3fv(p.hz,2,rdHz);glUniform3f(p.key,keyC.x,keyC.y,keyC.z);glUniform4fv(p.wx,1,wx);glUniform4fv(p.wy,1,wy);glUniform4fv(p.lc,1,&rdLc.x);glUniform3f(p.wb,wb.x,wb.y,wb.z);glUniform4fv(p.ortho,1,&rdOrtho.map.x);skyBind(p.p,8);glActiveTexture(GL_TEXTURE5);};
  gPass=PS_MAIN; if(reflOn||watOn){ rdRefl=true; glActiveTexture(GL_TEXTURE13);glBindTexture(GL_TEXTURE_2D,0); m4 rv=watOn?rdVP*translate({0,-5.f,0})*scaleM({1,-1,1}):rdVP*scaleM({1,-1,1}); rdPlanes(rv,rdPl);rdUsing=-1; for(int i=8;i<10;i++)U(rdPM[i],rv,(float)rdRw,(float)rdRh); glBindFramebuffer(GL_FRAMEBUFFER,rdRf);glViewport(0,0,rdRw,rdRh);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glFrontFace(GL_CW);drawWorld();glFrontFace(GL_CCW);rdRefl=false; } glActiveTexture(GL_TEXTURE13);glBindTexture(GL_TEXTURE_2D,rdRt);
  glBindFramebuffer(GL_FRAMEBUFFER,rdFb);glViewport(0,0,rw,rh);glEnable(GL_SCISSOR_TEST);glScissor(0,0,rw,rh);glClearColor(.7f,.6f,.5f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE2+i);glBindTexture(GL_TEXTURE_2D,rdSh[i]);}
#ifdef RD_HQ
  { static GLuint raw=0; if(!raw){ glGenSamplers(1,&raw); for(GLenum e:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glSamplerParameteri(raw,e,GL_NEAREST); for(GLenum e:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glSamplerParameteri(raw,e,GL_CLAMP_TO_EDGE); glSamplerParameteri(raw,GL_TEXTURE_COMPARE_MODE,GL_NONE); glBindSampler(15,raw); } glActiveTexture(GL_TEXTURE15);glBindTexture(GL_TEXTURE_2D,rdSh[0]); }
#endif
  glActiveTexture(GL_TEXTURE5);
  m4 bias={{.5f,0,0,0,0,.5f,0,0,0,0,.5f,0,.5f,.5f,.5f,1}},ss=bias*rdSV,sd=bias*rdDV; rdPlanes(rdVP,rdPl);rdUsing=-1;
  for(int i=0;i<8;i++){RdProg&p=rdPM[i];U(p,rdVP,(float)rw,(float)rh);glUniformMatrix4fv(p.ss,1,0,ss.m);glUniformMatrix4fv(p.sd,1,0,sd.m);}
  glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,rdRel);glActiveTexture(GL_TEXTURE5);
  drawWorld(); rdA2C(false);
  if(rdBn){ rdCull(false);glUseProgram(rdPBlob);{m4 rel=rdVP*translate(gCam.eye);glUniformMatrix4fv(rdBlobL[0],1,0,rel.m);}glBindVertexArray(rdEmptyVao);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE); for(int i=0;i<rdBn;i++){auto&b=rdBl[i];glUniform4f(rdBlobL[1],b.c.x-gCam.eye.x,b.c.y-gCam.eye.y,b.c.z-gCam.eye.z,0);glUniform4f(rdBlobL[2],b.x.x,b.x.y,b.hx,b.hz);glDrawArrays(GL_TRIANGLE_STRIP,0,4);rdCount(2);} glDepthMask(GL_TRUE);glDisable(GL_BLEND); }
  { v3 s=norm(cross(f,{0,1,0})),u=cross(s,f); float ty=tanf(gCam.fov*.5f),tx=ty*gW/gH; m4 inv={{s.x*tx,s.y*tx,s.z*tx,0,u.x*ty,u.y*ty,u.z*ty,0,0,0,0,0,f.x,f.y,f.z,1}}; rdCull(false);glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);glUseProgram(rdPSky);U(rdSkyR,rdVP,(float)rw,(float)rh);glUniformMatrix4fv(rdSkyL[0],1,0,inv.m);glBindVertexArray(rdEmptyVao);glDrawArrays(GL_TRIANGLES,0,3);glDepthMask(GL_TRUE);rdCount(1); rdHalos(s,u);rdFxFlush(rdVP); }
  glDisable(GL_SCISSOR_TEST);
#ifdef __ANDROID__
  GLenum da=GL_DEPTH_ATTACHMENT;glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&da); glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR);
#elif defined(RD_HQ)
  rdPostRun(rw,rh,dark); glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR);
#else
  glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFb);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,rdFbR);glBlitFramebuffer(0,0,rw,rh,0,0,rw,rh,GL_COLOR_BUFFER_BIT,GL_NEAREST);glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR);
#endif
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,rdTarget);glViewport(0,0,gW,gH);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT); static bool cas=true; if(gStats.gpuMs>7.f)cas=false; else if(gStats.gpuMs<4.5f&&!gFun.fast)cas=true; if(gShotMode)cas=true;
#ifdef __EMSCRIPTEN__
  cas=false;
#endif
  auto outP=[&](GLuint prog,float sx,float sy,float ox,bool sdr){ struct L{GLint q,f,d,k,o;}; static L loc[2]={{-2,0,0,0,0},{-2,0,0,0,0}}; L&l=loc[prog==rdPOut]; glUseProgram(prog); if(l.q==-2)l={glGetUniformLocation(prog,"uQ"),glGetUniformLocation(prog,"uF"),glGetUniformLocation(prog,"uD"),glGetUniformLocation(prog,"uK"),glGetUniformLocation(prog,"uO")}; float Q[8]={0,0,2,0,0,2,0,0}; v3 T=gHdr&&!sdr?gRdTint:v3{1,1,1}; glUniform4fv(l.q,2,Q);glUniform4f(l.f,sx/rdFW,sy/rdFH,1,0);glUniform4f(l.d,1.f/rdFW,1.f/rdFH,(rw-.5f)/rdFW,(rh-.5f)/rdFH);if(gHdr==1)T={powf(T.x,.36f),powf(T.y,.36f),powf(T.z,.36f)}; glUniform3f(l.k,T.x,T.y,T.z); if(l.o>=0)glUniform4f(l.o,ox/rdFW,0,sdr?1.f:0.f,0); glActiveTexture(GL_TEXTURE14);glBindTexture(GL_TEXTURE_2D,rdCol);glActiveTexture(GL_TEXTURE5);glBindVertexArray(rdEmptyVao);glDisable(GL_DEPTH_TEST);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glEnable(GL_DEPTH_TEST); };
  if(gHdr==2||(gHdr==1&&(cas||fabsf(gRdTint.x-1)+fabsf(gRdTint.y-1)+fabsf(gRdTint.z-1)>.01f))){ glBindFramebuffer(GL_FRAMEBUFFER,rdTarget); outP(cas?rdPCas:rdPOut,(float)rw,(float)rh,0,false); glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR); }
  else if(!cas)glBlitFramebuffer(0,0,rw,rh,0,0,gW,gH,GL_COLOR_BUFFER_BIT,GL_LINEAR); else{ glBindFramebuffer(GL_FRAMEBUFFER,rdTarget); outP(rdPCas,(float)rw,(float)rh,0,false); glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR); } 
#ifndef RD_HQ
  if(gHdr!=1&&gGfxMode!=2&&!rdHot){ static GLuint t[3]={0,0,0},f[3]={0,0,0},pg=0; static int bw=0,bh=0; if(!pg)pg=rdProgram("",rdTxVS,"",rdGlowFS); if(bw!=rdFW||bh!=rdFH){ bw=rdFW;bh=rdFH; for(int i=0;i<3;i++){ if(t[i]){glDeleteTextures(1,&t[i]);glDeleteFramebuffers(1,&f[i]);} rdTexT(t[i],f[i],14,GL_RGBA8,std::max(1,bw>>(i+1)),std::max(1,bh>>(i+1)),GL_UNSIGNED_BYTE); } }
    GLuint from=rdFbR; int w=rw,h=rh; for(int i=0;i<3;i++){ glBindFramebuffer(GL_READ_FRAMEBUFFER,from);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f[i]);glBlitFramebuffer(0,0,w,h,0,0,w/2,h/2,GL_COLOR_BUFFER_BIT,GL_LINEAR);from=f[i];w/=2;h/=2; }
    glBindFramebuffer(GL_FRAMEBUFFER,rdTarget);glViewport(0,0,gW,gH);glUseProgram(pg); static GLint q=glGetUniformLocation(pg,"uQ"),u=glGetUniformLocation(pg,"uF"),s0=glGetUniformLocation(pg,"uT"); float Q[8]={0,0,2,0,0,2,0,0}; float tw=(float)std::max(1,rdFW>>3),th=(float)std::max(1,rdFH>>3); glUniform1i(s0,14);glUniform4fv(q,2,Q);glUniform4f(u,w/tw,h/th,1.5f/tw,1.5f/th);
    glActiveTexture(GL_TEXTURE14);glBindTexture(GL_TEXTURE_2D,t[2]);glActiveTexture(GL_TEXTURE5);glBindVertexArray(rdEmptyVao);glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR); }
#endif
  if(rdPend){ int cw=std::min(rw,rh*4/3); for(int i=0;i<8;i++)if(rdPend>>i&1){rdPhMake(i);if(gHdr){glBindFramebuffer(GL_FRAMEBUFFER,rdPf[i]);glViewport(0,0,512,384);outP(rdPOut,(float)cw,(float)rh,(rw-cw)*.5f,true);glViewport(0,0,gW,gH);continue;}glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,rdPf[i]);glBlitFramebuffer((rw-cw)/2,0,(rw+cw)/2,rh,0,0,512,384,GL_COLOR_BUFFER_BIT,GL_LINEAR);} rdPend=0; }
  if(gRdBlur>.01f){ glBindFramebuffer(GL_READ_FRAMEBUFFER,rdFbR);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,rdBf);glBlitFramebuffer(0,0,rw,rh,0,0,192,96,GL_COLOR_BUFFER_BIT,GL_LINEAR); }
  glBindFramebuffer(GL_FRAMEBUFFER,rdTarget); glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE); if(gRdBlur>.01f)rdTexQuad(rdBt,0,0,(float)gW,(float)gH,0,clampf(gRdBlur,0,1),false); glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND); gCam=cam0;
  rdUiBuf.clear();rdOps.clear(); { v3 T=gRdTint; auto full=[&](uint32_t c){UiV q[6]={{0,0,0,0,c},{(float)gW,0,0,0,c},{(float)gW,(float)gH,0,0,c},{0,0,0,0,c},{(float)gW,(float)gH,0,0,c},{0,(float)gH,0,0,c}};rdUI(q,6);}; if(!gHdr&&fabsf(T.x-1)+fabsf(T.y-1)+fabsf(T.z-1)>.01f){full(rgb((int)(clampf(T.x,0,1)*255),(int)(clampf(T.y,0,1)*255),(int)(clampf(T.z,0,1)*255)));rdOps.push_back({6,-1,0,0,0,0,0,0});} if(gRdFade>.004f)full(rgba8(255,246,230,(int)(clampf(gRdFade,0,1)*255))); }
  if(drawUI)drawUI(); if(!rdUiBuf.empty()){ glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glUseProgram(rdPUI);glUniform2f(rdUiL,(float)gW,(float)gH);glBindVertexArray(rdUiVao);glBindBuffer(GL_ARRAY_BUFFER,rdUiVb);glBufferData(GL_ARRAY_BUFFER,rdUiBuf.size()*sizeof(UiV),rdUiBuf.data(),GL_STREAM_DRAW);{ int a=0; for(size_t i=0;i<=rdOps.size();i++){ int e=i<rdOps.size()?rdOps[i].a:(int)rdUiBuf.size(); if(i<rdOps.size()&&rdOps[i].slot<0)glBlendFunc(GL_DST_COLOR,GL_ZERO); if(e>a){glDrawArrays(GL_TRIANGLES,a,e-a);rdCount((e-a)/3);} glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA); a=e; if(i<rdOps.size()&&rdOps[i].slot>=0){auto&o=rdOps[i];rdTexQuad(rdPh[o.slot],o.x,o.y,o.w,o.h,o.g,o.al,false);glUseProgram(rdPUI);glBindVertexArray(rdUiVao);} } }glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST); }
  glBindVertexArray(0);
#ifdef __ANDROID__
  if(q){glEndQuery(GL_TIME_ELAPSED_EXT);rdQn++;}
#endif
}
static GpuMesh rdWarmM;
static void rdWarmDraw(){ m4 m=translate(gCam.at); uint32_t t=~0u; rdDraw(rdWarmM,gCam.at);rdDrawAt(rdWarmM,m);rdInst(rdWarmM,&m,&t,1); }
static void rdWarm(){ GLuint blank,fbo; rdTexT(blank,fbo,14,GL_RGBA8,1,1,GL_UNSIGNED_BYTE); sky.lut=sky.pano=sky.noise=blank; Mesh m; m.box({0,0,0},{1,1,1},0,M_LEAF,~0u); m.box({0,3,0},{1,1,1},0,M_WINDOW,~0u); m.box({0,6,0},{1,1,1},0,M_SIGNS,~0u); m.box({3,0,0},{1,1,1},0,M_PLASTER,~0u); rdWarmM=rdUpload(m); rdFrame(rdWarmDraw,nullptr); rdFree(rdWarmM); glDeleteTextures(1,&blank); glDeleteFramebuffers(1,&fbo); sky.lut=sky.pano=sky.noise=0; rdDirty=true; rdShC={1e9f,0,0}; while(GLenum e=glGetError())LOGI("warm-up gl error %x",e); }
