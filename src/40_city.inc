struct CtW{ v3 a,r,n; float L; v3 P(float s,float y,float o)const{return{a.x+r.x*s+n.x*o,y,a.z+r.z*s+n.z*o};} };
struct CtShop{ int bld,edge; float s; int name; uint8_t kind; };
struct CtSeg{ v2 a,b; float w; int k; };
struct CtBB{ int i; v2 lo,hi,c; };
static thread_local std::vector<int> ctB,ctR,ctA,ctN; static thread_local std::vector<CtBB> ctBox; static thread_local std::vector<CtSeg> ctSeg; static std::vector<CtShop> ctShops;
struct CtHole{float a,b,y;}; static CtHole ctHole{0,0,0},ctHole2{0,0,0};
static bool ctSkip(int b){return landmarkOwns(b)||placeOwns(b);}
static void ctSpRange(const CtW&w,float s,float&a,float&b);
static size_t ctStart;
static const uint32_t ctStucco=rgb(238,230,214),ctWhite=rgb(255,255,255),ctDark=rgb(46,46,50);

static CtW ctWall(v2 a,v2 b){ v2 d=norm(b-a); return{{a.x,0,a.y},{d.x,0,d.y},{-d.y,0,d.x},len(b-a)}; }
static bool ctIn(const v2*p,int n,v2 q){ bool in=false; for(int i=0,j=n-1;i<n;j=i++) if((p[i].y>q.y)!=(p[j].y>q.y)&&q.x<(p[j].x-p[i].x)*(q.y-p[i].y)/(p[j].y-p[i].y)+p[i].x) in=!in; return in; }
static v2 ctCentroid(const v2*p,int n){ float A=0,x=0,y=0; v2 o=p[0]; for(int i=0;i<n;i++){v2 a=p[i]-o,b=p[(i+1)%n]-o;float c=cross(a,b);A+=c;x+=(a.x+b.x)*c;y+=(a.y+b.y)*c;} if(fabsf(A)<1e-3f){v2 s{0,0};for(int i=0;i<n;i++)s+=p[i];return s/(float)n;} return{o.x+x/(3*A),o.y+y/(3*A)}; }
static float ctArea(const v2*p,int n){ float A=0; for(int i=0;i<n;i++){v2 a=p[i]-p[0],b=p[(i+1)%n]-p[0];A-=cross(a,b);} return A*.5f; }
static float ctDistSeg(v2 p,v2 a,v2 b,v2*c=nullptr){ v2 d=b-a; float t=saturate(dot(p-a,d)/std::max(dot(d,d),1e-6f)); v2 q=a+d*t; if(c)*c=q; return len(p-q); }
static int ctInside(v2 q,int self,float minH){ for(auto&b:ctBox) if(b.i!=self&&q.x>b.lo.x&&q.x<b.hi.x&&q.y>b.lo.y&&q.y<b.hi.y){ const Bld&B=gMap.b[b.i]; if(B.h>=minH&&B.minh<3&&ctIn(B.p,B.n,q))return b.i; } return -1; }

static void ctQ(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o,uint8_t mat,uint32_t col,int a0=255,int a1=255,float u0=-1,float v0=-1){
  if(s1-s0<.01f||y1-y0<.01f)return;
  for(CtHole*q:{&ctHole,&ctHole2})if(q->b>q->a&&s1>q->a&&s0<q->b&&y0<q->y){ CtHole h=*q; q->b=q->a; float U0=u0<0?s0:u0,V0=v0<0?y0:v0,ym=std::min(y1,h.y); if(s0<h.a)ctQ(m,w,s0,h.a,y0,ym,o,mat,col,a0,a1,U0,V0); if(s1>h.b){float x=std::max(s0,h.b);ctQ(m,w,x,s1,y0,ym,o,mat,col,a0,a1,U0+x-s0,V0);} if(y1>h.y)ctQ(m,w,s0,s1,h.y,y1,o,mat,col,a1,a1,U0,V0+h.y-y0); *q=h; return; }
  float U=u0<0?s0:u0,V=v0<0?y0:v0; U=std::max(U,0.f);V=std::max(V,0.f); if(U+s1-s0>255)U=0;
  uint32_t k=m.vert(w.P(s0,y0,o),w.n,mat,col,{U,V},a0); m.vert(w.P(s1,y0,o),w.n,mat,col,{U+s1-s0,V},a0); m.vert(w.P(s1,y1,o),w.n,mat,col,{U+s1-s0,V+y1-y0},a1); m.vert(w.P(s0,y1,o),w.n,mat,col,{U,V+y1-y0},a1); m.tri(k,k+1,k+2); m.tri(k,k+2,k+3); }
static void ctGlass(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o,uint8_t mat,uint32_t col){ ctQ(m,w,s0,s1,y0,y1,o,mat,col,235,215,0,0); }
static void ctSign(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o,int cell,uint32_t col=ctWhite,int ao=255){ if(ctHole.b>ctHole.a&&s1>ctHole.a&&s0<ctHole.b&&y0<ctHole.y)return; v2 a,b; signUV(cell,a,b); m.quad(w.P(s0,y0,o),w.P(s1,y0,o),w.P(s1,y1,o),w.P(s0,y1,o),M_SIGNS,col,a,b,(uint8_t)ao); }
static void ctLedge(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o0,float o1,uint8_t mat,uint32_t col,int parts=7){
  ctQ(m,w,s0,s1,y0,y1,o1,mat,col,225,255); float L=s1-s0,d=o1-o0; if(L>250)L=250;
  if(parts&1) m.quad(w.P(s0,y1,o1),w.P(s1,y1,o1),w.P(s1,y1,o0),w.P(s0,y1,o0),mat,col,{0,0},{L,d},250);
  if(parts&2) m.quad(w.P(s0,y0,o0),w.P(s1,y0,o0),w.P(s1,y0,o1),w.P(s0,y0,o1),mat,col,{0,0},{L,d},120);
  if(parts&4){ m.quad(w.P(s0,y0,o0),w.P(s0,y0,o1),w.P(s0,y1,o1),w.P(s0,y1,o0),mat,col,{0,0},{d,y1-y0},215); m.quad(w.P(s1,y0,o1),w.P(s1,y0,o0),w.P(s1,y1,o0),w.P(s1,y1,o1),mat,col,{0,0},{d,y1-y0},215); } }
static void ctBoxW(Mesh&m,const CtW&w,float s,float y,float o,v3 half,uint8_t mat,uint32_t col){ m.box(w.P(s,y,o),half,yawOf(w.n),mat,col); }

static void ctPolyCap(Mesh&m,const v2*p,int n,float y,uint8_t mat,uint32_t col,int ao=250){
  if(n<3)return; static std::vector<int> id; id.clear(); v2 lo=p[0]; for(int i=0;i<n;i++){lo.x=std::min(lo.x,p[i].x);lo.y=std::min(lo.y,p[i].y);id.push_back(i);}
  uint32_t k=(uint32_t)m.v.size(); for(int i=0;i<n;i++)m.vert({p[i].x,y,p[i].y},{0,1,0},mat,col,p[i]-lo,ao);
  int guard=0; while(id.size()>3&&guard<(int)id.size()){ bool cut=false; int c=(int)id.size();
    for(int j=0;j<c;j++){ int a=id[(j+c-1)%c],b=id[j],d=id[(j+1)%c]; v2 A=p[a],B=p[b],D=p[d]; float t=-cross(B-A,D-A); if(t<-1e-5f)continue; bool ok=true;
      if(t>1e-4f) for(int q:id){ if(q==a||q==b||q==d)continue; v2 Q=p[q]; if(-cross(B-A,Q-A)>=0&&-cross(D-B,Q-B)>=0&&-cross(A-D,Q-D)>=0&&len(Q-A)>1e-3f&&len(Q-B)>1e-3f&&len(Q-D)>1e-3f){ok=false;break;} }
      if(!ok)continue; if(t>1e-4f)m.tri(k+a,k+b,k+d); id.erase(id.begin()+j); cut=true; break; }
    if(!cut)break; guard=0; }
  if(id.size()==3)m.tri(k+id[0],k+id[1],k+id[2]); }
static bool ctInset(const v2*p,int n,float d,std::vector<v2>&out){
  out.clear(); for(int i=0;i<n;i++){ v2 a=p[(i+n-1)%n],b=p[i],c=p[(i+1)%n]; v2 d0=norm(b-a),d1=norm(c-b),n0{d0.y,-d0.x},n1{d1.y,-d1.x}; v2 h=n0+n1; float l=dot(h,h); if(l<.25f)return false; v2 q=b+h*(2*d/l); out.push_back(q); }
  for(int i=0;i<n;i++){ if(!ctIn(p,n,out[i]))return false; v2 e=p[(i+1)%n]-p[i],f=out[(i+1)%n]-out[i]; if(dot(e,f)<=.02f)return false; for(int j=0;j<n;j++) if(j!=i&&(j+1)%n!=i&&ctDistSeg(out[i],p[j],p[(j+1)%n])<d*.8f)return false; }
  return ctArea(out.data(),n)>.12f*ctArea(p,n); }
static void ctSlope(Mesh&m,const v2*p,const v2*q,int n,float y0,float y1,uint8_t mat,uint32_t col){ for(int i=0;i<n;i++){ int j=(i+1)%n; float L=std::min(len(p[j]-p[i]),250.f); m.quad({p[i].x,y0,p[i].y},{p[j].x,y0,p[j].y},{q[j].x,y1,q[j].y},{q[i].x,y1,q[i].y},mat,col,{0,0},{L,len(v2{len(q[i]-p[i])*.7f,y1-y0})},245); } }

static uint32_t ctMute(int bi){
  static const uint32_t tone[16]={rgb(240,220,176),rgb(232,196,128),rgb(238,230,208),rgb(212,208,198),rgb(188,206,168),rgb(180,202,222),rgb(230,180,156),rgb(220,192,142),
    rgb(236,184,130),rgb(192,176,150),rgb(242,216,142),rgb(242,234,214),rgb(212,180,144),rgb(170,194,198),rgb(224,158,122),rgb(232,208,164)};
  uint32_t h=hash2(bi,4711);
  if(h%100<11)return shade(rgb(158,152,146),.9f+.2f*((h>>9&255)/255.f));
  return shade(tone[h>>8&15],.92f+.08f*((hash2(bi,55)&255)/255.f));
}
static uint32_t ctTint(uint32_t a,uint32_t b){ return rgb((int)((a&255)*(b&255)/255),(int)((a>>8&255)*(b>>8&255)/255),(int)((a>>16&255)*(b>>16&255)/255)); }
static uint32_t ctFlatTone(uint8_t mat,uint32_t col){
  switch(mat){
    case M_PLASTER_WORN: return ctTint(col,rgb(205,197,189));
    case M_SANDSTONE: return ctTint(col,rgb(172,152,130));
    case M_PANEL: case M_CONCRETE: return ctTint(col,rgb(164,164,156));
    case M_STUCCO_DIRTY: return ctTint(col,rgb(172,164,148));
    default: return ctTint(col,rgb(222,222,213)); } }
static int ctStyle(int bi){ uint32_t h=hash2(bi,808)%100; return h<16?2:0; }
static const char*ctGl(int g){ static const char*const A[26]={"0004264440 0242","000636454433 0333424130 00 0030","4536160501103041","00062644422000","46060040 0333","460600 0333","453616050110304142 4222","0006 4046 0343","2026","4641301001","0006 4602 1340","060040","0006224640","00064046","100105163645413010","000636454433 0333","100105163645413010 2240","000636454433 0333 2340","453616050413334241301001","0646 2026","060110304146","062046","0610233046","0640 0046","062346 2320","06460040"};
  static const char*const D[10]={"100105163645413010","052620","0516364544000040","051636454433 1333424130 1001 1030","360242 3630","4606033342413010 1001","361605011030414233 3303","064610","160504133344453616 130201103041423313","103041453616050413 1343"};
  if(g>=65&&g<=90)g-=32; if(g>=33&&g<=58)return A[g-33]; if(g>=16&&g<=25)return D[g-16]; switch(g){case 13:return"1333";case 14:return"2021";case 7:return"2624";case 6:return"400416263403011042";case 11:return"2125 0343";case 15:return"0046";case 26:return"2122 2425";case 12:return"2110";case 8:return"36242230";case 9:return"16242210";case 1:return"2622 2021";} return ""; }
static void ctText(Mesh&m,v3 p,v3 n,float h,uint32_t col,const char*s,uint8_t mat,float maxW){
  auto fold=[](int g,int&ac){ac=0;switch(g){case 95:case 98:ac=1;return 33;case 96:case 99:ac=1;return 47;case 97:case 100:ac=1;return 53;case 102:return 37;}return g;};
  const char*q=s; float W=0; int g,ac; while((g=fontNext(q))>=0){W+=g==0?3.2f:g==101?11.6f:g==41||g==73||g==14||g==7||g==1||g==26?3.4f:5.8f;} if(W<=0)return; W-=1.8f; v3 r=norm(cross(v3{0,1,0},n)),u{0,1,0}; float py=h/6,px=py*.86f,w=W*px; if(w>maxW){float k=maxW/w;px*=k;py*=std::max(k,.62f);w=maxW;} v3 o=p-r*(w*.5f)-u*(py*3.f); float x=0,t=.5f*std::min(px,py)*1.05f;
  auto seg=[&](v2 a,v2 b){ v2 A{a.x*px,a.y*py},B{b.x*px,b.y*py},d=norm(B-A); if(len(B-A)<1e-5f)d={0,1}; A=A-d*t*.7f;B=B+d*t*.7f; v2 e{d.y*t,-d.x*t}; auto P=[&](v2 z){return o+r*z.x+u*z.y;}; m.quad(P(A-e),P(A+e),P(B+e),P(B-e),mat,col,{0,0},{0,0}); };
  while((g=fontNext(s))>=0){ if(!g){x+=3.2f;continue;} int rep=g==101?2:1; if(g==101)g=51; g=fold(g,ac); bool nar=g==41||g==73||g==14||g==7||g==1||g==26; float ox=nar?-1.2f:0; for(int k=0;k<rep;k++){ v2 a{0,0};bool pen=false; const char*c=ctGl(g); while(*c){ if(*c==' '){pen=false;c++;continue;} if(!c[1])break; v2 b{(float)(c[0]-'0'),(float)(c[1]-'0')}; c+=2; b.x+=x+ox; if(pen)seg(a,b); a=b;pen=true; }
      if(ac){seg({x+1,7.3f},{x+1,7.4f});seg({x+3,7.3f},{x+3,7.4f});} x+=nar?3.4f:5.8f; } } }
static void ctProd(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o,int cell,uint32_t col=ctWhite,int ao=255){ v2 a,b; prodUV(cell,a,b); m.quad(w.P(s0,y0,o),w.P(s1,y0,o),w.P(s1,y1,o),w.P(s0,y1,o),M_PRODUCTS,col,a,b,(uint8_t)ao); }
static uint32_t ctPane(Rng&r){ float k=r.r(.7f,1.f); return rgb((int)(250*k),(int)(248*k),(int)(242*k)); }

static void ctLight(const CtW&w,float s,float y,float o,v3 c,float rad,uint8_t kind){ rdLightStatic(w.P(s,y,o),c*.33f,rad*.9f,kind); }
struct CtType{ const char*key,*key2,*gen; uint32_t sign,awn; v3 l; int8_t cell; };
static const CtType ctTypes[9]={{"\1","\1",nullptr,0,0,{3.f,2.2f,1.3f},-1},{"äcker","ackerei","BÄCKEREI",rgb(196,150,84),rgb(150,96,52),{3.6f,2.4f,1.2f},-1},{"öner","ebap","DÖNER KEBAP",rgb(168,34,30),rgb(150,38,34),{4.2f,2.0f,1.f},-1},{"potheke","harma","APOTHEKE",rgb(232,230,224),rgb(150,28,30),{2.8f,2.8f,2.6f},-1},{"uch","Book","BUCHHANDLUNG",rgb(38,62,58),rgb(52,74,66),{3.f,2.1f,1.1f},-1},{"neipe","Bar","ZUR LINDE",rgb(52,40,30),rgb(70,36,30),{2.6f,1.3f,.5f},-1},{"riseur","Hair","FRISEUR",rgb(40,42,48),rgb(60,66,78),{2.6f,2.7f,3.f},-1},{"lume","Flor","BLUMEN",rgb(82,112,76),rgb(86,118,82),{2.8f,2.6f,1.6f},-1},{"\1","\1","SECOND HAND",rgb(190,120,120),rgb(90,84,110),{3.f,1.9f,1.8f},-1}};
static int ctTypeOf(const char*n){ if(n)for(int i=1;i<8;i++)if(strstr(n,ctTypes[i].key)||strstr(n,ctTypes[i].key2))return i; return 0; }
static void ctEll(Mesh&m,const CtW&w,float cs,float cy,float rx,float ry,float rot,float o,uint32_t col,int seg=16,float a0=0,float a1=2*PI){ uint32_t k=m.vert(w.P(cs,cy,o),w.n,M_FLAT,col,{0,0}); float c=cosf(rot),s=sinf(rot); for(int i=0;i<=seg;i++){float t=a0+(a1-a0)*i/seg,x=cosf(t)*rx,y=sinf(t)*ry;m.vert(w.P(cs+x*c-y*s,cy+x*s+y*c,o),w.n,M_FLAT,col,{0,0});} for(int i=0;i<seg;i++)m.tri(k,k+1+i,k+2+i); }
static void ctLine(Mesh&m,const CtW&w,v2 a,v2 b,float ta,float tb,float o,uint32_t col){ v2 d=norm(b-a),e{d.y,-d.x}; auto P=[&](v2 q){return w.P(q.x,q.y,o);}; m.quad(P(a-e*ta),P(a+e*ta),P(b+e*tb),P(b-e*tb),M_FLAT,col,{0,0},{0,0}); }
static void ctCurve(Mesh&m,const CtW&w,v2 a,v2 b,v2 c,float t0,float t1,float o,uint32_t col,int n=7){ v2 q=a; for(int i=1;i<=n;i++){float t=(float)i/n; v2 z=a*((1-t)*(1-t))+b*(2*t*(1-t))+c*(t*t); ctLine(m,w,q,z,lerp(t0,t1,(i-1.f)/n),lerp(t0,t1,t),o,col); if(i<n)ctEll(m,w,z.x,z.y,lerp(t0,t1,t),lerp(t0,t1,t),0,o,col,6); q=z;} }
static void ctMural(Mesh&m,const CtW&w,float H,int kind,Rng&r){ float L=w.L,y0=2.6f,h=H-y0-1.4f,S=std::min(L*.46f,h*.48f),cx=L*.5f,cy=y0+h*.52f; const float d=.04f; auto V=[&](float x,float y){return v2{cx+x*S,cy+y*S};};
  if(kind!=3){ static const uint32_t bg[6]={rgb(52,84,104),rgb(222,176,120),rgb(196,96,74),0,rgb(28,62,78),rgb(226,214,186)}; ctQ(m,w,.25f,L-.25f,y0,H-1.f,d,M_FLAT,bg[kind],235,250); }
  switch(kind){
    case 0:{ uint32_t ink=rgb(24,28,36),pale=rgb(236,226,200); ctEll(m,w,cx+S*.2f,cy+S*.25f,S*.72f,S*.72f,0,2*d,rgb(232,190,110),28);
      ctCurve(m,w,V(-.1f,.35f),V(-.2f,0),V(.02f,-.3f),S*.17f,S*.13f,3*d,ink); ctEll(m,w,cx-S*.08f,cy+S*.56f,S*.2f,S*.22f,.2f,3*d,ink); ctEll(m,w,cx-S*.03f,cy+S*.56f,S*.13f,S*.11f,.2f,4*d,pale,14); ctCurve(m,w,V(-.18f,.36f),V(-.6f,.4f),V(-.72f,.72f),S*.075f,S*.045f,3*d,ink); ctCurve(m,w,V(.02f,.32f),V(.4f,.12f),V(.62f,.4f),S*.075f,S*.045f,3*d,ink);
      ctCurve(m,w,V(-.02f,-.28f),V(-.35f,-.5f),V(-.2f,-.85f),S*.09f,S*.05f,3*d,ink); ctCurve(m,w,V(.06f,-.28f),V(.4f,-.42f),V(.55f,-.8f),S*.09f,S*.05f,3*d,ink); ctCurve(m,w,V(.62f,.4f),V(.9f,.6f),V(.7f,.92f),S*.012f,S*.012f,3*d,pale); ctLine(m,w,V(.5f,.92f),V(.9f,.92f),S*.05f,S*.05f,3*d,pale); ctLine(m,w,V(.7f,.95f),V(.7f,1.12f),S*.09f,S*.005f,3*d,rgb(200,70,60)); break; }
    case 1:{ uint32_t b=rgb(74,98,116),k=rgb(34,42,52); ctEll(m,w,cx+S*.35f,cy+S*.5f,S*.4f,S*.4f,0,2*d,rgb(206,84,56),24); for(int i=0;i<5;i++)ctLine(m,w,V(-.9f+i*.1f,-.98f+i*.05f),V(.95f-i*.13f,-.98f+i*.05f),S*.012f,S*.012f,2*d,rgb(80,120,130));
      ctLine(m,w,V(-.05f,-.35f),V(-.1f,-.95f),S*.018f,S*.014f,3*d,k); ctLine(m,w,V(.1f,-.35f),V(.14f,-.95f),S*.018f,S*.014f,3*d,k); ctEll(m,w,cx+S*.02f,cy-S*.2f,S*.46f,S*.22f,.35f,3*d,b,20); ctEll(m,w,cx+S*.16f,cy-S*.2f,S*.36f,S*.12f,.42f,4*d,rgb(48,64,80),16); ctCurve(m,w,V(-.28f,-.25f),V(-.75f,.1f),V(-.3f,.35f),S*.1f,S*.06f,3*d,b); ctCurve(m,w,V(-.3f,.35f),V(-.05f,.5f),V(-.25f,.72f),S*.06f,S*.05f,3*d,b); ctEll(m,w,cx-S*.28f,cy+S*.74f,S*.11f,S*.075f,.1f,3*d,b); ctLine(m,w,V(-.34f,.74f),V(-.85f,.66f),S*.04f,S*.004f,3*d,rgb(226,170,70)); ctLine(m,w,V(-.3f,.79f),V(.1f,.7f),S*.03f,S*.003f,4*d,k); ctEll(m,w,cx-S*.31f,cy+S*.76f,S*.018f,S*.018f,0,5*d,ctWhite,8); break; }
    case 2:{ for(int e=0;e<2;e++){ float q=e?-1.f:1.f; uint32_t c=e?rgb(70,44,40):rgb(238,206,170); auto U=[&](float x,float y){return V(x*q,y*q);}; ctCurve(m,w,U(-1.02f,-.55f),U(-.8f,-.4f),U(-.55f,-.22f),S*.17f,S*.16f,2*d,c); v2 p=U(-.45f,-.14f); ctEll(m,w,p.x,p.y,S*.24f,S*.19f,.5f,2*d,c);
        const float f[4][4]={{-.28f,.06f,-.04f,.2f},{-.22f,-.04f,.06f,.08f},{-.2f,-.14f,.06f,-.04f},{-.24f,-.24f,-.02f,-.18f}}; for(auto&g:f)ctCurve(m,w,U(g[0]-.06f,g[1]-.04f),U(g[0]+.08f,g[1]+.09f),U(g[2],g[3]),S*.055f,S*.036f,2*d,c,4); ctCurve(m,w,U(-.55f,.0f),U(-.52f,.2f),U(-.36f,.28f),S*.06f,S*.04f,2*d,c,4); } ctCurve(m,w,V(-.04f,.2f),V(.3f,.9f),V(.04f,-.2f),S*.014f,S*.014f,3*d,rgb(244,224,120),14); break; }
    case 3:{ static const uint32_t c[8]={rgb(28,52,82),rgb(38,104,122),rgb(120,166,152),rgb(236,214,160),rgb(232,160,92),rgb(206,92,74),rgb(130,54,84),rgb(66,38,76)}; int n=16; auto Y=[&](int b,int i){float x=(float)i/n; return clampf(y0+h*(b/8.f)+sinf(x*5.f+b*.7f)*h*.055f+sinf(x*11.f-b)*h*.02f,y0,H-1.f);}; for(int b=0;b<8;b++)for(int i=0;i<n;i++){ float a=lerp(.2f,L-.2f,(float)i/n),e=lerp(.2f,L-.2f,(i+1.f)/n); float p0=b?Y(b,i):y0,p1=b?Y(b,i+1):y0,q0=b<7?Y(b+1,i):H-1.f,q1=b<7?Y(b+1,i+1):H-1.f; m.quad(w.P(a,p0,d),w.P(e,p1,d),w.P(e,q1,d),w.P(a,q0,d),M_FLAT,c[b],{0,0},{0,0}); } break; }
    case 4:{ uint32_t b=rgb(150,186,190); ctEll(m,w,cx,cy-S*.1f,S*.8f,S*.34f,.12f,2*d,b,24); ctEll(m,w,cx-S*.05f,cy-S*.24f,S*.62f,S*.17f,.12f,3*d,rgb(226,228,214),18); ctCurve(m,w,V(.6f,0),V(.95f,.1f),V(.86f,.5f),S*.14f,S*.05f,2*d,b); ctLine(m,w,V(.86f,.45f),V(.62f,.66f),S*.08f,S*.01f,2*d,b); ctLine(m,w,V(.86f,.45f),V(1.02f,.68f),S*.08f,S*.01f,2*d,b); ctEll(m,w,cx-S*.55f,cy-S*.12f,S*.03f,S*.03f,0,4*d,rgb(20,30,36),8);
      for(int i=0;i<5;i++){ static const uint32_t c[5]={rgb(214,120,84),rgb(232,198,120),rgb(230,226,212),rgb(120,146,124),rgb(196,136,140)}; float x=-.42f+i*.17f,y=.17f+i*.02f-(i==0?.04f:0),t=.3f+.07f*((i*3)%4); ctLine(m,w,V(x,y),V(x,y+t),S*.08f,S*.08f,3*d,c[i]); ctLine(m,w,V(x,y+t),V(x,y+t+.12f),S*.09f,S*.004f,3*d,rgb(96,52,46)); for(int k=0;k<3;k++)ctLine(m,w,V(x-.03f,y+.1f+k*.1f),V(x+.03f,y+.1f+k*.1f),S*.02f,S*.02f,4*d,rgb(250,220,130)); } break; }
    default:{ static const uint32_t c[6]={rgb(196,72,52),rgb(36,66,96),rgb(228,172,62),rgb(40,40,44),rgb(120,158,150),rgb(214,140,130)}; for(int i=0;i<9;i++){ float x=r.r(-.6f,.6f),y=r.r(-.75f,.75f),k=r.r(.18f,.42f); if(i%3==0)ctEll(m,w,cx+x*S,cy+y*S,k*S,k*S,r.f()*6,(2+i%4)*d,c[r.i(6)],20,0,i%2?PI:2*PI); else ctLine(m,w,V(x-k,y-k*.6f),V(x+k,y+k*.5f),S*r.r(.05f,.2f),S*r.r(.02f,.2f),(2+i%4)*d,c[r.i(6)]); } } } }
