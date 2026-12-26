Sky gSky{{-.6f,.4f,.5f},{4,3.5f,3},{{.5f,.5f,.6f},{.5f,.5f,.6f},{.6f,.7f,.9f},{.3f,.3f,.3f},{.5f,.5f,.6f},{.5f,.5f,.6f}},1,{.6f,.7f,.85f},.0005f};

const int SKY_LUT=64,SKY_STARS=128,SKY_VOLUME=64,SKY_NOISE=256,SKY_PANO_W=2048,SKY_PANO_H=512;
const float SKY_GROUND=6360,SKY_TOP=6460,SKY_SUN=5.2f,SKY_DEG=57.2958f;
const v3 SKY_LUMA{.21f,.72f,.07f};

struct SkyLight{ v3 amb[6]; v3 horizon; float gain; };
struct SkyFade{ int front; float mix,seconds; };
struct SkyDeck{ v3 light; float cover,over,storm; };
enum SkyBakeUniform{SB_NOISE,SB_VOLUME,SB_LIGHT,SB_DECK,SB_WEATHER,SB_WIND,SB_BASE,SB_COUNT};
struct SkyState{
  GLuint lut,noise,volume,pano,fbo,vao,bake;
  GLint bakeAt[SB_COUNT];
  bool ready;
  int lutRow,panoRow;
  SkyDeck deck;
  SkyFade lutFade,panoFade;
  SkyLight light[2];
  v3 rowSun,lutSun;
  v2 wind,panoWind[2];
  float time,cover,rain,fog,open,lapse,exposure,stars;
  v3 colour[7];
  float equator[9];
};
static SkyState sky;
static v3 skyTrans[32][64],skyMulti[16][32],skyRows[SKY_LUT*SKY_LUT];
static uint8_t skyNoise[SKY_NOISE*SKY_NOISE*4];

static float skyLuma(v3 c){ return dot(c,SKY_LUMA); }
static v3 skyExp(v3 a){ return {expf(-a.x),expf(-a.y),expf(-a.z)}; }

struct SkyMedium{ v3 rayleigh; float mie; v3 extinction; };
static SkyMedium skyMedium(float h){
  v3 rayleigh=v3{.005802f,.013558f,.0331f}*expf(-h/8);
  float mie=.0045f*expf(-h/1.2f),ozone=std::max(0.f,1-fabsf(h-25)/15);
  return {rayleigh,mie,rayleigh+v3{1,1,1}*(mie*1.11f)+v3{.00065f,.001881f,.000085f}*ozone};
}
static float skyExitDistance(float r,float mu){ return std::max(0.f,-r*mu+sqrtf(std::max(0.f,r*r*(mu*mu-1)+SKY_TOP*SKY_TOP))); }
static bool skyHitsGround(float r,float mu){ return mu<0&&r*r*(mu*mu-1)+SKY_GROUND*SKY_GROUND>0; }
static float skyTableMu(int j,int n){ float x=j/(float)(n-1)*2-1; return x>=0?x*x:-x*x; }

template<int A,int B> static v3 skyLookup(const v3(&t)[A][B],float h,float mu){
  float y=sqrtf(saturate(h/100))*(A-1);
  float x=(mu>=0?.5f+.5f*sqrtf(std::min(mu,1.f)):.5f-.5f*sqrtf(std::min(-mu,1.f)))*(B-1);
  int i=std::min((int)y,A-2),j=std::min((int)x,B-2);
  y-=i; x-=j;
  return lerp(lerp(t[i][j],t[i][j+1],x),lerp(t[i+1][j],t[i+1][j+1],x),y);
}

struct SkyScatter{ v3 light,transfer; };
static SkyScatter skyMarch(v3 o,v3 d,v3 sun,int steps,bool view){
  float r=len(o),mu=dot(o,d)/r,L=skyExitDistance(r,mu);
  if(skyHitsGround(r,mu))L=-r*mu-sqrtf(std::max(0.f,r*r*(mu*mu-1)+SKY_GROUND*SKY_GROUND));
  float c=dot(d,sun),g=.8f,phaseR=.0796f,phaseM=.0796f;
  if(view){
    phaseR=.0597f*(1+c*c);
    phaseM=.1194f*(1-g*g)*(1+c*c)/((2+g*g)*powf(std::max(1+g*g-2*g*c,1e-4f),1.5f));
  }
  v3 T{1,1,1};
  SkyScatter out{{0,0,0},{0,0,0}};
  float t0=0;
  for(int i=0;i<steps;i++){
    float q=(i+1)/(float)steps,t1=L*q*q,dt=t1-t0;
    v3 p=o+d*((t0+t1)*.5f);
    t0=t1;
    float pl=len(p),h=std::max(0.f,pl-SKY_GROUND),ms=dot(p,sun)/pl;
    SkyMedium m=skyMedium(h);
    v3 total=m.rayleigh+v3{1,1,1}*m.mie;
    v3 s=(m.rayleigh*phaseR+v3{1,1,1}*(m.mie*phaseM))*skyLookup(skyTrans,h,ms);
    if(view)s+=total*skyLookup(skyMulti,h,ms);
    v3 e=skyExp(m.extinction*dt),k{(1-e.x)/m.extinction.x,(1-e.y)/m.extinction.y,(1-e.z)/m.extinction.z};
    out.light+=T*s*k;
    out.transfer+=T*total*k;
    T=T*e;
  }
  return out;
}

static void skyBuildTables(){
  for(int i=0;i<32;i++)for(int j=0;j<64;j++){
    float q=i/31.f,r=SKY_GROUND+q*q*100+.001f,mu=skyTableMu(j,64),L=skyExitDistance(r,mu);
    if(skyHitsGround(r,mu)){ skyTrans[i][j]={0,0,0}; continue; }
    v3 depth{0,0,0};
    for(int k=0;k<40;k++){
      float t=(k+.5f)/40*L;
      depth+=skyMedium(std::max(0.f,sqrtf(r*r+t*t+2*r*mu*t)-SKY_GROUND)).extinction*(L/40);
    }
    skyTrans[i][j]=skyExp(depth);
  }
  for(int i=0;i<16;i++)for(int j=0;j<32;j++){
    float q=i/15.f,h=q*q*100,mu=skyTableMu(j,32);
    v3 sun{sqrtf(1-mu*mu),mu,0},o{0,SKY_GROUND+h+.01f,0},S{0,0,0},F{0,0,0};
    for(int k=0;k<48;k++){
      float z=1-(k+.5f)/24,a=k*2.39996f,r=sqrtf(1-z*z);
      v3 d{r*cosf(a),z,r*sinf(a)};
      SkyScatter s=skyMarch(o,d,sun,14,false);
      if(skyHitsGround(len(o),d.y)&&mu>0)s.light+=skyLookup(skyTrans,0,mu)*(mu*.2f/PI)*skyExp(v3{.05f,.11f,.27f}*std::min(1.f,h/8));
      S+=s.light/48;
      F+=s.transfer/48;
    }
    skyMulti[i][j]={S.x/(1-F.x),S.y/(1-F.y),S.z/(1-F.z)};
  }
}