static void ctGhost(Mesh&m,const CtW&w,float H,uint32_t base,Rng&r){ static const char*const t[7][2]={{"KOHLEN","KARTOFFELN"},{"MÖBEL","ADLER"},{"SEIFEN","WOLFF"},{"BETTFEDERN","REINIGUNG"},{"PIANOS","MIETE KAUF"},{"MOLKEREI","IM HOF"},{"DRUCKEREI","SEIT 1896"}}; int k=r.i(7); uint32_t p=shade(base,r.f()<.5f?.72f:1.16f); float y=H-3.6f; ctQ(m,w,w.L*.08f,w.L*.92f,y-3.1f,y+1.5f,.035f,M_PLASTER_WORN,shade(p,.93f)); ctText(m,w.P(w.L*.5f,y,.07f),w.n,1.5f,shade(base,.42f),t[k][0],M_FLAT,w.L*.74f); ctText(m,w.P(w.L*.5f,y-2.1f,.07f),w.n,1.f,shade(rgb(150,70,56),.9f),t[k][1],M_FLAT,w.L*.7f); }
static void ctIvy(Mesh&m,const CtW&w,float s0,float s1,float H,Rng&r){
  v2 a,b; leafUV(3,a,b); uint32_t col=gWorld.autumn>.4f?rgb(196,110,80):rgb(150,168,130);
  float mid=lerp(s0,s1,r.r(.3f,.7f)),reach=std::min((s1-s0)*.5f,3.6f),top=std::min(H,11.f); int n=std::min(64,(int)(reach*top*1.8f));
  for(int i=0;i<n;i++){
    float t=(i+r.f())/n,y=.5f+top*t,spread=reach*(1-t*.8f)*(.75f+.25f*sinf(t*9)),k=r.r(.8f,1.25f)*(1-.35f*t),s=clampf(mid+sinf(t*5)*.5f+(r.f()*2-1)*spread,k,std::max(k,w.L-k)),o=.05f+r.f()*.14f;
    m.quad(w.P(s-k,y-k*.8f,o),w.P(s+k,y-k*.8f,o+.04f),w.P(s+k,y+k*.8f,o+.02f),w.P(s-k,y+k*.8f,o),M_LEAF,shade(col,r.r(.8f,1.1f)),a,b,215); } }
static void ctXmas(Mesh&m,const CtW&w,float s,float y,float o,Rng&r){ if(gWorld.xmas<.5f)return; float q=r.f(); uint32_t c=rgb(255,190,96); if(q<.13f){ ctQ(m,w,s-.36f,s+.36f,y+.06f,y+.11f,o,M_FLAT,rgb(120,78,46)); for(int i=0;i<7;i++){float t=PI*(i+.5f)/7,x=s+cosf(t)*.33f,z=y+.13f+sinf(t)*.26f;ctQ(m,w,x-.022f,x+.022f,z,z+.07f,o,M_EMISSIVE,c);} }
  else if(q<.19f){ uint32_t k=m.vert(w.P(s,y+1.35f,o),w.n,M_EMISSIVE,rgb(255,214,130),{0,0}); uint32_t e=r.f()<.5f?rgb(240,80,50):c; for(int i=0;i<=16;i++){float t=PI*.5f+2*PI*i/16,R=i&1?.1f:.27f;m.vert(w.P(s+cosf(t)*R,y+1.35f+sinf(t)*R,o),w.n,M_EMISSIVE,e,{0,0});} for(int i=0;i<16;i++)m.tri(k,k+1+i,k+2+i); } }
static void ctPassage(Mesh&m,const CtW&w,float s,float hw,float top,uint32_t col,Rng&r){ const float D=8.f; float a=s-hw,b=s+hw; uint32_t c=shade(col,.92f); auto q=[&](v3 p0,v3 p1,v3 p2,v3 p3,uint8_t mt,uint32_t k,float U,float Vv,int ao){m.quad(p0,p1,p2,p3,mt,k,{0,0},{U,Vv},(uint8_t)ao);};
  q(w.P(a,0,0),w.P(a,0,-D),w.P(a,top,-D),w.P(a,top,0),M_PLASTER_WORN,c,D,top,120); q(w.P(b,0,-D),w.P(b,0,0),w.P(b,top,0),w.P(b,top,-D),M_PLASTER_WORN,c,D,top,120); q(w.P(a,top,-D),w.P(b,top,-D),w.P(b,top,0),w.P(a,top,0),M_PLASTER,c,2*hw,D,90); q(w.P(a,.1406f,.02f),w.P(b,.1406f,.02f),w.P(b,.1406f,-D),w.P(a,.1406f,-D),M_COBBLE,rgb(190,186,180),2*hw,D,130);
  ctQ(m,w,a,b,.1f,top,-D,M_PLASTER_WORN,rgb(226,216,196),200,255); for(int e=-1;e<=1;e+=2){ctQ(m,w,s+e*.72f-.36f,s+e*.72f+.36f,1.f,2.5f,-D+.05f,M_WINDOW,rgb(250,230,190));} CtW g=w; g.a=w.a-w.n*(D-.12f); ctIvy(m,g,a+.2f,b-.2f,1.6f,r); for(int i=0;i<3;i++){float x=a+.3f+i*.62f;ctBoxW(m,w,x,.65f,-D+1.f,{.26f,.52f,.3f},M_FLAT,i==0?rgb(196,150,40):i==1?rgb(40,72,110):rgb(60,62,62));}
  ctBoxW(m,w,s,top-.18f,-2.6f,{.14f,.1f,.14f},M_EMISSIVE,rgb(255,206,130)); ctLight(w,s,top-.7f,-2.4f,{3.f,1.9f,.9f},7,LK_ALWAYS); for(int e=-1;e<=1;e+=2)ctLedge(m,w,s+e*hw-(e>0?0:.2f),s+e*hw+(e>0?.2f:0),0,top+.18f,0,.1f,M_SANDSTONE,shade(col,1.1f),4); ctLedge(m,w,a-.3f,b+.3f,top,top+.24f,0,.18f,M_SANDSTONE,shade(col,1.1f)); }
static const uint32_t ctShopCols[10]={rgb(48,48,50),rgb(226,222,212),rgb(96,34,36),rgb(34,62,50),rgb(34,46,70),rgb(196,160,74),rgb(70,60,52),rgb(120,118,114),rgb(166,58,44),rgb(28,28,30)};
static void ctAwning(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o0,float o1,int cell,uint32_t plain=0){
  uint8_t mt=plain?M_FABRIC:M_SIGNS; uint32_t c=plain?plain:rgb(226,220,208),cu=shade(c,.75f); int k=plain?1:std::max(1,(int)lrintf((s1-s0)/2.6f)); v2 a,b; if(plain){a={0,0};b={s1-s0,1.4f};}else signUV(cell,a,b); for(int i=0;i<k;i++){ float x=lerp(s0,s1,(float)i/k),z=lerp(s0,s1,(i+1.f)/k);
    m.quad(w.P(x,y0,o1),w.P(z,y0,o1),w.P(z,y1,o0),w.P(x,y1,o0),mt,c,a,b,255); m.quad(w.P(z,y0,o1),w.P(x,y0,o1),w.P(x,y1,o0),w.P(z,y1,o0),mt,cu,a,b,170);
    m.quad(w.P(x,y0-.2f,o1),w.P(z,y0-.2f,o1),w.P(z,y0,o1),w.P(x,y0,o1),mt,c,a,{b.x,a.y+(b.y-a.y)*.2f},235); } }
static void ctCafe(Mesh&m,const CtW&w,float s0,float s1,Rng&r){ float g=.12f,yaw=yawOf(w.n); int k=std::min(3,(int)((s1-s0)/1.7f)); uint32_t ch=r.f()<.5f?rgb(186,140,96):rgb(122,132,124);
  for(int i=0;i<k;i++){ float s=lerp(s0,s1,(i+.5f)/k),o=1.35f; m.cyl(w.P(s,g+.70f,o),.33f,.33f,.03f,10,M_STONE,rgb(222,218,210)); m.box(w.P(s,g+.35f,o),{.03f,.35f,.03f},yaw,M_METAL,rgb(60,60,62)); m.box(w.P(s,g+.02f,o),{.2f,.015f,.2f},yaw,M_METAL,rgb(60,60,62)); v3 q=w.P(s,0,o); mapSolid({q.x,q.z},{.3f,.3f},yaw,0,g+.73f,M_WOOD);
    for(int e=-1;e<=1;e+=2){ float x=s+e*.6f; m.box(w.P(x,g+.45f,o),{.2f,.02f,.2f},yaw,M_WOOD,ch); m.box(w.P(x+e*.19f,g+.72f,o),{.015f,.15f,.19f},yaw,M_WOOD,ch); for(int l=-1;l<=1;l+=2)m.box(w.P(x,g+.22f,o+l*.17f),{.17f,.22f,.014f},yaw,M_STEEL_PAINT,rgb(96,96,96)); } } }
static void ctGraffiti(Mesh&m,const CtW&w,float s,Rng&r,float o=.04f){ int layers=1+r.i(gMapId?3:2); for(int i=0;i<layers;i++){ float k=r.r(.4f,1.1f),y=r.r(.2f,1.f),x=s+r.r(-.6f,.6f); static const uint32_t c[8]={rgb(210,206,200),rgb(60,60,64),rgb(170,90,120),rgb(90,130,160),rgb(190,170,90),rgb(110,150,110),rgb(180,110,80),rgb(40,40,90)}; if(w.L<k*1.8f)return; x=clampf(x,k*.8f+.05f,w.L-k*.8f-.05f); ctSign(m,w,x-k*.75f,x+k*.75f,y,std::min(2.3f,y+k*1.15f),o+i*.017f,r.i(32),c[r.i(8)],235); } }

static void ctCornice(Mesh&m,const CtW&w,float H,float e0,float e1,float k,uint8_t mat,uint32_t col,bool br=false){
  const float pr[5][2]={{.0f,-1.05f},{.12f,-.85f},{.16f,-.42f},{.62f,-.22f},{.7f,.06f}}; const int ao[5]={165,200,140,215,255}; float s0=-e0*k*.7f,s1=w.L+e1*k*.7f,L=std::min(s1-s0,250.f);
  for(int i=0;i<4;i++){ v3 a=w.P(s0,H+pr[i][1]*k,pr[i][0]*k),b=w.P(s1,H+pr[i][1]*k,pr[i][0]*k),c=w.P(s1,H+pr[i+1][1]*k,pr[i+1][0]*k),d=w.P(s0,H+pr[i+1][1]*k,pr[i+1][0]*k); v3 n=norm(cross(c-a,d-b));
    uint32_t q=m.vert(a,n,mat,col,{0,0},ao[i]);m.vert(b,n,mat,col,{L,0},ao[i]);m.vert(c,n,mat,col,{L,.35f},ao[i+1]);m.vert(d,n,mat,col,{0,.35f},ao[i+1]);m.tri(q,q+1,q+2);m.tri(q,q+2,q+3); }
  m.quad(w.P(s0,H+.06f*k,.7f*k),w.P(s1,H+.06f*k,.7f*k),w.P(s1,H+.06f*k,-.1f),w.P(s0,H+.06f*k,-.1f),M_METAL,rgb(150,150,148),{0,0},{L,.7f});
  if(br&&w.L<60){ int nb=(int)(w.L/1.35f); for(int i=0;i<nb;i++){float s=(i+.5f)*w.L/nb;ctLedge(m,w,s-.1f,s+.1f,H-.72f*k,H-.3f*k,.14f*k,.46f*k,mat,col,6);} } }
static void ctPlain(Mesh&m,const CtW&w,float y0,float H,uint8_t mat,uint32_t col){ float ym=std::min(y0+2.5f,H); ctQ(m,w,0,w.L,y0,ym,0,mat,col,y0<1?135:235,248); ctQ(m,w,0,w.L,ym,H,0,mat,col,248,245); }
static void ctSash(Mesh&m,const CtW&w,float a,float c,float y0,float y1,float o,uint32_t sash,Rng&r,int kind=0){ uint32_t p=ctPane(r); ctQ(m,w,a,c,y0,y1,o,M_FLAT,sash,200,170); float f=.065f,g=.045f,z=o+.032f; auto G=[&](float x0,float x1,float q0,float q1){ctQ(m,w,x0,x1,q0,q1,z,M_WINDOW,p,235,205,x0-a,q0-y0);};
  if(kind==0){ float s=(a+c)*.5f,t=y0+(y1-y0)*.68f; G(a+f,s-g,y0+f,t-g);G(s+g,c-f,y0+f,t-g);G(a+f,s-g,t+g,y1-f);G(s+g,c-f,t+g,y1-f);} else { float s=lerp(a,c,(int)(a*7)&1?.62f:.5f); G(a+f,s-g,y0+f,y1-f);G(s+g,c-f,y0+f,y1-f);} }
#if defined(__APPLE__)&&!defined(__EMSCRIPTEN__)
static const bool ctDesk=true;
#else
static const bool ctDesk=false;
#endif
struct CtPr{float o,y;}; static inline v3 ctV(v2 p,float y){return{p.x,y,p.y};}
static const CtPr ctHood[6]={{0,0},{.05f,.03f},{.07f,.09f},{.20f,.13f},{.24f,.23f},{0,.29f}},ctBand[4]={{0,0},{.06f,.04f},{.10f,.14f},{0,.19f}},ctCon[5]={{0,-1},{.34f,-.88f},{.42f,-.5f},{.96f,-.24f},{1,0}},
  ctBig[11]={{0,-1.04f},{.07f,-1.f},{.10f,-.89f},{.03f,-.87f},{.03f,-.52f},{.10f,-.48f},{.15f,-.36f},{.54f,-.30f},{.57f,-.13f},{.70f,.03f},{0,.09f}};
static void ctMould(Mesh&m,const CtW&w,float s0,float s1,float y,const CtPr*p,int n,float ko,float ky,uint8_t mat,uint32_t col,bool ends=true,float t0=0,float t1=0){
  float L=std::min(s1-s0,250.f),v=0;
  for(int i=0;i+1<n;i++){ float o0=p[i].o*ko,o1=p[i+1].o*ko,h0=y+p[i].y*ky,h1=y+p[i+1].y*ky,dv=len(v2{o1-o0,h1-h0});
    v3 a=w.P(s0-t0*o0,h0,o0),b=w.P(s1+t1*o0,h0,o0),c=w.P(s1+t1*o1,h1,o1),d=w.P(s0-t0*o1,h1,o1),q=norm(cross(c-a,d-b)); int lo=q.y<-.3f?95:q.y>.3f?250:205,hi=q.y<-.3f?165:255;
    uint32_t k=m.vert(a,q,mat,col,{0,v},lo);m.vert(b,q,mat,col,{L,v},lo);m.vert(c,q,mat,col,{L,v+dv},hi);m.vert(d,q,mat,col,{0,v+dv},hi);m.tri(k,k+1,k+2);m.tri(k,k+2,k+3); v+=dv; }
  if(!ends)return; float ym=y+(p[0].y+p[n-1].y)*.5f*ky;
  for(int e=0;e<2;e++){ if((e?t1:t0)>0)continue; float s=e?s1:s0; v3 nn=e?w.r:-w.r; uint32_t k=m.vert(w.P(s,ym,0),nn,mat,col,{0,0},190); for(int i=0;i<n;i++)m.vert(w.P(s,y+p[i].y*ky,p[i].o*ko),nn,mat,col,{p[i].o*ko,1+p[i].y*ky},225); for(int i=0;i+1<n;i++){if(e)m.tri(k,k+2+i,k+1+i);else m.tri(k,k+1+i,k+2+i);} } }
static void ctRel(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o,int cell,uint32_t col,int n=1,int ao=240){ if(cell!=RL_IRON)col=shade(col,.78f); for(int i=0;i<n;i++){float a=lerp(s0,s1,(float)i/n),b=lerp(s0,s1,(i+1.f)/n); relief(m,w.P(a,y0,o),w.P(b,y0,o),w.P(b,y1,o),w.P(a,y1,o),cell,col,(uint8_t)ao);} }
static void ctConsole(Mesh&m,const CtW&w,float s,float hw,float y,float h,float d,uint8_t mat,uint32_t col){ ctMould(m,w,s-hw,s+hw,y,ctCon,5,d,h,mat,col); }
static void ctGablet(Mesh&m,const CtW&w,float s,float hw,float y,float h,bool arc,uint8_t mat,uint32_t col,int cell,bool full){
  const float d=.24f; int N=arc?(full?8:4):2; ctMould(m,w,s-hw,s+hw,y,ctHood,6,1,.8f,mat,col,full); y+=.22f; uint32_t c=m.vert(w.P(s,y,.05f),w.n,mat,col,{hw,0},150);
  auto pt=[&](int i,float k){ float t=(float)i/N; if(!arc)return v2{(t*2-1)*hw*k,i==1?h*k:0.f}; float a=PI*.17f+PI*.66f*(1-t),R=hw/cosf(PI*.17f); return v2{cosf(a)*R*k,std::max(0.f,(sinf(a)-sinf(PI*.17f))/(1-sinf(PI*.17f))*h*k)}; };
  for(int i=0;i<=N;i++){v2 q=pt(i,.84f);m.vert(w.P(s+q.x,y+q.y,.05f),w.n,mat,col,{hw+q.x,q.y},205);} for(int i=0;i<N;i++)m.tri(c,c+2+i,c+1+i);
  for(int i=0;i<N;i++){ v2 a=pt(i,1),b=pt(i+1,1),e=pt(i,.84f),f=pt(i+1,.84f); float L=len(b-a);
    m.quad(w.P(s+e.x,y+e.y,d),w.P(s+f.x,y+f.y,d),w.P(s+b.x,y+b.y+.05f,d),w.P(s+a.x,y+a.y+.05f,d),mat,col,{0,0},{L,.14f},245);
    m.quad(w.P(s+a.x,y+a.y+.05f,d),w.P(s+b.x,y+b.y+.05f,d),w.P(s+b.x,y+b.y+.05f,0),w.P(s+a.x,y+a.y+.05f,0),mat,col,{0,0},{L,d});
    if(full)m.quad(w.P(s+e.x,y+e.y,.05f),w.P(s+f.x,y+f.y,.05f),w.P(s+f.x,y+f.y,d),w.P(s+e.x,y+e.y,d),mat,col,{0,0},{L,d},110); }
  if(full){ float z=h*.40f; ctRel(m,w,s-z,s+z,y+.02f,y+z*1.75f,.09f,cell,col); } }
static void ctFrame(Mesh&m,const CtW&w,float a,float c,float y0,float y1,float o,uint32_t sash,Rng&r,int bs,int q){
  ctQ(m,w,a,c,y0,y1,o,M_WINDOW,ctPane(r),205,175,0,0); const float z=o+.05f,f=.075f; uint32_t dk=shade(sash,.86f);
  ctQ(m,w,a,a+f,y0,y1,z,M_FLAT,sash,225,170);ctQ(m,w,c-f,c,y0,y1,z,M_FLAT,sash,225,170);ctQ(m,w,a+f,c-f,y0,y0+.1f,z,M_FLAT,sash,235,235);ctQ(m,w,a+f,c-f,y1-f,y1,z,M_FLAT,dk,170,150);
  auto post=[&](float x,float hw,float ya,float yb){ if(q)ctLedge(m,w,x-hw,x+hw,ya,yb,o,o+.1f,M_FLAT,sash,q>1?4:0); else ctQ(m,w,x-hw,x+hw,ya,yb,z,M_FLAT,sash); };
  auto rail=[&](float y,float hh){ if(q)ctLedge(m,w,a+f,c-f,y-hh,y+hh,o,o+.12f,M_FLAT,sash,q>1?3:0); else ctQ(m,w,a+f,c-f,y-hh,y+hh,z,M_FLAT,sash); };
  float s=(a+c)*.5f,t=y0+(y1-y0)*.69f;
  if(bs==3){post(lerp(a,c,.62f),.055f,y0+.1f,y1-f);return;} if(bs==2){float k=(c-a)/3;post(a+k,.045f,y0+.1f,y1-f);post(c-k,.045f,y0+.1f,y1-f);rail(t,.05f);return;}
  post(s,.06f,y0+.1f,bs==4?t:y1-f); rail(t,.055f);
  if(q>1&&bs==4)for(int i=1;i<4;i++)ctQ(m,w,lerp(a,c,i*.25f)-.02f,lerp(a,c,i*.25f)+.02f,t,y1-f,z,M_FLAT,sash); if(q>1&&(bs==1||bs==4))ctQ(m,w,a+f,c-f,(t+y1)*.5f-.02f,(t+y1)*.5f+.02f,z-.0f,M_FLAT,sash);
  if(q>1&&bs==0)for(int e=-1;e<=1;e+=2)ctLedge(m,w,s+e*.11f-.012f,s+e*.11f+.012f,y0+.62f,y0+.76f,z,z+.05f,M_CHROME,rgb(200,176,120),0); }