static float skyValue(float x,float y,int px,int py,int seed){
  int i=(int)floorf(x),j=(int)floorf(y);
  x-=i; y-=j;
  x=x*x*x*(x*(x*6-15)+10); y=y*y*y*(y*(y*6-15)+10);
  auto h=[&](int a,int b){ return (hash2(((a%px)+px)%px+seed*977,((b%py)+py)%py+seed*131)&0xffff)/65535.f; };
  return lerp(lerp(h(i,j),h(i+1,j),x),lerp(h(i,j+1),h(i+1,j+1),x),y);
}
static float skyFbm(float u,float v,int period,int octaves,int seed){
  float sum=0,a=.5f;
  for(int i=0;i<octaves;i++,period*=2,a*=.52f)sum+=a*skyValue(u*period,v*period,period,period,seed+i);
  return sum;
}
static void skyBuildNoise(){
  const int N=SKY_NOISE*SKY_NOISE;
  std::vector<float> f(N*4);
  for(int i=0;i<N;i++){
    float u=(i%SKY_NOISE)/(float)SKY_NOISE,v=(i/SKY_NOISE)/(float)SKY_NOISE;
    float w=skyFbm(u,v,3,4,40)-.45f,x=skyFbm(u,v,3,4,52)-.45f;
    float strand=skyValue((u+w*.16f)*5,(v+x*.2f)*22,5,22,21)*.34f+skyValue((u+w*.16f)*9,(v+x*.2f)*47,9,47,22)*.22f+skyValue((u+w*.16f)*19,(v+x*.2f)*101,19,101,68)*.10f;
    f[i*4]=skyFbm(u,v,5,4,1);
    f[i*4+1]=strand+skyFbm(u+w*.3f,v+x*.3f,4,5,9)*.9f;
    f[i*4+2]=skyFbm(u,v,14,5,15);
    f[i*4+3]=skyFbm(u,v,6,5,30);
  }
  for(int c=0;c<4;c++){
    std::vector<int> order(4096,0);
    auto bin=[&](float a){ return (int)(clampf(a/1.9f,0,1)*4095); };
    for(int i=0;i<N;i++)order[bin(f[i*4+c])]++;
    for(int i=1;i<4096;i++)order[i]+=order[i-1];
    for(int i=0;i<N;i++)skyNoise[i*4+c]=(uint8_t)(order[bin(f[i*4+c])]*255.f/N);
  }
}

static v2 skyOctahedral(v3 d){
  d=d/(fabsf(d.x)+fabsf(d.y)+fabsf(d.z));
  v2 o{d.x,d.y};
  if(d.z<0)o={(1-fabsf(d.y))*(d.x>=0?1:-1),(1-fabsf(d.x))*(d.y>=0?1:-1)};
  return {o.x*.5f+.5f,o.y*.5f+.5f};
}
static void skyPutStar(std::vector<float>&t,v3 d,float magnitude,float warmth){
  v2 o=skyOctahedral(d)*(float)SKY_STARS;
  int x=std::min(SKY_STARS-1,(int)o.x),y=std::min(SKY_STARS-1,(int)o.y);
  float*q=&t[(y*SKY_STARS+x)*4],power=std::min(1.6f,powf(2.f,-magnitude)*1.4f);
  if(q[2]>=power)return;
  q[0]=clampf(o.x-x,.06f,.94f); q[1]=clampf(o.y-y,.06f,.94f); q[2]=power; q[3]=warmth;
}
static std::vector<float> skyBuildStars(){
  static const float S[][4]={{5.92f,7.4f,.5f,1},{5.24f,-8.2f,.1f,.1f},{5.42f,6.35f,1.6f,.1f},{5.53f,-.3f,2.1f,.1f},{5.6f,-1.2f,1.7f,.1f},{5.68f,-1.94f,1.8f,.1f},{5.8f,-9.67f,2,.1f},{5.59f,-5.4f,2.9f,.2f},
    {11.06f,61.75f,1.8f,.8f},{11.03f,56.4f,2.3f,.3f},{11.9f,53.7f,2.4f,.3f},{12.26f,57,3.1f,.3f},{12.9f,55.96f,1.8f,.3f},{13.4f,54.9f,2.1f,.3f},{13.79f,49.3f,1.9f,.1f},
    {.675f,56.5f,2.2f,.8f},{.15f,59.15f,2.3f,.4f},{.945f,60.7f,2.2f,.1f},{1.43f,60.2f,2.6f,.3f},{1.9f,63.67f,3.2f,.1f},{2.53f,89.26f,2,.5f},{6.75f,-16.7f,-1.2f,.2f},{5.28f,46,.08f,.6f},
    {18.62f,38.8f,0,.2f},{20.69f,45.3f,1.25f,.2f},{19.85f,8.87f,.77f,.3f},{14.26f,19.2f,-.05f,.9f},{4.6f,16.5f,.85f,1},{7.65f,5.2f,.34f,.4f},{7.76f,28,1.14f,.8f},{7.58f,31.9f,1.58f,.3f},
    {10.14f,11.97f,1.35f,.1f},{13.42f,-11.16f,.97f,0},{3.79f,24.1f,2.4f,0},{3.73f,24.4f,3,0},{20.37f,40.26f,2.2f,.5f},{20.77f,33.97f,2.5f,.7f},{19.75f,45.1f,2.9f,.2f},{19.51f,27.96f,3,.7f}};
  std::vector<float> t(SKY_STARS*SKY_STARS*4,0.f);
  Rng g{77};
  for(int i=0;i<2200;i++){
    float z=g.f()*2-1,a=g.f()*2*PI,r=sqrtf(1-z*z),magnitude=5.6f-3.f*powf(g.f(),2.8f);
    skyPutStar(t,{r*cosf(a),r*sinf(a),z},magnitude,g.f());
  }
  for(auto&s:S){
    float a=s[0]*PI/12,b=s[1]*PI/180;
    skyPutStar(t,{cosf(b)*cosf(a),cosf(b)*sinf(a),sinf(b)},s[2],s[3]);
  }
  return t;
}

#if defined(__ANDROID__)||defined(__EMSCRIPTEN__)
static const char*skyHeader="#version 300 es\nprecision highp float;precision highp int;precision highp sampler3D;\n";
#else
static const char*skyHeader="#version 410 core\n";
#endif
static const char*skyTriangle="void main(){ gl_Position=vec4(vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.,0.,1.); }";