struct CtFace{ uint8_t mat; uint32_t col,trim,sash; int bs,q,style; };
static void ctWin2(Mesh&m,const CtW&w,float s,float ww,float si,float he,const CtFace&F,int crown,int panel,Rng&r){
  const float rec=ctDesk?.27f:.2f; float a=s-ww*.5f,c=s+ww*.5f,h=he-si; const uint8_t mat=F.mat==M_BRICK_RED||F.mat==M_BRICK_YELLOW?(uint8_t)M_PLASTER:F.mat; const uint32_t t=F.trim; ctFrame(m,w,a,c,si,he,-rec,F.sash,r,F.bs,F.q); ctXmas(m,w,s,si,-rec+.13f,r);
  auto rv=[&](v3 p0,v3 p1,v3 p2,v3 p3,float U,float V,int a0,int a1){ v3 n=norm(cross(p2-p0,p3-p1)); uint32_t k=m.vert(p0,n,mat,t,{0,0},a0);m.vert(p1,n,mat,t,{U,0},a1);m.vert(p2,n,mat,t,{U,V},a1);m.vert(p3,n,mat,t,{0,V},a0);m.tri(k,k+1,k+2);m.tri(k,k+2,k+3); };
  rv(w.P(a,si,0),w.P(a,si,-rec),w.P(a,he,-rec),w.P(a,he,0),rec,h,225,105); rv(w.P(c,si,-rec),w.P(c,si,0),w.P(c,he,0),w.P(c,he,-rec),rec,h,105,225); m.quad(w.P(a,he,-rec),w.P(c,he,-rec),w.P(c,he,0),w.P(a,he,0),mat,t,{0,0},{ww,rec},85);
  if(F.style==2){ ctLedge(m,w,a-.05f,c+.05f,si-.05f,si,-rec,.09f,M_METAL,rgb(150,150,150),F.q>1?3:1); return; }
  const float sw=.17f; if(F.q>1){ ctLedge(m,w,a-.24f,c+.24f,si-.14f,si,-rec,.17f,mat,t,7); for(int e=-1;e<=1;e+=2)ctLedge(m,w,s+e*(ww*.5f+.09f)-.06f,s+e*(ww*.5f+.09f)+.06f,si-.3f,si-.14f,0,.12f,mat,t,6); } else ctLedge(m,w,a-.2f,c+.2f,si-.13f,si,-rec,.15f,mat,t,3);
  int sp=F.q>1?4:0; if(crown>=0){ ctLedge(m,w,a-sw,a,si,he,0,.07f,mat,t,sp); ctLedge(m,w,c,c+sw,si,he,0,.07f,mat,t,sp); ctLedge(m,w,a-sw,c+sw,he,he+.17f,0,.07f,mat,t,F.q>1?6:2); }
  if(panel>0&&F.q>1){ float y1=si-.34f,y0=y1-.42f; ctLedge(m,w,a-.02f,c+.02f,y0,y1,0,.05f,mat,shade(t,.97f),7); if(panel==1)ctRel(m,w,a+.03f,c-.03f,y0+.02f,y1-.02f,.075f,RL_BALUSTER,t,std::max(3,(int)(ww/.2f))); else ctRel(m,w,s-.45f,s+.45f,y0-.02f,y1+.04f,.075f,panel==2?RL_GARLAND:panel==3?RL_CARTOUCHE:RL_SWAG,t); }
  if(crown<=0){ if(crown==0&&F.q>1){ ctMould(m,w,s-.11f,s+.11f,he+.24f,ctCon,5,.17f,.28f,mat,t); } return; }
  float y=he+.17f;
  if(crown==1){ ctMould(m,w,a-.24f,c+.24f,y,ctHood,6,1,1,mat,t,F.q>1); return; }
  if(crown==2||crown==5){ float fr=.3f; if(F.q>1){ ctLedge(m,w,a-.1f,c+.1f,y,y+fr,0,.045f,mat,t,4); ctRel(m,w,s-ww*.46f,s+ww*.46f,y-.01f,y+fr,.075f,crown==5?RL_SCROLL:RL_GARLAND,t,crown==5?2:1); for(int e=-1;e<=1;e+=2)ctConsole(m,w,s+e*(ww*.5f+.13f),.075f,y+fr,fr+.12f,.19f,mat,t); } ctMould(m,w,a-.28f,c+.28f,y+fr,ctHood,6,1.05f,1,mat,t,F.q>1); return; }
  if(F.q>1)for(int e=-1;e<=1;e+=2)ctConsole(m,w,s+e*(ww*.5f+.1f),.07f,y+.02f,.34f,.19f,mat,t); static const uint8_t ce[4]={RL_SHELL,RL_MASK,RL_PALMETTE,RL_ROSETTE}; ctGablet(m,w,s,ww*.5f+.3f,y,.46f,crown==4,mat,t,ce[(uint32_t)(F.col>>3)&3],F.q>1); }
static void ctCornice2(Mesh&m,const CtW&w,float H,float e0,float e1,float k,const CtFace&F,int orn){
  uint8_t mat=F.mat==M_BRICK_RED||F.mat==M_BRICK_YELLOW?(uint8_t)M_PLASTER:F.mat; uint32_t t=F.trim; ctMould(m,w,0,w.L,H,ctBig,11,k,k,mat,t,true,e0,e1); if(w.L>90)return;
  if(F.q>1){ int n=std::max(1,(int)lrintf(w.L/.9f)); ctRel(m,w,0,w.L,H-.485f*k,H-.355f*k,.165f*k,RL_DENTIL,t,n,215); int nb=std::max(1,(int)lrintf(w.L/(orn&1?.86f:1.3f))); for(int i=0;i<nb;i++)ctConsole(m,w,(i+.5f)*w.L/nb,.075f,H-.30f*k,.5f*k,.46f*k,mat,t); if(orn>1)for(int i=0;i<nb;i++){float s=(i+1.f)*w.L/nb;if(i+1<nb)ctRel(m,w,s-.3f,s+.3f,H-.88f*k,H-.51f*k,.055f,orn==2?RL_ROSETTE:orn==3?RL_SWAG:RL_GARLAND,t);} }
  else if(F.q){ int nb=std::max(1,(int)(w.L/1.5f)); for(int i=0;i<nb;i++){float s=(i+.5f)*w.L/nb;ctLedge(m,w,s-.09f,s+.09f,H-.74f*k,H-.3f*k,0,.46f*k,mat,t,6);} }
  static const CtPr gu[5]={{.62f,.02f},{.74f,.0f},{.82f,.07f},{.82f,.16f},{.7f,.15f}}; ctMould(m,w,0,w.L,H,gu,F.q>1?5:4,k,k,M_METAL,rgb(136,142,138),false,e0,e1); }
static void ctPipe(Mesh&m,const CtW&w,float s,float H,float k){ uint32_t c=rgb(138,144,140); v3 a=w.P(s,H-.05f*k,.72f*k),b=w.P(s,H-1.15f*k,.13f),d=w.P(s,1.6f,.13f); int g=ctDesk?6:4; m.tube(b,a,.055f,g,M_METAL,c); m.tube(d,b,.055f,g,M_METAL,c); m.tube(w.P(s,.1f,.13f),d,.07f,g,M_METAL,rgb(70,76,74)); if(ctDesk)for(float y=1.6f;y<H-1.5f;y+=2.9f)ctLedge(m,w,s-.08f,s+.08f,y-.03f,y+.03f,0,.21f,M_METAL,shade(c,.9f),7); }
static void ctFlowers(Mesh&m,const CtW&w,float s0,float s1,float y,float o,Rng&r){ ctLedge(m,w,s0,s1,y,y+.2f,o,o+.2f,M_FLAT,r.f()<.5f?rgb(120,66,44):rgb(84,96,84),7); if(gWorld.leaf<.5f)return; v2 a,b; leafUV(3,a,b); static const uint32_t fc[5]={rgb(214,50,70),rgb(240,120,150),rgb(246,226,120),rgb(240,238,240),rgb(170,90,190)}; uint32_t f=fc[r.i(5)]; int n=std::max(1,(int)((s1-s0)/.55f)); for(int i=0;i<n;i++){ float x=lerp(s0,s1,(i+.5f)/n); m.quad(w.P(x-.38f,y+.02f,o+.24f),w.P(x+.38f,y+.02f,o+.24f),w.P(x+.38f,y+.6f,o+.12f),w.P(x-.38f,y+.6f,o+.12f),M_LEAF,rgb(196,206,166),a,b,235); for(int k=0;k<(ctDesk?4:1);k++){float X=x+r.r(-.26f,.26f),Y=y+r.r(.18f,.46f);ctQ(m,w,X-.045f,X+.045f,Y-.04f,Y+.05f,o+.27f,M_FLAT,shade(f,r.r(.8f,1.1f)));} } }
static void ctRailing(Mesh&m,const CtW&w,float s0,float s1,float y,float o,bool iron,uint32_t c){
  ctLedge(m,w,s0,s1,y+.97f,y+1.02f,o-.05f,o+.02f,M_STEEL_PAINT,c,3); ctLedge(m,w,s0,s1,y+.08f,y+.12f,o-.03f,o,M_STEEL_PAINT,c,3); float L=s1-s0; int k=std::max(3,(int)lrintf(L/(ctDesk?.145f:.26f)));
  if(iron){ int n=std::max(1,(int)lrintf(L/.85f)); v2 u,v; reliefUV(RL_IRON,u,v); for(int i=0;i<n;i++){ float a=lerp(s0,s1,(float)i/n),b=lerp(s0,s1,(i+1.f)/n); ctRel(m,w,a,b,y+.1f,y+.98f,o,RL_IRON,c); relief(m,w.P(b,y+.1f,o-.03f),w.P(a,y+.1f,o-.03f),w.P(a,y+.98f,o-.03f),w.P(b,y+.98f,o-.03f),RL_IRON,c); } }
  else for(int i=0;i<=k;i++){float x=lerp(s0,s1-.03f,(float)i/k);ctQ(m,w,x,x+.03f,y+.1f,y+.98f,o-.012f,M_STEEL_PAINT,c);} }
static void ctBalcony2(Mesh&m,const CtW&w,float s,float y,float hw,const CtFace&F,int kind,bool plants,Rng&r){
  const float d=1.05f; const uint8_t mat=F.mat==M_BRICK_RED||F.mat==M_BRICK_YELLOW?(uint8_t)M_PLASTER:F.mat; static const CtPr sl[5]={{.9f,-.2f},{.98f,-.17f},{1,-.07f},{1.05f,-.05f},{1.05f,0}}; ctMould(m,w,s-hw,s+hw,y,sl,F.q>1?5:3,1,1,mat,F.trim,false);
  m.quad(w.P(s-hw,y,d),w.P(s+hw,y,d),w.P(s+hw,y,0),w.P(s-hw,y,0),M_CONCRETE,rgb(196,190,180),{0,0},{2*hw,d}); m.quad(w.P(s-hw,y-.2f,0),w.P(s+hw,y-.2f,0),w.P(s+hw,y-.2f,.92f),w.P(s-hw,y-.2f,.92f),mat,F.trim,{0,0},{2*hw,d},110); for(int e=0;e<2;e++){float x=e?s+hw:s-hw; v3 A=w.P(x,y-.2f,e?d:0),B=w.P(x,y-.2f,e?0:d),u{0,.2f,0}; m.quad(A,B,B+u,A+u,mat,F.trim,{0,0},{d,.2f},220);}
  if(F.style!=2)for(int e=-1;e<=1;e+=2){ if(F.q>1)ctConsole(m,w,s+e*hw*.72f,.1f,y-.2f,.62f,.82f,mat,F.trim); else ctLedge(m,w,s+e*hw*.72f-.09f,s+e*hw*.72f+.09f,y-.55f,y-.2f,0,.5f,mat,F.trim,6); }
  uint32_t c=kind==3?rgb(226,224,216):rgb(40,44,46); CtW L=w,R=w; L.a=w.P(s-hw,0,0);L.r=w.n;L.n=-w.r;L.L=d; R.a=w.P(s+hw,0,d);R.r=-w.n;R.n=w.r;R.L=d; L.a.y=R.a.y=0;
  if(kind==2){ ctLedge(m,w,s-hw,s+hw,y,y+.95f,d-.12f,d,mat,F.col,3); ctLedge(m,w,s-hw-.03f,s+hw+.03f,y+.95f,y+1.03f,d-.16f,d+.04f,mat,F.trim,7); if(F.q>1)ctRel(m,w,s-hw+.15f,s+hw-.15f,y+.16f,y+.8f,d+.03f,RL_PANEL,F.trim,std::max(1,(int)lrintf(hw*2/.9f))); for(CtW*q:{&L,&R}){ctQ(m,*q,0,d,y,y+.95f,0,mat,F.col,215,235);} }
  else { ctRailing(m,w,s-hw,s+hw,y,d-.02f,kind==1,c); CtHole h1=ctHole,h2=ctHole2; ctHole=ctHole2={0,0,0}; for(CtW*q:{&L,&R}){ if(kind==1){ctRel(m,*q,0,d,y+.1f,y+.98f,-.02f,RL_IRON,c);ctLedge(m,*q,0,d,y+.97f,y+1.02f,-.05f,0,M_STEEL_PAINT,c,1);} else ctRailing(m,*q,0,d-.03f,y,0,false,c); } ctHole=h1;ctHole2=h2; }
  if(plants)ctFlowers(m,w,s-hw+.1f,s+hw-.1f,y+.72f,d,r);
  if(F.q>1&&r.f()<.3f){ float x=s+hw*.45f; static const uint32_t pc[4]={rgb(214,70,52),rgb(236,190,80),rgb(80,120,150),rgb(232,226,210)}; uint32_t p=pc[r.i(4)]; m.cyl(w.P(x,y,.6f),.025f,.02f,2.25f,5,M_METAL,rgb(210,210,206)); for(int i=0;i<8;i++){float a=2*PI*i/8,b=2*PI*(i+1)/8;v3 T=w.P(x,y+2.35f,.6f),A=T+v3{cosf(a)*.95f,-.4f,-sinf(a)*.95f},B=T+v3{cosf(b)*.95f,-.4f,-sinf(b)*.95f};uint32_t q=i&1?p:rgb(240,234,220);m.quad(A,B,T,T,M_FABRIC,q,{0,0},{1,1});m.quad(B,A,T,T,M_FABRIC,shade(q,.6f),{0,0},{1,1},180);} } }
static void ctWallWin(Mesh&m,const CtW&e,float y,float yt,float si,float he,float ww,const CtFace&F,int crown,int panel,Rng&r){ float s=e.L*.5f,a=s-ww*.5f,c=s+ww*.5f; ctQ(m,e,0,e.L,y,si,0,F.mat,F.col,235,250);ctQ(m,e,0,a,si,he,0,F.mat,F.col);ctQ(m,e,c,e.L,si,he,0,F.mat,F.col);ctQ(m,e,0,e.L,he,yt,0,F.mat,F.col,250,235);ctWin2(m,e,s,ww,si,he,F,crown,panel,r); }
static void ctErker(Mesh&m,const CtW&w,float s,float hw,float y,float fh,int nf,float si0,float hh,const CtFace&F,bool cant,int top,bool plants,Rng&r){
  const float d=.95f,fw=cant?hw*.62f:hw; const uint8_t mat=F.mat==M_BRICK_RED||F.mat==M_BRICK_YELLOW?(uint8_t)M_PLASTER:F.mat; auto at=[&](float x,float o){v3 p=w.P(s+x,0,o);return v2{p.x,p.z};};
  v2 p[4]={at(-hw,0),at(-fw,d),at(fw,d),at(hw,0)}; CtHole h1=ctHole,h2=ctHole2; ctHole=ctHole2={0,0,0}; CtW e[3]; for(int i=0;i<3;i++)e[i]=ctWall(p[i],p[i+1]);
  float yt=y+nf*fh; for(int f=0;f<nf;f++){ float Y=y+f*fh; for(int i=0;i<3;i++){ float ww=i==1?std::min(1.35f,e[1].L*.62f):std::min(.55f,e[i].L*.55f); CtFace G=F; if(i!=1){G.bs=3;G.q=std::min(G.q,1);} ctWallWin(m,e[i],Y,Y+fh,Y+si0,Y+si0+hh,ww,G,i==1?(f==0?3:1):-1,i==1?(f%2?2:1):0,r); if(f)ctMould(m,e[i],0,e[i].L,Y-.1f,ctBand,4,1,1,mat,F.trim,false,.3f,.3f); if(i!=1&&F.q>1&&e[i].L>.8f)ctRel(m,e[i],e[i].L*.5f-.27f,e[i].L*.5f+.27f,Y+.12f,Y+.12f+.54f,.05f,RL_ROUNDEL,F.trim); } }
  const float tk[4]={.0f,.45f,.82f,1.f},yk[4]={-1.25f,-.75f,-.3f,0}; for(int j=0;j<3;j++)for(int i=0;i<3;i++){ auto q=[&](int z,float t){v2 c=at(0,0);v2 g=p[z];return c+(g-c)*(.25f+.75f*t);}; v2 a0=q(i,tk[j]),b0=q(i+1,tk[j]),a1=q(i,tk[j+1]),b1=q(i+1,tk[j+1]); m.quad(ctV(a0,y+yk[j]),ctV(b0,y+yk[j]),ctV(b1,y+yk[j+1]),ctV(a1,y+yk[j+1]),mat,F.trim,{0,0},{len(b1-a1),.5f},(uint8_t)(110+j*35)); }
  for(int i=0;i<3;i++){ ctMould(m,e[i],0,e[i].L,y-.12f,ctBand,4,1.2f,1.3f,mat,F.trim,false,.3f,.3f); ctMould(m,e[i],0,e[i].L,yt-.05f,ctHood,6,1.2f,1.1f,mat,F.trim,false,.3f,.3f); }
  yt+=.24f; if(top==0){ for(int i=0;i<3;i++)ctRailing(m,e[i],0,e[i].L,yt,-.04f,true,rgb(40,44,46)); m.quad(ctV(p[0],yt),ctV(p[1],yt),ctV(p[2],yt),ctV(p[3],yt),M_CONCRETE,rgb(190,186,178),{0,0},{2*hw,d}); if(plants)ctFlowers(m,e[1],.1f,e[1].L-.1f,yt+.72f,-.02f,r); }
  else { v2 c=at(0,0); float z[4]={0,.35f,1.1f,1.9f},k[4]={1.08f,.98f,.62f,.06f}; for(int j=0;j<3;j++)for(int i=0;i<3;i++){ v2 a0=c+(p[i]-c)*k[j],b0=c+(p[i+1]-c)*k[j],a1=c+(p[i]-c)*k[j+1],b1=c+(p[i+1]-c)*k[j+1]; m.quad(ctV(a0,yt+z[j]),ctV(b0,yt+z[j]),ctV(b1,yt+z[j+1]),ctV(a1,yt+z[j+1]),top==1?M_COPPER:M_ROOF_TILE,top==1?rgb(206,232,218):rgb(210,170,156),{0,0},{len(b0-a0),.8f},240); } }
  ctHole=h1;ctHole2=h2; }
static void ctDish(Mesh&m,const CtW&w,float s,float y){ v3 c=w.P(s,y,.45f),n=norm(w.n+v3{0,.5f,0}),x=w.r,u=cross(n,x)*-1.f; if(u.y<0)u=-u; uint32_t k=m.vert(c-n*.08f,n,M_STEEL_PAINT,rgb(190,188,184),{0,0},200); for(int i=0;i<=8;i++){float t=2*PI*i/8;v3 q=c+x*(cosf(t)*.36f)+u*(sinf(t)*.36f);m.vert(q,n,M_STEEL_PAINT,rgb(205,203,198),{0,0},240);} for(int i=1;i<=8;i++)m.tri(k,k+i,k+i+1); ctLedge(m,w,s-.02f,s+.02f,y-.03f,y+.02f,0,.4f,M_METAL,rgb(90,90,90),7); }
static bool ctInHole(float a,float b,float y){
  for(const CtHole*q:{&ctHole,&ctHole2})if(q->b>q->a&&b>q->a&&a<q->b&&y<q->y)return true;
  return false; }
static void ctYardDoor(Mesh&m,const CtW&w,float s,uint32_t trim){
  const float hw=.62f,top=2.3f; uint32_t wood=rgb(150,126,104);
  ctLedge(m,w,s-hw-.14f,s-hw,0,top+.5f,0,.09f,M_PLASTER,trim,4); ctLedge(m,w,s+hw,s+hw+.14f,0,top+.5f,0,.09f,M_PLASTER,trim,4); ctLedge(m,w,s-hw-.2f,s+hw+.2f,top+.5f,top+.64f,0,.3f,M_PLASTER,trim);
  ctQ(m,w,s-hw,s+hw,.02f,top+.5f,.02f,M_WOOD,shade(wood,.62f),150,190); ctGlass(m,w,s-hw+.08f,s+hw-.08f,top+.06f,top+.42f,.035f,M_WINDOW,ctWhite);
  for(int e=-1;e<=1;e+=2)for(int k=0;k<2;k++)ctLedge(m,w,s+e*hw*.5f-.23f,s+e*hw*.5f+.23f,k?1.12f:.24f,k?top-.12f:.94f,.02f,.05f,M_WOOD,wood,1);
  ctLedge(m,w,s-hw-.1f,s+hw+.1f,0,.14f,0,.4f,M_GRANITE,rgb(180,178,174),5); }
static void ctSimple(Mesh&m,const CtW&w,float y0,float H,uint8_t mat,uint32_t col,Rng&r,bool frames,bool ornate=false){
  int nf=std::max(1,(int)lrintf((H-y0-.6f)/3.45f)),nb=(int)lrintf(w.L/2.75f);
  if(nb<1&&w.L>=2)nb=1;
  float fh=(H-y0-.5f)/nf,bw=nb?w.L/nb:0,ww=std::min(1.3f,bw*.52f);
  if(!nb||fh<2.2f){ctPlain(m,w,y0,H,mat,col);return;}
  uint32_t trim=shade(col,1.12f),sash=rgb(222,220,214); bool ground=y0<1;
  if(ground)ctLedge(m,w,0,w.L,0,.6f,0,.05f,M_GRANITE,rgb(150,148,144),1);
  if(H-y0>8)ctLedge(m,w,0,w.L,H-.3f,H+.04f,0,.3f,mat,trim,3);
  if(ground&&w.L>5)ctLedge(m,w,.12f,.22f,.1f,H-.3f,.04f,.15f,M_METAL,rgb(150,154,152),4);
  if(!frames)ctPlain(m,w,y0,H,mat,col);
  float prev=y0;
  for(int f=0;f<nf;f++){
    float si=y0+f*fh+.85f,he=std::min(si+2.05f,y0+(f+1)*fh-.4f); bool street=f==0&&ground;
    if(frames){
      ctQ(m,w,0,w.L,f?prev-.02f:prev,si+.02f,0,mat,col,street?140:235,248); prev=he;
      for(int b=0;b<=nb;b++)ctQ(m,w,b?(b-.5f)*bw+ww*.5f:0,b<nb?(b+.5f)*bw-ww*.5f:w.L,si,he,0,mat,col); }
    for(int b=0;b<nb;b++){
      float s=(b+.5f)*bw,a=s-ww*.5f,c=s+ww*.5f; bool door=street&&b==nb/2;
      if(frames&&(door||ctInHole(a,c,si)))ctQ(m,w,a,c,si,he,0,mat,col);
      if(ctInHole(a,c,si))continue;
      if(door)ctYardDoor(m,w,s,trim);
      else if(frames){
        ctWin2(m,w,s,ww,si,he,{mat,col,trim,sash,3,1,0},ornate?(f<nf-1?1:0):-1,0,r); }
      else { ctQ(m,w,a-.1f,c+.1f,si-.12f,he+.1f,.035f,M_FLAT,ctFlatTone(mat,trim),200,235); ctQ(m,w,a,c,si,he,.05f,M_FLAT,shade(sash,.72f),190,120); const uint32_t pn=ctPane(r); ctQ(m,w,a+.07f,s-.04f,si+.07f,he-.07f,.07f,M_WINDOW,pn,215,150,.07f,.07f); ctQ(m,w,s+.04f,c-.07f,si+.07f,he-.07f,.07f,M_WINDOW,pn,215,150,ww*.5f+.04f,.07f); } } }
  if(frames)ctQ(m,w,0,w.L,prev-.02f,H,0,mat,col,248,200);
  if(ornate&&nf>2)ctMould(m,w,0,w.L,y0+fh+.22f,ctBand,4,1.2f,1.2f,mat,trim,false); }