static const char*skyVolumeFS=R"(
uniform float uSlice;
out vec4 oC;
vec3 hash(ivec3 c,int period){
  uvec3 v=uvec3((c%period+period)%period+period*17);
  v=v*1664525u+1013904223u;
  v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y;
  v^=v>>16u;
  v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y;
  return vec3(v>>8u)/16777215.;
}
float worley(vec3 p,int period){
  p*=float(period);
  ivec3 c=ivec3(floor(p));
  float best=1.;
  for(int i=0;i<27;i++){
    ivec3 o=ivec3(i%3,(i/3)%3,i/9)-1;
    vec3 q=vec3(c+o)+hash(c+o,period)-p;
    best=min(best,dot(q,q));
  }
  return 1.-sqrt(best);
}
float perlin(vec3 p,int period){
  p*=float(period);
  ivec3 c=ivec3(floor(p));
  vec3 f=fract(p),w=f*f*f*(f*(f*6.-15.)+10.);
  float sum=0.;
  for(int i=0;i<8;i++){
    ivec3 o=ivec3(i&1,(i>>1)&1,i>>2);
    vec3 k=mix(1.-w,w,vec3(o));
    sum+=k.x*k.y*k.z*dot(hash(c+o,period+64)*2.-1.,f-vec3(o));
  }
  return sum;
}
void main(){
  vec3 p=vec3(gl_FragCoord.xy,uSlice)/64.;
  float w4=worley(p,4),w8=worley(p,8),w16=worley(p,16),w32=worley(p,28);
  float puff=w4*.625+w8*.25+w16*.125;
  float soft=perlin(p,4)*.6+perlin(p,8)*.3+perlin(p,16)*.15;
  oC=vec4(clamp(puff*1.25+soft*.45-.1,0.,1.),clamp((w8*.5+w16*.32+w32*.18)*1.3,0.,1.),0.,1.);
}
)";

static const char*skyPanoFS=R"(
uniform sampler2D uNoise;
uniform highp sampler3D uVolume;
uniform highp vec3 uLight,uDeck,uWeather;
uniform highp vec2 uWind;
uniform highp float uBase;
out vec4 oC;
float shell(float y,float h){ return 2.*h/(y+sqrt(y*y+(1.-y*y)*h/3180.)); }
float cover(vec2 p){
  float w=textureLod(uNoise,p/12.,0.).r*.84+textureLod(uNoise,p/7.,0.).b*.16;
  return smoothstep(1.-uWeather.x,1.42-uWeather.x,w);
}
float density(vec3 p,float h,float c,bool fine){
  float top=mix(.22,1.,c*c);
  float body=c*smoothstep(0.,.07,h)*(1.-smoothstep(top*.45,top,h));
  if(body<.01)return 0.;
  float n=textureLod(uVolume,p.xzy/2.3,0.).r+uWeather.y*.45;
  float d=clamp((n-1.+body)/max(body,.05),0.,1.);
  if(fine&&d>0.){
    float e=textureLod(uVolume,p.xzy/.64+.31,0.).g;
    e=mix(1.-e,e,clamp(h*5.,0.,1.)*.25);
    d=clamp((d-e*.52*(1.-.6*d)*(1.-.6*uWeather.y))/.62,0.,1.);
  }
  return d;
}
float hg(float c,float g){ return (1.-g*g)/pow(1.+g*g-2.*g*c,1.5); }
void main(){
  vec2 uv=(gl_FragCoord.xy-vec2(0.,uBase))/vec2(2048.,512.);
  float az=uv.x*6.2831853,el=pow(uv.y,1.6666667)*1.5707963;
  vec3 d=vec3(cos(el)*cos(az),max(sin(el),.001),cos(el)*sin(az));
  float curve=(1.-d.y*d.y)/12720.;
  float t0=shell(d.y,uDeck.x),t1=min(shell(d.y,uDeck.x+uDeck.y),t0+14.),coarse=(t1-t0)/48.,dt=coarse*.25;
  float jitter=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  float mu=dot(d,uLight);
  vec3 phase=vec3(mix(hg(mu,-.18),hg(mu,.8),.42),mix(hg(mu,-.1),hg(mu,.5),.5),hg(mu,.12));
  phase.x=min(phase.x,5.);
  float T=1.,sun=0.,ambient=0.,t=t0+jitter*dt;
  int empty=9;
  for(int i=0;i<150&&T>.015&&t<t1;i++){
    float y=t*d.y+t*t*curve,h=(y-uDeck.x)/uDeck.y;
    vec3 p=vec3(d.x*t+uWind.x,y,d.z*t+uWind.y);
    float c=cover(p.xz);
    float n=c<.01?0.:density(p,h,c,true);
    if(n<.004){
      empty++;
      t+=empty>5?coarse:dt;
      continue;
    }
    if(empty>5){
      empty=0;
      t-=coarse*.8;
      continue;
    }
    empty=0;
    t+=dt;
    float shade=n*.02,step=.035,s=.03;
    for(int k=0;k<5;k++){
      vec3 q=p+uLight*s;
      float hq=h+uLight.y*s/uDeck.y;
      if(hq<1.)shade+=density(q,hq,cover(q.xz),k<2)*step;
      step*=1.8;
      s+=step;
    }
    shade*=uDeck.z;
    vec3 beam=exp(-shade*vec3(1.,.36,.10))*vec3(1.,.55,.30);
    float powder=mix(1.-.6*exp(-n*7.-shade*.7),1.,smoothstep(-.2,.9,mu));
    float held=exp(-n*uDeck.z*dt),gained=T*(1.-held);
    sun+=gained*dot(beam,phase)*powder;
    float belly=textureLod(uNoise,p.xz/9.+.3,0.).a*.65+textureLod(uVolume,p.xzy/1.7,0.).g*.35;
    ambient+=gained*mix(.38+.3*(1.-c),1.,smoothstep(0.,.9,h))*(1.-.22*n)*mix(1.,mix(1.35,mix(.42,.22,uWeather.z),smoothstep(.2,.85,belly)),uWeather.y);
    T*=held;
  }
  vec2 high=d.xz*shell(d.y,9.)+uWind*.6;
  vec4 a=textureLod(uNoise,high.yx/vec2(58.,71.),0.),b=textureLod(uNoise,high/17.,0.);
  float cirrus=smoothstep(.52,1.05,a.g*.8+b.g*.2)*smoothstep(.2,.75,textureLod(uNoise,high/160.,0.).r)*(.55+.45*b.b);
  float seen=smoothstep(0.,.02,uv.y);
  oC=vec4(sqrt(clamp(sun*.62/3.,0.,1.)),clamp(ambient,0.,1.),cirrus,1.-T)*seen;
}
)";

static GLuint skyProgram(const char*fragment){
  GLuint p=glCreateProgram();
  for(GLenum kind:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}){
    GLuint s=glCreateShader(kind);
    const char*text[2]={skyHeader,kind==GL_VERTEX_SHADER?skyTriangle:fragment};
    glShaderSource(s,2,text,nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){ char log[1500]=""; glGetShaderInfoLog(s,1500,nullptr,log); LOGI("sky shader: %s",log); }
    glAttachShader(p,s);
    glDeleteShader(s);
  }
  glLinkProgram(p);
  return p;
}
static void skyTexture(GLuint id,GLenum target,GLint filter,GLint wrapS,GLint wrapT){
  glBindTexture(target,id);
  glTexParameteri(target,GL_TEXTURE_MIN_FILTER,filter);
  glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(target,GL_TEXTURE_WRAP_S,wrapS);
  glTexParameteri(target,GL_TEXTURE_WRAP_T,wrapT);
}
static void skyBeginBake(GLuint program){
  glBindFramebuffer(GL_FRAMEBUFFER,sky.fbo);
  glBindVertexArray(sky.vao);
  glUseProgram(program);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
}
static void skyEndBake(){
  glEnable(GL_DEPTH_TEST);
  glBindVertexArray(0);
  glBindFramebuffer(GL_FRAMEBUFFER,0);
  glActiveTexture(GL_TEXTURE0);
}
static void skyBakeVolume(){
  GLuint program=skyProgram(skyVolumeFS);
  skyBeginBake(program);
  glViewport(0,0,SKY_VOLUME,SKY_VOLUME);
  for(int z=0;z<SKY_VOLUME;z++){
    glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,sky.volume,0,z);
    glUniform1f(glGetUniformLocation(program,"uSlice"),z+.5f);
    glDrawArrays(GL_TRIANGLES,0,3);
  }
  glDeleteProgram(program);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sky.pano,0);
  glViewport(0,0,SKY_PANO_W,SKY_PANO_H*2);
  glClearColor(0,0,0,0);
  glClear(GL_COLOR_BUFFER_BIT);
  skyEndBake();
}

void skyInit(){
  skyBuildTables();
  skyBuildNoise();
  std::vector<float> stars=skyBuildStars();
  GLuint t[4];
  glGenTextures(4,t);
  sky.lut=t[0]; sky.noise=t[1]; sky.volume=t[2]; sky.pano=t[3];
  glGenFramebuffers(1,&sky.fbo);
  glGenVertexArrays(1,&sky.vao);
  glPixelStorei(GL_UNPACK_ALIGNMENT,4);
  glActiveTexture(GL_TEXTURE15);
  skyTexture(sky.lut,GL_TEXTURE_2D,GL_LINEAR,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,SKY_STARS,SKY_LUT+SKY_STARS,0,GL_RGBA,GL_FLOAT,nullptr);
  glTexSubImage2D(GL_TEXTURE_2D,0,0,SKY_LUT,SKY_STARS,SKY_STARS,GL_RGBA,GL_FLOAT,stars.data());
  skyTexture(sky.pano,GL_TEXTURE_2D,GL_LINEAR,GL_REPEAT,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,SKY_PANO_W,SKY_PANO_H*2,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  skyTexture(sky.volume,GL_TEXTURE_3D,GL_LINEAR,GL_REPEAT,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_REPEAT);
  glTexImage3D(GL_TEXTURE_3D,0,GL_RG8,SKY_VOLUME,SKY_VOLUME,SKY_VOLUME,0,GL_RG,GL_UNSIGNED_BYTE,nullptr);
  skyTexture(sky.noise,GL_TEXTURE_2D,GL_LINEAR_MIPMAP_LINEAR,GL_REPEAT,GL_REPEAT);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,SKY_NOISE,SKY_NOISE,0,GL_RGBA,GL_UNSIGNED_BYTE,skyNoise);
  glGenerateMipmap(GL_TEXTURE_2D);
  skyBakeVolume();
  sky.bake=skyProgram(skyPanoFS);
  const char*names[SB_COUNT]={"uNoise","uVolume","uLight","uDeck","uWeather","uWind","uBase"};
  for(int i=0;i<SB_COUNT;i++)sky.bakeAt[i]=glGetUniformLocation(sky.bake,names[i]);
}

static float skyElevation(v3 d){ return asinf(clampf(d.y,-1,1))*SKY_DEG; }
static float skyOvercast(){ return smoothstep(.6f,1.02f,sky.cover); }
static float skyShell(float y,float h){ return 2*h/(y+sqrtf(y*y+(1-y*y)*h/3180)); }
static float skyCoverAt(v2 p){
  auto noise=[](v2 q,int channel){
    int x=(int)floorf(q.x*SKY_NOISE)&(SKY_NOISE-1),y=(int)floorf(q.y*SKY_NOISE)&(SKY_NOISE-1);
    return skyNoise[(y*SKY_NOISE+x)*4+channel]/255.f;
  };
  return smoothstep(1-sky.cover,1.42f-sky.cover,noise(p/12.f,0)*.84f+noise(p/7.f,2)*.16f);
}