static void ctPortal(Mesh&m,const CtW&w,float s,float hw,float top,uint32_t col){
  float light=std::min(top-.12f,2.45f); uint32_t dark=shade(col,.55f),brass=rgb(214,186,120);
  ctQ(m,w,s-hw,s+hw,0,top,.02f,M_WOOD,dark,130,180); ctGlass(m,w,s-hw+.09f,s-.04f,light+.1f,top-.08f,.045f,M_WINDOW,ctWhite); ctGlass(m,w,s+.04f,s+hw-.09f,light+.1f,top-.08f,.045f,M_WINDOW,ctWhite);
  ctLedge(m,w,s-hw,s+hw,light-.02f,light+.08f,.02f,.09f,M_WOOD,col,3);
  for(int e=-1;e<=1;e+=2){
    float c=s+e*hw*.5f,h=hw*.5f-.07f;
    ctLedge(m,w,c-h,c+h,.16f,.72f,.02f,.06f,M_WOOD,col,5); ctQ(m,w,c-h+.09f,c+h-.09f,.25f,.63f,.075f,M_WOOD,shade(col,.82f)); ctLedge(m,w,c-h,c+h,.8f,light-.1f,.02f,.06f,M_WOOD,col,5);
    ctGlass(m,w,c-h+.11f,c+h-.11f,1.1f,light-.22f,.075f,M_WINDOW,rgb(210,204,190)); ctLedge(m,w,s+e*.07f-.018f,s+e*.07f+.018f,.95f,1.3f,.06f,.13f,M_CHROME,brass,7); } }
template<class F> static void ctSpans(float s0,float s1,float y,F fn){ for(CtHole*q:{&ctHole,&ctHole2})if(q->b>q->a&&s1>q->a&&s0<q->b&&y<q->y){ CtHole h=*q; q->b=q->a; if(h.a-s0>.05f)ctSpans(s0,h.a,y,fn); if(s1-h.b>.05f)ctSpans(h.b,s1,y,fn); *q=h; return; } if(s1-s0>.05f)fn(s0,s1); }
static void ctRustic(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,uint8_t mat,uint32_t col,int q){
  if(q<2){ for(float y=y0+.4f;y<y1-.1f;y+=.46f)ctQ(m,w,s0,s1,y,y+.035f,.035f,M_FLAT,shade(col,.5f),200,200); return; }
  int n=std::max(1,(int)lrintf((y1-y0)/.56f)); float h=(y1-y0)/n; for(int i=0;i<n;i++){ float y=y0+i*h; ctSpans(s0,s1,y,[&](float a,float b){ctLedge(m,w,a,b,y+.02f,y+h-.03f,0,.055f,mat,shade(col,.96f+.08f*((hash2((int)(a*9),i)&15)/15.f)),y>1.7f?6:5);}); } }
static void ctPatch(Mesh&m,const CtW&w,float s,float y,float R){ int n=9; for(int k=0;k<2;k++){ uint8_t mt=k?M_BRICK_RED:M_PLASTER_WORN; uint32_t c=k?rgb(214,190,176):rgb(214,206,194); float Q=k?R*.7f:R,o=k?.045f:.03f; uint32_t b=m.vert(w.P(s,y,o),w.n,mt,c,{4,std::max(0.f,y)},210); for(int i=0;i<=n;i++){ float t=2*PI*(i%n)/n,z=Q*(.7f+.5f*((hash2((int)(s*8)+k,i%n)&255)/255.f)),X=clampf(s+cosf(t)*z*1.3f,.02f,w.L-.02f),Y=std::max(.05f,y+sinf(t)*z); m.vert(w.P(X,Y,o),w.n,mt,c,{4+X-s,Y},210); } for(int i=0;i<n;i++)m.tri(b,b+1+i,b+2+i); } }
static void ctCrates(Mesh&m,const CtW&w,float s0,float s1,Rng&r){ static const uint32_t fr[7]={rgb(206,40,36),rgb(240,150,30),rgb(110,160,50),rgb(236,206,60),rgb(110,46,110),rgb(214,90,50),rgb(70,120,50)}; int n=std::min(5,(int)((s1-s0)/.58f)); if(n<1)return; float yaw=yawOf(w.n);
  for(int i=0;i<n;i++)for(int t=0;t<2;t++){ float s=s0+.3f+i*.58f,o=.42f+t*.42f,y=.12f+(t?.42f:.72f); ctBoxW(m,w,s,y,o,{.27f,.1f,.2f},M_WOOD,rgb(206,166,110)); if(!t)ctBoxW(m,w,s,.38f,o,{.25f,.26f,.18f},M_WOOD,rgb(150,116,76)); else ctBoxW(m,w,s,.27f,o,{.25f,.15f,.18f},M_WOOD,rgb(150,116,76)); uint32_t c=fr[r.i(7)]; for(int k=0;k<(ctDesk?10:3);k++){ float x=s+((k%5)-2)*.1f,z=o+(k/5-.5f)*.17f; m.cyl(w.P(x,y+.08f,z),.055f,.03f,.08f,5,M_CARPAINT,shade(c,r.r(.8f,1.1f))); } if(!t&&(i&1))ctBoxW(m,w,s,y+.28f,o-.1f,{.09f,.07f,.016f},M_FLAT,rgb(240,232,200)); }
  v3 q=w.P(s0+n*.29f,0,.62f); mapSolid({q.x,q.z},{n*.29f,.42f},yaw,0,.9f,M_WOOD); }
static void ctBoard(Mesh&m,const CtW&w,float s,float o,uint32_t seed){ float yaw=yawOf(w.r)+.25f; v3 c=w.P(s,.12f,o),f=yawFwd(yaw),r=yawRight(yaw); for(int e=-1;e<=1;e+=2){ v3 b=c+f*(.24f*e),t=c+v3{0,1.02f,0}+f*(.03f*e),R=r*.31f; v3 A=b-R,B=b+R,C=t+R,D=t-R; if(dot(cross(C-A,D-B),f)*e<0){std::swap(A,B);std::swap(C,D);} m.quad(A,B,C,D,M_WOOD,rgb(170,118,70),{0,0},{.6f,1}); v3 z=norm(cross(C-A,D-B))*.03f; auto L=[&](float u,float v){return lerp(lerp(A,B,u),lerp(D,C,u),v)+z;}; m.quad(L(.08f,.1f),L(.92f,.1f),L(.92f,.93f),L(.08f,.93f),M_FLAT,rgb(34,42,40),{0,0},{1,1}); z=z*2.f; for(int i=0;i<6;i++){ float y=.76f-i*.11f,l=.3f+.5f*((hash2((int)seed,i)&7)/7.f),h=i?.03f:.07f; m.quad(L(.16f,y),L(.16f+l,y),L(.16f+l,y+h),L(.16f,y+h),M_FLAT,i?rgb(214,214,206):rgb(240,200,110),{0,0},{1,1}); } } }
static void ctScallop(Mesh&m,const CtW&w,float s0,float s1,float y0,float y1,float o0,float o1,uint32_t a,uint32_t b,bool stripes){
  int n=std::max(2,(int)lrintf((s1-s0)/.34f)); auto P=[&](float s,float t){return w.P(s,lerp(y1,y0,t)-.05f*sinf(PI*t),lerp(o0,o1,t));};
  for(int i=0;i<n;i++){ float x=lerp(s0,s1,(float)i/n),z=lerp(s0,s1,(i+1.f)/n),c=(x+z)*.5f; uint32_t k=stripes&&(i&1)?b:a; int J=ctDesk?2:1; for(int j=0;j<J;j++){float t0=(float)j/J,t1=(j+1.f)/J;m.quad(P(x,t1),P(z,t1),P(z,t0),P(x,t0),M_FABRIC,k,{0,t0},{z-x,t1},250);} m.quad(P(z,1),P(x,1),P(x,0),P(z,0),M_FABRIC,shade(k,.55f),{0,0},{.3f,1.3f},150);
    v3 A=P(x,1),B=P(z,1),u{0,-.16f,0},v{0,-.25f,0}; uint32_t q=m.vert(A,w.n,M_FABRIC,k,{0,.25f},235);m.vert(A+u,w.n,M_FABRIC,k,{0,.1f},235);m.vert(w.P(c,y0,o1)+v,w.n,M_FABRIC,k,{.17f,0},235);m.vert(B+u,w.n,M_FABRIC,k,{.34f,.1f},235);m.vert(B,w.n,M_FABRIC,k,{.34f,.25f},235);m.tri(q,q+1,q+2);m.tri(q,q+2,q+3);m.tri(q,q+3,q+4); }
  if(ctDesk)for(int e=0;e<2;e++){float x=e?s1-.04f:s0+.04f;m.tube(w.P(x,y0,o1),w.P(x,y1-.75f,.04f),.02f,4,M_METAL,rgb(60,62,64));} }
static void ctShop2(Mesh&m,const CtW&w,float s0,float s1,float top,const char*name,Rng&r,int kind,int q){
  int ty=ctTypeOf(name); if(!name&&kind==0){ty=1+r.i(8);name=ctTypes[ty].gen;} if(kind==1&&!name){ty=5;name="CAFE";} const CtType&T=ctTypes[ty]; uint32_t c=ty?T.sign:ctShopCols[r.i(10)]; static const uint32_t frs[6]={rgb(44,42,40),rgb(96,62,40),rgb(40,66,56),rgb(196,190,178),rgb(112,38,36),rgb(40,52,76)}; uint32_t fr=frs[r.i(6)]; const float gt=std::min(2.95f,top-.95f),D=.3f,Dd=.78f; const uint8_t fm=M_STEEL_PAINT;
  float dw=1.02f,ds=r.f()<.5f?s0+.16f:s1-.16f-dw; bool left=ds<(s0+s1)*.5f; float g0=left?ds+dw+.12f:s0+.08f,g1=left?s1-.08f:ds-.12f;
  CtW g=w; g.a=w.a-w.n*D; CtW h=w; h.a=w.a-w.n*Dd;
  ctQ(m,g,g0,g1,.5f,gt,.03f,kind==1||ty==5||ty==6?M_WINDOW:M_SHOPGLASS,rgb(226,214,190),205,170,0,0);
  ctLedge(m,g,g0,g1,.0f,.46f,0,D-.02f,ty==2?M_TILES:fm,shade(fr,1.05f),1); if(q>1){int np=std::max(1,(int)lrintf((g1-g0)/.8f));for(int i=0;i<np;i++){float a=lerp(g0,g1,(float)i/np)+.07f,b=lerp(g0,g1,(i+1.f)/np)-.07f;ctLedge(m,w,a,b,.12f,.38f,-.02f,.02f,fm,shade(fr,1.3f),7);}} ctLedge(m,g,g0,g1,.46f,.53f,0,D+.05f,M_GRANITE,rgb(196,194,190),7);
  int k=std::max(1,(int)lrintf((g1-g0)/1.5f)); for(int i=0;i<=k;i++){ float x=clampf(lerp(g0,g1,(float)i/k),g0+.05f,g1-.05f); ctLedge(m,g,x-.05f,x+.05f,.53f,gt,0,.14f,fm,fr,4); } ctLedge(m,g,g0,g1,gt-.56f,gt-.48f,0,.13f,fm,fr,3); if(q>1&&(ty==4||ty==5||kind==1))for(int i=0;i<k*3;i++){float x=lerp(g0,g1,(i+.5f)/(k*3));ctQ(m,g,x-.018f,x+.018f,gt-.48f,gt,.06f,fm,fr);}
  ctQ(m,h,ds,ds+dw,.14f,gt,.0f,fm,fr,150,200); ctQ(m,h,ds+.1f,ds+dw-.1f,.42f,gt-.58f,.04f,M_SHOPGLASS,rgb(206,196,176),200,190,0,0); ctQ(m,h,ds+.06f,ds+dw-.06f,gt-.48f,gt-.06f,.04f,M_WINDOW,rgb(206,204,196)); ctLedge(m,h,ds+(left?dw-.2f:.14f),ds+(left?dw-.16f:.18f),.85f,1.5f,.04f,.13f,M_CHROME,rgb(220,206,170),4);
  auto side=[&](float x,float o1,bool rt){ v3 a=w.P(x,0,0),b=w.P(x,0,-o1); if(rt)std::swap(a,b); v3 u{0,gt,0},l{0,.5f,0}; m.quad(a,b,b+l,a+l,fm,fr,{0,0},{o1,.5f},170); m.quad(a+l,b+l,b+u,a+u,fm,fr,{0,0},{o1,gt-.5f},180); };
  side(ds,Dd,false);side(ds+dw,Dd,true); if(left)side(s1,D,true); else side(s0,D,false); if(left)ctQ(m,w,s0,ds,.0f,gt,.0f,fm,fr);else ctQ(m,w,ds+dw,s1,.0f,gt,.0f,fm,fr); ctLedge(m,w,left?ds+dw:g1,left?g0:ds,0,gt,-D,.03f,fm,fr,4);
  m.quad(w.P(ds,.14f,0),w.P(ds+dw,.14f,0),w.P(ds+dw,.14f,-Dd),w.P(ds,.14f,-Dd),M_TILES,rgb(196,190,178),{0,0},{dw,Dd},170); ctLedge(m,w,ds-.05f,ds+dw+.05f,0,.14f,-.02f,.34f,M_GRANITE,rgb(190,188,184),5); m.quad(w.P(s0,gt,-Dd),w.P(s1,gt,-Dd),w.P(s1,gt,.0f),w.P(s0,gt,.0f),fm,shade(fr,.8f),{0,0},{s1-s0,Dd},110);
  if(q>1){ static const CtPr fs[7]={{0,0},{.1f,.03f},{.12f,.09f},{.12f,.60f},{.2f,.64f},{.26f,.73f},{0,.80f}}; ctMould(m,w,s0-.05f,s1+.05f,gt,fs,7,1,1,fm,c); for(int e=0;e<2;e++){float x=e?s1-.07f:s0+.07f;ctLedge(m,w,x-.13f,x+.13f,0,gt,0,.07f,fm,shade(fr,1.12f),6);ctConsole(m,w,x,.1f,gt+.66f,.62f,.24f,fm,shade(fr,1.2f));} } else ctLedge(m,w,s0-.05f,s1+.05f,gt,gt+.66f,0,.14f,M_FLAT,c);
  bool lt=((c&255)+((c>>8)&255))>270,late=ty==5||ty==2||kind==1; if(name)ctText(m,w.P((s0+s1)*.5f,gt+.35f,.16f),w.n,.32f,lt?rgb(38,34,32):rgb(244,232,200),name,late?M_EMISSIVE:M_FLAT,(s1-s0)*.8f);
  int nl=q>1?3:2; for(int e=0;e<nl;e++){float lx=lerp(s0,s1,(e+.5f)/nl); m.tube(w.P(lx,gt+.82f,.0f),w.P(lx,gt+.95f,.4f),.018f,4,M_METAL,rgb(40,40,42)); ctBoxW(m,w,lx,gt+.91f,.45f,{.09f,.045f,.07f},M_METAL,rgb(40,40,42)); ctBoxW(m,w,lx,gt+.85f,.45f,{.07f,.02f,.05f},M_EMISSIVE,rgb(255,214,150));} ctLight(w,(s0+s1)*.5f,gt+.7f,.45f,T.l*1.5f,8.f,late?LK_ALWAYS:LK_SHOP);
  if(late)for(int i=0;i<13;i++){float x=lerp(s0+.1f,s1-.1f,i/12.f),y=gt-.1f-.14f*sinf(PI*((i%4)/4.f));ctQ(m,w,x-.03f,x+.03f,y,y+.06f,.0f,M_EMISSIVE,rgb(255,196,104));} float fs=left?s1-.05f:s0+.05f;
  auto flag=[&](uint32_t bg,const char*tx){ float y=gt+1.35f; ctBoxW(m,w,fs,y,.55f,{.06f,.3f,.32f},M_EMISSIVE,bg); ctLedge(m,w,fs-.02f,fs+.02f,y+.3f,y+.34f,0,.9f,M_METAL,rgb(40,40,42),7); for(int e=-1;e<=1;e+=2)ctText(m,w.P(fs+e*.09f,y,.55f),w.r*(float)e,tx[1]?.17f:.44f,rgb(255,240,220),tx,M_EMISSIVE,.54f); };
  if(ty==3){flag(rgb(214,20,28),"A");ctLight(w,fs,gt+1.f,.8f,{2.6f,.3f,.3f},5,LK_LAMP);} else if(ty==5||kind==1)flag(rgb(190,130,40),"BIER"); else if(ty==2){ctText(m,w.P((g0+g1)*.5f,1.95f,-D+.08f),w.n,.24f,rgb(255,70,40),"DÖNER",M_EMISSIVE,1.2f);}
  else if(ty==6){float y=1.9f;for(int i=0;i<6;i++)ctBoxW(m,w,fs,y+i*.1f,.2f,{.06f,.05f,.06f},M_EMISSIVE,i%3==0?rgb(210,40,40):i%3==1?rgb(240,240,236):rgb(40,70,170));}
  else if(ty==7){ for(int i=0;i<4;i++)ctFlowers(m,w,lerp(g0,g1,i/4.f)+.05f,lerp(g0,g1,(i+1)/4.f)-.05f,i&1?.3f:.55f,.2f,r); }
  static const uint32_t fc[7]={rgb(150,40,38),rgb(46,84,66),rgb(206,170,96),rgb(60,72,88),rgb(196,96,50),rgb(50,70,120),rgb(170,48,60)}; float aw=r.f(); uint32_t ac=ty&&r.f()<.4f?T.awn:fc[r.i(7)]; const uint32_t cream=rgb(240,230,208);
  if(kind==1||aw<.72f)ctScallop(m,w,s0+.05f,s1-.05f,gt-.38f,gt+.12f,.13f,1.4f,ac,cream,kind==1?r.f()<.7f:aw<.45f); else ctLedge(m,w,s0+.05f,s1-.05f,gt-.02f,gt+.12f,.05f,.28f,M_FABRIC,ac);
  if(kind==1){ ctBoard(m,w,left?s1-.3f:s0+.3f,1.7f,r.s); if(w.L>5)ctCafe(m,w,g0,g1,r); } else if(kind==0&&w.L>5&&(ty==1||ty==8||!ty)&&r.f()<.5f)ctCrates(m,w,g0,g1,r); else if(r.f()<.4f)ctBoard(m,w,ds+dw*.5f+(left?.9f:-.9f),.9f,r.s); if(r.f()<.5f)ctSign(m,h,ds+.3f,ds+.72f,1.2f,1.75f,.06f,40+r.i(8),rgb(215,212,205)); }
static void ctDoor2(Mesh&m,const CtW&w,float s,float hw,float dt,uint8_t gm,uint32_t gc,uint32_t trim,uint32_t leaf,int bi,int ei,int q,bool arch){
  const float D=.42f; CtW g=w; g.a=w.a-w.n*D; float a=s-hw,b=s+hw,sp=arch?dt-hw*.62f:dt; const uint8_t tm=gm;
  auto Y=[&](float x){float t=(x-s)/hw;return arch?sp+(dt-sp)*sqrtf(std::max(0.f,1-t*t)):dt;}; int N=q>1?10:6;
  if(arch)for(int i=0;i<N;i++){ float x0=s-hw*cosf(PI*i/N),x1=s-hw*cosf(PI*(i+1)/N),y0=Y(x0),y1=Y(x1); v3 A=w.P(x0,y0,0),B=w.P(x1,y1,0); uint32_t k=m.vert(A,w.n,tm,gc,{x0,y0},205);m.vert(B,w.n,tm,gc,{x1,y1},205);m.vert(w.P(x1,dt+.1f,0),w.n,tm,gc,{x1,dt+.1f},215);m.vert(w.P(x0,dt+.1f,0),w.n,tm,gc,{x0,dt+.1f},215);m.tri(k,k+1,k+2);m.tri(k,k+2,k+3); m.quad(w.P(x0,y0,-D),w.P(x1,y1,-D),B,A,tm,trim,{0,0},{.4f,D},110);
      float e=1.16f; v3 A1=w.P(s+(x0-s)*e,sp+(y0-sp)*e,.08f),B1=w.P(s+(x1-s)*e,sp+(y1-sp)*e,.08f),A0=w.P(x0,y0,.08f),B0=w.P(x1,y1,.08f); m.quad(A0,B0,B1,A1,tm,trim,{0,0},{.4f,.2f},240); m.quad(A1,B1,B1-w.n*.08f,A1-w.n*.08f,tm,trim,{0,0},{.4f,.1f}); }
  else m.quad(w.P(a,dt,-D),w.P(b,dt,-D),w.P(b,dt,0),w.P(a,dt,0),tm,trim,{0,0},{2*hw,D},100);
  m.quad(w.P(a,0,0),w.P(a,0,-D),w.P(a,sp,-D),w.P(a,sp,0),tm,trim,{0,0},{D,sp},160); m.quad(w.P(b,0,-D),w.P(b,0,0),w.P(b,sp,0),w.P(b,sp,-D),tm,trim,{0,0},{D,sp},160);
  ctPortal(m,g,s,hw,dt,leaf); if(arch&&q>1){ v2 u,v; reliefUV(RL_ARCH_FAN,u,v); m.quad(g.P(s-hw,2.53f,.075f),g.P(s+hw,2.53f,.075f),g.P(s+hw,dt,.075f),g.P(s-hw,dt,.075f),M_RELIEF,shade(leaf,1.25f),{u.x,u.y-.125f*.06f},{v.x,u.y-.125f*.49f},235); } if(q>1)for(int e=-1;e<=1;e+=2)ctRel(m,g,s+e*hw*.5f-.2f,s+e*hw*.5f+.2f,.24f,.64f,.1f,RL_ROSETTE,leaf);
  for(int e=-1;e<=1;e+=2){ float x=s+e*(hw+.16f); ctLedge(m,w,x-.13f,x+.13f,.12f,arch?sp:dt,0,.1f,tm,trim,4); ctLedge(m,w,x-.17f,x+.17f,0,.34f,0,.14f,M_GRANITE,rgb(170,166,160),7); ctMould(m,w,x-.16f,x+.16f,(arch?sp:dt)-.02f,ctBand,4,1.3f,.9f,tm,trim); if(!arch)ctConsole(m,w,x,.09f,dt+.42f,.4f,.24f,tm,trim); }
  if(arch){ if(q>1){ ctLedge(m,w,s-.3f,s+.3f,dt+.02f,dt+.62f,0,.2f,tm,trim,7); ctRel(m,w,s-.3f,s+.3f,dt+.02f,dt+.62f,.22f,RL_MASK,trim); } else ctConsole(m,w,s,.12f,dt+.26f,.42f,.2f,tm,trim); } else { ctQ(m,w,a-.2f,b+.2f,dt,dt+.42f,.04f,tm,trim,215,200); if(q>1)ctRel(m,w,s-hw*.8f,s+hw*.8f,dt+.02f,dt+.42f,.07f,RL_GARLAND,trim,2); ctMould(m,w,a-.36f,b+.36f,dt+.42f,ctHood,6,1.3f,1.1f,tm,trim); }
  ctLedge(m,w,a-.1f,b+.1f,0,10/64.f,-D,.38f,M_GRANITE,rgb(186,184,180),5); float lx=s+hw+.42f; ctLedge(m,w,lx-.02f,lx+.02f,2.72f,2.76f,0,.22f,M_METAL,rgb(40,42,44)); ctBoxW(m,w,lx,2.6f,.22f,{.08f,.12f,.08f},M_EMISSIVE,rgb(255,214,150)); ctBoxW(m,w,lx,2.74f,.22f,{.11f,.025f,.11f},M_METAL,rgb(40,42,44)); ctLight(w,s,2.7f,.5f,{2.2f,1.5f,.8f},5.5f,LK_LAMP);
  float px=s-hw-.62f; if(px>.3f){ ctLedge(m,w,px,px+.2f,1.15f,1.62f,0,.07f,M_CHROME,rgb(206,190,150)); for(int i=0;i<5;i++)ctQ(m,w,px+.03f,px+.17f,1.2f+i*.08f,1.24f+i*.08f,.09f,M_FLAT,rgb(40,40,42)); } char nr[8]; snprintf(nr,8,"%d",1+(int)(hash2(bi,ei)%190)); float nx=lx-.15f; ctLedge(m,w,nx,nx+.32f,1.95f,2.24f,0,.06f,M_CARPAINT,rgb(28,48,110)); ctText(m,w.P(nx+.16f,2.095f,.085f),w.n,.18f,rgb(240,240,236),nr,M_FLAT,.26f); }