static float skyTwilightTarget(float el){
  static const float X[]={-90,-18,-14,-11,-8,-6,-4,-2,0,2,5},Y[]={.0007f,.0012f,.003f,.007f,.015f,.032f,.060f,.115f,.19f,.27f,.36f};
  int k=0;
  while(k<9&&el>X[k+1])k++;
  return lerp(Y[k],Y[k+1],saturate((el-X[k])/(X[k+1]-X[k])));
}
static void skyLutRow(int row){
  float e=row/(float)(SKY_LUT-1),el=e*e*PI*.5f,y=sinf(std::max(el,.0015f)),ce=cosf(el);
  v3 sun{sqrtf(std::max(0.f,1-sky.rowSun.y*sky.rowSun.y)),sky.rowSun.y,0};
  for(int x=0;x<SKY_LUT;x++){
    float a=x/(float)(SKY_LUT-1)*PI;
    skyRows[row*SKY_LUT+x]=skyMarch({0,SKY_GROUND+.05f,0},norm(v3{ce*cosf(a),y,ce*sinf(a)}),sun,22,true).light*(SKY_SUN*PI);
  }
}
static void skyTintTwilight(float el){
  float dusk=smoothstep(3,-4,el);
  if(dusk<=0)return;
  for(int i=0;i<SKY_LUT*SKY_LUT;i++){
    v3&c=skyRows[i];
    float height=(i/SKY_LUT)/(float)(SKY_LUT-1),behind=(i%SKY_LUT)/(float)(SKY_LUT-1);
    float high=smoothstep(.04f+.26f*(1-behind),.34f+.32f*(1-behind),height),luma=skyLuma(c);
    c=lerp(c,v3{.46f,.98f,2.35f}*luma,dusk*high*.82f);
    c=lerp(c,v3{1.95f,.76f,.42f}*luma,dusk*(1-high)*(1-behind)*.45f);
    c=lerp(c,v3{1.18f,.98f,.92f}*luma,dusk*high*(1-high)*(1-behind)*2.2f);
  }
}
static SkyLight skyIntegrate(){
  static const v3 axis[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  SkyLight out{};
  v2 h=norm(v2{sky.rowSun.x,sky.rowSun.z});
  if(len(h)<.5f)h={1,0};
  float weight=0;
  for(int j=1;j<SKY_LUT;j+=2)for(int i=1;i<SKY_LUT;i+=3){
    float t=j/(float)(SKY_LUT-1),e=t*t*PI*.5f,a=i/(float)(SKY_LUT-1)*PI,solid=cosf(e)*(t*PI*2/(SKY_LUT-1))*(3*PI/(SKY_LUT-1));
    v3 L=skyRows[j*SKY_LUT+i];
    if(t<.4f){ out.horizon+=L; weight+=1; }
    for(float side:{-1.f,1.f}){
      v2 q{cosf(a),sinf(a)*side};
      v3 d{cosf(e)*(h.x*q.x-h.y*q.y),sinf(e),cosf(e)*(h.y*q.x+h.x*q.y)};
      for(int k=0;k<6;k++)out.amb[k]+=L*(std::max(0.f,dot(d,axis[k]))*solid/PI);
    }
  }
  out.horizon=out.horizon/weight;
  return out;
}
static void skyFinishLut(){
  float el=skyElevation(sky.rowSun);
  skyTintTwilight(el);
  SkyLight now=skyIntegrate();
  float night=smoothstep(-13,-19,el);
  float gain=std::max(1.f,skyTwilightTarget(el)/std::max(skyLuma(now.amb[2]),1e-9f));
  now.gain=std::min(lerp(gain,1.f,smoothstep(2,7,el)),400000.f);
  auto grade=[&](v3 c){ c*=now.gain; return lerp(c,v3{.35f,.55f,1.25f}*skyLuma(c),night); };
  for(v3&a:now.amb)a=grade(a);
  now.horizon=grade(now.horizon);
  static float pixels[SKY_LUT*SKY_LUT*4];
  for(int i=0;i<SKY_LUT*SKY_LUT;i++){
    v3 c=grade(skyRows[i]);
    float*p=pixels+i*4;
    p[0]=std::min(c.x,60.f); p[1]=std::min(c.y,60.f); p[2]=std::min(c.z,60.f); p[3]=1;
  }
  int side=sky.ready?1-sky.lutFade.front:0;
  if(!sky.ready)sky.light[1]=now;
  sky.light[side]=now;
  sky.lutFade={side,sky.ready?0.f:1.f,1.f};
  sky.lutSun=sky.rowSun;
  sky.lutRow=0;
  glActiveTexture(GL_TEXTURE15);
  glBindTexture(GL_TEXTURE_2D,sky.lut);
  glTexSubImage2D(GL_TEXTURE_2D,0,side*SKY_LUT,0,SKY_LUT,SKY_LUT,GL_RGBA,GL_FLOAT,pixels);
  glActiveTexture(GL_TEXTURE0);
}
static void skyStepLut(v3 sun,bool frozen){
  if(sky.lutFade.mix<1)return;
  float turn=sky.ready?dot(sun,sky.lutSun):-1;
  if(turn>.9999985f)return;
  if(frozen)sky.lutRow=0;
  int rows=frozen?SKY_LUT:turn<.9997f?16:3;
  for(int i=0;i<rows;i++){
    if(sky.lutRow==0)sky.rowSun=sun;
    skyLutRow(sky.lutRow);
    if(++sky.lutRow==SKY_LUT){ skyFinishLut(); return; }
  }
}

static void skyStepPano(v3 light,int rows){
  if(sky.panoFade.mix<1)return;
  int side=1-sky.panoFade.front;
  if(sky.panoRow==0){
    sky.panoWind[side]=sky.wind;
    sky.deck={light,sky.cover,skyOvercast(),smoothstep(.45f,1.f,sky.rain)};
  }
  rows=std::min(rows,SKY_PANO_H-sky.panoRow);
  const SkyDeck&k=sky.deck;
  const GLint*at=sky.bakeAt;
  skyBeginBake(sky.bake);
  glActiveTexture(GL_TEXTURE15);
  glBindTexture(GL_TEXTURE_3D,sky.volume);
  glActiveTexture(GL_TEXTURE14);
  glBindTexture(GL_TEXTURE_2D,sky.noise);
  glUniform1i(at[SB_NOISE],14);
  glUniform1i(at[SB_VOLUME],15);
  glUniform3f(at[SB_LIGHT],k.light.x,k.light.y,k.light.z);
  glUniform3f(at[SB_DECK],lerp(1.3f,.85f,k.over),lerp(1.25f,.75f,k.over)+k.storm*1.3f,lerp(30.f,16.f,k.over));
  glUniform3f(at[SB_WEATHER],k.cover,k.over,k.storm);
  glUniform2f(at[SB_WIND],sky.panoWind[side].x,sky.panoWind[side].y);
  glUniform1f(at[SB_BASE],(float)(side*SKY_PANO_H));
  glViewport(0,side*SKY_PANO_H,SKY_PANO_W,SKY_PANO_H);
  glEnable(GL_SCISSOR_TEST);
  glScissor(0,side*SKY_PANO_H+sky.panoRow,SKY_PANO_W,rows);
  glDrawArrays(GL_TRIANGLES,0,3);
  glDisable(GL_SCISSOR_TEST);
  skyEndBake();
  sky.panoRow+=rows;
  if(sky.panoRow<SKY_PANO_H)return;
  sky.panoRow=0;
  sky.panoFade={side,sky.ready?0.f:1.f,1.2f};
  if(!sky.ready)sky.panoWind[1-side]=sky.panoWind[side];
}

static void skyAdvance(SkyFade&f,float dt,bool frozen){ f.mix=frozen?1:std::min(1.f,f.mix+dt/f.seconds); }
static float skyWeight(const SkyFade&f){ float k=smoothstep(0,1,f.mix); return f.front?k:1-k; }
static SkyLight skyCurrentLight(){
  float k=skyWeight(sky.lutFade);
  SkyLight out;
  for(int i=0;i<6;i++)out.amb[i]=lerp(sky.light[0].amb[i],sky.light[1].amb[i],k);
  out.horizon=lerp(sky.light[0].horizon,sky.light[1].horizon,k);
  out.gain=lerp(sky.light[0].gain,sky.light[1].gain,k);
  return out;
}
static v3 skySunAt(float km,float mu){ return skyLookup(skyTrans,km,mu)*SKY_SUN; }

static void skyFollowWeather(float dt,bool frozen){
  const World&w=gWorld;
  float k=frozen?1:1-expf(-dt*1.2f);
  sky.cover+=(clampf(w.cloud*1.06f+w.rain*.5f+w.snow*.4f,0,1.3f)-sky.cover)*k;
  sky.rain+=(saturate(w.rain+w.snow*.35f)-sky.rain)*k;
  sky.fog+=(saturate(w.fog)-sky.fog)*k;
  sky.lapse+=((w.live?0.f:smoothstep(20,250,w.timeScale))-sky.lapse)*(1-expf(-dt*.7f));
  sky.wind+=w.windDir*(dt*lerp(.006f+w.wind*.0018f,.25f,sky.lapse));
}

static bool skyCityLit(v3 sun,v3 moon){
  const float full=.5f-.5f*dot(moon,sun);
  return skyElevation(sun)<=-7&&smoothstep(-.02f,.10f,moon.y)*powf(saturate(full),1.4f)<.3f;
}
static v3 skyCloudKey(v3 sun,v3 moon){ return skyElevation(sun)>-7?sun:skyCityLit(sun,moon)?norm(v3{.62f,-.38f,.44f}):moon; }

static void skyLightWorld(v3 sun,float dt,bool frozen){
  const World&w=gWorld;
  SkyLight air=skyCurrentLight();
  v3 moon=norm(w.moon);
  float el=skyElevation(sun),night=smoothstep(1,-8,el),over=skyOvercast(),cover=saturate(sky.cover),snow=std::max(w.snow,w.snowCover);
  v3 key=skySunAt(.05f,sun.y)*smoothstep(-1.2f,.8f,el);
  float strength=std::max(skyLuma(key),1e-4f),wanted=lerp(strength,std::max(strength,1.7f),smoothstep(-1.2f,1.5f,el));
  key=lerp(key*(wanted/strength),v3{1,1,1}*wanted,.10f);

  float reach=skyShell(std::max(sun.y,.02f),1.6f);
  float shade=skyCoverAt(v2{sun.x,sun.z}*reach+sky.wind)*smoothstep(.02f,.12f,sun.y);
  float open=(1-.8f*shade)*(1-over*.985f)*(1-sky.fog*.9f)*(1-sky.rain*.85f);
  sky.open+=(open-sky.open)*(frozen?1:1-expf(-dt*.8f));

  v3 direct=key*sky.open,zenith=air.amb[2],flash=v3{.75f,.82f,1.1f}*w.lightning;
  v3 deck=v3{.93f,.98f,1.06f}*((skyLuma(key)*std::max(sun.y,.03f)*.30f+skyLuma(zenith)*1.05f)*(1-.55f*sky.rain)*(1+.35f*sky.fog));
  v3 city=lerp(v3{1.f,.62f,.40f},v3{.95f,.70f,.66f},snow)*(.013f*smoothstep(-3,-12,el)*(1+1.3f*cover+1.2f*sky.fog)*(.75f+.25f*w.homes));
  float moonUp=smoothstep(-.02f,.10f,moon.y),moonFull=.5f-.5f*dot(moon,sun);
  v3 moonlight=v3{.78f,.88f,1.1f}*(.075f*moonUp*powf(saturate(moonFull),1.4f)*night*(1-.93f*over)*(1-sky.fog*.8f));

  float dusk=std::min(powf(air.gain,.42f),7.f);
  v3 lit=skySunAt(2,sun.y)*dusk;
  lit=lit*(std::min(1.f,5.f/std::max(lit.x,1e-4f))*(1-.92f*over)*(1-.6f*sky.rain))+(skyCityLit(sun,moon)?city*lerp(3.6f,3.f,over):moonlight*1.2f);
  lit=lerp(lit,v3{1.32f,.96f,.62f}*skyLuma(lit),.55f*smoothstep(9,1,el)*(1-night));
  v3 veil=skySunAt(9,sun.y)*(dusk*.2f);
  veil=veil*std::min(1.f,1.6f/std::max(std::max(veil.x,veil.y),1e-4f));
  v3 under=lerp(zenith*1.05f+v3{1.f,.98f,.93f}*(skyLuma(key)*.07f*std::max(sun.y,0.f)),deck*1.25f,over)+lerp(v3{.0125f,.0165f,.036f},v3{.026f,.030f,.058f},snow)*night+flash*1.6f;

  for(int i=0;i<6;i++){
    bool up=i==2,down=i==3;
    v3 a=lerp(air.amb[i],deck*(up?1.f:down?0.f:.5f),saturate(over+sky.fog*.5f));
    a+=lit*((up?.09f:down?0.f:.055f)*cover*(1-over));
    a+=city*(up?.4f:down?1.2f:.8f)+moonlight*(down?.05f:.25f)+flash*(down?.15f:.7f);
    a+=v3{.013f,.019f,.034f}*(night*(up?1.25f:down?.3f:.8f)*(1+.5f*cover)*(1+1.3f*snow));
    gSky.amb[i]=a;
  }
  v3 bounce=(direct*std::max(sun.y,0.f)+gSky.amb[2])*v3{.20f,.185f,.165f}*(1+1.8f*w.snowCover);
  gSky.amb[3]+=bounce;
  for(int i:{0,1,4,5})gSky.amb[i]+=bounce*.5f;

  v3 dirs[3]={norm(v3{sun.x,std::max(sun.y,.035f),sun.z}),norm(v3{moon.x,std::max(moon.y,.09f),moon.z}),norm(v3{.12f,1,.08f})};
  v3 cols[3]={direct,moonlight,gSky.amb[2]*.30f};
  int best=0;
  for(int i=1;i<3;i++)if(skyLuma(cols[i])>skyLuma(cols[best]))best=i;
  float rival=std::max(skyLuma(cols[(best+1)%3]),skyLuma(cols[(best+2)%3]));
  gSky.keyDir=dirs[best];
  gSky.keyCol=cols[best]*smoothstep(1,1.6f,skyLuma(cols[best])/std::max(rival,1e-6f));

  float light=skyLuma(gSky.amb[2])+skyLuma(direct)*std::max(sun.y,.12f)*.8f;
  float exposure=clampf(powf(2.6f/std::max(light,1e-4f),.30f),.92f,lerp(1.2f,1.55f,smoothstep(0,-5,el)));
  exposure=lerp(exposure,1.65f,smoothstep(-5,-10,el));
  sky.exposure+=(exposure-sky.exposure)*(frozen?1:1-expf(-dt*1.5f));
  gSky.exposure=sky.exposure;

  float mist=smoothstep(4,6,w.hour)*(1-smoothstep(8,10,w.hour))*(w.month>=9||w.month<=4?1.f:.45f)*(1-saturate(w.wind/6))*(1-.6f*sky.rain);
  v3 day=air.horizon*lerp(.6f,.8f,smoothstep(4,22,el)),late=lerp(air.horizon,zenith*1.6f,.8f)*.36f;
  gSky.haze=lerp(lerp(day,late,smoothstep(3,-3,el)),deck*.95f,saturate(over*.9f+sky.fog))+city*.6f+moonlight*.10f+lerp(v3{.012f,.016f,.028f},v3{.017f,.020f,.037f},snow)*night+flash*.5f;
  gSky.hazeDensity=(w.tempC<3?.00018f:.00026f)+mist*.0008f+w.rain*.00042f+w.snow*lerp(.0020f,.0011f,night)+sky.fog*sky.fog*.011f+over*.0002f;

  v3 disc=skySunAt(.05f,sun.y)*(smoothstep(-1.5f,.3f,el)*(1-over)*(1-sky.fog));
  if(el>-1.2f)disc=disc*std::max(1.f,std::min(4.f,2/std::max(disc.x,1e-4f)));
  v3 colour[7]={lit,under,veil,city,moonlight,disc,gSky.haze};
  std::copy(colour,colour+7,sky.colour);
  sky.stars=smoothstep(-5,-12,el)*(1-sky.fog)*(1-over);
}

static void skyTurnStars(){
  const World&w=gWorld;
  float summer=w.doy>87&&w.doy<299?2.f:1.f;
  double days=(w.year-2000)*365.25+w.doy-1.5+(w.hour-summer)/24.0;
  float a=(float)fmod(280.46062+360.98564737*days+13.4,360.0)*PI/180,c=cosf(a),s=sinf(a),cl=.6088f,sl=.7934f;
  float m[9]={-s,c,0,cl*c,cl*s,sl,sl*c,sl*s,-cl};
  memcpy(sky.equator,m,sizeof m);
}

void skyStep(){
  float dt=clampf(gTime-sky.time,0,.1f);
  bool frozen=!sky.ready||dt<=0;
  sky.time=gTime;
  v3 sun=norm(gWorld.sun),moon=norm(gWorld.moon);
  skyAdvance(sky.lutFade,dt,frozen);
  skyAdvance(sky.panoFade,dt,frozen);
  if(!sky.ready)sky.lutFade.mix=sky.panoFade.mix=1;
  skyFollowWeather(dt,frozen);
  skyStepLut(sun,frozen);
  skyStepPano(skyCloudKey(sun,moon),!sky.ready?SKY_PANO_H:gShotMode?SKY_PANO_H/8:4);
  skyLightWorld(sun,dt,frozen);
  skyTurnStars();
  sky.ready=true;
}

const char*skyGLSL=R"(
uniform highp sampler2D uSkyL; uniform mediump sampler2D uSkyP,uSkyN;
uniform highp vec3 uSkyS,uSkyM; uniform highp mat3 uSkyE; uniform highp vec4 uSkyW,uSkyF; uniform highp vec2 uSkyD; uniform mediump vec4 uSkyA; uniform mediump vec3 uSkyC[7];
highp vec3 skyUv(highp vec3 d){ highp float e=asin(clamp(d.y,0.,1.))*.63661977; return vec3(atan(d.z,d.x)*.15915494,sqrt(e),pow(max(e,1e-5),.6)); }
highp vec3 skyAtm(highp vec3 q){
  highp vec2 p=vec2(.5+126.*abs(fract(q.x-uSkyF.z+.5)-.5),.5+63.*q.y)/vec2(128.,192.);
  return mix(textureLod(uSkyL,p,0.).rgb,textureLod(uSkyL,p+vec2(.5,0.),0.).rgb,uSkyF.x);
}
mediump vec4 skyTap(highp vec3 q,highp float side){ return textureLod(uSkyP,vec2(q.x,(clamp(q.z,.002,.998)+side)*.5),0.); }
mediump vec4 skySoft(highp vec3 q,highp float side){
  highp vec2 size=vec2(2048.,512.),p=vec2(q.x,q.z)*size-.5,i=floor(p),f=p-i,g=1.-f;
  highp vec2 w0=g*g*g/6.,w1=(4.-6.*f*f+3.*f*f*f)/6.,w3=f*f*f/6.,a=w0+w1,b=1.-a;
  highp vec2 lo=(i-.5+w1/a)/size,hi=(i+1.5+w3/b)/size;
  highp vec2 y=(clamp(vec2(lo.y,hi.y),.002,.998)+side)*.5;
  return a.y*(a.x*textureLod(uSkyP,vec2(lo.x,y.x),0.)+b.x*textureLod(uSkyP,vec2(hi.x,y.x),0.))+b.y*(a.x*textureLod(uSkyP,vec2(lo.x,y.y),0.)+b.x*textureLod(uSkyP,vec2(hi.x,y.y),0.));
}
mediump vec4 skyDetail(mediump vec4 k,highp vec3 d){
  highp vec2 p=d.xz/(d.y+.55)+uSkyD*.35;
  mediump vec2 warp=texture(uSkyN,p*.9).ra-.5;
  mediump float puff=texture(uSkyN,p*1.7+warp*.10).r*.5+texture(uSkyN,p.yx*3.9+warp*.16).b*.5-.5,near=smoothstep(.02,.18,d.y);
  k.a=clamp(k.a+puff*near*3.6*k.a*(1.-k.a),0.,1.);
  k.rg*=1.+puff*near*vec2(.16,.20);
  return k;
}
highp vec3 skyDrift(highp vec3 d,highp vec2 w){ return skyUv(normalize(vec3(d.x+w.x*d.y,d.y,d.z+w.y*d.y))); }
mediump float skyFar(highp float y){ return exp(-.07/(y+sqrt(y*y+.0009))); }
mediump vec3 skyCloud(mediump vec4 k){ return uSkyC[0]*(k.r*k.r*3.*mix(1.,k.g*k.g*2.6,uSkyA.y))+uSkyC[1]*k.g+uSkyC[3]*(k.a*.16); }
mediump vec3 skyLow(highp vec3 d){
  d.y=max(d.y,.01);
  highp vec3 q=skyUv(d);
  mediump vec3 c=skyAtm(q);
  mediump vec4 k=mix(skyTap(q,0.),skyTap(q,1.),uSkyF.y);
  c=mix(c,uSkyC[2],k.b*.4);
  c=c*(1.-k.a)+mix(c*k.a,skyCloud(k),skyFar(d.y))+uSkyC[3]*(1.7*exp(-d.y*7.));
  return mix(c,uSkyC[6],max(uSkyA.w*.9,exp(-d.y*14.)*(.25+.6*uSkyA.z)));
}
mediump vec3 skyStar(highp vec3 d){
  highp vec3 v=uSkyE*d,e=v/(abs(v.x)+abs(v.y)+abs(v.z));
  highp vec2 o=e.z>=0.?e.xy:(1.-abs(e.yx))*vec2(e.x>=0.?1.:-1.,e.y>=0.?1.:-1.);
  o=(o*.5+.5)*128.;
  highp vec2 cell=min(floor(o),127.);
  highp vec4 s=texelFetch(uSkyL,ivec2(cell)+ivec2(0,64),0);
  highp float galaxy=dot(v,vec3(-.8676,-.1981,.4560));
  mediump float dust=texture(uSkyN,v.xy*1.1).a*texture(uSkyN,v.yz*2.3+.4).b;
  mediump vec3 c=vec3(.011,.012,.016)*exp(-galaxy*galaxy*22.)*(.35+2.2*dust);
  if(s.z<=0.)return c;
  highp vec2 q=(cell+s.xy)/64.-1.;
  highp vec3 w=vec3(q,1.-abs(q.x)-abs(q.y));
  if(w.z<0.)w.xy=(1.-abs(w.yx))*vec2(q.x>=0.?1.:-1.,q.y>=0.?1.:-1.);
  highp float r=length(normalize(w)-v)/(.0007+.0005*min(s.z,1.));
  mediump float twinkle=1.+.4*sin(uSkyF.w*(5.+s.x*7.)+s.y*60.)*(1.-d.y*.7);
  return c+mix(vec3(.72,.85,1.25),vec3(1.25,.88,.6),s.w)*(exp(-r*r)*(s.z*4.5+.1)*twinkle);
}
mediump vec3 skyMoon(mediump vec3 c,highp vec3 d,mediump float clear){
  highp float away=length(d-uSkyM),q=away/.0078;
  if(uSkyM.y<-.03||away>.35)return c;
  if(q<1.){
    highp vec3 n=(d-uSkyM*dot(d,uSkyM))/.0078-uSkyM*sqrt(max(1.-q*q,0.));
    highp vec2 face=vec2(dot(n,normalize(vec3(uSkyM.z,0.,-uSkyM.x)+1e-5)),n.y);
    mediump float maria=smoothstep(.42,.75,texture(uSkyN,face*.11+.31).a),rough=texture(uSkyN,face*.35).b;
    mediump vec3 tint=mix(vec3(1.,.60,.34),vec3(1.,.96,.88),smoothstep(0.,.3,uSkyM.y));
    c+=tint*((.85-.42*maria+.16*(rough-.5))*(smoothstep(-.03,.25,dot(n,uSkyS))*1.6+.01)*smoothstep(1.,.92,q)*clear);
  }
  return c+uSkyC[4]*((2.*exp(-away*70.)+.5*exp(-away*14.))*(.4+.6*clear));
}
mediump vec3 skyColor(highp vec3 ray){
  highp vec3 d=normalize(vec3(ray.x,max(ray.y,.0008),ray.z)),q=skyUv(d);
  mediump vec3 air=skyAtm(q),c=air;
  mediump vec4 g=textureLod(uSkyN,vec2(q.x*28.,q.y*q.y*7.),.5);
  highp vec3 wobble=vec3((g.b-.5)*.0013,0.,(g.a-.5)*.0050);
  mediump vec4 k=vec4(0.);
  if(uSkyF.y<.999)k+=skySoft(skyDrift(d,uSkyW.xy)+wobble,0.)*(1.-uSkyF.y);
  if(uSkyF.y>.001)k+=skySoft(skyDrift(d,uSkyW.zw)+wobble,1.)*uSkyF.y;
  k=skyDetail(k,d);
  mediump float clear=1.-k.a,s=max(dot(d,uSkyS),0.),s4=s*s*s*s,far=skyFar(d.y);
  highp float ds=length(d-uSkyS),r=ds/.0058;
  if(uSkyA.x>.02&&clear>.05)c+=skyStar(d)*(uSkyA.x*smoothstep(.02,.35,d.y));
  mediump float open=clear*clear;
  if(r<1.)c+=uSkyC[5]*((.4+.6*sqrt(max(1.-r*r,0.)))*smoothstep(1.,.93,r)*14.*open);
  c+=uSkyC[5]*((exp(-ds*24.)*.22+exp(-ds*95.)*.9)*(.25*clear+.75*open));
  c=skyMoon(c,d,clear);
  mediump float ice=k.b*far*(1.-uSkyA.y);
  c=c*(1.-.45*ice)+uSkyC[2]*(ice*(.55+1.5*s4*s4));
  mediump vec3 cloud=skyCloud(k)*(1.+(g.b-.5)*.20*k.a);
  cloud+=uSkyC[3]*(k.a*(.25+k.r)*1.5*exp(-d.y*4.5)*uSkyA.x);
  c=c*clear+mix(air*k.a,cloud,far);
  c+=uSkyC[3]*(1.7*exp(-d.y*7.)+.10)*(1.-.35*k.a)+vec3(.0022,.0046,.0125)*(uSkyA.x*clear);
  mediump float haze=max(uSkyA.w*(.55+.45*exp(-d.y*3.)),exp(-d.y*18.)*(.15+.6*uSkyA.z));
  return min(mix(c,uSkyC[6],haze),vec3(60.));
}
)";

enum SkyUniform{SU_LUT,SU_PANO,SU_NOISE,SU_SUN,SU_MOON,SU_EQUATOR,SU_WIND,SU_FRAME,SU_AIR,SU_COLOUR,SU_DRIFT,SU_COUNT};
struct SkyUniforms{ GLuint program; GLint at[SU_COUNT]; };
static const GLint*skyUniforms(GLuint p){
  static std::vector<SkyUniforms> known;
  for(const SkyUniforms&u:known)if(u.program==p)return u.at;
  const char*names[SU_COUNT]={"uSkyL","uSkyP","uSkyN","uSkyS","uSkyM","uSkyE","uSkyW","uSkyF","uSkyA","uSkyC","uSkyD"};
  SkyUniforms u{p,{}};
  for(int i=0;i<SU_COUNT;i++)u.at[i]=glGetUniformLocation(p,names[i]);
  known.push_back(u);
  return known.back().at;
}
void skyBind(GLuint p,int unit){
  glUseProgram(p);
  const GLint*at=skyUniforms(p);
  const GLuint textures[3]={sky.lut,sky.pano,sky.noise};
  const int units[3]={unit,unit+1,15};
  for(int i=0;i<3;i++){
    glActiveTexture(GL_TEXTURE0+units[i]);
    glBindTexture(GL_TEXTURE_2D,textures[i]);
    glUniform1i(at[SU_LUT+i],units[i]);
  }
  glActiveTexture(GL_TEXTURE0);
  v3 s=norm(gWorld.sun),m=norm(gWorld.moon);
  v2 a=(sky.wind-sky.panoWind[0])/1.7f,b=(sky.wind-sky.panoWind[1])/1.7f;
  glUniform3f(at[SU_SUN],s.x,s.y,s.z);
  glUniform3f(at[SU_MOON],m.x,m.y,m.z);
  glUniformMatrix3fv(at[SU_EQUATOR],1,0,sky.equator);
  glUniform4f(at[SU_WIND],a.x,a.y,b.x,b.y);
  glUniform4f(at[SU_FRAME],skyWeight(sky.lutFade),skyWeight(sky.panoFade),atan2f(s.z,s.x)/(2*PI),fmodf(gTime,628.f));
  glUniform4f(at[SU_AIR],sky.stars,skyOvercast(),sky.rain,sky.fog);
  glUniform3fv(at[SU_COLOUR],7,&sky.colour[0].x);
  glUniform2f(at[SU_DRIFT],fmodf(sky.wind.x,200/.35f),fmodf(sky.wind.y,200/.35f));
}