static void ctStreetFront(Mesh&m,const CtW&w,int bi,int ei,float y0,float H,uint32_t col,Rng&r,int style,float e0,float e1,int q){
  const bool kb=gMapId==1; Rng h{hash2(bi,313)}; h.f(); const float L=w.L; const uint32_t fh0=hash2(bi,211); const int fam=style==0?(fh0%6==4&&(fh0>>9&1)?1:(int)(fh0%6)):style==1?6:7; CtFace F; F.style=style; F.q=q; F.mat=fam==1?(h.f()<.55f?M_BRICK_RED:M_BRICK_YELLOW):style==1?M_SANDSTONE:h.f()<(kb?.4f:.18f)?M_PLASTER_WORN:h.f()<.1f?M_STUCCO_DIRTY:M_PLASTER; if(style==1)col=rgb(222,214,200); if(fam==1)col=h.f()<.5f?rgb(255,240,224):rgb(232,206,190); F.col=col;
  static const uint32_t cream[4]={rgb(246,240,224),rgb(236,226,204),rgb(248,246,238),rgb(240,234,220)},wood[6]={rgb(240,238,230),rgb(240,238,230),rgb(236,232,222),rgb(230,226,214),rgb(240,238,230),rgb(112,76,52)}; F.trim=fam==1||h.f()<.82f?cream[h.i(4)]:style==1?rgb(234,228,214):shade(col,1.16f); F.sash=wood[h.i(6)]; F.bs=style==2?3:style==1?0:fam==3?4:h.i(3)==0?1:0;
  float yg=y0<1?(style==1?4.8f:style==2?3.6f:4.2f):y0; if(H-yg<2.9f)yg=std::min(yg,H-.9f); float fhw=style==1?4.4f:style==2?2.95f:3.45f,top=style==2?.35f:1.05f; int nf=std::max(0,(int)lrintf((H-yg-top)/fhw)); float fh=nf?(H-yg-top)/nf:0; if(fh<2.6f&&nf>1){nf--;fh=(H-yg-top)/nf;}
  int nb=std::max(1,(int)lrintf(L/(style==1?3.6f:style==2?3.1f:2.7f))); const float bw=L/nb,ww=std::min(style==1?1.85f:style==2?1.75f:1.3f,bw*.52f); const bool plants=h.f()<.6f; const int bk=style==2?2:h.f()<.22f?1:h.f()<.72f?0:2;
  uint64_t bal=0,erk=0; auto pair=[&](uint64_t&k,int b){ if(b>=0&&b<nb&&b<60)k|=1ull<<b; int c=nb-1-b; if(c>=0&&c<60)k|=1ull<<c; };
  if(style!=1&&nb>=3){ int lay=(int)(hash2(bi,ei+917)%7); if(fam==4&&lay<2)lay=4; if(style==2)lay=3+lay%3; if(lay==0&&nb>=5)pair(erk,nb/2); else if(lay==1&&nb>=6){pair(erk,1);pair(bal,nb/2);} else if(lay==2&&nb>=5){pair(erk,1);pair(bal,2);} else if(lay==3)pair(bal,1); else if(lay==4)pair(bal,(nb-1)/2); else if(lay==5){pair(bal,0);if(nb>7)pair(bal,nb/2);} if(nb>10)for(int b=4;b<nb-4;b+=5)pair(bal,b); }
  if(nf<3)erk=0; auto E=[&](int b){return b>=0&&b<60&&(erk>>b&1);}; auto Bn=[&](int b){return b>=0&&b<60&&(bal>>b&1)&&!E(b);}; const int ef=std::max(1,nf-1),panel=fam==0?1:fam==2?2:fam==3?3:fam==5?4:0; const int crw[8][4]={{3,2,1,0},{5,3,1,0},{2,3,1,1},{4,0,0,0},{0,0,0,0},{2,1,1,0},{3,1,1,0},{-1,-1,-1,-1}}; const float si0=style==1?1.f:style==2?.9f:.76f,hh=std::min(style==1?2.8f:style==2?1.5f:2.15f,fh-si0-(fam==4||style==2?.4f:.56f));
  float prev=yg; for(int f=0;f<nf;f++){ const float y=yg+f*fh,si=y+si0,he=si+hh; const int cw=crw[fam][f==0?0:f==nf-1?3:f==1?1:2];
    ctQ(m,w,0,L,f?prev-.02f:prev,si+.02f,0,F.mat,F.col,f?240:225,250); prev=he; for(int b=0;b<=nb;b++)ctQ(m,w,b?(b-.5f)*bw+ww*.5f:0,b<nb?(b+.5f)*bw-ww*.5f:L,si,he,0,F.mat,F.col);
    for(int b=0;b<nb;b++){ const float s=(b+.5f)*bw; if(E(b)&&f<ef){ if(f==0)ctErker(m,w,s,bw*.5f-.04f,y,fh,ef,si0,hh,F,hash2(bi,71)&1,(int)(hash2(bi,72)%3),plants,r); continue; }
      const bool bl=Bn(b)&&(f<nf-1||style==2); CtFace G=F; if(F.q>1&&!(ctDesk&&f<4))G.q=1; int cr=cw; if((fam==2||fam==0)&&f==1&&(b&1))cr=fam==2?4:1; ctWin2(m,w,s,ww,si,he,G,cr,bl||f>1&&fam!=0?0:panel,r);
      if(bl)ctBalcony2(m,w,s,y+.12f,std::min(bw*.52f,1.55f),F,bk,plants&&r.f()<.8f,r); else if(kb&&r.f()<.05f)ctDish(m,w,s+ww*.9f,si+.3f); else if(q>1&&plants&&fam!=4&&r.f()<.12f)ctFlowers(m,w,s-ww*.45f,s+ww*.45f,si,-.02f,r); } }
  ctQ(m,w,0,L,nf?prev-.02f:prev,H,0,F.mat,F.col,250,150);
  if(style==2){ static const CtPr ev[4]={{0,-.3f},{.42f,-.24f},{.46f,-.02f},{0,.06f}}; ctMould(m,w,0,L,H,ev,4,1,1,M_PLASTER,F.trim,true,e0,e1); } else ctCornice2(m,w,H,e0,e1,style==1?1.3f:fam==4?.62f:fam==3?.8f:1.05f,F,fam==4?0:1+(int)(hash2(bi,77)&3));
  const uint8_t tm=F.mat==M_BRICK_RED||F.mat==M_BRICK_YELLOW?(uint8_t)M_PLASTER:F.mat;
  if(nf>1&&style!=2)for(int f=1;f<nf;f++)if(f==1||fam!=4){ float s0=0; for(int b=0;b<=nb;b++){ bool cut=b==nb||(E(b)&&f<ef); if(!cut)continue; float s1=b==nb?L:b*bw; if(s1-s0>.1f)ctMould(m,w,s0,s1,yg+f*fh+.02f,ctBand,4,f==1?1.2f:.8f,f==1?1.2f:.9f,tm,F.trim,true,s0<=0?e0:0,b==nb?e1:0); s0=(b+1)*bw; } }
  if(fam==2&&q>1&&nf>1)for(int b=1;b<nb;b++){ if(E(b)||E(b-1))continue; float s=b*bw,yb=yg+fh+.25f,yt=H-1.12f; if(yt-yb<4)break; ctLedge(m,w,s-.2f,s+.2f,yb,yt-.45f,0,.1f,tm,F.trim,4); ctMould(m,w,s-.24f,s+.24f,yb,ctBand,4,1.6f,1.4f,tm,F.trim); ctLedge(m,w,s-.19f,s+.19f,yt-.45f,yt,0,.12f,tm,F.trim,4); ctRel(m,w,s-.3f,s+.3f,yt-.5f,yt+.04f,.15f,RL_COR_CAPITAL,F.trim); }
  if(q>1&&(fam==0||fam==1||fam==5||fam==6)&&L>6)for(int e=0;e<2;e++){ int k=0; for(float y=yg+.25f;y<H-1.3f;y+=.42f,k++){ float z=k&1?.62f:.42f; ctLedge(m,w,e?L-z:0,e?L:z,y,y+.37f,0,.06f,tm,F.trim,6); } }
  if(fam==3&&q>1&&nf>2)for(int b=0;b<nb;b++)if(!E(b)&&!Bn(b))ctRel(m,w,(b+.5f)*bw-.42f,(b+.5f)*bw+.42f,yg+(nf-1)*fh+si0+hh+.2f,yg+(nf-1)*fh+si0+hh+.72f,.06f,b&1?RL_MASK:RL_SUN,F.trim);
  if(L>5&&y0<1)ctPipe(m,w,e0>0?.32f:.2f,H,style==2?.5f:1.f); if(y0>=1)return;
  const uint8_t gm=style==1?M_SANDSTONE:F.mat==M_PLASTER_WORN||h.f()<.35f?M_PLASTER_WORN:M_PLASTER; const uint32_t gc=style==1?col:fam==1?shade(F.trim,h.r(.72f,.9f)):shade(col,h.r(.72f,.95f)),gt3=fam==1?F.trim:shade(gc,1.12f); const bool rus=style!=2&&fam!=4&&h.f()<.85f;
  static std::vector<uint8_t> used; used.assign(nb,0); struct Sh{int a,b,kind;const char*n;}; static std::vector<Sh> sh; sh.clear();
  for(auto&s:ctShops)if(s.bld==bi&&s.edge==ei){ float hw=s.kind==2?3.f:std::max(1.9f,bw*.9f),c=clampf(s.s,std::min(hw,L*.5f),std::max(L-hw,L*.5f)); if(s.kind!=2){ int b0=std::min(nb-1,std::max(0,(int)(c/bw-.5f))),b1=std::min(nb-1,b0+1); bool fr=true; for(int b=b0;b<=b1;b++)if(used[b])fr=false; if(!fr)continue; for(int b=b0;b<=b1;b++)used[b]=3; sh.push_back({b0,b1+1,s.kind,s.name>=0?gMap.str+s.name:nullptr}); } else for(int b=0;b<nb;b++)if((b+1)*bw>c-hw&&b*bw<c+hw)used[b]=1; }
  int door=nb>1?nb/2:0; for(int k=0;k<nb;k++){int b=(door+k)%nb;if(!used[b]){door=b;break;}} const float phw=std::min(1.45f,bw*.75f),ps=(door+.5f)*bw; const bool pas=style==0&&nb>=4&&door>0&&door<nb-1&&!used[door]&&!used[door-1]&&!used[door+1]&&h.f()<.38f; if(pas){ctHole2={ps-phw,ps+phw,3.2f};used[door-1]=used[door+1]=2;ctPassage(m,w,ps,phw,3.2f,gc,r);}
  auto isDoor=[&](int b){return !used[b]&&!pas&&(b==door||(nb>11&&b%9==2));};
  if(style!=1)for(int b=0;b+1<nb;b++)if(!used[b]&&!used[b+1]&&!isDoor(b)&&!isDoor(b+1)&&!(pas&&(b==door||b+1==door))&&r.f()<(kb?.5f:.32f)){used[b]=used[b+1]=3;sh.push_back({b,b+2,r.f()<.24f?1:0,nullptr});}
  const float gt=std::min(yg-.75f,3.05f),sg=std::min(2.95f,yg-.95f); auto wall=[&](float a,float b,float c,float d){ if(b-a<.03f||d-c<.03f)return; if(c<1.6f&&d>1.6f){ctQ(m,w,a,b,c,1.6f,0,gm,gc,130,220);ctQ(m,w,a,b,1.6f,d,0,gm,gc,220,205);} else ctQ(m,w,a,b,c,d,0,gm,gc,c<1?130:215,215); if(rus&&d-c>.4f)ctRustic(m,w,a,b,std::max(c,.5f),std::min(d,yg-.28f),gm,gc,q); };
  auto plinth=[&](float a,float b){ ctSpans(a,b,0,[&](float x,float z){ctLedge(m,w,x,z,0,.5f,0,.1f,M_GRANITE,rgb(150,146,140),1);}); };
  for(int b=0;b<nb;b++){ const float x0=b*bw,x1=x0+bw,s=x0+bw*.5f; if(used[b]==3)continue; if(used[b]==1||(pas&&b==door)){wall(x0,x1,0,yg);plinth(x0,x1);continue;}
    if(isDoor(b)){ const bool arch=style!=2&&(hash2(bi,b+7)%5)<3; const float hw=std::min(bw*.40f,style==2?.75f:1.08f),dt=std::min(yg-.95f,style==2?2.6f:3.22f); wall(x0,s-hw,0,yg);wall(s+hw,x1,0,yg);ctQ(m,w,s-hw,s+hw,dt+(arch?.1f:0),yg,0,gm,gc,215,205); plinth(x0,s-hw-.3f);plinth(s+hw+.3f,x1); static const uint32_t dT[6]={rgb(150,104,72),rgb(82,112,92),rgb(140,58,46),rgb(74,88,118),rgb(176,130,88),rgb(110,84,66)}; ctDoor2(m,w,s,hw,dt,tm,gc,gt3,dT[hash2(bi,b+401)%6],bi,ei,q,arch); if(kb||r.f()<.25f)ctGraffiti(m,w,x0+.3f,r,.075f); continue; }
    const float a=s-ww*.5f,c=s+ww*.5f; wall(x0,a,0,yg);wall(c,x1,0,yg);ctQ(m,w,a,c,0,1.1f,0,gm,gc,130,200);ctQ(m,w,a,c,gt,yg,0,gm,gc,215,205); plinth(x0,x1); CtFace G=F; G.mat=gm;G.trim=gt3; ctWin2(m,w,s,ww,1.1f,gt,G,style==2?-1:0,0,r); if(q>1&&style!=2&&(hash2(bi,b)&3)==0){ ctLedge(m,w,s-.42f,s+.42f,.52f,.86f,0,.13f,M_GRANITE,rgb(170,166,160),7); ctQ(m,w,s-.32f,s+.32f,.57f,.81f,.145f,M_WINDOW,rgb(120,118,112),160,160); for(int i=0;i<5;i++)ctQ(m,w,s-.28f+i*.13f,s-.25f+i*.13f,.57f,.81f,.165f,M_STEEL_PAINT,rgb(40,42,44)); }
    if(r.f()<(style==1?.04f:kb?.8f:.3f))ctGraffiti(m,w,x0+r.r(-.1f,.4f),r,.075f); if(style!=1&&r.f()<(kb?.5f:.2f))ctPatch(m,w,x0+r.r(0,.4f),r.r(.5f,1.5f),r.r(.25f,.55f)); }
  for(auto&s:sh){ const float x0=s.a*bw,x1=s.b*bw,a=x0+.2f,b=x1-.2f; wall(x0,a,0,yg);wall(b,x1,0,yg);ctQ(m,w,a,b,sg,yg,0,gm,gc,190,205); plinth(x0,a);plinth(b,x1); ctShop2(m,w,a,b,yg,s.n,r,s.kind,q); if(kb&&r.f()<.6f)ctGraffiti(m,w,x0,r,.09f); }
  if(nf&&style!=2)ctMould(m,w,0,L,yg-.16f,ctHood,6,1.1f,1.1f,tm,F.trim,true,e0,e1); ctHole2={0,0,0}; }
static void ctPlatt(Mesh&m,const CtW&w,float y0,float H,uint32_t col,Rng&r,bool det){
  static const uint32_t ac[6]={rgb(176,120,84),rgb(110,134,148),rgb(190,168,112),rgb(134,148,120),rgb(156,96,86),rgb(170,168,162)}; uint32_t acc=ac[(col>>3)%6]; ctPlain(m,w,y0,H,M_PANEL,col); if(w.L<4)return;
  int nf=std::max(1,(int)lrintf((H-y0)/2.8f)),nb=std::max(1,(int)lrintf(w.L/3.f)); float fh=(H-y0)/nf,bw=w.L/nb; int ph=(int)((col>>9)%4); uint32_t ln=rgb(96,94,90),sash=rgb(220,218,212);
  for(int f=1;f<nf;f++)ctQ(m,w,0,w.L,y0+f*fh-.02f,y0+f*fh+.02f,.035f,M_FLAT,ln); for(int b=0;b<=nb;b++)ctQ(m,w,std::max(0.f,b*bw-.02f),std::min(w.L,b*bw+.02f),y0,H,.035f,M_FLAT,ln);
  for(int b=0;b<nb;b++){ bool lg=nb>3&&(b+ph)%4<(nb>12?2:1); float s=(b+.5f)*bw;
    if(lg&&det&&nf>1){ ctQ(m,w,s-bw*.48f,s+bw*.48f,y0+fh,H-.2f,.05f,M_CONCRETE,rgb(104,101,97),120,140); for(int e=-1;e<=1;e+=2)ctLedge(m,w,s+e*bw*.47f-.07f,s+e*bw*.47f+.07f,y0+fh,H-.1f,0,1.1f,M_PANEL,col,4);
      for(int f=1;f<nf;f++){ float y=y0+f*fh; ctGlass(m,w,s-bw*.38f,s+bw*.38f,y+.1f,y+fh-.35f,.085f,M_WINDOW,ctPane(r)); ctLedge(m,w,s-bw*.47f,s+bw*.47f,y-.08f,y+.08f,0,1.1f,M_CONCRETE,rgb(180,178,172),3); ctLedge(m,w,s-bw*.44f,s+bw*.44f,y+.08f,y+.98f,1.f,1.08f,M_FLAT,acc,1); if(r.f()<.12f)ctDish(m,w,s,y+1.1f); }
      if(y0<1){ctSign(m,w,s-.9f,s+.9f,.02f,2.4f,.06f,53,rgb(170,168,164));ctLedge(m,w,s-1.4f,s+1.4f,2.5f,2.66f,0,1.3f,M_CONCRETE,rgb(190,188,182));} continue; }
    for(int f=0;f<nf;f++){ float y=y0+f*fh+.9f,t=std::min(y+1.4f,y0+(f+1)*fh-.25f),a=s-bw*.3f,c=s+bw*.3f; if(det){ctSash(m,w,a,c,y,t,.035f,sash,r,1);ctLedge(m,w,a-.04f,c+.04f,y-.05f,y,0,.1f,M_METAL,rgb(160,160,158),1);} else ctGlass(m,w,a,c,y,t,.05f,M_WINDOW,ctPane(r)); } if(y0<1&&r.f()<(gMapId?.7f:.2f))ctGraffiti(m,w,s+bw*.5f,r,.08f); } }
static bool ctPhoto(int bi){ return hash2(bi,99)%10<6; }
static void ctLobby(Mesh&m,const CtW&w,float top,Rng&r,bool det){
  ctQ(m,w,0,w.L,0,.35f,.05f,M_GRANITE,rgb(120,118,115),130,200); int k=std::max(1,(int)lrintf(w.L/(det?2.4f:12.f))),door=k/2; float bw=(w.L-.6f)/k;
  for(int i=0;i<k;i++){
    float a=.3f+i*bw+.05f,b=a+bw-.1f; ctGlass(m,w,a,b,det&&i==door?.05f:.35f,top-.75f,.05f,det&&(i==door||r.f()<.35f)?M_SHOPGLASS:M_WINDOW,rgb(196,200,202));
    if(!det)continue;
    ctLedge(m,w,a-.09f,a-.01f,.35f,top-.7f,0,.16f,M_METAL,rgb(96,100,104),4); ctQ(m,w,a,b,2.4f,2.46f,.08f,M_METAL,rgb(96,100,104));
    if(i==door&&!ctInHole(a,b,1)){ ctLedge(m,w,a-.5f,b+.5f,2.75f,2.93f,0,1.7f,M_METAL,rgb(150,154,158)); ctLight(w,(a+b)*.5f,2.6f,1.f,{2.4f,2.2f,1.8f},6,LK_LAMP); ctQ(m,w,(a+b)*.5f-.02f,(a+b)*.5f+.02f,.05f,2.4f,.08f,M_METAL,rgb(60,62,64)); } }
  if(det)ctLedge(m,w,0,w.L,top-.5f,top-.15f,0,.24f,M_METAL,rgb(118,122,126),3); }
static void ctCurtainWall(Mesh&m,const CtW&w,float base,float H,int nf,float fh,int bi,bool det){
  static const uint32_t panel[5]={rgb(150,164,170),rgb(186,182,172),rgb(96,108,116),rgb(168,150,130),rgb(130,146,140)};
  uint32_t spandrel=panel[hash2(bi,83)%5],metal=hash2(bi,89)&1?rgb(178,182,186):rgb(92,96,102); const float m0=.3f,m1=w.L-.3f;
  for(int f=0;f<nf;f++){
    float y=base+f*fh; ctGlass(m,w,m0,m1,y+.75f,y+fh-.3f,.05f,M_WINDOW,rgb(190,202,208));
    if(det){ ctQ(m,w,m0,m1,y-.3f,y+.75f,.06f,M_METAL,shade(spandrel,1.25f)); ctLedge(m,w,m0,m1,y+.69f,y+.75f,.05f,.14f,M_METAL,metal,1); ctQ(m,w,m0,m1,y+fh-.86f,y+fh-.81f,.09f,M_METAL,metal); } }
  if(!det)return;
  int nb=std::max(1,(int)lrintf((m1-m0)/1.5f)); for(int b=0;b<=nb;b++){ float s=lerp(m0,m1,(float)b/nb); bool major=b%4==0; ctLedge(m,w,s-(major?.06f:.03f),s+(major?.06f:.03f),base,H,0,major?.3f:.16f,M_METAL,metal,4); } }
static void ctSlab(Mesh&m,const CtW&w,float base,int nf,float fh,int bi,Rng&r,bool det){
  static const uint32_t accent[7]={rgb(196,84,60),rgb(70,112,150),rgb(222,186,92),rgb(216,214,206),rgb(120,150,132),rgb(150,160,166),rgb(222,216,204)};
  uint32_t acc=accent[hash2(bi,97)%7],frame=hash2(bi,101)&1?rgb(226,224,218):rgb(74,76,78); const float m0=.3f,m1=w.L-.3f; int nb=std::max(1,(int)lrintf(w.L/3.1f)); float bw=(m1-m0)/nb; int phase=hash2(bi,103)&1;
  for(int f=0;f<nf;f++)for(int b=0;b<nb;b++){
    bool loggia=nb>2&&((b+phase)%2==0)&&base+f*fh>2; float s=m0+(b+.5f)*bw,y=base+f*fh,k=loggia?.44f:.34f,a=s-bw*k,c=s+bw*k,lo=y+(loggia?.1f:.85f),hi=y+fh-.4f;
    if(!det){ctGlass(m,w,a,c,lo,hi,.05f,M_WINDOW,ctPane(r));continue;}
    ctSash(m,w,a,c,lo,hi,.035f,frame,r,1); if(!loggia){ctLedge(m,w,a-.05f,c+.05f,lo-.06f,lo,0,.12f,M_METAL,rgb(170,172,174),1);continue;}
    float e0=s-bw*.49f,e1=s+bw*.49f; ctLedge(m,w,e0,e1,y-.1f,y+.08f,0,1.35f,M_CONCRETE,rgb(222,220,214)); ctLedge(m,w,e0+.03f,e1-.03f,y+.14f,y+.98f,1.27f,1.32f,M_FLAT,acc,1); ctQ(m,w,e0,e1,y+1.02f,y+1.07f,1.34f,M_CHROME,rgb(200,202,204));
    for(float x:{e0,e1}){ v3 A=w.P(x,y+.08f,0),D=w.P(x,y+.08f,1.3f),u{0,.92f,0}; uint32_t side=shade(acc,.92f); m.quad(A,D,D+u,A+u,M_FLAT,side,{0,0},{1.3f,.9f},215); m.quad(D,A,A+u,D+u,M_FLAT,side,{0,0},{1.3f,.9f},190); }
    if(r.f()<.4f&&gWorld.leaf>.5f){ v2 u,v; leafUV(3,u,v); m.quad(w.P(s-.6f,y+.75f,1.4f),w.P(s+.6f,y+.75f,1.4f),w.P(s+.6f,y+1.4f,1.25f),w.P(s-.6f,y+1.4f,1.25f),M_LEAF,rgb(200,206,170),u,v,235); } } }
static void ctGridWall(Mesh&m,const CtW&w,float base,float H,int nf,float fh,int bi,Rng&r,int q,uint8_t mat,uint32_t col,int kind){
  static const uint32_t bl[4]={rgb(226,222,210),rgb(206,150,90),rgb(190,196,200),rgb(120,132,140)}; const uint32_t fr=hash2(bi,101)&1?rgb(54,56,60):rgb(150,132,104),blind=bl[hash2(bi,131)&3]; const float D=kind==2?.30f:.42f; const int nb=std::max(1,(int)lrintf(w.L/(kind==1?2.9f:kind==2?1.45f:2.5f))); const float bw=w.L/nb,pw=kind==1?bw*.2f:kind==2?.07f:.24f,lo=kind==1?.85f:kind==2?.35f:.24f,hi=kind==1?.5f:.3f;
  for(int f=0;f<nf;f++){ const float y=base+f*fh,y0=y+lo,y1=y+fh-hi; ctLedge(m,w,0,w.L,y-(f?hi:0),kind==0&&q?y0-.05f:y0,0,D-.06f,mat,kind==1?col:shade(col,.93f),3); if(kind==0&&q)ctLedge(m,w,0,w.L,y0-.09f,y0,0,D+.06f,mat,shade(col,1.05f),3);
    for(int b=0;b<nb;b++){ const float a=b*bw+pw,c=(b+1)*bw-pw,s=(a+c)*.5f; ctQ(m,w,a,c,y0,y1,.05f,M_WINDOW,ctPane(r),190,150,0,0); if(!q)continue; if(kind!=2)ctLedge(m,w,s-.035f,s+.035f,y0,y1,.05f,.15f,M_METAL,fr,4); ctQ(m,w,a,c,y1-.1f,y1,.1f,M_METAL,fr,150,130); ctQ(m,w,a,c,y0,y0+.08f,.1f,M_METAL,fr); float z=r.f(); if(z<.42f)ctQ(m,w,a+.03f,c-.03f,y1-(y1-y0)*(.2f+1.3f*z),y1-.05f,.19f,M_FABRIC,shade(blind,r.r(.9f,1.05f)),235,170); if(kind==1&&q>1){ ctLedge(m,w,a-.02f,c+.02f,y0+.02f,y0+.06f,D-.06f,D+.04f,M_METAL,rgb(150,152,154),7); if(hash2(bi,b)%3==0)for(int i=0;i<=9;i++){float x=lerp(a,c-.03f,i/9.f);ctQ(m,w,x,x+.03f,y0+.06f,y0+.92f,D+.02f,M_STEEL_PAINT,fr);} if(hash2(bi,b)%3==0)ctLedge(m,w,a,c,y0+.92f,y0+.97f,D-.02f,D+.04f,M_STEEL_PAINT,fr,3);} } }
  ctLedge(m,w,0,w.L,base+nf*fh-hi,H,0,D-.06f,mat,col,3); for(int b=0;b<=nb;b++)ctLedge(m,w,std::max(0.f,b*bw-pw),std::min(w.L,b*bw+pw),base,H,0,D,kind==2?(uint8_t)M_METAL:mat,kind==2?fr:col,q?4:0); }
struct CtSkin{uint8_t mat;uint32_t col;int kind;};
static CtSkin ctSkinOf(int bi,bool office){ static const CtSkin s[8]={{M_CONCRETE,rgb(236,222,196),0},{M_BRICK_RED,rgb(255,240,228),1},{M_CONCRETE,rgb(206,204,198),0},{M_GRANITE,rgb(206,196,184),0},{M_BRICK_YELLOW,rgb(255,246,226),1},{M_METAL,rgb(120,126,132),2},{M_BRICK_RED,rgb(206,176,164),1},{M_STONE,rgb(226,212,190),0}}; return s[(hash2(bi,99)>>3)%(office?8:7)]; }
static void ctOffice(Mesh&m,const CtW&w,float y0,float H,uint32_t col,Rng&r,bool office,int q,bool skinned,int bi){
  float g=y0<1&&H>6?3.9f:0,base=y0+g; const CtSkin S=ctSkinOf(bi,office); if(skinned)ctPlain(m,w,y0,H,S.mat,S.col); else ctPlain(m,w,y0,H,office?M_CONCRETE:M_PLASTER,col);
  if(w.L<2.5f)return; if(g>0)ctLobby(m,w,g,r,q>0);
  if(g>0&&skinned&&q&&S.kind!=2){ int nb=std::max(1,(int)lrintf(w.L/(S.kind==1?2.9f:2.5f))); float bw=w.L/nb,pw=S.kind==1?bw*.2f:.24f; for(int b=0;b<=nb;b+=2){ float a=std::max(0.f,b*bw-pw),c=std::min(w.L,b*bw+pw); if(ctInHole(a,c,1))continue; ctLedge(m,w,a,c,.5f,g,0,.26f,S.mat,S.col,4); ctLedge(m,w,std::max(0.f,a-.04f),std::min(w.L,c+.04f),0,.5f,0,.30f,M_GRANITE,rgb(120,116,110),5); } }
  int nf=std::max(1,(int)lrintf((H-base)/3.35f)); float fh=(H-base-.3f)/nf;
  if(skinned)ctGridWall(m,w,base,H,nf,fh,bi,r,q,S.mat,S.col,S.kind); else if(office)ctCurtainWall(m,w,base,H-.2f,nf,fh,bi,q>0); else ctSlab(m,w,base,nf,fh,bi,r,q>0);
  if(q&&y0<1&&r.f()<(gMapId==MAP_KREUZBERG?.6f:.12f))ctGraffiti(m,w,r.f()*w.L,r,.1f); }

static bool ctExposed(const CtW&w,int self,float minH){ int hit=0; for(float t:{.2f,.5f,.8f}){ v3 q=w.P(w.L*t,0,.6f); if(ctInside({q.x,q.z},self,minH)>=0)hit++; } return hit<2; }
static float ctCoverH(float H){ return std::min(H*.55f,H-3); }
static bool ctBuried(const CtW&w,int self,float H){
  for(float t:{.03f,.35f,.65f,.97f}){ v3 q=w.P(w.L*t,0,.35f); int k=ctInside({q.x,q.z},self,H-.05f); if(k<0||ctSkip(k))return false; }
  return true; }
struct CtCover{ uint8_t mat; uint32_t col; };
static CtCover ctShedSkin(int bi){
  static const CtCover skin[8]={{M_PLANKS,rgb(255,240,220)},{M_FLAT,rgb(112,132,98)},{M_PLASTER,rgb(238,226,196)},{M_FLAT,rgb(146,66,48)},{M_BRICK_RED,rgb(255,255,255)},{M_PLASTER,rgb(214,210,200)},{M_FLAT,rgb(214,204,180)},{M_PLASTER_WORN,rgb(224,216,204)}};
  return skin[hash2(bi,73)&7]; }
static void ctHutWall(Mesh&m,const CtW&w,float y0,float H,CtCover skin,bool front){
  ctPlain(m,w,y0,H,skin.mat,skin.col); if(w.L<2.2f||H-y0<1.9f||y0>1)return;
  uint32_t trim=rgb(232,228,218); float door=std::min(2.f,H-.2f); int n=std::clamp((int)(w.L/3.2f),1,8);
  for(int i=0;i<n;i++){
    float s=(i+.5f)*w.L/n;
    if(front&&i==n/2){ ctQ(m,w,s-.5f,s+.5f,.02f,door+.07f,.03f,M_FLAT,trim,170,220); ctQ(m,w,s-.43f,s+.43f,.02f,door,.05f,M_FLAT,rgb(78,104,84),170,225); ctLedge(m,w,s+.3f,s+.33f,.95f,1.1f,.05f,.1f,M_CHROME,ctWhite,5); continue; }
    float hi=std::min(1.95f,H-.25f); ctQ(m,w,s-.52f,s+.52f,1.f,hi,.03f,M_FLAT,trim); ctGlass(m,w,s-.45f,s-.02f,1.07f,hi-.07f,.055f,M_WINDOW,ctWhite); ctGlass(m,w,s+.02f,s+.45f,1.07f,hi-.07f,.055f,M_WINDOW,ctWhite); ctLedge(m,w,s-.58f,s+.58f,.95f,1.f,0,.1f,M_FLAT,trim,1); } }
static CtCover ctCover(int bi){
  static const CtCover flat[6]={{M_ROOF_BITUMEN,rgb(255,255,255)},{M_CONCRETE,rgb(120,120,118)},{M_CONCRETE,rgb(158,156,150)},{M_GRAVEL,rgb(176,192,206)},{M_CONCRETE,rgb(98,102,104)},{M_ROOF_BITUMEN,rgb(255,246,230)}};
  return flat[hash2(bi,61)%6]; }
static uint32_t ctTile(int bi){ static const uint32_t c[6]={rgb(255,236,226),rgb(214,204,200),rgb(236,206,190),rgb(150,166,186),rgb(196,180,172),rgb(255,222,196)}; return c[hash2(bi,67)%6]; }
static bool ctIsHouse(const Bld&B,const v2*p,int n){
  if(n!=4||B.minh>1||B.h>13||B.use==BU_CHURCH||B.use==BU_CIVIC||B.use==BU_LANDMARK||B.use==BU_OFFICE)return false;
  float a=ctArea(p,n); bool shed=B.use==BU_SHED;
  return a>3&&a<(shed?60:420)&&(shed||B.roof==1||(gMapId==MAP_TEMPELHOF&&B.use==BU_MODERN&&B.h<9.5f)); }
static void ctGable(Mesh&m,const v2*p,float H,int lod,int bi){
  const Bld&B=gMap.b[bi]; bool shed=B.use==BU_SHED,joined[4]; for(int i=0;i<4;i++)joined[i]=!shed&&!ctExposed(ctWall(p[i],p[(i+1)%4]),bi,H*.6f);
  int along=(joined[1]+joined[3])-(joined[0]+joined[2]),s=along?(along>0?0:1):len(p[1]-p[0])>=len(p[2]-p[1])?0:1;
  v2 e[4]; for(int i=0;i<4;i++)e[i]=p[(i+s)%4];
  float half=len(e[2]-e[1])*.5f,rise=half*(shed?.42f:.95f),over=shed?.18f:.38f,drop=over*rise/half; float endA=joined[(s+3)%4]?0:over,endB=joined[(s+1)%4]?0:over; v2 axis=norm(e[1]-e[0]),side=norm(e[2]-e[1]);
  v2 ra=(e[3]+e[0])*.5f,rb=(e[1]+e[2])*.5f; uint8_t mat=shed?(hash2(bi,71)&1?M_ROOF_BITUMEN:M_METAL):M_ROOF_TILE; uint32_t col=shed?rgb(206,200,194):ctTile(bi);
  const CtCover wall=shed?ctShedSkin(bi):CtCover{M_PLASTER,ctMute(bi)};
  auto tri=[&](v2 a,v2 b,v2 t){ v3 A{a.x,H,a.y},D{b.x,H,b.y},T{t.x,H+rise,t.y},n=norm(cross(D-A,T-A)); uint32_t k=m.vert(A,n,wall.mat,wall.col,{0,0}); m.vert(D,n,wall.mat,wall.col,{2*half,0}); m.vert(T,n,wall.mat,wall.col,{half,rise}); m.tri(k,k+1,k+2); };
  tri(e[1],e[2],rb); tri(e[3],e[0],ra);
  auto slope=[&](v2 a,v2 b,v2 rb1,v2 ra1,v2 out,float ea,float eb){
    v2 dir=norm(b-a),a1=a+out*over-dir*ea,b1=b+out*over+dir*eb,r1=rb1+dir*eb,r0=ra1-dir*ea; float L=std::min(len(b1-a1),250.f),W=sqrtf(half*half+rise*rise)+over;
    v3 A{a1.x,H-drop,a1.y},D{b1.x,H-drop,b1.y},C{r1.x,H+rise,r1.y},E{r0.x,H+rise,r0.y}; m.quad(A,D,C,E,mat,col,{0,0},{L,W},245);
    if(lod)return;
    v3 d{0,.09f,0}; m.quad(D-d,A-d,E-d,C-d,M_WOOD,rgb(170,150,130),{0,0},{L,W},110); m.quad(A-d,D-d,D,A,M_METAL,rgb(150,152,152),{0,0},{L,.1f}); m.quad(D-d,C-d,C,D,M_WOOD,rgb(214,206,194),{0,0},{W,.1f}); m.quad(E-d,A-d,A,E,M_WOOD,rgb(214,206,194),{0,0},{W,.1f}); };
  slope(e[0],e[1],rb,ra,-side,endA,endB); slope(e[2],e[3],ra,rb,side,endB,endA);
  if(shed)return;
  v2 q=lerp(ra,rb,.3f)+side*.5f; float yaw=yawOf({side.x,0,side.y}); m.box({q.x,H+rise+.1f,q.y},{.32f,.75f,.3f},yaw,M_BRICK_RED,rgb(230,210,200)); if(lod)return;
  m.box({q.x,H+rise+.9f,q.y},{.38f,.05f,.36f},yaw,M_CONCRETE,rgb(200,198,194)); m.tube({ra.x,H+rise+.03f,ra.y},{rb.x,H+rise+.03f,rb.y},.09f,5,M_ROOF_TILE,shade(col,.9f)); }
static void ctRoofGear(Mesh&m,const v2*p,int n,v2 c,float y,int bi){
  if(ctArea(p,n)<120)return;
  Rng r{hash2(bi,409)}; r.f(); v2 d=norm(p[1]-p[0]); float yaw=yawOf({d.y,0,-d.x}); auto fits=[&](v2 q,float R){ if(!ctIn(p,n,q))return false; for(int i=0;i<n;i++)if(ctDistSeg(q,p[i],p[(i+1)%n])<R)return false; return true; };
  bool solar=r.f()<.32f;
  for(int k=0;k<7;k++){
    v2 q=lerp(p[r.i(n)],c,r.r(.25f,.95f));
    if(solar&&k<4){ if(!fits(q,2.6f))continue;
      for(int j=0;j<3;j++){ v2 z=q+v2{0,(j-1)*1.5f}; v3 A{z.x-2,y+.12f,z.y+.5f},D{z.x+2,y+.12f,z.y+.5f},u{0,.5f,-.95f}; m.quad(A,D,D+u,A+u,M_CARGLASS,rgb(40,62,120),{0,0},{4,1}); m.quad(D+u-v3{0,.5f,0},A+u-v3{0,.5f,0},A+u,D+u,M_METAL,rgb(170,172,174),{0,0},{4,.5f}); }
      continue; }
    if(!fits(q,.8f))continue;
    if(k&1){ m.box({q.x,y+.16f,q.y},{.62f,.16f,.45f},yaw,M_METAL,rgb(176,178,180)); m.box({q.x,y+.36f,q.y},{.54f,.04f,.38f},yaw,M_CARGLASS,rgb(170,190,200)); }
    else m.cyl({q.x,y,q.y},.11f,.11f,.8f,6,M_METAL,rgb(186,188,190)); } }
static void ctFirewalls(Mesh&m,const v2*p,int n,const uint8_t*cls,float H,float up,int bi){
  for(int i=0;i<n;i++){
    CtW w=ctWall(p[i],p[(i+1)%n]); if(cls[i]||w.L<8)continue;
    float top=H+up+.25f; ctLedge(m,w,2.2f,w.L-2.2f,H,top,-.3f,.02f,M_PLASTER_WORN,rgb(206,200,192),5);
    int stacks=1+(int)(hash2(bi,i)&1);
    for(int k=0;k<stacks;k++){ float s=w.L*(k?.68f:.36f); ctBoxW(m,w,s,top+.55f,-.3f,{.85f,.75f,.28f},M_BRICK_RED,rgb(222,196,184)); ctBoxW(m,w,s,top+1.34f,-.3f,{.95f,.06f,.36f},M_CONCRETE,rgb(196,194,190)); for(int e=-1;e<=1;e++)m.cyl(w.P(s+e*.5f,top+1.4f,-.3f),.11f,.09f,.35f,6,M_ROOF_TILE,ctWhite); } } }

static void ctChimney(Mesh&m,v3 p,float yaw,float h){ m.box(p+v3{0,h*.5f,0},{.55f,h*.5f,.32f},yaw,M_BRICK_RED,rgb(214,190,178)); m.box(p+v3{0,h-.12f,0},{.62f,.06f,.39f},yaw,M_BRICK_RED,rgb(196,172,160)); m.box(p+v3{0,h+.03f,0},{.6f,.05f,.37f},yaw,M_CONCRETE,rgb(196,192,184)); v3 r=yawRight(yaw); for(int i=-1;i<=1;i++)m.cyl(p+r*(i*.34f)+v3{0,h+.07f,0},.11f,.09f,.3f+.08f*(i&1),6,M_ROOF_TILE,rgb(236,210,196)); }
static void ctDormer(Mesh&m,const CtW&w,float s,float y,float o,float back,uint32_t wall,uint32_t tile,int kind,int q,Rng&r){
  const float hw=.62f,h=1.75f; CtW g=w; g.a=w.a+w.n*o; ctQ(m,g,s-hw,s-hw+.14f,y,y+h,0,M_PLASTER,wall);ctQ(m,g,s+hw-.14f,s+hw,y,y+h,0,M_PLASTER,wall);ctQ(m,g,s-hw,s+hw,y,y+.16f,0,M_PLASTER,wall);ctQ(m,g,s-hw,s+hw,y+h-.12f,y+h,0,M_PLASTER,wall); ctFrame(m,g,s-hw+.14f,s+hw-.14f,y+.16f,y+h-.12f,-.1f,rgb(232,228,218),r,3,q>1?1:0);
  for(int e=0;e<2;e++){ v3 A=g.P(s+(e?hw:-hw),y,e?0:-back),B=g.P(s+(e?hw:-hw),y,e?-back:0),u{0,h,0}; m.quad(A,B,B+u,A+u,M_METAL,rgb(150,156,156),{0,0},{back,h},215); }
  const float z=.14f,rise=kind==0?.5f:kind==1?.34f:.12f; int N=kind==1?5:kind==0?2:1; auto P=[&](int i,float oo){ float t=(float)i/N,x=(t*2-1)*(hw+z),yy=kind==2?y+h+.02f+(oo<0?rise:0):y+h+.02f+rise*(kind==1?sinf(PI*t):1-fabsf(t*2-1)); return g.P(s+x,yy,oo); };
  for(int i=0;i<N;i++){ m.quad(P(i,.2f),P(i+1,.2f),P(i+1,-back-.35f),P(i,-back-.35f),kind==0?(uint8_t)M_ROOF_TILE:(uint8_t)M_METAL,kind==0?tile:rgb(140,148,148),{0,0},{1.f,1.6f}); v3 d{0,-.07f,0}; m.quad(P(i,.2f)+d,P(i+1,.2f)+d,P(i+1,.2f),P(i,.2f),M_PLASTER,wall,{0,0},{1,.07f}); if(kind!=2){ uint32_t k=m.vert(g.P(s,y+h,.0f),g.n,M_PLASTER,wall,{0,0},200);m.vert(P(i,.0f),g.n,M_PLASTER,wall,{0,1},200);m.vert(P(i+1,.0f),g.n,M_PLASTER,wall,{1,1},200);m.tri(k,k+2,k+1); } m.quad(P(i+1,.2f)+d,P(i,.2f)+d,P(i,0)+d,P(i+1,0)+d,M_PLASTER,wall,{0,0},{1,.2f},120); } }
static void ctRoof(Mesh&m,int bi,const v2*p,int n,const uint8_t*cls,Rng&r,int lod){
  static std::vector<v2> in; const Bld&B=gMap.b[bi]; float H=B.h; const bool pit=B.roof==1||B.use==BU_CHURCH||(B.use==BU_ALTBAU&&B.minh<1&&H>11&&!ctStyle(bi)&&hash2(bi,419)%100<62&&ctArea(p,n)>110); v2 c=ctCentroid(p,n); const CtCover cover=ctCover(bi); const uint32_t tile=ctTile(bi),bit=cover.col;
  if(B.minh>1&&lod==0){ static std::vector<v2> rv; rv.assign(p,p+n); std::reverse(rv.begin(),rv.end()); size_t k0=m.v.size(),i0=m.i.size(); ctPolyCap(m,p,n,B.minh,M_CONCRETE,ctWhite,130); for(size_t k=k0;k<m.v.size();k++)m.v[k].a.ny=-127; for(size_t k=i0;k+2<m.i.size();k+=3)std::swap(m.i[k+1],m.i[k+2]); }
  if(ctIsHouse(B,p,n)){ctGable(m,p,H,lod,bi);return;}
  if(B.roof==2&&ctIn(p,n,c)){ float R=sqrtf(std::max(1.f,ctArea(p,n))/PI),h=std::min(R*1.2f,30.f); for(int i=0;i<n;i++){v2 a=p[i],b=p[(i+1)%n];v3 A{a.x,H,a.y},D{b.x,H,b.y},T{c.x,H+h,c.y};v3 nn=norm(cross(D-A,T-A));float L=std::min(len(b-a),250.f);uint32_t k=m.vert(A,nn,M_COPPER,ctWhite,{0,0},240);m.vert(D,nn,M_COPPER,ctWhite,{L,0},240);m.vert(T,nn,M_COPPER,ctWhite,{L*.5f,h});m.tri(k,k+1,k+2);} return; }
  if(pit&&(lod==0||n<=14)){ const bool ch=B.use==BU_CHURCH; float d=ch?3.f:1.15f,up=ch?5.f:2.45f; bool ok=ctInset(p,n,d,in); if(!ok&&ch){d=1.6f;up*=.65f;ok=ctInset(p,n,d,in);}
    if(ok){ ctSlope(m,p,in.data(),n,H,H+up,M_ROOF_TILE,tile); static std::vector<v2> i2; bool r2=ctInset(in.data(),n,ch?2.f:3.4f,i2); float d2=ch?3.f:1.15f; if(!r2&&!ch){r2=ctInset(in.data(),n,1.6f,i2);d2=.6f;} if(r2){ctSlope(m,in.data(),i2.data(),n,H+up,H+up+d2,ch?(uint8_t)M_ROOF_TILE:cover.mat,ch?tile:bit);ctPolyCap(m,i2.data(),n,H+up+d2,ch?(uint8_t)M_COPPER:cover.mat,ch?ctWhite:bit);} else ctPolyCap(m,in.data(),n,H+up,cover.mat,bit); if(lod||ch){if(lod==0)ctFirewalls(m,p,n,cls,H,up,bi);return;}
      const float yt=H+up+(r2?d2:0); ctRoofGear(m,r2?i2.data():in.data(),n,c,yt,bi); ctFirewalls(m,p,n,cls,H,up,bi); const uint32_t dc=shade(ctMute(bi),1.06f); const int dk=(int)(hash2(bi,421)%3),every=(ctDesk?1:2)+(int)(hash2(bi,422)%3); const size_t used=(m.i.size()-ctStart)/3;
      for(int i=0;i<n;i++){ CtW w=ctWall(p[i],p[(i+1)%n]); if(!cls[i]||w.L<6)continue; if(cls[i]!=2&&(hash2(bi,i)&1))continue; int nb=std::max(1,(int)lrintf(w.L/2.7f)); float bw=w.L/nb; for(int b=0;b<nb;b++){ float s=(b+.5f)*bw; if(s<1.7f||s>w.L-1.7f)continue; if(b%every==every/2)ctDormer(m,w,s,H+.36f,-.24f,.86f,dc,tile,dk,ctDesk&&used<100000?2:1,r); else if((hash2(bi,b*7+i)&3)==0){ v3 A=w.P(s-.4f,H+.95f,-.40f),B=w.P(s+.4f,H+.95f,-.40f),C=w.P(s+.4f,H+1.95f,-.87f),D=w.P(s-.4f,H+1.95f,-.87f); m.quad(A,B,C,D,M_CARGLASS,rgb(120,146,160),{0,0},{.8f,1.1f}); m.quad(A-v3{0,.07f,0}-w.r*.07f+w.n*.0f,B-v3{0,.07f,0}+w.r*.07f,B,A,M_METAL,rgb(90,96,98),{0,0},{.8f,.07f}); } } }
      Rng z{hash2(bi,433)}; z.f(); float yaw=ctWall(p[0],p[1]).r.x>0?atan2f(p[1].y-p[0].y,p[1].x-p[0].x):0; for(int k=0;k<3;k++){ v2 q=lerp(in[z.i(n)],c,z.r(.3f,.75f)); if(ctIn(in.data(),n,q))ctChimney(m,{q.x,H+up,q.y},yaw,2.1f+z.r(0,.5f)); }
      v2 q=lerp(in[0],c,.55f); if(ctIn(in.data(),n,q)){ m.box({q.x,yt+1.6f,q.y},{.025f,1.6f,.025f},0,M_METAL,rgb(110,110,112)); for(int k=0;k<4;k++)m.box({q.x,yt+2.f+k*.33f,q.y},{.5f-k*.08f,.016f,.016f},.6f,M_METAL,rgb(120,120,122)); }
      return; } }
  if(lod==0&&B.use!=BU_SHED&&ctArea(p,n)>90){ ctRoofGear(m,p,n,c,H,bi); float yw=atan2f(p[1].y-p[0].y,p[1].x-p[0].x); for(int k=0;k<6;k++){ v2 q=lerp(p[r.i(n)],c,r.r(.3f,.85f)); if(!ctIn(p,n,q))continue; int t=r.i(4); if(t==0)m.box({q.x,H+.35f,q.y},{.5f,.35f,.7f},yw,M_METAL,rgb(176,178,180)); else if(t==1)m.cyl({q.x,H,q.y},.13f,.13f,1.1f,6,M_METAL,rgb(150,152,154)); else if(t==2){m.box({q.x,H+.2f,q.y},{.6f,.2f,.6f},yw,M_CONCRETE,rgb(190,190,188));m.box({q.x,H+.45f,q.y},{.5f,.06f,.5f},yw,M_CARGLASS,rgb(150,170,180));} else {m.box({q.x,H+1.7f,q.y},{.025f,1.7f,.025f},yw,M_METAL,rgb(120,120,122));for(int e=0;e<3;e++)m.box({q.x,H+2.4f+e*.35f,q.y},{.45f-e*.1f,.012f,.012f},yw,M_METAL,rgb(130,130,132));} } }
  bool par=lod==0&&B.use!=BU_SHED&&B.use!=BU_ALTBAU&&n<=40;
  if(par&&ctInset(p,n,.35f,in)){ float t=H+.55f; for(int i=0;i<n;i++){ int j=(i+1)%n; CtW w=ctWall(p[i],p[j]); ctQ(m,w,0,w.L,H,t,0,M_CONCRETE,rgb(225,222,216)); v2 a=in[i],b=in[j]; float L=std::min(w.L,250.f); m.quad({p[i].x,t,p[i].y},{p[j].x,t,p[j].y},{b.x,t,b.y},{a.x,t,a.y},M_METAL,rgb(190,192,194),{0,0},{L,.35f}); m.quad({b.x,H,b.y},{a.x,H,a.y},{a.x,t,a.y},{b.x,t,b.y},M_CONCRETE,rgb(205,202,198),{0,0},{L,.55f},180); }
    ctPolyCap(m,in.data(),n,H,cover.mat,bit,235); if(ctIn(p,n,c)&&ctArea(p,n)>150)m.box({c.x,H+1.2f,c.y},{2.f,1.2f,1.5f},atan2f(p[1].y-p[0].y,p[1].x-p[0].x),M_METAL,rgb(200,202,204)); return; }
  ctPolyCap(m,p,n,H,cover.mat,bit);
  if(lod==0&&B.use==BU_ALTBAU)for(int k=0;k<3;k++){ v2 q=lerp(p[r.i(n)],c,r.r(.3f,.7f)); if(ctIn(p,n,q))ctChimney(m,{q.x,H,q.y},atan2f(p[1].y-p[0].y,p[1].x-p[0].x),1.6f); } }

static bool ctStreetSide(const CtW&w,int self){ v2 q{w.a.x+w.r.x*w.L*.5f,w.a.z+w.r.z*w.L*.5f},n{w.n.x,w.n.z}; float best=25+.01f; v2 bp{0,0}; bool ok=false;
  for(auto&s:ctSeg){ if(std::min(s.a.x,s.b.x)>q.x+25||std::max(s.a.x,s.b.x)<q.x-25||std::min(s.a.y,s.b.y)>q.y+25||std::max(s.a.y,s.b.y)<q.y-25)continue; v2 c; float d=ctDistSeg(q,s.a,s.b,&c); if(d<best&&dot(c-q,n)>d*.35f){best=d;bp=c;ok=true;} }
  if(!ok)return false; for(int i=1;i<5;i++)if(ctInside(lerp(q,bp,i*.2f)+n*.3f,self,3)>=0)return false; return true; }
static int ctClass(const CtW&w,int self,float h){ if(!ctExposed(w,self,ctCoverH(h)))return 0; return ctStreetSide(w,self)?2:1; }

static thread_local std::vector<float> ctLens;
static void ctSimplify(std::vector<v2>&p,float tolerance){
  for(size_t i=0;i<p.size()&&p.size()>4;){
    v2 a=p[(i+p.size()-1)%p.size()],b=p[(i+1)%p.size()];
    if(ctDistSeg(p[i],a,b)<tolerance)p.erase(p.begin()+(long)i); else i++; } }
static void ctFarWall(Mesh&m,const CtW&w,float y0,float H,float g,int use,uint8_t mat,uint32_t col,int bi){
  uint32_t face=ctFlatTone(mat,col); float base=y0+g,storey=use==BU_PLATTENBAU?2.8f:use==BU_ALTBAU?3.45f:3.35f;
  int nf=std::clamp((int)lrintf((H-base-.7f)/storey),1,6); float fh=(H-base-.7f)/nf;
  if(g>0)ctQ(m,w,0,w.L,y0,base,0,mat,shade(col,.84f),150,235); ctQ(m,w,0,w.L,base,H,0,mat,col,y0<1&&g==0?160:240,245);
  if(use==BU_OFFICE){ for(int f=0;f<nf;f++)ctGlass(m,w,.4f,w.L-.4f,base+f*fh+.6f,base+(f+1)*fh-.45f,.14f,M_WINDOW,rgb(190,202,208)); return; }
  int nb=std::clamp((int)lrintf(w.L/(use==BU_PLATTENBAU?3.f:2.6f)),1,7); float bw=w.L/nb,half=std::min(.62f,bw*.27f),low=g>0?1.1f:base+.85f;
  for(int b=0;b<nb;b++)ctGlass(m,w,(b+.5f)*bw-half,(b+.5f)*bw+half,low,base+(nf-1)*fh+std::min(2.95f,fh-.38f),.10f,M_WINDOW,rgb(214,212,206));
  if(g>0)ctQ(m,w,0,w.L,3.05f,base+.8f,.14f,M_FLAT,shade(face,.97f));
  for(int f=1;f<nf;f++)ctQ(m,w,0,w.L,base+f*fh-.45f,base+f*fh+.82f,.14f,M_FLAT,face);
  if(use==BU_ALTBAU)ctQ(m,w,0,w.L,H-.5f,H,.18f,M_FLAT,shade(face,hash2(bi,313)&1?1.1f:.86f)); }
static void ctBuilding(Mesh&m,int bi,int lod){
  const Bld&B=gMap.b[bi]; static std::vector<v2> p; static std::vector<uint8_t> cls; p.clear(); for(int i=0;i<B.n;i++)if(p.empty()||len(B.p[i]-p.back())>.08f)p.push_back(B.p[i]); if(p.size()>3&&len(p.back()-p[0])<.08f)p.pop_back(); if(lod)ctSimplify(p,.6f); int n=(int)p.size(); if(n<3)return;
  if(ctArea(p.data(),n)<0)std::reverse(p.begin(),p.end()); float H=B.h,y0=B.minh; if(H-y0<.3f)return; if(mapNudged(bi)){ static std::vector<v2> pi; if(ctInset(p.data(),n,.035f,pi)&&(int)pi.size()==n)p=pi; } Rng r{hash2(bi,977+gMapId)}; r.f(); uint32_t col=ctMute(bi); int use=B.use; const bool hansa=gMapId==MAP_TIERGARTEN&&use==BU_PLATTENBAU; if(hansa){use=BU_MODERN;col=hash2(bi,107)&1?rgb(244,242,236):rgb(226,222,212);} if(use==BU_PLATTENBAU)col=shade(col,1.05f); if(use==BU_OFFICE)col=lerp(0,1,.5f)>0?rgb(182,180,176):col;
  uint8_t mat=use==BU_PLATTENBAU?M_PANEL:use==BU_OFFICE?M_CONCRETE:use==BU_CIVIC||use==BU_CHURCH?M_SANDSTONE:M_PLASTER; const bool photo=!hansa&&(use==BU_OFFICE||use==BU_MODERN)&&ctPhoto(bi); if(mat==M_SANDSTONE)col=rgb(222,214,200); if(use==BU_SHED){CtCover skin=ctShedSkin(bi);mat=skin.mat;col=skin.col;}
  if(lod){
    cls.assign(n,0); ctLens.clear();
    for(int i=0;i<n;i++){ CtW w=ctWall(p[i],p[(i+1)%n]); if(w.L>4.5f&&ctExposed(w,bi,ctCoverH(H))){cls[i]=1;ctLens.push_back(w.L);} }
    std::sort(ctLens.rbegin(),ctLens.rend()); float reach=ctLens.empty()?0:ctLens[std::min<size_t>(1,ctLens.size()-1)]-.01f;
    bool flat=use==BU_SHED||H-y0<3.4f; float g=y0<1&&H>7&&use!=BU_PLATTENBAU?3.9f:0;
    for(int i=0;i<n;i++){
      CtW w=ctWall(p[i],p[(i+1)%n]); if(ctBuried(w,bi,H))continue;
      if(photo&&!flat&&H-y0-g>5){ const CtSkin S=ctSkinOf(bi,use==BU_OFFICE); if(!cls[i]||w.L<reach){ctQ(m,w,0,w.L,y0,H,0,S.mat,S.col,y0<1?150:240,245);continue;} const uint32_t tn=ctFlatTone(S.mat,S.col); const float bs=y0+g; ctQ(m,w,0,w.L,y0,bs,0,M_CONCRETE,rgb(120,118,115),150,220); ctQ(m,w,0,w.L,bs,H,0,S.mat,S.col,240,250); int nf=std::clamp((int)lrintf((H-bs)/3.35f),1,9),nb=std::clamp((int)lrintf(w.L/(S.kind==1?2.9f:2.5f)),1,9); float fh=(H-bs-.3f)/nf,bw=w.L/nb; for(int f=0;f<nf;f++)ctGlass(m,w,bw*.12f,w.L-bw*.12f,bs+f*fh+(S.kind==1?.85f:.3f),bs+(f+1)*fh-.4f,.10f,M_WINDOW,rgb(206,208,206)); for(int b=1;b<nb;b++)ctQ(m,w,b*bw-bw*(S.kind==1?.2f:.1f),b*bw+bw*(S.kind==1?.2f:.1f),bs,H,.2f,M_FLAT,tn); continue; }
      if(flat||!cls[i]||w.L<reach)ctQ(m,w,0,w.L,y0,H,0,mat,col,y0<1?150:240,245); else ctFarWall(m,w,y0,H,g,use,mat,col,bi); }
    cls.assign(n,1); ctRoof(m,bi,p.data(),n,cls.data(),r,1); return; }
  if(y0>2&&y0<14)for(int i=0;i<n;i++){ v2 a=p[i],b=p[(i+1)%n]; CtW w=ctWall(a,b); int k=std::max(1,(int)lrintf(w.L/4.5f)); if(w.L<1.5f||k>30)continue; for(int j=0;j<k;j++){ v3 q=w.P(w.L*j/k+.35f,0,-.4f); v2 z{q.x,q.z}; if(ctInside(z,bi,y0*.6f)>=0)continue; bool road=false; for(auto&g:ctSeg)if(ctDistSeg(z,g.a,g.b)<g.w*.5f+.3f){road=true;break;} if(road)continue; m.box({q.x,y0*.5f,q.z},{.17f,y0*.5f,.17f},yawOf(w.n),use==BU_CIVIC?M_SANDSTONE:M_CONCRETE,rgb(206,206,204)); m.box({q.x,.2f,q.z},{.24f,.2f,.24f},yawOf(w.n),M_GRANITE,rgb(160,158,156)); mapSolid(z,{.2f,.2f},yawOf(w.n),0,y0,M_CONCRETE); } }
  size_t tris=(m.i.size()-ctStart)/3,spare=gMapId==MAP_TEMPELHOF?16000:0; const int lv=ctDesk&&tris<40000?2:tris<(ctDesk?92000u:21000u)+spare?1:0; bool rich=lv>0,ornate=tris<(ctDesk?105000u:29000u)+spare,mid=tris<(ctDesk?120000u:38000u)+spare; cls.assign(n,1);
  for(int i=0;i<n;i++){ CtW w=ctWall(p[i],p[(i+1)%n]); cls[i]=(uint8_t)ctClass(w,bi,H); }
  for(int i=0;i<n;i++){ CtW w=ctWall(p[i],p[(i+1)%n]); int c=cls[i]; if(c==0&&ctBuried(w,bi,H))continue; if(c==0&&use!=BU_ALTBAU&&H>16&&ctExposed(w,bi,H-4))c=3; int ei=i; for(int k=0;k<B.n;k++)if(B.p[k].x==p[i].x&&B.p[k].y==p[i].y){ei=k;break;} float e0=0,e1=0; { v2 a=p[(i+n-1)%n],b=p[i],d=p[(i+1)%n],f=p[(i+2)%n]; auto mit=[](v2 x,v2 y){x=norm(x);y=norm(y);return cross(x,y)>=0?0.f:clampf(-cross(x,y)/std::max(.2f,1+dot(x,y)),0,1.6f);}; if(cls[(i+n-1)%n])e0=mit(b-a,d-b); if(cls[(i+1)%n])e1=mit(d-b,f-d); }
    ctHole={0,0,0}; for(auto&q:ctShops)if(q.kind==2&&q.bld==bi&&q.edge==ei){ctSpRange(w,q.s,ctHole.a,ctHole.b);ctHole.y=2.9f;}
    if(use==BU_SHED||H-y0<2.6f){ ctHutWall(m,w,y0,H,{mat,col},c==2||i==0); if(c&&w.L>3.5f&&r.f()<(gMapId==MAP_KREUZBERG?.6f:.08f))ctGraffiti(m,w,r.f()*w.L,r); continue; }
    if(use==BU_ALTBAU&&c==1&&w.L>7.5f&&w.L<26&&H>12&&y0<1&&hash2(bi,i)%100<34){ bool open=true; for(float o:{5.f,10.f,16.f}){v3 q=w.P(w.L*.5f,0,o);if(ctInside({q.x,q.z},bi,5)>=0)open=false;} if(open){ Rng q{hash2(bi,i*7+3)}; q.f(); uint32_t fc=q.f()<.5f?rgb(204,206,206):rgb(178,176,174); ctPlain(m,w,y0,H,q.f()<.3f?M_BRICK_RED:M_PLASTER_WORN,fc); float z=q.f(); if(z<.32f)ctMural(m,w,H,(int)(hash2(bi,i+91)%6),q); else if(z<.66f)ctGhost(m,w,H,fc,q); else ctIvy(m,w,w.L*.1f,w.L*.8f,H*.8f,q); for(int k=0;k<3;k++)ctGraffiti(m,w,q.f()*w.L,q,.06f); for(int k=0;k<2;k++){float x=w.L*(.3f+.4f*k);m.box(w.P(x,H+1.2f,-.5f),{.5f,1.3f,.35f},yawOf(w.n),M_BRICK_RED,rgb(200,180,170));} continue; } }
    if(c==1&&w.L>6&&H>7){ bool far=true; for(float o:{6.f,14.f,24.f}){v3 q=w.P(w.L*.5f,0,o);if(ctInside({q.x,q.z},bi,4)>=0)far=false;} if(far)c=tris<15000?2:3; }
    if(c==0||w.L<1.3f){ ctPlain(m,w,y0,H,use==BU_ALTBAU?(hash2(bi,i)&3?M_PLASTER_WORN:M_BRICK_RED):mat,c==0&&use==BU_ALTBAU?rgb(186,184,180):col); if(c==2&&use==BU_ALTBAU&&!ctStyle(bi))ctCornice(m,w,H,e0,e1,1,M_STUCCO_DIRTY,shade(col,1.1f)); continue; }
    switch(use){
      case BU_PLATTENBAU: ctPlatt(m,w,y0,H,col,r,rich&&c==2); break;
      case BU_OFFICE: ctOffice(m,w,y0,H,col,r,true,c==2?lv:0,photo,bi); break;
      case BU_MODERN: ctOffice(m,w,y0,H,col,r,false,c==2?lv:0,photo,bi); break;
      case BU_CHURCH: { ctPlain(m,w,y0,H,r.s&1?M_BRICK_RED:M_SANDSTONE,ctWhite); int nb=(int)(w.L/4.5f); for(int b=0;b<nb;b++){float s=(b+.5f)*w.L/nb,t=std::max(3.5f,H-1.6f);ctLedge(m,w,s-.95f,s-.7f,1.8f,t,0,.12f,M_SANDSTONE,ctWhite,4);ctLedge(m,w,s+.7f,s+.95f,1.8f,t,0,.12f,M_SANDSTONE,ctWhite,4);ctGlass(m,w,s-.7f,s+.7f,2.f,t,.05f,M_WINDOW,rgb(170,190,215));
          v3 A=w.P(s-.95f,t,.1f),D=w.P(s+.95f,t,.1f),T=w.P(s,t+1.1f,.1f);uint32_t k=m.vert(A,w.n,M_SANDSTONE,ctWhite,{0,0});m.vert(D,w.n,M_SANDSTONE,ctWhite,{1.9f,0});m.vert(T,w.n,M_SANDSTONE,ctWhite,{.9f,1});m.tri(k,k+1,k+2);} ctCornice(m,w,H,e0,e1,.8f,M_SANDSTONE,ctWhite); } break;
      case BU_CIVIC: case BU_LANDMARK: if(rich&&(c==2||n<16)&&w.L>2)ctStreetFront(m,w,bi,ei,y0,H,col,r,1,e0,e1,lv); else ctSimple(m,w,y0,H,mat,col,r,mid); break;
      default: if(c==2&&rich&&w.L>2)ctStreetFront(m,w,bi,ei,y0,H,col,r,ctStyle(bi),e0,e1,lv); else { ctSimple(m,w,y0,H,hash2(bi,5)&1?M_PLASTER_WORN:M_PLASTER,col,r,c==2?mid:ornate,c==2&&ornate); if(c==2)ctCornice(m,w,H,e0,e1,1,M_STUCCO_DIRTY,shade(col,1.1f)); } } }
  ctHole={0,0,0}; if(use==BU_ALTBAU&&rich&&!ctStyle(bi)&&H>13&&y0<1)for(int i=0;i<n;i++){ int k=(i+n-1)%n; if(cls[i]!=2||cls[k]!=2||hash2(bi,17)%100>58)continue; v2 a=p[k],b=p[i],d=p[(i+1)%n]; if(len(b-a)<7||len(d-b)<7||cross(norm(b-a),norm(d-b))>-.6f)continue; CtW w0=ctWall(a,b),w1=ctWall(b,d); v3 nn=norm(w0.n+w1.n),c{b.x-nn.x*1.1f,0,b.y-nn.z*1.1f}; const float Rr=1.75f; uint32_t tc=shade(col,1.05f); const v2 sh[4]={{.5f,3.7f},{Rr,4.6f},{Rr,H+1.7f},{Rr+.3f,H+1.9f}}; m.lathe(c,sh,4,12,M_PLASTER,tc);
      bool cu=hash2(bi,18)&1; const v2 dm[6]={{Rr+.3f,H+1.9f},{Rr*1.02f,H+2.7f},{Rr*.8f,H+3.8f},{Rr*.36f,H+4.7f},{.12f,H+5.3f},{0,H+7.f}}; m.lathe(c,dm,6,12,cu?M_COPPER:M_ROOF_BITUMEN,cu?rgb(236,244,238):rgb(120,122,126)); if(ctDesk)for(float y:{4.35f,7.7f,H-.35f})if(y<H){ const v2 rg[5]={{Rr,y-.12f},{Rr+.07f,y-.08f},{Rr+.11f,y+.04f},{Rr+.03f,y+.1f},{Rr,y+.1f}}; m.lathe(c,rg,5,14,M_PLASTER,shade(tc,1.1f)); } { const v2 fn[5]={{.05f,H+6.6f},{.14f,H+6.85f},{.14f,H+7.02f},{.03f,H+7.2f},{0,H+8.f}}; m.lathe(c,fn,5,7,M_CHROME,rgb(226,186,96)); } for(int f=0;f<6;f++){float y=4.1f+f*(H-5.1f)/std::max(1.f,floorf((H-5.1f)/3.45f+.5f))+.8f; if(y>H-1.5f)break; for(int e=-1;e<=1;e++){ float yw=yawOf(nn)+e*.8f; v3 q=yawFwd(yw); CtW t; t.n=q; t.r=norm(cross(v3{0,1,0},q)); t.L=1.3f; t.a=c+q*(Rr*.985f)-t.r*.65f; const uint32_t tt=shade(tc,1.12f); ctLedge(m,t,.0f,.15f,y-.02f,y+2.1f,-.2f,.1f,M_PLASTER,tt,6);ctLedge(m,t,1.15f,1.3f,y-.02f,y+2.1f,-.2f,.1f,M_PLASTER,tt,6);ctLedge(m,t,-.04f,1.34f,y+2.1f,y+2.26f,-.25f,.16f,M_PLASTER,tt,7);ctLedge(m,t,-.04f,1.34f,y-.14f,y,-.25f,.18f,M_PLASTER,tt,7); ctFrame(m,t,.15f,1.15f,y,y+2.1f,.035f,rgb(230,226,218),r,0,1); } } break; }
  ctRoof(m,bi,p.data(),n,cls.data(),r,0); }

static bool ctNearWall(v2 q,float R,int&bo,int&eo,float&so,CtW&wo){ float best=1e9f; for(auto&b:ctBox){ if(q.x<b.lo.x-R||q.x>b.hi.x+R||q.y<b.lo.y-R||q.y>b.hi.y+R)continue; const Bld&B=gMap.b[b.i]; if(B.minh>1||B.h<4.1f||ctSkip(b.i))continue;
    for(int i=0;i<B.n;i++){ v2 a=B.p[i],e=B.p[(i+1)%B.n]; float L=len(e-a); if(L<2.8f)continue; float d=ctDistSeg(q,a,e); if(d>R||d>=best)continue; CtW w=ctWall(a,e); int c=ctClass(w,b.i,B.h); if(!c)continue; float sc=d+(c==2?0:14)+(L<5?3:0); if(sc<best){best=sc;bo=b.i;eo=i;so=clampf(dot(q-a,norm(e-a)),0,L);wo=w;} } }
  return best<1e8f; }

static void ctSpRange(const CtW&w,float s,float&a,float&b){ float hw=std::min(2.6f,w.L*.5f-.1f); s=clampf(s,hw+.05f,std::max(hw+.05f,w.L-hw-.05f)); a=s-hw; b=s+hw; }
static float ctDoorS(float a,float b){ (void)a; return b-.98f; }
static void ctSpaeti(Mesh&m,const CtW&w,float s,const char*name,uint32_t seed){
  Rng r{seed}; r.f(); float a,b; ctSpRange(w,s,a,b); const float g=.12f,t=2.78f,D=2.9f; const uint32_t fc[5]={rgb(34,74,58),rgb(116,34,32),rgb(34,54,88),rgb(52,50,48),rgb(150,72,36)}; uint32_t c=fc[r.i(5)]; float W=b-a,dc=ctDoorS(a,b),d0=dc-.58f,d1=dc+.58f,yaw=yawOf(w.n);
  auto lq=[&](v3 p0,v3 p1,v3 p2,v3 p3,uint32_t lo,uint32_t hi){ v3 n=norm(cross(p2-p0,p3-p1)); uint32_t k=m.vert(p0,n,M_EMISSIVE,lo,{0,0});m.vert(p1,n,M_EMISSIVE,lo,{0,0});m.vert(p2,n,M_EMISSIVE,hi,{0,0});m.vert(p3,n,M_EMISSIVE,hi,{0,0});m.tri(k,k+1,k+2);m.tri(k,k+2,k+3); };
  float a1=a+.1f,b1=b-.1f; uint32_t wl=rgb(126,96,62),wh=rgb(214,178,122); lq(w.P(a1,g,-D),w.P(b1,g,-D),w.P(b1,t,-D),w.P(a1,t,-D),wl,wh); lq(w.P(a1,g,0),w.P(a1,g,-D),w.P(a1,t,-D),w.P(a1,t,0),wl,wh); lq(w.P(b1,g,-D),w.P(b1,g,0),w.P(b1,t,0),w.P(b1,t,-D),wl,wh); lq(w.P(a1,g+.02f,0),w.P(b1,g+.02f,0),w.P(b1,g+.02f,-D),w.P(a1,g+.02f,-D),rgb(92,74,56),rgb(134,108,78)); lq(w.P(a1,t,-D),w.P(b1,t,-D),w.P(b1,t,0),w.P(a1,t,0),rgb(196,170,126),rgb(170,144,104));
  for(int i=0;i<3;i++){ float z=-.5f-i*.95f; lq(w.P(a1+.4f,t-.04f,z-.07f),w.P(b1-.4f,t-.04f,z-.07f),w.P(b1-.4f,t-.04f,z+.07f),w.P(a1+.4f,t-.04f,z+.07f),rgb(255,240,206),rgb(255,240,206)); }
  float fx=d0-.15f; int ns=std::max(1,(int)((fx-a1)/1.05f)); for(int i=0;i<ns;i++){ float x0=lerp(a1+.05f,fx,(float)i/ns),x1=lerp(a1+.05f,fx,(i+1.f)/ns)-.06f; for(int k=0;k<2;k++)ctProd(m,w,x0,x1,g+.15f+k*1.15f,g+1.25f+k*1.15f,-D+.32f,r.i(16)); ctLedge(m,w,x1,x1+.05f,g,t-.2f,-D,-D+.36f,M_WOOD,rgb(170,130,90),4); }
  for(int i=0;i<2;i++){ float x0=lerp(fx+.05f,b1,i*.5f),x1=lerp(fx+.05f,b1,(i+1)*.5f)-.03f; ctQ(m,w,x0,x1,g,2.3f,-D+.4f,M_EMISSIVE,rgb(190,214,226)); ctSign(m,w,x0+.03f,x1-.03f,g+.12f,2.1f,-D+.43f,49); ctQ(m,w,x0,x1,2.12f,2.3f,-D+.44f,M_EMISSIVE,i?rgb(200,40,40):rgb(30,90,170)); }
  { v2 u,v; for(int i=0;i<2;i++){prodUV(r.i(16),u,v); m.quad(w.P(a1+.3f,g+.15f+i*1.1f,-.35f),w.P(a1+.3f,g+.15f+i*1.1f,-D+.4f),w.P(a1+.3f,g+1.2f+i*1.1f,-D+.4f),w.P(a1+.3f,g+1.2f+i*1.1f,-.35f),M_PRODUCTS,ctWhite,u,v); } }
  float cx=lerp(a,d0,.62f); ctBoxW(m,w,cx,g+.5f,-1.45f,{.75f,.5f,.28f},M_WOOD,rgb(196,150,100)); ctProd(m,w,cx-.7f,cx+.7f,g+.1f,g+.92f,-1.15f,r.i(16)); ctBoxW(m,w,cx-.35f,g+1.12f,-1.45f,{.2f,.13f,.16f},M_FLAT,rgb(40,42,46)); ctQ(m,w,cx-.5f,cx-.2f,g+1.04f,g+1.22f,-1.27f,M_EMISSIVE,rgb(120,200,230));
  int nd=std::max(1,(int)((d0-a)/1.1f)); for(int i=0;i<nd;i++)ctProd(m,w,lerp(a+.12f,d0-.1f,(float)i/nd)+.03f,lerp(a+.12f,d0-.1f,(i+1.f)/nd)-.03f,.55f,1.12f,-.22f,r.i(16)); m.quad(w.P(a+.1f,1.12f,-.22f),w.P(d0-.1f,1.12f,-.22f),w.P(d0-.1f,1.12f,-.5f),w.P(a+.1f,1.12f,-.5f),M_WOOD,rgb(180,140,100),{0,0},{2,.3f});
  auto bar=[&](float x0,float x1,float y0,float y1,uint32_t q){ctLedge(m,w,x0,x1,y0,y1,-.12f,.1f,M_FLAT,q);}; ctLedge(m,w,a,d0,0,.52f,-.12f,.1f,M_TILES,shade(c,1.3f)); bar(a,a+.1f,0,t+.1f,c); bar(b-.1f,b,0,t+.1f,c); bar(a+.1f,b-.1f,t-.06f,t+.1f,c); float mx=lerp(a,d0,.5f); bar(mx-.03f,mx+.03f,.52f,t-.06f,c); bar(a+.1f,d0-.09f,2.2f,2.25f,c); if(b-.1f-d1>.03f)bar(d1+.09f,b-.1f,0,t,c);
  uint32_t df=rgb(232,196,92); ctLedge(m,w,d0-.1f,d0,0,t,-.12f,.17f,M_FLAT,df); ctLedge(m,w,d1,d1+.1f,0,t,-.12f,.17f,M_FLAT,df); ctLedge(m,w,d0-.1f,d1+.1f,t-.14f,t,-.12f,.17f,M_FLAT,df); ctQ(m,w,d0+.02f,d1-.02f,t-.36f,t-.16f,-.02f,M_EMISSIVE,rgb(40,120,64)); ctText(m,w.P(dc,t-.26f,.0f),w.n,.13f,rgb(240,255,240),"EINGANG",M_EMISSIVE,1.f);
  { v3 h0=w.P(d0,g,-.1f),h1=w.P(d0+.12f,g,-1.05f),u{0,2.2f,0}; m.quad(h0,h1,h1+u,h0+u,M_CARGLASS,rgb(120,150,150),{0,0},{1,2}); m.quad(h1,h0,h0+u,h1+u,M_CARGLASS,rgb(120,150,150),{0,0},{1,2}); }
  ctLedge(m,w,d0-.12f,d1+.12f,0,g+.06f,-.1f,.38f,M_GRANITE,rgb(206,204,200),5); m.quad(w.P(d0+.08f,g+.035f,1.12f),w.P(d1-.08f,g+.035f,1.12f),w.P(d1-.08f,g+.035f,.45f),w.P(d0+.08f,g+.035f,.45f),M_FABRIC,rgb(86,52,44),{0,0},{1,.7f},230);
  ctLedge(m,w,a-.04f,b+.04f,2.92f,3.62f,0,.24f,M_FLAT,shade(c,.8f)); bool lit=r.f()<.7f; if(lit)ctQ(m,w,a+.03f,b-.03f,2.98f,3.56f,.258f,M_EMISSIVE,rgb(236,220,178)); ctText(m,w.P((a+b)*.5f,3.27f,.285f),w.n,.4f,lit?rgb(128,22,24):rgb(255,226,150),name,lit?M_FLAT:M_EMISSIVE,W*.86f);
  ctText(m,w.P(lerp(a,mx,.52f),1.95f,.02f),w.n,.17f,rgb(255,74,60),"OFFEN 24H",M_EMISSIVE,1.25f); { uint32_t n1=rgb(255,70,130),n2=rgb(70,210,255); float x0=a+.12f,x1=d0-.12f; ctQ(m,w,x0,x1,2.62f,2.65f,.125f,M_EMISSIVE,n1);ctQ(m,w,x0,x0+.03f,.55f,2.62f,.125f,M_EMISSIVE,n1);ctQ(m,w,x1-.03f,x1,.55f,2.62f,.125f,M_EMISSIVE,n2);ctQ(m,w,x0,x1,.54f,.57f,.125f,M_EMISSIVE,n2); ctQ(m,w,a-.04f,b+.04f,3.63f,3.67f,.26f,M_EMISSIVE,n1);ctQ(m,w,a-.04f,b+.04f,2.87f,2.91f,.26f,M_EMISSIVE,n2);
    ctBoxW(m,w,dc,2.84f,.5f,{.3f,.035f,.05f},M_EMISSIVE,rgb(255,232,190)); ctLight(w,dc,2.78f,.55f,{9.f,6.4f,3.6f},10.f,LK_ALWAYS); ctBoxW(m,w,mx,2.42f,.5f,{.5f,.03f,.04f},M_EMISSIVE,rgb(255,226,170)); ctLight(w,mx,2.38f,.7f,{7.f,4.8f,2.6f},10.f,LK_ALWAYS); ctLight(w,b+.2f,3.35f,.95f,{4.f,.5f,.45f},7.f,LK_ALWAYS); ctLight(w,a,3.6f,.45f,{2.6f,.4f,1.4f},6.f,LK_ALWAYS); ctLight(w,mx,2.3f,-1.4f,{4.f,3.f,1.9f},5.f,LK_ALWAYS);
    for(int i=0;i<9;i++){float sx=i<5?lerp(a+.15f,d0-.3f,r.f()):d0-.09f,sy=i<5?r.r(.08f,.4f):r.r(.5f,1.7f),k=i<5?r.r(.09f,.16f):.08f;ctSign(m,w,sx,sx+k,sy,sy+k,i<5?.125f:.195f,r.i(40),rgb(220,216,210));} }
  { float x=b+.1f,y=3.35f; ctLedge(m,w,x-.02f,x+.02f,y+.38f,y+.42f,0,1.2f,M_METAL,rgb(50,50,52)); ctBoxW(m,w,x,y,.72f,{.07f,.32f,.46f},M_EMISSIVE,rgb(206,44,40)); ctText(m,w.P(x+.1f,y+.02f,.72f),w.r,.27f,rgb(255,246,226),"SPÄTI",M_EMISSIVE,.8f); ctText(m,w.P(x-.1f,y+.02f,.72f),-w.r,.27f,rgb(255,246,226),"SPÄTI",M_EMISSIVE,.8f); }
  static const uint32_t ac[4]={rgb(60,84,70),rgb(128,48,42),rgb(176,164,138),rgb(62,66,84)}; bool str=r.f()<.35f; ctAwning(m,w,a,d0-.12f,2.45f,2.9f,.24f,1.25f,60+r.i(4),str?0:ac[r.i(4)]);
  const uint32_t cc[6]={rgb(150,40,36),rgb(40,78,56),rgb(190,148,56),rgb(40,62,104),rgb(98,60,36),rgb(176,92,40)}; for(int k=0;k<2;k++){ int hg=k?2:4; float x=a+.3f+k*.46f; for(int j=0;j<hg;j++){ float y=g+.15f+j*.3f; m.box(w.P(x+r.r(-.02f,.02f),y,.36f),{.2f,.14f,.15f},yaw+r.r(-.06f,.06f),M_STEEL_PAINT,cc[(k*2+j/2+seed%3)%6]); ctQ(m,w,x-.08f,x+.08f,y+.03f,y+.09f,.53f,M_FLAT,rgb(24,20,18)); }
    for(int q=0;q<3;q++)m.box(w.P(x-.12f+q*.12f,g+hg*.3f+.05f,.36f),{.03f,.07f,.03f},yaw,M_CARGLASS,rgb(86,52,22)); } { v3 q=w.P(a+.53f,0,.36f); mapSolid({q.x,q.z},{.45f,.17f},yaw,0,1.f,M_FLAT); }
  if(d0-a>2.4f){ float x=d0-.42f; ctBoxW(m,w,x,g+.5f,.3f,{.28f,.5f,.14f},M_STEEL_PAINT,rgb(64,66,70)); ctSign(m,w,x-.26f,x+.26f,g+.06f,g+.98f,.455f,58); v3 q=w.P(x,0,.3f); mapSolid({q.x,q.z},{.28f,.14f},yaw,0,1.1f,M_METAL); }
  if(W<4.4f)return;
  uint32_t wood=rgb(206,160,104),leg=rgb(48,62,52); float cs=a+1.f,hl=.95f; auto plank=[&](float o,float y,float hz){ ctBoxW(m,w,cs,g+y,o,{hl,.022f,hz},M_WOOD,wood); for(int e=-1;e<=1;e+=2)ctBoxW(m,w,cs+e*.72f,g+y*.5f,o,{.02f,y*.5f-.02f,hz*.75f},M_METAL,leg); v3 q=w.P(cs,0,o); mapSolid({q.x,q.z},{hl,hz},yaw,0,g+y+.022f,M_WOOD); };
  plank(1.35f,.46f,.13f); plank(1.85f,.76f,.24f); plank(2.35f,.46f,.13f); for(float o:{1.22f,1.48f,2.22f,2.48f})mapRail(w.P(cs-hl,g+.482f,o),w.P(cs+hl,g+.482f,o)); mapRail(w.P(cs-hl,g+.782f,2.09f),w.P(cs+hl,g+.782f,2.09f));
  for(int k=0;k<3;k++){ v3 q=w.P(cs-.6f+k*.5f,g+.782f,1.78f+(k&1)*.15f); uint32_t gc=k&1?rgb(40,84,44):rgb(92,54,24); m.cyl(q,.032f,.032f,.15f,6,M_CARGLASS,gc,false); m.cyl(q+v3{0,.15f,0},.03f,.013f,.09f,6,M_CARGLASS,gc); } }
static CtW ctKioskGeo(v2 c,float yaw,v2*k){ v3 f=yawFwd(yaw),r=yawRight(yaw); float hx=2.75f,hz=1.6f; v2 F{f.x,f.z},R{r.x,r.z}; k[0]=c+F*hz+R*hx;k[1]=c+F*hz-R*hx;k[2]=c-F*hz-R*hx;k[3]=c-F*hz+R*hx; if(ctArea(k,4)<0)std::reverse(k,k+4); int fr=0;float bd=-9;for(int i=0;i<4;i++){float d=dot(ctWall(k[i],k[(i+1)%4]).n,f);if(d>bd){bd=d;fr=i;}} v2 q[4]; for(int i=0;i<4;i++)q[i]=k[(i+fr)%4]; for(int i=0;i<4;i++)k[i]=q[i]; return ctWall(k[0],k[1]); }
static void ctKiosk(Mesh&m,v2 c,float yaw,const char*name,uint32_t seed){
  v2 k[4]; CtW f=ctKioskGeo(c,yaw,k); float a,b; ctSpRange(f,f.L*.5f,a,b); for(int i=0;i<4;i++){ CtW w=ctWall(k[i],k[(i+1)%4]); if(!i)ctHole={a,b,2.9f}; ctPlain(m,w,0,3.7f,M_STEEL_PAINT,rgb(92,104,96)); ctHole={0,0,0}; if(i){Rng r{seed+i};ctGraffiti(m,w,w.L*.5f,r);} } ctPolyCap(m,k,4,3.7f,M_ROOF_BITUMEN,ctWhite); mapSolid(c,{2.75f,1.6f},yaw,0,3.7f,M_METAL); ctSpaeti(m,f,f.L*.5f,name,seed); }

struct CtSp{CtW w;float s,yaw;bool kiosk,ok;};
static void ctGather(v2 c,float R,float pad){ mapNear(c,R+pad,ctB,ctR,ctA,ctN); ctBox.clear(); ctSeg.clear();
  for(int i:ctB){ const Bld&B=gMap.b[i]; if(B.n<3)continue; CtBB b{i,B.p[0],B.p[0],ctCentroid(B.p,B.n)}; for(int k=1;k<B.n;k++){b.lo.x=std::min(b.lo.x,B.p[k].x);b.lo.y=std::min(b.lo.y,B.p[k].y);b.hi.x=std::max(b.hi.x,B.p[k].x);b.hi.y=std::max(b.hi.y,B.p[k].y);} ctBox.push_back(b); }
  for(int i:ctR){ const Road&r=gMap.r[i]; if(r.kind>RD_SERVICE||r.tunnel)continue; for(int k=0;k+1<r.n;k++)ctSeg.push_back({r.p[k],r.p[k+1],r.width,r.kind}); } }
static CtSp ctPlace(int idx,int*bo=nullptr,int*eo=nullptr){ v2 p=gMap.n[idx].p; CtSp o{}; int b=-1,e=0; o.ok=true; if(ctNearWall(p,15,b,e,o.s,o.w)){ if(bo){*bo=b;*eo=e;} return o; }
  float best=1e9f; v2 bp=p+v2{0,1}; for(auto&g:ctSeg){v2 q;float d=ctDistSeg(p,g.a,g.b,&q);if(d<best){best=d;bp=q;}} v2 d=bp-p; o.kiosk=true; o.yaw=len(d)>.1f?yawOf({d.x,0,d.y}):0; v2 k[4]; o.w=ctKioskGeo(p,o.yaw,k); o.s=o.w.L*.5f; return o; }
bool citySpaetiDoor(int idx,v3&p,float&yaw){ struct E{v3 p;float yaw;int8_t st;}; static std::vector<E> c; static int map=-1; if(map!=gMapId||c.size()!=gMap.n.size()){map=gMapId;c.assign(gMap.n.size(),E{});} if(idx<0||idx>=(int)c.size()||gMap.n[idx].kind!=ND_SPAETI)return false;
  E&e=c[idx]; if(!e.st){ ctGather(gMap.n[idx].p,40,60); CtSp s=ctPlace(idx); float a,b; ctSpRange(s.w,s.s,a,b); e.p=s.w.P(ctDoorS(a,b),.12f,1.25f); e.yaw=yawOf(-s.w.n); e.st=1; } p=e.p; yaw=e.yaw; return true; }

void cityTile(Mesh&m,v2 lo,v2 hi,v3 origin,int lod){
  (void)origin; ctStart=m.i.size(); v2 c=(lo+hi)*.5f; float R=len(hi-lo)*.5f; ctGather(c,R,lod?40:80); ctShops.clear(); auto own=[&](v2 p){return p.x>=lo.x&&p.x<hi.x&&p.y>=lo.y&&p.y<hi.y;};
  if(lod){ for(auto&b:ctBox)if(own(b.c)&&!ctSkip(b.i))ctBuilding(m,b.i,1); return; }
  static std::vector<std::pair<int,CtSp>> sp; sp.clear();
  for(int pass=0;pass<2;pass++)for(int i:ctN){ const Node&n=gMap.n[i]; bool S=n.kind==ND_SPAETI; if(pass==0?!S:(n.kind!=ND_SHOP&&n.kind!=ND_CAFE))continue; if(n.p.x<lo.x-60||n.p.x>hi.x+60||n.p.y<lo.y-60||n.p.y>hi.y+60)continue; int b=-1,e=0;
    if(S){ CtSp s=ctPlace(i,&b,&e); if(b>=0)ctShops.push_back({b,e,s.s,n.name,2}); if(own(n.p))sp.push_back({i,s}); } else { float s; CtW w; if(ctNearWall(n.p,15,b,e,s,w))ctShops.push_back({b,e,s,n.name,(uint8_t)(n.kind==ND_CAFE?1:0)}); } }
  static std::vector<std::pair<float,int>> ord; ord.clear(); for(auto&b:ctBox)if(own(b.c)&&!ctSkip(b.i)){ const Bld&B=gMap.b[b.i]; float d=60; for(auto&g:ctSeg)if(g.k<=RD_STREET)for(int k=0;k<B.n;k++)d=std::min(d,ctDistSeg(B.p[k],g.a,g.b)-g.w*.5f); ord.push_back({d,b.i}); }
  std::sort(ord.begin(),ord.end()); for(auto&b:ord)ctBuilding(m,b.second,0);
  for(auto&q:sp){ const Node&n=gMap.n[q.first]; const char*nm=n.name>=0&&gMap.str[n.name]?gMap.str+n.name:"SPÄTI"; uint32_t seed=hash2(q.first,31); if(q.second.kiosk)ctKiosk(m,n.p,q.second.yaw,nm,seed); else ctSpaeti(m,q.second.w,q.second.s,nm,seed); } }
