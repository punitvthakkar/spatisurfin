static int stSeasonNow(){
  if(gWorld.leaf<.22f)return 0;
  if(gWorld.autumn>.4f)return 3;
  return gWorld.leaf<.8f&&gWorld.month<7?1:2;
}

enum VegKind{VG_LINDEN,VG_LINDEN_TALL,VG_PLANE,VG_OAK,VG_CHESTNUT,VG_BIRCH,VG_MAPLE,VG_POPLAR,VG_PINE,VG_SHRUB,VG_REED};
enum VegLod{VL_NEAR,VL_MID,VL_FAR,VL_HORIZON};
const int VG_KINDS=VG_REED+1,VG_LODS=VL_HORIZON+1;
struct VegSpec{float height,radius,crownFrom,peak,fork,rise,droop,lobe; int leaders,lobes,cards,cell; float card; uint8_t barkMat; uint32_t bark,leaf;};
static const VegSpec vgSpec[VG_KINDS]={
  {15.f,4.6f,.32f,.36f,.30f,.75f,.10f,.37f,4,21,1120,0,1.04f,M_BARK,rgb(212,206,182),rgb(206,226,190)},
  {18.f,4.9f,.32f,.42f,.34f,.85f,.10f,.36f,3,23,1220,0,1.08f,M_BARK,rgb(204,200,180),rgb(200,224,196)},
  {17.5f,6.3f,.34f,.45f,.25f,.55f,.05f,.35f,4,20,1240,1,1.30f,M_BARK,rgb(236,222,182),rgb(212,224,176)},
  {16.f,6.8f,.27f,.40f,.22f,.35f,.0f,.355f,5,22,1300,3,1.24f,M_BARK,rgb(186,180,158),rgb(214,220,170)},
  {14.5f,5.2f,.28f,.38f,.28f,.50f,.18f,.385f,3,19,1060,1,1.24f,M_BARK,rgb(196,188,164),rgb(196,220,180)},
  {14.5f,3.1f,.28f,.32f,.90f,1.0f,.65f,.33f,1,22,840,0,.78f,M_PLASTER,rgb(234,238,248),rgb(224,230,172)},
  {14.f,4.8f,.30f,.42f,.27f,.60f,.06f,.385f,4,19,1060,1,1.14f,M_BARK,rgb(206,200,178),rgb(216,228,182)},
  {21.f,2.3f,.09f,.30f,.92f,2.6f,-.30f,.44f,1,22,980,0,.90f,M_BARK,rgb(202,198,178),rgb(204,222,184)},
  {17.f,3.7f,.62f,.42f,.80f,.30f,.0f,.50f,2,13,980,3,1.05f,M_BARK,rgb(200,164,134),rgb(176,206,186)},
  {2.3f,1.5f,.10f,.45f,.0f,.60f,.05f,.42f,1,9,340,3,.66f,M_BARK,rgb(180,170,146),rgb(212,222,178)},
  {1.9f,1.f,0,0,0,0,0,0,0,0,0,0,0,M_BLADE,0,0}};
#ifdef RD_HQ
static const float vgRange[VG_LODS]={28,90,340,3000};
static const float vgTurfRange=60,vgFieldRange=300,vgWoodStep=7.f;
static const int vgBlades=10400,vgCellsPerFrame=3,vgBarkSides=5;
static const float vgLeafShare=1;
#else
static const float vgRange[VG_LODS]={17,60,190,900};
static const float vgTurfRange=22,vgFieldRange=130,vgWoodStep=9.5f;
static const int vgBlades=4200,vgCellsPerFrame=1,vgBarkSides=4;
static const float vgLeafShare=.5f;
#endif

struct VegPath{v3 p[13]; float r[13]; int n;};
static v3 vgAt(const VegPath&l,float t){float x=saturate(t)*(l.n-1);int i=std::min((int)x,l.n-2);return lerp(l.p[i],l.p[i+1],x-i);}
static v3 vgDir(const VegPath&l,float t){int i=std::min((int)(saturate(t)*(l.n-1)),l.n-2);return norm(l.p[i+1]-l.p[i]);}
static VegPath vgCurve(Rng&g,v3 a,v3 b,v3 bow,float wobble,float r0,float r1,int n){
  VegPath l{}; l.n=n;
  for(int i=0;i<n;i++){
    float t=(float)i/(n-1),k=4*t*(1-t);
    v3 jitter{g.r(-1,1),g.r(-.6f,.6f),g.r(-1,1)};
    l.p[i]=lerp(a,b,t)+bow*k+jitter*(wobble*k);
    l.r[i]=lerp(r0,r1,powf(t,.8f));
  }
  return l;
}
static uint32_t vgBark(int species,v3 p,v3 n,float H,uint32_t base){
  auto pick=[&](float s,float t){return hash2((int)floorf(p.x*s+p.z*s*.6f+40+.5f*sinf(p.y*3)),(int)floorf(p.y*t+.4f*sinf(p.x*9+p.z*7))+97*species);};
  if(species==VG_PLANE){static const uint32_t scale[5]={rgb(236,226,184),rgb(218,208,162),rgb(170,166,118),rgb(186,166,134),rgb(142,132,100)}; return shade(scale[pick(5,3.2f)%5],.80f+.2f*saturate(p.y/2));}
  if(species==VG_BIRCH){ if(pick(3,9)%5==0||p.y<.9f&&pick(6,4)%2)return rgb(92,86,80); return shade(base,.9f+.1f*(pick(4,5)%8)/7.f); }
  if(species==VG_PINE){ const float up=smoothstep(.30f,.55f,p.y/H); return shade(rgb((int)lerp(180,240,up),(int)lerp(156,156,up),(int)lerp(130,96,up)),.86f+.2f*(pick(6,3)%8)/7.f); }
  const uint32_t c=shade(base,.82f+.26f*(pick(5,2.4f)%8)/7.f); const float moss=saturate(-n.z*1.2f)*(1-smoothstep(.6f,2.8f,p.y))*.62f; if(moss<.05f||species>=VG_SHRUB)return c;
  auto mix=[&](int s,int to){return (int)lerp((float)(c>>s&255),(float)to,moss);}; return rgb(mix(0,112),mix(8,124),mix(16,62));
}
static void vgTube(Mesh&m,v3 base,const VegPath&l,int sides,int species,float H,float flare,int swayFrom){
  const VegSpec&sp=vgSpec[species]; const bool thin=stSeasonNow()==0&&l.r[0]<.115f&&sp.barkMat==M_BARK; uint32_t k=(uint32_t)m.v.size(); float along=0; v3 ref{.31f,.2f,.93f};
  for(int i=0;i<l.n;i++){
    v3 d=norm(l.p[std::min(i+1,l.n-1)]-l.p[std::max(i-1,0)]),x=norm(cross(fabsf(dot(ref,d))>.96f?v3{1,0,0}:ref,d)),y=cross(d,x);
    if(i)along+=len(l.p[i]-l.p[i-1]);
    float lobe=flare*powf(saturate(1-l.p[i].y/1.1f),2.2f);
    for(int s=0;s<=sides;s++){
      float t=2*PI*(s%sides)/sides; v3 n=x*cosf(t)+y*sinf(t),q=l.p[i]+n*(l.r[i]*(1+lobe*(.55f+.75f*powf(.5f+.5f*sinf(t*4+1),2))+(sides>7?.05f*sinf(t*3+l.p[i].y*2.1f):0)));
      m.vert(base+q,n,thin?M_FLAT:sp.barkMat,species==VG_BIRCH&&l.r[0]<.12f?rgb(104,84,76):shade(vgBark(species,q,n,H,sp.bark),thin?.21f:1.f),{2*PI*s/sides*std::max(l.r[0],.05f),along},(uint8_t)clampf(150+100*saturate(l.p[i].y*.7f),0,250),i>=swayFrom);
    }
  }
  for(int i=0;i+1<l.n;i++)for(int s=0;s<sides;s++){
    uint32_t q=k+i*(sides+1)+s,u=q+sides+1;
    m.tri(q,q+1,u+1);m.tri(q,u+1,u);
  }
}

static const v2 vgGold{0.2383f,0.6973f},vgNeedle{0.6387f,0.6387f};
struct VegCrown{v3 centre,half;};
struct VegLobe{v3 c,h; bool inner;};
static float vgDepth(v3 p,v3 c,v3 h){v3 o=p-c;return len(v3{o.x/h.x,o.y/h.y,o.z/h.z});}
static void vgCluster(Mesh&m,v3 base,const VegCrown&c,const VegLobe&b,v3 p,v3 face,float s,float roll,int cell,uint32_t col,float light,bool dome=false){
  v3 x=norm(cross(fabsf(face.y)>.94f?v3{.3f,0,1}:v3{0,1,0},face)),y=cross(face,x),r=(x*cosf(roll)+y*sinf(roll))*(s*.5f),u=(y*cosf(roll)-x*sinf(roll))*(s*.5f);
  v2 a,e; leafUV(cell,a,e); if(hash2((int)(p.x*64),(int)(p.z*64))&1)std::swap(a.x,e.x);
  const float edge=dome?.15f:.17f,bow=dome?.09f:-.03f; const v3 q[5]={p-r-u-face*(s*edge),p+r-u-face*(s*bow),p+r+u-face*(s*edge),p-r+u-face*(s*bow),p+face*(s*.17f)}; const uint32_t k=(uint32_t)m.v.size(); const int n=dome?5:4;
  for(int i=0;i<n;i++){
    v3 o=q[i]-c.centre,l=q[i]-b.c,big=norm(v3{o.x/c.half.x,o.y/c.half.y*.9f+.12f,o.z/c.half.z}),nn=norm(norm(v3{l.x/b.h.x,l.y/b.h.y+.10f,l.z/b.h.z})*.46f+big*.54f);
    const float deep=smoothstep(.42f,1.02f,vgDepth(q[i],c.centre,c.half)),under=smoothstep(-.9f,.55f,l.y/b.h.y),high=saturate(.5f+.5f*o.y/c.half.y);
    m.vert(base+q[i],nn,M_LEAF,col,i==4?(a+e)*.5f:v2{i==1||i==2?e.x:a.x,i>1?e.y:a.y},(uint8_t)clampf((b.inner?34:44+210*(.24f+.76f*deep)*(.56f+.44f*under)*(.80f+.20f*high))*light*(i==4?1.08f:1),22,255),1);
  }
  if(dome)for(int i=0;i<4;i++)m.tri(k+i,k+(i+1)%4,k+4); else {m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);}
}
static void vgTuft(Mesh&m,v3 p,v3 d,float s,int needles,uint32_t col,uint8_t ao,float wide){
  v3 x=norm(cross(fabsf(d.y)>.9f?v3{1,0,0}:v3{0,1,0},d)),y=cross(d,x);
  for(int i=0;i<needles;i++){float a=i*2.39996f+p.x*7,w=.35f+.75f*((i*5)%needles)/needles; v3 e=norm(d*(1.15f-w*.6f)+(x*cosf(a)+y*sinf(a))*w),z=norm(cross(e,d+v3{.01f,0,.02f}))*(s*wide),n=norm(d+v3{0,.4f,0});
    uint32_t k=m.vert(p-z,n,M_LEAF,col,vgNeedle-v2{.01f,0},ao*3/4,1);m.vert(p+z,n,M_LEAF,col,vgNeedle+v2{.01f,0},ao*3/4,1);m.vert(p+e*s,n,M_LEAF,col,vgNeedle+v2{0,.012f},ao,1);m.tri(k,k+1,k+2);}
}
static void vgTwig(Mesh&m,v3 base,v3 a,v3 b,float w,uint8_t mat,uint32_t col,float end=0){
  v3 d=norm(b-a),x=norm(cross(d,fabsf(d.y)>.9f?v3{1,0,0}:v3{.3f,1,.2f})),n=norm(cross(x,d));
  uint32_t k=m.vert(base+a-x*w,n,mat,col,{0,0},215,1); m.vert(base+a+x*w,n,mat,col,{.05f,0},215,1); m.vert(base+b+x*(w*end),n,mat,col,{.02f,1},235,1); m.tri(k,k+1,k+2);
  if(end>0){m.vert(base+b-x*(w*end),n,mat,col,{0,1},235,1);m.tri(k,k+2,k+3);}
}
static void vgHangingLeaf(Mesh&m,v3 p,float yaw,float s){
  const v2 c=vgGold; const v3 r{cosf(yaw)*s*.36f,0,sinf(yaw)*s*.36f},n=norm(v3{-sinf(yaw),.5f,cosf(yaw)}); const uint32_t col=rgb(206,166,120);
  uint32_t k=m.vert(p,n,M_LEAF,col,c,220,1);m.vert(p+r-v3{0,s*.55f,0},n,M_LEAF,col,c+v2{.012f,.006f},220,1);m.vert(p-v3{0,s,0}+r*.3f,n,M_LEAF,col,c+v2{0,.014f},200,1);m.vert(p-r-v3{0,s*.5f,0},n,M_LEAF,col,c+v2{-.012f,.006f},220,1);m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);
}
static float vgEnvelope(float t,float peak){
  if(t<peak)return lerp(.62f,1.f,sqrtf(saturate(t/peak)));
  float u=(t-peak)/(1.06f-peak); return sqrtf(std::max(0.f,1-u*u));
}
static void vgGrow(Mesh&m,v3 base,float H,float R,int species,uint32_t seed,int lod,bool caster=false){
  const VegSpec&s=vgSpec[species]; const int season=species==VG_PINE?2:stSeasonNow(); const bool shrub=species==VG_SHRUB,near=lod==VL_NEAR;
  const float from=H*s.crownFrom,span=H-from,r0=shrub?.035f:.07f+H*.0092f; const VegCrown crown{{0,from+span*.48f,0},{R*1.02f,span*.54f,R*1.02f}};
  Rng g{hash2((int)seed,species*31+7)};
  std::vector<VegLobe> lobes;
  for(int i=0;i<s.lobes;i++){
    Rng q{hash2((int)seed*977+i,species+101)}; const float f=(i+.5f)/s.lobes,t=.05f+.90f*powf(f,.9f),yaw=i*2.39996f+q.r(-.4f,.4f),rl=R*s.lobe*(1.16f-.42f*f)*q.r(.80f,1.16f),flat=species==VG_PINE?.34f:species==VG_POPLAR?1.7f:species==VG_BIRCH?q.r(1.05f,1.45f):q.r(.60f,.90f);
    const float out=std::max(0.f,R*vgEnvelope(t,s.peak)*q.r(.84f,1.06f)-rl*.72f); v3 c{cosf(yaw)*out,from+span*t-s.droop*out*.35f,sinf(yaw)*out}; c.y=clampf(c.y,from+rl*flat*.35f,std::max(from+rl*.4f,H-rl*flat*.8f)); lobes.push_back({c,{rl,rl*flat,rl},false});
  }
  const size_t outer=lobes.size();
  if(species!=VG_PINE)for(int i=0;i<2;i++){float t=.32f+.28f*i,r=R*vgEnvelope(t,s.peak);lobes.push_back({{0,from+span*t,0},{r*.5f,span*.16f,r*.5f},true});}
  const float F=H*s.fork; VegPath trunk{},lead[5]; int leads=0;
  if(!shrub){
    trunk=vgCurve(g,{0,-.12f,0},{g.r(-.35f,.35f),F,g.r(-.35f,.35f)},{g.r(-.16f,.16f),0,g.r(-.16f,.16f)},H*.004f,r0*1.12f,r0*(s.leaders>1?.86f:.24f),7); trunk.p[1]=lerp(trunk.p[0],trunk.p[1],.35f); trunk.r[1]=r0*1.06f;
    if(s.leaders>1)for(int i=0;i<s.leaders;i++){ const float yaw=i*2*PI/s.leaders+g.r(-.35f,.35f),top=H*g.r(.76f,.92f)-(i?H*.05f:0),out=R*g.r(.26f,.46f)*(i?1.f:.4f); const v3 a=vgAt(trunk,.96f),b{cosf(yaw)*out,top,sinf(yaw)*out}; lead[leads++]=vgCurve(g,a,b,v3{cosf(yaw),-.25f,sinf(yaw)}*(R*.09f),H*.012f,r0*g.r(.62f,.76f),r0*.22f,6); }
    else lead[leads++]=trunk;
    if(lod<VL_FAR){ VegPath t=trunk; if(near){t.n=13;for(int i=0;i<13;i++){const float u=powf(i/12.f,1.7f),x=u*6;const int j=std::min((int)x,5);t.p[i]=vgAt(trunk,u);t.r[i]=lerp(trunk.r[j],trunk.r[j+1],x-j);} if(s.leaders>1){t.p[12].y+=r0*1.2f;t.r[12]*=.40f;}} vgTube(m,base,t,near?species==VG_PLANE?16:12:6,species,H,near?.55f:.25f,s.leaders>1?19:near?9:4); if(s.leaders>1)for(int i=0;i<leads;i++)vgTube(m,base,lead[i],near?7:4,species,H,0,2); }
    else if(lod==VL_FAR){ VegPath stub=trunk; stub.n=2; stub.p[1]=vgAt(trunk,1); stub.r[0]=r0*1.02f; stub.r[1]=trunk.r[6]*.9f; vgTube(m,base,stub,4,species,H,0,9); if(season==0&&s.leaders>1)for(int i=0;i<leads;i++)vgTwig(m,base,lead[i].p[0],lead[i].p[5],r0*.7f,s.barkMat,s.bark); }
    else if(season==0)vgTwig(m,base,{0,0,0},{0,H*.9f,0},r0*1.3f,s.barkMat,s.bark);
  }
  if(near&&species==VG_BIRCH)for(int i=0;i<90;i++){
    Rng q{hash2(i,5147)}; const float t=i<14?q.r(.02f,.09f):q.r(.08f,.86f),a=q.r(0,2*PI),x=t*6; const int j=std::min((int)x,5); const float r=lerp(trunk.r[j],trunk.r[j+1],x-j)*1.03f+.014f,w=i<14?q.r(.25f,.5f):q.r(.30f,.85f),h=i<14?q.r(.06f,.16f):q.r(.022f,.055f); const v3 c=vgAt(trunk,t); auto P=[&](float s,float y){return base+c+v3{cosf(a+s*w)*r,y*h,sinf(a+s*w)*r};}; const v3 n{cosf(a),0,sinf(a)}; const uint32_t col=rgb(58,54,52);
    const uint32_t k=m.vert(P(-1,0),n,M_FLAT,col,{0,0},230); m.vert(P(0,1),n,M_FLAT,col,{0,0},230); m.vert(P(1,0),n,M_FLAT,col,{0,0},230); m.vert(P(0,-1),n,M_FLAT,col,{0,0},230); m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);
  }
  const uint32_t twigCol=species==VG_BIRCH?rgb(58,42,38):species==VG_PLANE?rgb(78,68,54):shade(s.bark,.25f); const uint8_t twigMat=M_FLAT;
  if(lod<VL_HORIZON)for(size_t i=0;i<outer;i++){
    Rng q{hash2((int)seed*353+(int)i,species+7)}; const VegLobe&b=lobes[i]; v3 root{q.r(-.12f,.12f),0,q.r(-.12f,.12f)}; float thick=r0;
    if(!shrub){ int best=0; float far=1e9f; for(int k=0;k<leads;k++){v3 e=lead[k].p[4]-b.c;float d=e.x*e.x+e.z*e.z;if(d<far){far=d;best=k;}}
      const VegPath&l=lead[best]; const float out=len(v2{b.c.x,b.c.z}),want=std::max(b.c.y-out*s.rise-b.h.y*.3f,s.leaders==1?from*.80f+(float)(i%5)*H*.022f:F*.7f); float t=0; while(t<.93f&&vgAt(l,t).y<want)t+=.04f; if(s.leaders==1)t=std::max(t,from*.75f/F); root=vgAt(l,t); const int j=std::min((int)(t*(l.n-1)),l.n-2); thick=std::max(.028f,l.r[j]*(s.leaders==1?.36f:.60f)); }
    const float L=len(b.c-root); if(L<.1f)continue; VegPath limb=vgCurve(q,root,b.c,v3{0,L*(species==VG_POPLAR?-.05f:.10f),0},L*.05f,thick,std::max(.022f,thick*.36f),near?6:4);
    if(lod<VL_FAR){if(season==0||!(i&1)||near)vgTube(m,base,limb,near?vgBarkSides:3,species,H,0,shrub?2:0);} else if(season==0||species==VG_PINE)vgTwig(m,base,limb.p[0],limb.p[caster?2:3],std::max(thick,.05f),s.barkMat,s.bark);
    const int subs=caster?0:species==VG_PINE?(near?6:3):season?(near?4:0):near?8:5;
    for(int k=0;k<subs;k++){
      const float a=k*2.39996f+i*1.3f,up=lerp(-.5f,1.f,(k+.5f)/subs); v3 dir=norm(v3{cosf(a)*sqrtf(1-up*up*.9f),up,sinf(a)*sqrtf(1-up*up*.9f)}+norm(limb.p[limb.n-1]-limb.p[limb.n-2])*.35f); const float at=.42f+.58f*((k*3)%subs+.5f)/subs; const v3 p=vgAt(limb,at);
      v3 e=b.c+v3{dir.x*b.h.x,dir.y*b.h.y,dir.z*b.h.z}*q.r(.86f,1.08f); if(species==VG_BIRCH)e.y-=b.h.y*.5f; const float l=len(e-p); VegPath sub=vgCurve(q,p,e,v3{0,l*(species==VG_BIRCH?.22f:.08f),0},l*.07f,std::max(.020f,thick*.36f),.017f,3);
      if(near)vgTube(m,base,sub,3,species,H,0,0); else vgTwig(m,base,p,e,lod==VL_MID?.030f:.05f,twigMat,twigCol,lod==VL_MID?.7f:0);
      if(season)continue;
      const int twigs=near?6:lod==VL_MID?4:0;
      for(int c=0;c<twigs;c++){
        const float u=.25f+.75f*(c+.5f)/twigs; const v3 o=vgAt(sub,u),along=vgDir(sub,u),across=norm(cross(along,v3{q.r(-1,1),.6f,q.r(-1,1)})); v3 w=norm(along+across*((c&1?1.f:-1.f)*q.r(.6f,1.1f))+v3{0,.22f-s.droop*1.7f,0}); const float tl=b.h.x*q.r(.34f,.60f)*(1.15f-.4f*u); const v3 tip=o+w*tl;
        vgTwig(m,base,o,tip,near?.015f:.024f,twigMat,twigCol,.55f); if(!near)continue;
        for(int z=0;z<2;z++){const v3 a2=lerp(o,tip,.25f+.35f*z),w2=norm(w+norm(cross(w,v3{q.r(-1,1),.5f,q.r(-1,1)}))*((z&1)?.85f:-.85f)+v3{0,.2f-s.droop*1.6f,0});vgTwig(m,base,a2,a2+w2*(tl*q.r(.36f,.56f)),.0125f,twigMat,twigCol);}
        if(hash2((int)i*64+k*8+c,species)%(species==VG_OAK?5:22)==0)vgHangingLeaf(m,base+tip,q.r(0,2*PI),q.r(.09f,.14f));
        if(species==VG_PLANE&&(k+c)%7==0){const v3 h=tip-v3{0,.12f,0};v2 ball[3]={{0,0},{.024f,.022f},{0,.044f}};vgTwig(m,base,tip,h,.008f,twigMat,twigCol);m.lathe(base+h-v3{0,.04f,0},ball,3,4,s.barkMat,rgb(150,122,84));}
      }
    }
  }
  if(near&&!shrub&&season==3)for(int i=0;i<90;i++){
    Rng q{hash2(i,species*7+61)}; const v2 c=vgGold+v2{q.r(-.03f,.03f),q.r(-.03f,.03f)}; const float t=q.r(0,2*PI),d=.35f+2.1f*q.f()*q.f(),y=q.r(0,2*PI),z=q.r(.05f,.085f); const v3 o{cosf(t)*d,q.r(.025f,.05f),sinf(t)*d},x{cosf(y)*z,q.r(-.3f,.3f)*z,sinf(y)*z},w{-sinf(y)*z*.6f,0,cosf(y)*z*.6f}; const uint32_t col=q.i(2)?rgb(230,200,150):rgb(210,170,130),k=m.vert(base+o-x,{0,1,0},M_LEAF,col,c+v2{-.025f,0},235);
    m.vert(base+o+w,{0,1,0},M_LEAF,col,c+v2{0,.015f},235);m.vert(base+o+x,{0,1,0},M_LEAF,col,c+v2{.025f,0},235);m.vert(base+o-w,{0,1,0},M_LEAF,col,c+v2{0,-.015f},235);m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);
  }
  if(season==0)return;
  if(species==VG_PINE&&lod<VL_FAR){
    static const uint32_t needle[4]={rgb(150,214,190),rgb(170,220,180),rgb(140,206,196),rgb(186,220,170)}; const int per=near?(int)(s.cards*vgLeafShare/outer):26;
    for(size_t i=0;i<outer;i++)for(int k=0;k<per;k++){
      Rng q{hash2((int)i*512+k,71)}; const VegLobe&b=lobes[i]; const float y=1-1.5f*(k+.5f)/per,a=k*2.39996f,w=sqrtf(std::max(0.f,1-y*y)); const v3 d{cosf(a)*w,y,sinf(a)*w},p=b.c+v3{d.x*b.h.x,d.y*b.h.y,d.z*b.h.z}*sqrtf(q.r(.25f,1.f));
      vgTuft(m,base+p,norm(v3{d.x*.8f,.55f+.4f*y,d.z*.8f}),q.r(.24f,.38f)*(near?1/sqrtf(vgLeafShare):2.1f),near?6:4,needle[q.i(4)],(uint8_t)(100+120*saturate(.45f+.55f*y)),near?.06f:.11f);
    }
    return;
  }
  float area=0; for(const VegLobe&b:lobes)area+=b.h.x*b.h.y*(b.inner?.35f:1.f);
  const float share=lod<VL_FAR?vgLeafShare:1,total=near?s.cards*share:lod==VL_MID?s.cards*.22f*share:lod==VL_FAR?72:5,grow=near?1/sqrtf(share):lod==VL_MID?1.90f/sqrtf(share):1;
  int serial=0; if(lod==VL_HORIZON){ const VegLobe whole{crown.centre,crown.half,false}; for(int i=0;i<5;i++){const float a=i*2.39996f;const v3 d=norm(v3{cosf(a),i==4?.9f:.12f,sinf(a)});vgCluster(m,base,crown,whole,crown.centre+v3{d.x*R*.22f,(i-1.8f)*span*.12f,d.z*R*.22f},d,std::max(R*1.9f,span*.72f),0,season==3?2:s.cell,s.leaf,1);} return; }
  for(size_t i=0;i<lobes.size();i++){
    const VegLobe&b=lobes[i]; const int n=std::max(1,(int)(total*b.h.x*b.h.y*(b.inner?.35f:1.f)/area+.5f)); const float hue=(hash2((int)i,species*17+3)&255)/255.f;
    for(int k=0;k<n;k++){
      Rng q{hash2((int)i*4096+k,species*5+(int)seed)}; const float y=1-2*(k+.5f)/n,a=k*2.39996f+i,w=sqrtf(std::max(0.f,1-y*y)); const v3 d{cosf(a)*w,y,sinf(a)*w},p=b.c+v3{d.x*b.h.x,d.y*b.h.y,d.z*b.h.z}*(lod==VL_FAR?.72f:(.88f+.17f*sinf(d.x*4.1f+d.y*2.3f+i*1.7f)+.14f*sinf(d.z*5.3f-d.y*3.1f+i*2.9f))*q.r(.84f,1.10f)); serial++;
      if(season==1&&serial%3==2||season==3&&serial%6==5)continue;
      if(!b.inner&&lod<VL_FAR&&y<-.86f)continue; if(!b.inner&&lod<VL_FAR){bool hidden=vgDepth(p,crown.centre,crown.half)<.38f;for(size_t j=0;j<outer&&!hidden;j++)hidden=j!=i&&vgDepth(p,lobes[j].c,lobes[j].h)<.60f;if(hidden)continue;}
      const v3 face=norm(d+(lod==VL_FAR?v3{0,-.62f*d.y,0}:v3{0,(near?-.58f:-.10f)*(1-smoothstep(.1f,.8f,d.y)),0}+norm(v3{p.x,.01f,p.z})*(.75f*smoothstep(.15f,.8f,-d.y)))+v3{q.r(-1,1),q.r(-.8f,.8f),q.r(-1,1)}*(b.inner?.9f:lod==VL_FAR?.22f:near?.42f:.32f)); const float size=lod==VL_FAR?std::max(b.h.x,b.h.y)*1.5f:s.card*q.r(.78f,1.20f)*grow;
      const bool turned=season==3&&(species==VG_OAK||species==VG_PLANE?hue*.6f+q.f()*.4f<.55f:hue*.5f+q.f()*.5f<.78f); const uint32_t leaf=season==3&&!turned?rgb(238,214,120):season==1?rgb(218,244,120):s.leaf;
      vgCluster(m,base,crown,b,p-face*(size*.08f),face,size,q.r(-.65f,.65f),turned?2:s.cell,rgb((int)clampf((leaf&255)*(.94f+.12f*hue),0,255),(int)(leaf>>8&255),(int)clampf((leaf>>16&255)*(1.08f-.18f*q.f()),0,255)),q.r(.84f,1.12f),lod<VL_FAR&&!b.inner&&!shrub);
    }
  }
  if(season==1&&species==VG_CHESTNUT&&lod<VL_FAR)for(size_t i=0;i<outer;i++)for(int k=0;k<(near?6:3);k++){
    const VegLobe&b=lobes[i]; const float a=k*2.39996f+i,w=near?.75f:.6f; const v3 d{cosf(a)*w,.62f,sinf(a)*w},p=base+b.c+v3{d.x*b.h.x,d.y*b.h.y,d.z*b.h.z}*.96f; if(vgDepth(p-base,crown.centre,crown.half)<.6f)continue;
    const v2 bloom[4]={{0,0},{.05f,.04f},{.036f,.13f},{0,.23f}}; m.lathe(p,bloom,4,near?5:3,M_CLOTH,k%3?rgb(238,230,212):rgb(232,206,196));
  }
}
static void vgBlade(Mesh&m,v3 p,float h,float w,float yaw,float lean,uint32_t col,int segments,uint8_t sway=1){
  v3 side{cosf(yaw)*w*.5f,0,sinf(yaw)*w*.5f},fall{-sinf(yaw)*lean*h,0,cosf(yaw)*lean*h},n=norm(v3{-sinf(yaw)*.45f,1,cosf(yaw)*.45f});
  const uint32_t low=shade(col,.80f); uint32_t k=m.vert(p-side,n,M_BLADE,low,{0,0},120); m.vert(p+side,n,M_BLADE,low,{1,0},120);
  if(segments>1){
    v3 c=p+fall*.32f+v3{0,h*.6f,0}; m.vert(c-side*.8f,n,M_BLADE,shade(col,.86f),{0,.6f},205); m.vert(c+side*.8f,n,M_BLADE,shade(col,.86f),{1,.6f},205);
    m.tri(k,k+1,k+3);m.tri(k,k+3,k+2);k+=2;
  }
  uint32_t top=m.vert(p+fall+v3{0,h,0},n,M_BLADE,col,{.5f,1},255,sway); m.tri(k,k+1,top);
}
static void vgFlower(Mesh&m,v3 root,float h,float r,float tilt,uint32_t col,uint32_t eye){
  const uint32_t stem=rgb(112,136,62); const v3 c=root+v3{0,h,0},w{r*.16f,0,r*.10f};
  const uint32_t s=m.vert(root-w,{0,1,0},M_BLADE,stem,{0,0},140); m.vert(root+w,{0,1,0},M_BLADE,stem,{1,0},140); m.vert(c,{0,1,0},M_BLADE,stem,{.5f,.227f},255,1); m.tri(s,s+1,s+2);
  v3 n=norm(v3{tilt,1,tilt*.6f}),x=norm(cross(n,v3{0,0,1}))*r,z=norm(cross(x,n))*r;
  uint32_t k=m.vert(c-n*(r*.45f),n,M_FLAT,shade(col,.7f),{.5f,.9f},215,1);
  for(int i=0;i<6;i++){float a=i*PI/3;m.vert(c+(x*cosf(a)+z*sinf(a))*(i&1?1.f:.8f),n,M_FLAT,col,{.5f,1},255,1);}
  for(int i=0;i<6;i++)m.tri(k,k+1+i,k+1+(i+1)%6);
  v3 up=c-n*(r*.2f); k=m.vert(up+x*.34f,n,M_FLAT,eye,{.5f,1},255,1); m.vert(up-x*.2f+z*.3f,n,M_FLAT,eye,{.5f,1},255,1); m.vert(up-x*.2f-z*.3f,n,M_FLAT,eye,{.5f,1},255,1); m.tri(k,k+1,k+2);
}
static void vgSeedHead(Mesh&m,v3 p,float s,float yaw,uint32_t col){
  for(int i=0;i<2;i++){
    float a=yaw+i*PI*.5f; v3 x{cosf(a)*s*.045f,0,sinf(a)*s*.045f},n=norm(v3{-sinf(a),.8f,cosf(a)});
    uint32_t k=m.vert(p-v3{0,s*.4f,0},n,M_BLADE,shade(col,.8f),{.5f,.9f},220,1); m.vert(p+x,n,M_BLADE,col,{1,1},255,1); m.vert(p+v3{0,s*.6f,0},n,M_BLADE,col,{.5f,1},255,1); m.vert(p-x,n,M_BLADE,col,{0,1},255,1);
    m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);
  }
}
static void vgReeds(Mesh&m,int lod){
  const int step=lod==VL_NEAR?1:lod==VL_MID?2:5;
  for(int i=0;i<64;i+=step){
    Rng g{hash2(i,811)}; float a=g.r(0,2*PI),r=sqrtf(g.f())*.85f,h=g.r(1.1f,1.9f); v3 p{cosf(a)*r,0,sinf(a)*r};
    vgBlade(m,p,h,.028f*sqrtf((float)step),g.r(0,2*PI),g.r(-.28f,.28f),g.f()<.3f?rgb(184,166,104):rgb(108,128,62),lod<VL_FAR?2:1);
    if(i%9==0&&lod<VL_FAR){m.cyl(p,.008f,.006f,h*.98f,3,M_BLADE,rgb(140,132,80),false);m.cyl(p+v3{0,h*.86f,0},.024f,.022f,.17f,5,M_BLADE,rgb(98,64,38));}
  }
}

struct VegPlant{v2 p; float yaw,scale; uint32_t tint; uint8_t kind;};
static std::vector<VegPlant> vgPlanted;
struct VegForest{std::vector<VegPlant> plants; std::vector<m4> at; std::vector<uint32_t> tint; std::vector<uint8_t> bucket; int start[VG_KINDS*VG_LODS+1]; GpuMesh mesh[VG_KINDS][VG_LODS],caster[VG_KINDS]; int season; v2 eye;};
static VegForest vgForest{{},{},{},{},{},{},{},-1,{1e9f,1e9f}};

static float vgLineDist(v2 p,v2 a,v2 b){v2 e=b-a;return len(p-(a+e*saturate(dot(p-a,e)/dot(e,e))));}
static int vgKindAt(v2 p,uint32_t h){
  static const uint8_t city[8]={VG_LINDEN,VG_LINDEN_TALL,VG_LINDEN,VG_PLANE,VG_MAPLE,VG_CHESTNUT,VG_LINDEN,VG_OAK},field[8]={VG_BIRCH,VG_POPLAR,VG_MAPLE,VG_LINDEN,VG_BIRCH,VG_OAK,VG_MAPLE,VG_POPLAR},park[8]={VG_OAK,VG_LINDEN_TALL,VG_PINE,VG_MAPLE,VG_CHESTNUT,VG_BIRCH,VG_PLANE,VG_LINDEN};
  if(gMapId==MAP_TIERGARTEN&&vgLineDist(p,geo(3,52.51265,13.3230),geo(3,52.51630,13.3777))<48)return h&3?VG_LINDEN:VG_LINDEN_TALL;
  const uint8_t*mix=gMapId==MAP_TEMPELHOF?field:gMapId==MAP_TIERGARTEN?park:city; const float patch=gMapId==MAP_TIERGARTEN?34.f:90.f;
  return (h&7)<5?mix[hash2((int)floorf(p.x/patch),(int)floorf(p.y/patch))&7]:mix[h>>5&7];
}
void vegPlant(v2 p,float yaw,float scale,uint32_t tint){ vgPlanted.push_back({p,yaw,gMapId==MAP_TIERGARTEN?scale*1.15f:scale,tint,(uint8_t)vgKindAt(p,hash2((int)(p.x*4),(int)(p.y*4)))}); }

static bool vgGrassAt(v2 p){
  uint8_t mat=M_SLABS; const float y=mapGround(p.x,p.y,.3f,nullptr,&mat); if(mat!=M_GRASS||fabsf(y-.12f)>.02f||inselNoGround(p)||thfGarden(p))return false;
  int c=mpCell(p.x,p.y); for(int k=mpGB.st[c];k<mpGB.st[c+1];k++){const Bld&b=gMap.b[mpGB.it[k]];const v4&q=mpBB[mpGB.it[k]];if(p.x>=q.x&&p.x<=q.z&&p.y>=q.y&&p.y<=q.w&&mpIn(b.p,b.n,p.x,p.y))return false;}
  return true;
}
static bool vgGrassAround(v2 p,float r){ return vgGrassAt(p)&&vgGrassAt(p+v2{r,0})&&vgGrassAt(p-v2{r,0})&&vgGrassAt(p+v2{0,r})&&vgGrassAt(p-v2{0,r}); }
struct VegWood{int16_t x,z;};
static const VegWood vgWoods[]={
  {-9999,234},{-1597,137},{-1616,131},{-1616,118},{-1608,109},{-1331,77},{-1331,81},{-1173,57},{-1172,54},{-487,-23},{-484,0},{-454,-6},{-439,14},{-414,33},{-373,44},{-361,129},{-377,139},{-394,135},{-399,123},{-441,106},{-465,88},{-425,40},{-441,26},{-481,75},{-501,60},{-507,64},{-506,74},{-522,72},{-535,87},{-555,88},{-564,82},{-596,79},{-629,101},{-635,117},{-646,126},{-636,97},{-603,62},{-601,23},{-606,18},{-642,18},{-655,30},{-659,40},{-648,62},{-687,70},{-705,82},{-714,82},{-718,64},{-748,47},{-759,32},{-774,28},{-796,34},{-857,38},{-898,38},{-909,31},{-912,44},{-921,47},{-912,55},{-889,47},{-822,49},{-791,39},{-766,52},{-744,58},{-732,82},{-719,95},{-700,93},{-688,105},{-667,99},{-662,110},{-664,141},{-676,162},{-681,197},{-700,219},{-733,237},{-732,241},{-724,240},{-667,225},{-662,218},{-667,198},{-656,174},{-651,135},{-647,135},{-644,144},{-609,172},{-604,184},{-615,199},{-599,207},{-596,215},{-600,231},{-659,307},{-641,320},{-607,275},{-592,276},{-581,266},{-571,265},{-561,273},{-527,344},{-525,365},{-507,366},{-538,277},{-535,265},{-521,258},{-495,256},{-484,267},{-478,297},{-479,319},{-490,363},{-450,363},{-450,320},{-431,276},{-378,274},{-354,281},{-332,302},{-301,471},{-356,492},{-385,511},{-444,497},{-440,487},{-446,478},{-467,483},{-615,450},{-668,349},{-683,338},{-705,367},{-767,321},{-793,352},{-807,354},{-814,351},{-816,342},{-829,342},{-852,328},{-849,313},{-842,307},{-801,299},{-781,290},{-723,311},{-719,321},{-706,319},{-700,330},{-681,326},{-666,332},{-682,323},{-692,309},{-762,281},{-764,269},{-755,258},{-772,254},{-791,241},{-799,224},{-850,200},{-884,194},{-918,176},{-936,172},{-981,185},{-987,198},{-995,201},{-1039,208},{-1151,207},{-1176,182},{-1196,141},{-1200,98},{-1212,90},{-1225,94},{-1215,121},{-1217,171},{-1210,214},{-1196,223},{-1162,227},{-1154,254},{-1157,266},{-1151,290},{-1131,320},{-1120,327},{-1084,327},{-1054,336},{-1032,329},{-1013,344},{-1022,358},{-1039,366},{-1061,388},{-1063,395},{-1037,390},{-1028,381},{-993,380},{-984,372},{-968,382},{-949,373},{-936,380},{-934,388},{-909,391},{-901,436},{-902,444},{-913,456},{-926,459},{-941,446},{-956,444},{-983,459},{-915,493},{-856,508},{-858,497},{-880,492},{-889,475},{-893,442},{-887,419},{-869,400},{-877,378},{-887,366},{-903,359},{-902,353},{-867,357},{-855,367},{-848,377},{-854,396},{-849,407},{-823,388},{-788,415},{-807,442},{-830,513},{-840,516},{-828,523},{-842,526},{-874,510},{-849,527},{-968,478},{-1153,356},{-1185,322},{-1235,243},{-1308,185},{-1330,156},{-1350,149},{-1350,132},{-1388,120},{-1438,112},{-1475,113},{-1552,129},{-1591,123},
  {-9999,107},{757,-11},{757,-41},{747,-70},{745,-95},{750,-129},{725,-125},{736,7},{743,14},{829,7},{836,10},{830,23},{815,36},{808,53},{795,63},{760,121},{685,81},{695,79},{699,64},{709,59},{708,49},{720,31},{713,1},{725,-20},{719,-88},{722,-101},{711,-136},{705,-134},{705,-119},{715,-110},{711,-88},{717,-77},{721,-31},{707,0},{709,8},{673,-5},{658,7},{651,6},{641,29},{660,15},{665,14},{670,24},{653,43},{652,51},{646,53},{625,49},{333,-110},{1397,-220},{1418,-184},{1439,-169},{1463,-159},{1454,-89},{1404,-97},{1393,-86},{1401,-72},{1394,-62},{1376,-61},{1365,-67},{1356,-55},{1342,-64},{1333,-79},{1321,-81},{1316,-95},{1308,-97},{1302,-95},{1299,-87},{1305,-73},{1295,-68},{1279,-72},{1274,-92},{1281,-150},{1267,-193},{1254,-197},{1249,-186},{1248,-118},{1237,-118},{1249,-101},{1251,-68},{1209,-62},{1195,-55},{1181,-59},{1161,-53},{1115,-55},{1089,-46},{1069,-68},{1059,-70},{1044,-65},{1061,-127},{1070,-135},{1073,-159},{1016,-156},{997,-72},{990,-65},{960,-71},{958,-89},{943,-105},{973,-152},{950,-151},{935,-108},{910,-107},{891,-89},{889,-68},{899,-49},{890,-29},{875,-16},{869,-14},{856,-21},{798,-11},
  {-9999,36},{-824,-180},{-777,-183},{-743,-191},{-737,-183},{-708,-184},{-732,-135},{-752,-112},{-785,-111},{-803,-119},{-812,-117},{-818,-100},{-830,-104},{-838,-122},{-898,-116},{-901,-166},{-1094,-148},{-1129,-165},{-1165,-122},{-1100,-128},{-1092,-63},{-1162,-67},{-1185,-74},{-1187,-37},{-1178,16},{-491,-62},{-494,-85},{-463,-85},{-460,-94},{-463,-100},{-669,-243},{-694,-214},{-762,-210},{-764,-221},{-776,-220},{-773,-194},{-814,-190},
  {-9999,77},{1272,245},{1246,255},{1113,285},{1088,265},{1058,259},{1042,191},{1017,197},{1035,264},{1032,267},{789,137},{838,89},{870,22},{884,6},{884,-4},{903,-24},{921,-15},{920,7},{948,8},{952,30},{963,43},{963,51},{953,59},{931,55},{929,60},{952,69},{956,103},{968,107},{967,126},{972,146},{988,153},{992,170},{1009,174},{1017,169},{1026,175},{1034,142},{1033,138},{1017,138},{1014,122},{1019,104},{1004,89},{1005,84},{1028,89},{1030,82},{999,70},{1005,39},{1015,33},{1018,18},{1025,20},{1036,12},{1041,4},{1042,-11},{1069,-10},{1085,-23},{1095,-12},{1108,-10},{1138,-20},{1145,-3},{1169,-11},{1220,-5},{1240,-8},{1265,19},{1269,29},{1263,39},{1247,47},{1231,43},{1180,94},{1180,113},{1163,138},{1109,162},{1108,203},{1157,174},{1192,162},{1198,146},{1219,131},{1232,130},{1249,170},{1249,199},
  {-9999,25},{1026,317},{1019,296},{1021,283},{785,157},{778,163},{775,179},{764,189},{762,198},{805,224},{812,233},{826,234},{829,247},{821,264},{810,276},{802,267},{804,244},{774,222},{742,221},{727,230},{690,269},{677,296},{671,327},{687,363},{683,393},{697,407},
  {-9999,28},{281,-78},{344,-15},{361,-7},{365,2},{373,5},{392,0},{396,15},{447,35},{461,65},{455,75},{424,84},{421,95},{435,120},{454,128},{451,144},{456,149},{472,142},{478,145},{485,164},{515,172},{542,189},{554,191},{592,173},{655,157},{663,142},{691,118},{691,106},{332,-87},
  {-9999,45},{-30,272},{-40,253},{-59,242},{-103,254},{-105,306},{-123,318},{-134,345},{-138,368},{-121,409},{-129,421},{-181,434},{-185,427},{-159,368},{-174,350},{-176,334},{-228,300},{-252,294},{-272,280},{-281,282},{-283,288},{-276,300},{-276,332},{-264,363},{-273,386},{-259,463},{-251,453},{-261,448},{-241,441},{-223,446},{-213,441},{-202,452},{-187,451},{-171,438},{-142,447},{-129,431},{-110,426},{-87,399},{-57,389},{-46,374},{-44,361},{-20,356},{-3,341},{-2,320},{-16,305},{-23,278},
  {-9999,45},{-36,7},{-65,-18},{-30,-41},{-30,-48},{-10,-51},{-13,-39},{10,-35},{16,-56},{49,-61},{61,-53},{134,-48},{147,-51},{159,-46},{163,-48},{160,-73},{183,-74},{188,-46},{198,-32},{192,-4},{205,16},{206,35},{201,47},{168,63},{162,75},{132,77},{84,102},{82,81},{93,78},{80,63},{61,56},{60,66},{50,66},{35,56},{19,53},{-7,26},{-26,15},{30,4},{22,-5},{-3,-11},{6,-18},{8,-27},{-13,-30},{-18,-20},{-17,-8},{-30,-3},
  {-9999,42},{153,206},{183,190},{198,200},{215,199},{245,213},{248,211},{246,201},{252,195},{322,180},{370,199},{394,225},{413,272},{424,281},{443,284},{471,300},{453,331},{424,339},{397,356},{340,358},{310,321},{321,270},{331,250},{315,241},{318,223},{330,213},{328,188},{312,185},{295,188},{302,200},{291,211},{293,220},{284,219},{283,231},{271,255},{262,268},{230,290},{221,279},{218,262},{206,264},{193,259},{192,250},{172,237},
  {-9999,19},{379,425},{371,417},{367,399},{391,391},{393,382},{444,393},{463,390},{480,380},{477,357},{482,347},{453,331},{471,300},{540,322},{538,344},{575,369},{575,400},{601,431},{510,455},{382,451},
  {-9999,21},{-70,-68},{-240,-49},{-239,-27},{-269,-27},{-278,-6},{-165,71},{-151,56},{-152,52},{-161,48},{-161,42},{-153,37},{-141,9},{-131,-2},{-125,-21},{-117,-24},{-140,-47},{-104,-36},{-100,-49},{-30,-48},{111,-69},{110,-86},
  {-9999,12},{-310,151},{-325,36},{-287,7},{-168,89},{-170,129},{-177,145},{-185,148},{-197,141},{-220,147},{-235,142},{-274,140},{-289,148},
  {-9999,36},{-50,9},{-57,4},{-76,6},{-86,-6},{-106,5},{-115,36},{-112,44},{-120,55},{-126,82},{-126,98},{-105,112},{-97,93},{-96,78},{-78,49},{-78,37},{-69,43},{-48,29},{-32,39},{-46,61},{-60,116},{-58,137},{-49,149},{-42,146},{-9,163},{6,163},{51,140},{63,127},{61,120},{70,114},{84,125},{79,110},{67,97},{22,72},{-1,51},{-19,46},{-42,27},
  {-9999,16},{135,435},{137,449},{209,445},{360,450},{353,435},{364,430},{341,410},{350,393},{348,383},{298,389},{282,397},{233,363},{221,371},{198,375},{182,369},{136,370},
  {-9999,15},{1293,237},{1282,191},{1290,183},{1296,144},{1292,137},{1302,111},{1331,95},{1345,98},{1377,85},{1395,92},{1417,133},{1425,136},{1423,152},{1414,166},{1367,210},
  {-9999,29},{447,263},{457,266},{448,275},{457,283},{541,313},{549,302},{565,300},{576,289},{588,285},{615,291},{627,277},{664,255},{656,253},{646,260},{626,234},{629,216},{647,177},{640,174},{617,192},{549,213},{547,225},{527,251},{527,258},{511,275},{493,272},{489,263},{496,250},{475,237},{464,239},
  {-9999,24},{-40,463},{-21,460},{-3,447},{5,463},{95,451},{79,421},{80,405},{84,392},{105,381},{103,359},{84,350},{66,358},{43,379},{20,363},{5,374},{-13,371},{-22,364},{-40,368},{-42,386},{-38,384},{-30,394},{-30,408},{-55,421},{-42,444},
  {-9999,24},{54,316},{67,332},{81,338},{162,339},{194,328},{213,304},{182,265},{174,263},{167,246},{152,261},{123,264},{124,250},{172,237},{153,206},{142,207},{134,216},{116,223},{112,230},{118,244},{115,254},{105,257},{93,270},{88,289},{67,315},
  {-9999,16},{110,-86},{298,-106},{332,-87},{262,-76},{280,-55},{286,-29},{340,17},{340,22},{263,42},{251,34},{246,17},{257,-24},{254,-38},{241,-52},{230,-77},{111,-69},
  {-9999,13},{-1070,317},{-1055,314},{-1046,317},{-1030,296},{-1023,255},{-1031,233},{-1043,223},{-1146,223},{-1149,230},{-1142,249},{-1144,272},{-1131,303},{-1120,313},
  {-9999,11},{1264,-246},{1356,-256},{1353,-264},{1360,-264},{1358,-256},{1393,-260},{1401,-289},{1411,-305},{1371,-333},{1296,-337},{1289,-334},
  {-9999,15},{533,-226},{565,-238},{576,-224},{588,-219},{635,-212},{666,-216},{685,-197},{690,-214},{671,-218},{644,-241},{650,-257},{696,-256},{732,-249},{717,-190},{547,-172},
  {-9999,16},{-17,191},{-40,194},{-56,203},{-36,223},{-24,261},{-14,274},{6,276},{10,313},{22,319},{29,322},{38,313},{63,306},{100,250},{113,245},{106,229},{66,249},
  {-9999,11},{-297,231},{-305,183},{-241,165},{-200,167},{-184,184},{-167,192},{-158,218},{-163,227},{-244,240},{-274,253},{-286,249},
  {-9998,23},{321,-364},{311,-365},{274,-350},{270,-331},{255,-326},{255,-322},{241,-325},{235,-334},{165,-311},{165,-304},{166,-301},{182,-303},{195,-298},{201,-312},{205,-303},{220,-294},{229,-305},{245,-294},{259,-303},{268,-297},{250,-272},{266,-263},{350,-324},
  {-9999,10},{765,-325},{788,-374},{925,-363},{918,-350},{896,-350},{873,-308},{859,-302},{828,-311},{801,-305},{769,-317},
  {-9998,16},{-1664,51},{-1646,46},{-1653,30},{-1713,-30},{-1786,-73},{-1831,-109},{-1925,-252},{-2003,-330},{-2060,-371},{-2065,-364},{-1993,-308},{-1929,-240},{-1839,-100},{-1794,-64},{-1705,-7},{-1684,16},
  {-9999,13},{960,-215},{970,-238},{951,-242},{971,-245},{976,-266},{926,-263},{912,-282},{894,-287},{875,-281},{861,-254},{891,-235},{844,-222},{823,-201},
  {-9999,5},{1422,-317},{1455,-336},{1435,-404},{1321,-405},{1318,-396},
  {-9999,15},{673,246},{678,256},{688,254},{720,200},{752,177},{758,163},{760,143},{696,109},{699,140},{693,173},{677,173},{662,191},{664,210},{671,217},{664,243},
  {-9999,14},{199,143},{204,115},{213,100},{236,85},{266,78},{272,83},{284,123},{307,156},{308,169},{278,166},{261,171},{246,170},{234,158},{203,151},
  {-9999,19},{758,-320},{755,-314},{706,-299},{677,-305},{657,-315},{658,-322},{652,-330},{669,-383},{778,-374},{759,-327},{730,-334},{730,-349},{722,-353},{691,-355},{688,-349},{688,-330},{695,-326},{720,-320},{729,-326},
  {-9999,4},{376,-224},{450,-227},{441,-161},{332,-149},
  {-9999,4},{1208,-240},{1252,-245},{1285,-335},{1199,-342},
  {-9999,21},{322,171},{385,182},{392,201},{414,215},{415,225},{422,229},{420,243},{446,274},{447,263},{464,239},{463,231},{436,194},{426,203},{423,181},{427,177},{414,165},{413,152},{398,135},{386,130},{372,135},{352,154},
  {-9999,4},{215,-179},{361,-221},{316,-148},{270,-143},
  {-9999,19},{-259,463},{-251,453},{-240,450},{-223,453},{-219,448},{-195,458},{-172,447},{-153,455},{-136,457},{-126,440},{-97,428},{-96,417},{-78,402},{-60,401},{-70,412},{-73,424},{-58,464},{-160,476},{-223,461},
  {-9998,24},{184,-264},{168,-270},{152,-265},{148,-276},{155,-278},{148,-300},{162,-304},{160,-311},{101,-303},{49,-278},{50,-272},{71,-260},{81,-264},{91,-258},{109,-269},{122,-265},{128,-248},{142,-243},{140,-232},{145,-219},{155,-218},{160,-226},{159,-243},{173,-262},
  {-9999,9},{783,-245},{739,-251},{757,-303},{785,-294},{847,-295},{854,-290},{854,-269},{842,-259},{815,-247},
  {-9998,9},{-362,-615},{-358,-588},{-423,-613},{-455,-613},{-482,-602},{-496,-591},{-524,-555},{-540,-567},{-511,-634},
  {-9999,11},{-128,545},{-148,548},{-152,564},{-165,566},{-168,611},{-189,629},{-159,642},{-66,698},{-57,666},{-150,638},{-153,625},
  {-9999,15},{-1021,231},{-1013,253},{-1015,277},{-1029,318},{-1000,343},{-988,324},{-981,324},{-987,306},{-968,296},{-970,283},{-961,275},{-982,258},{-993,232},{-1005,221},{-1024,222},
  {-9999,9},{-481,214},{-457,159},{-466,148},{-490,140},{-504,148},{-508,163},{-543,213},{-532,224},{-517,227},
  {-9998,12},{-590,-598},{-525,-544},{-532,-407},{-561,-412},{-560,-441},{-547,-440},{-545,-467},{-550,-468},{-548,-495},{-556,-496},{-554,-561},{-592,-594},
  {-9999,7},{-341,247},{-354,171},{-364,166},{-391,167},{-408,176},{-417,220},{-370,230},
  {-9999,5},{723,-190},{737,-246},{806,-236},{820,-224},{812,-199},
  {-9998,20},{-39,-362},{-26,-351},{14,-339},{70,-333},{121,-335},{222,-360},{232,-367},{245,-368},{346,-404},{353,-413},{350,-428},{401,-476},{405,-493},{340,-427},{311,-405},{268,-383},{208,-362},{145,-346},{81,-339},{46,-341},
  {-9998,16},{-714,-333},{-706,-330},{-670,-335},{-668,-348},{-663,-351},{-638,-352},{-634,-340},{-625,-342},{-621,-373},{-639,-396},{-670,-395},{-685,-401},{-688,-392},{-679,-388},{-682,-380},{-701,-363},
  {-9998,16},{-203,-192},{-139,-217},{-110,-186},{-133,-176},{-151,-176},{-172,-161},{-192,-163},{-184,-144},{-186,-142},{-207,-158},{-217,-171},{-213,-173},{-214,-177},{-225,-171},{-231,-179},{-210,-193},
  {-9999,7},{-534,133},{-534,114},{-550,99},{-607,107},{-613,120},{-578,170},{-568,173},
  {-9998,7},{-39,-253},{-28,-223},{-18,-212},{3,-203},{31,-206},{64,-227},{-5,-264},
  {-9998,11},{-466,-539},{-468,-560},{-459,-575},{-469,-582},{-458,-597},{-403,-590},{-347,-565},{-346,-555},{-350,-553},{-390,-563},{-423,-558},
  {-9999,8},{1199,-351},{1250,-347},{1251,-368},{1217,-366},{1217,-404},{1045,-406},{1043,-394},{1195,-391},
  {-9999,10},{66,188},{51,154},{36,166},{5,176},{28,204},{65,230},{94,215},{77,189},{87,152},{85,135},
  {-9999,7},{325,-218},{365,-227},{402,-289},{377,-297},{358,-316},{342,-255},{326,-242},
  {-9999,22},{84,102},{99,112},{109,126},{116,121},{125,133},{118,137},{123,144},{144,153},{177,148},{182,153},{187,149},{193,153},{203,151},{199,143},{183,141},{180,120},{168,95},{162,94},{151,105},{135,113},{118,112},{101,93},
  {-9998,15},{-306,-532},{-282,-519},{-267,-501},{-245,-489},{-244,-484},{-206,-469},{-186,-437},{-177,-440},{-172,-454},{-216,-496},{-294,-555},{-303,-554},{-288,-539},{-296,-530},{-303,-535},
  {-9998,11},{-372,-377},{-413,-400},{-421,-397},{-430,-377},{-354,-352},{-311,-332},{-312,-284},{-289,-277},{-282,-295},{-303,-340},{-365,-367},
  {-9998,16},{-456,-142},{-470,-152},{-471,-177},{-463,-199},{-449,-217},{-436,-204},{-434,-176},{-425,-166},{-412,-174},{-390,-170},{-388,-155},{-418,-144},{-427,-157},{-441,-148},{-431,-134},{-436,-129},
  {-9999,7},{526,-227},{482,-225},{482,-206},{478,-198},{483,-179},{479,-165},{544,-172},
  {-9999,11},{-830,229},{-841,239},{-836,261},{-850,276},{-852,286},{-845,296},{-807,292},{-793,275},{-777,269},{-776,264},{-804,236},
  {-9998,5},{214,-184},{319,-217},{277,-248},{208,-199},{206,-192},
  {-9998,13},{184,-264},{185,-252},{168,-228},{167,-219},{173,-214},{199,-220},{206,-231},{219,-231},{265,-258},{236,-276},{223,-261},{196,-278},{192,-265},
  {-9998,5},{-65,-68},{-62,-50},{-41,-51},{111,-73},{110,-86},
  {-9998,13},{-148,-111},{-154,-111},{-152,-115},{-158,-122},{-179,-128},{-186,-142},{-170,-137},{-168,-143},{-149,-152},{-127,-147},{-116,-155},{-91,-157},{-79,-128},
  {-9999,5},{297,69},{351,55},{374,91},{348,112},{323,111},
  {-9998,12},{-437,-379},{-431,-392},{-504,-415},{-508,-422},{-509,-445},{-504,-465},{-472,-538},{-474,-550},{-485,-558},{-500,-502},{-514,-473},{-517,-408},
  {-9998,9},{85,-148},{19,-140},{6,-158},{8,-170},{19,-183},{43,-187},{54,-185},{65,-171},{87,-162},
  {-9998,25},{877,-318},{873,-308},{916,-288},{948,-293},{964,-305},{984,-303},{992,-305},{1008,-356},{997,-357},{996,-340},{989,-334},{989,-327},{977,-320},{972,-323},{976,-333},{983,-344},{993,-350},{994,-358},{943,-362},{965,-348},{968,-321},{955,-308},{938,-303},{903,-303},{888,-306},
  {-9998,7},{-74,-240},{-66,-235},{-61,-204},{-64,-193},{-71,-191},{-106,-188},{-134,-218},
  {-9999,9},{1030,-228},{1018,-333},{1004,-291},{1013,-264},{1005,-256},{994,-259},{983,-227},{994,-218},{1030,-222},
  {-9999,5},{413,-280},{379,-229},{451,-231},{456,-265},{433,-264},
  {-9999,15},{1431,89},{1441,5},{1435,-5},{1415,-15},{1405,-15},{1397,-7},{1394,5},{1408,15},{1419,11},{1435,16},{1432,29},{1402,32},{1399,41},{1416,55},{1425,85},
  {-9998,7},{-246,-95},{-225,-106},{-240,-148},{-251,-162},{-290,-121},{-278,-105},{-248,-111},
  {-9998,20},{-254,-613},{-229,-595},{-163,-586},{-163,-590},{-155,-589},{-156,-585},{-129,-581},{-114,-584},{-114,-580},{-91,-578},{-76,-577},{-76,-588},{-52,-588},{-52,-579},{-22,-582},{-19,-595},{-100,-591},{-100,-587},{-231,-605},{-231,-610},
  {-9999,6},{947,-375},{948,-370},{1010,-367},{1023,-401},{1020,-408},{983,-408},
  {-9998,10},{-213,-261},{-198,-249},{-227,-224},{-274,-195},{-322,-226},{-311,-227},{-284,-215},{-261,-223},{-234,-249},{-229,-244},
  {-9998,4},{104,-126},{224,-138},{184,-163},{127,-146},
  {-9999,6},{613,-388},{536,-395},{549,-387},{546,-376},{604,-347},{614,-356},
  {-9998,9},{-467,-250},{-520,-258},{-510,-290},{-496,-285},{-476,-336},{-462,-325},{-481,-286},{-480,-277},{-467,-259},
  {-9999,12},{767,-415},{752,-417},{734,-438},{724,-436},{712,-467},{726,-472},{738,-467},{754,-449},{796,-437},{792,-434},{795,-424},{773,-426},
  {-9998,9},{-638,-281},{-657,-294},{-684,-330},{-666,-332},{-649,-315},{-638,-322},{-633,-336},{-621,-337},{-612,-305},
  {-9998,7},{-240,-49},{-235,-44},{-196,-39},{-134,-53},{-69,-50},{-68,-56},{-70,-68},
  {-9998,6},{505,-455},{527,-497},{565,-488},{550,-456},{538,-443},{524,-442},
  {-9999,10},{566,-244},{570,-246},{565,-271},{568,-283},{559,-292},{550,-299},{529,-304},{512,-299},{522,-265},{542,-265},
  {-9999,17},{1608,96},{1601,88},{1598,93},{1591,91},{1571,113},{1547,105},{1538,118},{1527,112},{1518,121},{1510,118},{1498,124},{1498,136},{1489,139},{1488,175},{1481,174},{1489,116},{1611,77},
  {-9999,6},{1254,-345},{1287,-343},{1298,-378},{1259,-405},{1259,-396},{1255,-395},
  {-9998,9},{-74,-128},{-88,-160},{-70,-169},{-60,-170},{-57,-166},{-36,-176},{-30,-165},{-38,-151},{-34,-134},
  {-9998,5},{-78,-243},{-137,-221},{-151,-233},{-92,-273},{-78,-254},
  {-9998,7},{363,-332},{353,-349},{346,-377},{387,-388},{394,-382},{395,-367},{377,-342},
  {-9999,8},{606,374},{613,357},{631,349},{648,355},{655,374},{648,390},{631,397},{613,390},
  {-9998,8},{38,-281},{47,-281},{113,-310},{69,-301},{51,-303},{34,-312},{3,-311},{1,-301},
  {-9998,8},{-739,-662},{-734,-653},{-844,-626},{-918,-581},{-925,-581},{-878,-613},{-843,-631},{-784,-653},
  {-9998,6},{-74,-107},{-78,-123},{-143,-108},{-209,-102},{-238,-94},{-238,-89},
  {-9999,7},{532,-354},{549,-335},{565,-326},{603,-331},{602,-338},{548,-367},{538,-364},
  {-9998,12},{-305,-163},{-319,-146},{-324,-148},{-319,-164},{-335,-170},{-340,-154},{-376,-157},{-379,-175},{-365,-184},{-355,-177},{-341,-183},{-319,-181},
  {-9998,7},{-389,-424},{-298,-411},{-289,-411},{-288,-420},{-321,-432},{-371,-438},{-388,-437},
  {-9998,14},{440,-396},{430,-393},{436,-375},{451,-361},{474,-353},{504,-360},{521,-374},{529,-388},{529,-392},{517,-393},{511,-381},{500,-373},{478,-366},{457,-373},
  {-9999,8},{470,-264},{465,-256},{468,-246},{480,-230},{525,-233},{519,-254},{513,-259},{493,-258},
  {-9998,7},{-347,-565},{-348,-575},{-406,-604},{-436,-610},{-462,-607},{-460,-598},{-403,-590},
  {-9998,7},{-437,-379},{-439,-373},{-524,-404},{-520,-493},{-505,-493},{-514,-473},{-517,-408},
  {-9998,7},{-561,-582},{-556,-586},{-551,-582},{-534,-587},{-511,-634},{-489,-631},{-540,-563},
  {-9998,7},{202,-479},{236,-514},{254,-523},{261,-521},{246,-495},{215,-468},{200,-466},
  {-9998,5},{19,-135},{85,-142},{86,-133},{77,-123},{13,-116},
  {-9998,7},{-373,-473},{-317,-453},{-297,-456},{-297,-466},{-312,-473},{-329,-473},{-360,-488},
  {-9998,6},{-389,-404},{-387,-395},{-366,-379},{-347,-377},{-322,-383},{-319,-395},
  {-9999,6},{-139,199},{-134,181},{-107,180},{-107,219},{-122,223},{-134,218},
  {-9998,6},{-594,-261},{-592,-278},{-568,-273},{-520,-276},{-526,-259},{-564,-256},
  {-9998,7},{-680,-403},{-650,-398},{-563,-412},{-563,-421},{-662,-406},{-666,-440},{-669,-422},
  {-9998,7},{-594,-633},{-591,-640},{-600,-645},{-600,-653},{-697,-662},{-704,-653},{-636,-648},
  {-9998,5},{-750,-445},{-739,-359},{-734,-364},{-723,-397},{-747,-453},
  {-9999,13},{730,-486},{722,-488},{700,-507},{700,-519},{719,-541},{728,-540},{736,-529},{735,-523},{718,-523},{712,-515},{719,-509},{735,-511},{734,-490},
  {-9999,5},{675,-262},{733,-253},{738,-266},{705,-284},{690,-280},
  {-9998,7},{-497,-249},{-448,-241},{-431,-232},{-455,-223},{-468,-225},{-483,-221},{-493,-228},
  {-9999,5},{470,-279},{511,-271},{495,-312},{483,-313},{473,-306},
  {-9998,7},{115,-178},{104,-161},{91,-155},{90,-149},{118,-150},{155,-178},{139,-187},
  {-9998,13},{-424,-339},{-425,-362},{-462,-376},{-467,-364},{-454,-361},{-453,-365},{-437,-358},{-441,-351},{-447,-350},{-468,-361},{-474,-341},{-461,-337},{-438,-344},
  {-9998,7},{-390,-217},{-391,-234},{-369,-237},{-343,-233},{-361,-205},{-375,-204},{-378,-217},
  {-9998,9},{-519,-279},{-517,-292},{-530,-296},{-522,-316},{-525,-317},{-556,-292},{-591,-282},{-572,-278},{-538,-283},
  {-9998,6},{-289,-362},{-274,-377},{-237,-376},{-248,-348},{-265,-346},{-272,-355},
  {-9999,14},{-1285,283},{-1293,280},{-1290,272},{-1270,274},{-1262,265},{-1263,255},{-1276,230},{-1253,246},{-1251,268},{-1255,287},{-1264,291},{-1269,286},{-1275,292},{-1286,288},
  {-9999,6},{417,-292},{458,-279},{461,-295},{451,-310},{442,-316},{430,-316},
  {-9998,7},{-313,-294},{-322,-300},{-326,-293},{-339,-298},{-366,-287},{-359,-319},{-314,-310},
  {-9999,3},{1296,-346},{1361,-338},{1306,-375},
  {-9998,7},{-714,-253},{-726,-263},{-767,-271},{-785,-269},{-792,-260},{-768,-262},{-766,-248},
  {-9999,8},{-1306,319},{-1335,331},{-1376,369},{-1359,369},{-1333,342},{-1320,348},{-1312,332},{-1304,333},
  {-9998,6},{-451,-247},{-424,-237},{-413,-239},{-422,-265},{-444,-275},{-451,-267},
  {-9998,6},{-314,-507},{-302,-489},{-277,-468},{-264,-475},{-270,-489},{-291,-506},
  {-9998,5},{-633,-397},{-616,-372},{-589,-384},{-583,-395},{-599,-404},
  {-9998,6},{-715,-322},{-713,-326},{-691,-327},{-666,-297},{-639,-276},{-639,-269},
  {-9999,6},{-915,345},{-920,336},{-919,317},{-941,310},{-953,339},{-920,348},
  {-9998,4},{-168,-270},{-119,-301},{-143,-316},{-170,-278},
  {-9999,10},{-892,201},{-909,202},{-919,208},{-918,213},{-908,221},{-895,219},{-888,229},{-872,230},{-868,224},{-875,211},
  {-9998,6},{-688,-626},{-696,-625},{-713,-633},{-714,-644},{-657,-643},{-659,-632},
  {-9998,8},{-730,-442},{-743,-459},{-745,-481},{-736,-462},{-688,-473},{-696,-456},{-714,-457},{-721,-441},
  {-9998,4},{-342,-564},{-353,-586},{-353,-604},{-304,-558},
  {-9999,4},{1733,70},{1752,91},{1774,85},{1764,56},
  {-9998,9},{-975,-614},{-976,-611},{-928,-615},{-938,-642},{-941,-667},{-959,-674},{-962,-667},{-947,-645},{-943,-616},
  {-9998,6},{354,-325},{360,-330},{352,-342},{343,-376},{323,-370},{321,-364},
  {-9999,10},{578,344},{574,332},{561,329},{562,317},{588,305},{604,306},{585,294},{565,304},{549,324},{551,335},
  {-9998,8},{-430,-377},{-433,-370},{-387,-354},{-382,-360},{-385,-353},{-345,-338},{-343,-344},{-354,-352},
  {-9998,17},{-272,-662},{-268,-664},{-261,-654},{-252,-653},{-251,-691},{-280,-698},{-283,-684},{-273,-670},{-276,-667},{-293,-689},{-290,-704},{-250,-695},{-248,-702},{-244,-701},{-247,-684},{-246,-649},{-264,-651},
  {-9998,6},{-316,-516},{-334,-519},{-367,-544},{-370,-556},{-335,-536},{-312,-529},
  {-9998,5},{-50,-289},{-54,-287},{-52,-269},{-40,-256},{-8,-266},
  {-9998,8},{-442,-211},{-449,-217},{-446,-222},{-397,-233},{-394,-219},{-403,-215},{-402,-202},{-423,-218},
  {-9998,4},{-495,-801},{-492,-811},{-436,-738},{-442,-733},
  {-9999,4},{54,316},{16,364},{24,368},{64,328},
  {-9999,11},{1145,-325},{1115,-322},{1114,-307},{1122,-305},{1122,-314},{1135,-316},{1137,-305},{1121,-302},{1141,-295},{1143,-280},{1151,-280},
  {-9999,11},{1075,-318},{1105,-321},{1109,-307},{1101,-303},{1100,-312},{1086,-311},{1087,-300},{1103,-300},{1085,-289},{1086,-274},{1079,-273},
  {-9998,5},{-442,-733},{-437,-720},{-395,-667},{-389,-668},{-436,-738},
  {-9999,4},{-129,115},{-137,142},{-110,146},{-94,140},
  {-9998,15},{993,692},{978,670},{967,673},{940,739},{979,738},{984,720},{974,722},{978,730},{971,733},{968,725},{962,735},{954,735},{949,721},{969,682},{980,678},
  {-9998,12},{-376,-807},{-357,-793},{-347,-802},{-340,-792},{-341,-782},{-350,-776},{-346,-769},{-353,-764},{-361,-775},{-345,-752},{-334,-804},{-375,-814},
  {-9998,4},{-74,-123},{-70,-108},{-33,-111},{-35,-130},
  {-9998,7},{-63,-551},{-70,-564},{-62,-572},{-43,-568},{-34,-557},{-34,-551},{-45,-544},
  {-9998,5},{-367,-300},{-358,-339},{-373,-343},{-377,-338},{-381,-309},
  {-9999,5},{-1359,336},{-1352,327},{-1364,313},{-1372,317},{-1386,362},
  {-9998,7},{-72,-486},{-71,-499},{-66,-506},{-52,-507},{-49,-490},{-53,-477},{-62,-472},
  {-9998,7},{-573,-363},{-567,-380},{-552,-379},{-536,-371},{-547,-367},{-560,-352},{-570,-353},
  {-9999,6},{85,187},{89,196},{100,203},{112,174},{109,169},{93,168},
  {-9999,5},{531,-236},{524,-254},{529,-263},{543,-260},{561,-243},
  {-9999,4},{-251,-272},{-277,-290},{-288,-274},{-263,-257},
  {-9998,8},{-731,-584},{-723,-593},{-699,-602},{-673,-600},{-663,-606},{-647,-599},{-673,-593},{-699,-593},
  {-9998,5},{-247,-276},{-212,-282},{-232,-300},{-240,-293},{-262,-288},
  {-9998,7},{285,-253},{320,-223},{316,-230},{319,-238},{317,-250},{310,-257},{301,-259},
  {-9999,6},{398,-304},{370,-325},{403,-322},{415,-311},{414,-303},{410,-296},
  {-9998,10},{-504,-370},{-515,-366},{-524,-369},{-525,-399},{-469,-378},{-469,-374},{-489,-377},{-490,-381},{-512,-389},{-520,-381},
  {-9999,5},{712,25},{704,51},{683,34},{684,23},{689,20},
  {-9998,3},{-154,-231},{-141,-219},{-207,-195},
  {-9998,4},{433,-415},{396,-412},{407,-432},{435,-430},
  {-9998,4},{557,-782},{610,-818},{625,-836},{615,-838},
  {-9998,8},{-640,-595},{-631,-602},{-615,-606},{-608,-629},{-601,-625},{-601,-617},{-618,-593},{-642,-586},
  {-9998,6},{-800,754},{-820,680},{-817,649},{-810,671},{-818,673},{-800,727},
  {-9998,6},{-326,-352},{-308,-350},{-300,-354},{-276,-381},{-293,-381},{-304,-365},
  {-9999,7},{1740,-26},{1724,-72},{1705,-65},{1701,-59},{1715,-54},{1720,-61},{1735,-26},
  {-9998,6},{-311,-531},{-309,-535},{-326,-553},{-318,-560},{-342,-564},{-332,-537},
  {-9999,4},{710,-287},{737,-274},{742,-276},{750,-301},
  {-9999,6},{-188,307},{-169,306},{-157,321},{-168,326},{-181,324},{-189,320},
  {-9998,4},{-694,-590},{-697,-581},{-649,-585},{-649,-595},
  {-9998,5},{-291,-359},{-273,-343},{-282,-338},{-287,-323},{-300,-347},
  {-9998,5},{-553,-384},{-533,-375},{-531,-402},{-537,-404},{-551,-395},
  {-9998,10},{-558,-620},{-560,-613},{-575,-612},{-578,-601},{-572,-593},{-565,-594},{-559,-588},{-563,-584},{-586,-604},{-579,-625},
  {-9999,5},{-959,346},{-978,344},{-983,352},{-977,366},{-965,369},
  {-9998,5},{405,-436},{390,-441},{405,-461},{412,-464},{420,-459},
  {-9998,6},{-809,531},{-802,539},{-754,556},{-693,605},{-759,551},{-806,526},
  {-9998,6},{443,-531},{446,-528},{471,-545},{523,-568},{535,-578},{485,-556},
  {-9999,5},{415,-289},{451,-276},{453,-268},{427,-271},{412,-285},
  {-9998,5},{-541,-681},{-540,-684},{-507,-680},{-459,-673},{-456,-668},
  {-9998,3},{130,-155},{159,-176},{179,-165},
  {-9998,5},{501,-448},{489,-414},{500,-413},{506,-421},{507,-438},
  {-9999,6},{-951,256},{-944,256},{-942,251},{-952,238},{-973,238},{-959,256},
  {-9999,7},{-455,266},{-444,258},{-438,258},{-433,264},{-437,276},{-447,279},{-454,277},
  {-9998,4},{-92,-363},{-82,-378},{-67,-366},{-76,-351},
  {-9998,4},{-420,-336},{-421,-361},{-403,-351},{-407,-334},
  {-9998,4},{-311,-515},{-274,-501},{-293,-521},{-307,-527},
  {-9998,9},{-1399,533},{-1409,538},{-1413,534},{-1401,498},{-1385,502},{-1404,516},{-1393,524},{-1406,519},{-1406,526},
  {-9999,6},{736,-391},{729,-407},{733,-410},{749,-405},{754,-394},{752,-390},
  {-9998,5},{445,-506},{448,-501},{479,-523},{469,-528},{460,-524},
  {-9998,4},{-223,-345},{-213,-346},{-239,-365},{-245,-346},
  {-9998,4},{-621,-271},{-600,-264},{-596,-279},{-604,-288},
  {-9999,4},{363,-314},{366,-322},{405,-293},{402,-289},
  {-9999,5},{468,-274},{512,-268},{513,-262},{483,-263},{471,-268},
  {-9998,4},{-503,-190},{-511,-180},{-487,-164},{-485,-179},
  {-9998,3},{-512,-819},{-581,-879},{-509,-826},
  {-9998,6},{-912,-546},{-918,-545},{-923,-581},{-909,-587},{-906,-583},{-914,-575},
  {-9999,6},{210,172},{209,176},{227,184},{238,183},{234,172},{221,167},
  {-9998,4},{-601,-243},{-600,-258},{-623,-268},{-627,-261},
  {-9999,6},{-643,343},{-627,353},{-631,368},{-641,365},{-646,358},{-648,351},
  {-9998,5},{554,-552},{541,-552},{535,-562},{549,-572},{556,-568},
  {-9998,4},{163,-316},{163,-324},{202,-335},{194,-325},
  {-9999,5},{476,233},{457,215},{465,210},{475,214},{480,227},
  {-9998,4},{520,-540},{537,-544},{530,-563},{521,-560},
  {-9998,4},{-708,-439},{-705,-431},{-689,-430},{-694,-453},
  {-9998,6},{-328,-229},{-340,-245},{-358,-243},{-372,-264},{-373,-259},{-359,-241}};
static void vgPlantWoods(std::vector<VegPlant>&plants){
  const v2 lo=gMap.lo,size=gMap.hi-gMap.lo; const float grid=3.2f; const int w=(int)(size.x/grid)+1,h=(int)(size.y/grid)+1; std::vector<uint8_t> taken((size_t)w*h,0);
  auto slot=[&](v2 p){return clampf(floorf((p.y-lo.y)/grid),0,h-1.f)*w+clampf(floorf((p.x-lo.x)/grid),0,w-1.f);};
  for(const VegPlant&t:plants)taken[(size_t)slot(t.p)]=1;
  std::vector<v2> poly;
  for(size_t i=0;i<sizeof vgWoods/sizeof*vgWoods;){
    const bool wood=vgWoods[i].x==-9999; const int n=vgWoods[i++].z; poly.clear(); v2 a{1e9f,1e9f},b{-1e9f,-1e9f};
    for(int k=0;k<n;k++,i++){v2 p{(float)vgWoods[i].x,(float)vgWoods[i].z};poly.push_back(p);a={std::min(a.x,p.x),std::min(a.y,p.y)};b={std::max(b.x,p.x),std::max(b.y,p.y)};}
    const float step=wood?vgWoodStep:3.4f;
    for(float z=a.y;z<b.y;z+=step)for(float x=a.x;x<b.x;x+=step){
      Rng g{hash2((int)(x*8),(int)(z*8))}; v2 p{x+g.r(0,step),z+g.r(0,step)}; if(!mpIn(poly.data(),n,p.x,p.y))continue;
      const bool shrub=!wood||g.f()<.30f; if(p.x<lo.x||p.y<lo.y||p.x>gMap.hi.x||p.y>gMap.hi.y||taken[(size_t)slot(p)]||!vgGrassAround(p,shrub?1.6f:3.f)||placeRoadside(p))continue;
      taken[(size_t)slot(p)]=1; float yaw=g.r(0,2*PI); uint32_t tint=shade(rgb(246,248,236),g.r(.84f,1.f));
      if(shrub){plants.push_back({p,yaw,g.r(.7f,1.35f),tint,VG_SHRUB});continue;}
      plants.push_back({p,yaw,g.r(.95f,1.4f),tint,(uint8_t)vgKindAt(p,(uint32_t)(g.f()*65535))}); mapSolid(p,{.2f,.2f},yaw,0,4,M_BARK);
    }
  }
  for(const Area&A:gMap.a)if(A.kind==AR_WATER)for(int k=0;k<A.n;k++){
    v2 a=A.p[k],d=A.p[(k+1)%A.n]-a; float L=len(d);
    for(float s=.5f;s<L;s+=1.15f){v2 p=a+d*(s/L); uint32_t q=hash2((int)(p.x*4),(int)(p.y*4)); if(hash2((int)floorf(p.x/14),(int)floorf(p.y/14))%5<3)continue; v2 n=v2{-d.y,d.x}/L; for(int e=-1;e<=1;e+=2)if(vgGrassAround(p+n*(.9f*e),.4f)){plants.push_back({p+n*(.5f*e),q%628*.01f,.7f+(q>>10&63)*.009f,rgb(250,250,240),VG_REED});break;}}
  }
}
static void vgBuildForest(){
  VegForest&f=vgForest; f.season=stSeasonNow();
  for(int k=0;k<VG_SHRUB;k++){if(f.caster[k])rdFree(f.caster[k]);f.caster[k]=0;if(f.season)continue;Mesh m;vgGrow(m,{0,0,0},vgSpec[k].height,vgSpec[k].radius,k,(uint32_t)k+3,VL_FAR,k!=VG_PINE);f.caster[k]=rdUpload(m);}
  for(int k=0;k<VG_KINDS;k++)for(int l=0;l<VG_LODS;l++){
    if(f.mesh[k][l])rdFree(f.mesh[k][l]); f.mesh[k][l]=0; if(k>=VG_SHRUB&&l==VL_HORIZON)continue;
    Mesh m; if(k==VG_REED)vgReeds(m,l); else vgGrow(m,{0,0,0},vgSpec[k].height,vgSpec[k].radius,k,(uint32_t)k+3,l); f.mesh[k][l]=rdUpload(m);
  }
}
static uint32_t vgSeasonTint(const VegPlant&t){
  const uint32_t h=hash2((int)(t.p.x*3),(int)(t.p.y*3)); const float a=(h&255)/255.f,b=(h>>8&255)/255.f; v3 k{lerp(.88f,1.f,a),lerp(.94f,1.f,b),lerp(.80f,1.f,1-a)};
  if(vgForest.season==3&&t.kind!=VG_PINE)k=a<.22f?v3{.84f,1,.70f}:a<.62f?v3{1,.90f,.62f}:v3{1,.74f,.54f};
  return rgb((int)((t.tint&255)*k.x),(int)((t.tint>>8&255)*k.y),(int)((t.tint>>16&255)*k.z));
}
static void vgGatherForest(v2 e){
  VegForest&f=vgForest; f.eye=e; const float q=gFun.fast&&!gShotMode?.75f:1.f; int count[VG_KINDS*VG_LODS+1]={};
  for(size_t i=0;i<f.plants.size();i++){
    const VegPlant&t=f.plants[i]; float d=len(t.p-e)/q; int l=0; while(l<VG_LODS&&d>vgRange[l]*(t.kind>=VG_SHRUB?.55f:1.f))l++;
    f.bucket[i]=l==VG_LODS||(t.kind>=VG_SHRUB&&l==VL_HORIZON)?255:(uint8_t)(t.kind*VG_LODS+l); if(f.bucket[i]!=255)count[f.bucket[i]+1]++;
  }
  for(int b=0;b<VG_KINDS*VG_LODS;b++)count[b+1]+=count[b];
  memcpy(f.start,count,sizeof count);
  for(size_t i=0;i<f.plants.size();i++)if(f.bucket[i]!=255){
    const VegPlant&t=f.plants[i]; int j=count[f.bucket[i]]++; const float lean=t.kind<VG_SHRUB?.045f:0;
    f.at[j]=trs({t.p.x,.12f,t.p.y},t.yaw,lean*sinf(t.p.x*3.1f),lean*sinf(t.p.y*2.7f),{t.scale,t.scale*(1+.12f*sinf(t.p.x+t.p.y)),t.scale}); f.tint[j]=vgSeasonTint(t);
  }
}
enum VegTurf{VT_MEADOW,VT_FLOWERS,VT_LAWN};
enum VegPatch{VP_NEAR,VP_MID,VP_FAR,VP_BLOCK,VP_TUFT,VP_FIELD};
const int VT_COUNT=VT_LAWN+1,VP_COUNT=VP_FIELD+1,vgCellCache=256,vgFieldCache=4096,vgPatchCap=1400;
static const float vgCell=8,vgField=16,vgBit=.5f,vgScale=1/16.f;
struct VegCell{int x,z; uint8_t turf; uint16_t row[16];};
struct VegField{int16_t x,z; uint8_t grown;};
struct VegMeadow{VegCell cell[vgCellCache]; VegField field[vgFieldCache]; m4 at[VT_COUNT][VP_COUNT][vgPatchCap]; uint32_t tint[VT_COUNT][VP_COUNT][vgPatchCap]; int count[VT_COUNT][VP_COUNT]; GpuMesh mesh[VT_COUNT][VP_COUNT]; v2 eye; int pending;};
static VegMeadow vgMeadow;

static float vgWave(v2 p,float s){ return .5f+.25f*(sinf(p.x*s+1.3f*sinf(p.y*s*.7f))+sinf(p.y*s*1.1f+1.7f*sinf(p.x*s*.6f+2))); }
static void vgTurfPlant(Mesh&m,int turf,v3 p,Rng&g,float wide,int segments){
  const float unit=1/vgScale,clump=vgWave({p.x/unit,p.z/unit},2*PI/vgCell*2),yaw=g.r(0,2*PI),pick=g.f();
  if(turf==VT_LAWN){
    static const uint32_t green[6]={rgb(118,142,70),rgb(130,152,78),rgb(108,132,66),rgb(142,158,88),rgb(124,146,82),rgb(160,162,104)};
    if(segments>1&&pick<.055f&&clump>.52f){const float r=g.r(.011f,.018f)*unit,h=g.r(.012f,.03f)*unit; for(int k=0;k<3;k++){const float a=yaw+k*2.1f;const v3 c=p+v3{0,h,0},o{cosf(a)*r,0,sinf(a)*r},z{-o.z*.55f,r*.12f,o.x*.55f};const uint32_t q=m.vert(c,{0,1,0},M_BLADE,rgb(84,120,62),{.5f,.6f},210);m.vert(c+o-z,{0,1,0},M_BLADE,rgb(104,142,78),{0,1},250);m.vert(c+o+z,{0,1,0},M_BLADE,rgb(104,142,78),{1,1},250);m.tri(q,q+2,q+1);} return;}
    if(segments>1&&pick>.985f&&clump<.60f&&(stSeasonNow()==1||stSeasonNow()==2)){vgFlower(m,p,g.r(.035f,.06f)*unit,.0125f*unit,g.r(-.3f,.3f),rgb(244,242,234),rgb(232,186,50));return;}
    vgBlade(m,p,g.r(.028f,.062f)*(.8f+.5f*clump)*unit,g.r(.009f,.017f)*wide*unit,yaw,g.r(-1.1f,1.1f),green[g.i(6)],1,0); return;
  }
  static const uint32_t dry[6]={rgb(212,174,104),rgb(194,158,92),rgb(218,186,124),rgb(182,150,84),rgb(160,142,74),rgb(124,130,60)},fresh[6]={rgb(164,146,76),rgb(126,134,62),rgb(190,158,90),rgb(204,170,104),rgb(140,138,68),rgb(210,178,116)};
  const uint32_t leaf=(turf==VT_MEADOW?dry:fresh)[g.i(6)]; const float tall=.65f+.6f*clump;
  if(pick<.74f){vgBlade(m,p,g.r(.18f,.46f)*tall*unit,g.r(.007f,.013f)*wide*unit,yaw,g.r(-.75f,.75f),leaf,segments);return;}
  if(pick<(turf==VT_MEADOW?.97f:.86f)){
    const float h=g.r(.38f,.74f)*tall*unit,lean=g.r(-.22f,.22f); const uint32_t straw=shade(rgb(204,178,124),g.r(.72f,1.08f));
    vgBlade(m,p,h,.0055f*wide*unit,yaw,lean,straw,1); vgSeedHead(m,p+v3{-sinf(yaw)*lean*h,h*.96f,cosf(yaw)*lean*h},g.r(.05f,.10f)*unit*sqrtf(sqrtf(wide)),yaw,straw); return;
  }
  const float h=g.r(.20f,.46f)*unit; const float r=sqrtf(wide)*unit; const int bloom=(int)(clump*3.99f);
  if(bloom==0)vgFlower(m,p,h,.016f*r,g.r(-.4f,.4f),rgb(248,246,240),rgb(236,190,50));
  else if(bloom==1)vgFlower(m,p,h,.027f*r,g.r(-.7f,.7f),rgb(176,8,4),rgb(30,20,18));
  else if(bloom==2)vgFlower(m,p,h*.55f,.014f*r,g.r(-.3f,.3f),rgb(206,140,176),rgb(232,190,212));
  else vgFlower(m,p,h*1.2f,.026f*r,g.r(-.35f,.35f),rgb(232,228,212),rgb(224,218,196));
}
static void vgFieldMesh(Mesh&m){
  static const uint32_t straw[4]={rgb(208,172,106),rgb(190,158,92),rgb(172,150,80),rgb(142,140,70)};
  for(int i=0;i<310;i++){
    Rng g{hash2(i,4099)}; const v3 p{g.r(-.5f,.5f)*vgField/vgScale,0,g.r(-.5f,.5f)*vgField/vgScale};
    vgBlade(m,p,g.r(.34f,.62f)/vgScale,g.r(.05f,.09f)/vgScale,g.r(0,2*PI),g.r(-.4f,.4f),straw[g.i(4)],1);
  }
}
static void vgTurfMesh(Mesh&m,int turf,int patch){
  const float size=patch==VP_BLOCK?2.f:patch==VP_TUFT?vgBit:vgCell; const int stride=patch==VP_MID?3:patch==VP_FAR?9:1; const int blades=(int)(vgBlades*size*size/(vgCell*vgCell)); const float reach=size/vgScale;
  m.v.reserve((size_t)blades/stride*7); m.i.reserve((size_t)blades/stride*10);
  for(int i=0;i<blades;i+=stride){
    Rng g{hash2(i,turf*71+patch/VP_BLOCK*patch*13+5)}; const v3 p{g.r(-.5f,.5f)*reach,0,g.r(-.5f,.5f)*reach};
    vgTurfPlant(m,turf,p,g,stride==1?1.f:sqrtf((float)stride)*1.25f,patch==VP_FAR||patch==VP_MID?1:2);
  }
  if(turf==VT_LAWN&&patch<=VP_BLOCK)for(int i=0;i<(int)(size*size*(stSeasonNow()==3?4.5f:stSeasonNow()==0?1.1f:.12f));i++){
    Rng g{hash2(i,977+patch)}; static const uint32_t gold[4]={rgb(198,154,72),rgb(172,114,56),rgb(206,180,96),rgb(146,102,62)},brown[4]={rgb(128,98,66),rgb(108,82,58),rgb(146,116,78),rgb(96,74,54)}; const uint32_t*fallen=stSeasonNow()==3?gold:brown;
    const float a=g.r(0,2*PI),s=g.r(.03f,.055f)/vgScale; const v3 c{g.r(-.5f,.5f)*reach,g.r(.02f,.05f)/vgScale,g.r(-.5f,.5f)*reach},x{cosf(a)*s,g.r(-.3f,.3f)*s,sinf(a)*s},z{-sinf(a)*s*.6f,0,cosf(a)*s*.6f}; const uint32_t col=fallen[g.i(4)];
    const uint32_t k=m.vert(c-x,{0,1,0},M_BLADE,col,{.5f,.9f}); m.vert(c+z,{0,1,0},M_BLADE,col,{.5f,.9f}); m.vert(c+x,{0,1,0},M_BLADE,shade(col,.85f),{.5f,.9f}); m.vert(c-z,{0,1,0},M_BLADE,col,{.5f,.9f}); m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);
  }
}
static int vgTurfAt(v2 p){
  if(gMapId!=MAP_TEMPELHOF)return VT_LAWN;
  static thread_local std::vector<int> b,r,a,n; mapNear(p,34,b,r,a,n);
  for(int i:r){const Road&w=gMap.r[i];if(w.width>=30)for(int k=0;k+1<w.n;k++)if(vgLineDist(p,w.p[k],w.p[k+1])<w.width*.5f+13)return VT_LAWN;}
  return vgWave(p,.021f)>.66f?VT_FLOWERS:VT_MEADOW;
}
static void vgClassify(VegCell&c,int x,int z){
  c.x=x;c.z=z;c.turf=(uint8_t)vgTurfAt({(x+.5f)*vgCell,(z+.5f)*vgCell});
  for(int j=0;j<16;j++){c.row[j]=0;for(int i=0;i<16;i++)if(vgGrassAt({x*vgCell+(i+.5f)*vgBit,z*vgCell+(j+.5f)*vgBit}))c.row[j]|=1<<i;}
}
static void vgPut(int turf,int patch,v2 p,float high,uint32_t h){
  int&n=vgMeadow.count[turf][patch]; if(n>=vgPatchCap)return;
  vgMeadow.tint[turf][patch][n]=rgb((int)lerp(176,255,high),(int)lerp(210,255,high),(int)lerp(140,255,high));
  vgMeadow.at[turf][patch][n++]=trs({p.x,.115f,p.y},(h&3)*PI*.5f,0,0,{vgScale,vgScale*high,vgScale});
}
static void vgPutCell(const VegCell&c,float d){
  const v2 o{c.x*vgCell,c.z*vgCell}; const uint32_t h=hash2(c.x,c.z); const float high=c.turf==VT_LAWN?1-smoothstep(vgTurfRange*.5f,vgTurfRange,d):1.f;
  bool full=true; for(uint16_t r:c.row)full&=r==0xffff;
  if(full){vgPut(c.turf,d<vgTurfRange*.23f?VP_NEAR:d<vgTurfRange*.5f?VP_MID:VP_FAR,o+v2{4,4},high,h);return;}
  if(d>vgTurfRange*.7f)return;
  for(int bz=0;bz<4;bz++)for(int bx=0;bx<4;bx++){
    const uint16_t mask=0xf<<(bx*4); int set=0; for(int j=0;j<4;j++)set+=__builtin_popcount(c.row[bz*4+j]&mask);
    if(set==16){vgPut(c.turf,VP_BLOCK,o+v2{bx*2+1.f,bz*2+1.f},high,h>>(bz*4+bx));continue;}
    if(set&&d<vgTurfRange*.35f)for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(c.row[bz*4+j]>>(bx*4+i)&1)vgPut(c.turf,VP_TUFT,o+v2{bx*2+(i+.5f)*vgBit,bz*2+(j+.5f)*vgBit},high,h>>(i+j));
  }
}
static void vgGatherField(v2 e){
  const int cx=(int)floorf(e.x/vgField),cz=(int)floorf(e.y/vgField),R=(int)(vgFieldRange/vgField);
  for(int z=cz-R;z<=cz+R;z++)for(int x=cx-R;x<=cx+R;x++){
    const v2 c{(x+.5f)*vgField,(z+.5f)*vgField}; const float d=len(c-e); if(d>vgFieldRange||d<vgTurfRange-vgField*.35f)continue;
    VegField&f=vgMeadow.field[(z&63)*64+(x&63)];
    if(f.x!=x||f.z!=z)f={(int16_t)x,(int16_t)z,(uint8_t)(vgGrassAround(c,vgField*.45f)&&vgGrassAround(c,vgField*.22f)&&vgTurfAt(c)!=VT_LAWN)};
    if(f.grown)vgPut(VT_MEADOW,VP_FIELD,c,1-smoothstep(vgFieldRange*.55f,vgFieldRange,d),hash2(x,z));
  }
}
static void vgGatherTurf(v2 e){
  VegMeadow&f=vgMeadow; f.eye=e; f.pending=0; memset(f.count,0,sizeof f.count);
  if(gMapId==MAP_TEMPELHOF)vgGatherField(e);
  const int cx=(int)floorf(e.x/vgCell),cz=(int)floorf(e.y/vgCell),R=(int)(vgTurfRange/vgCell)+1; int budget=gShotMode?1000:vgCellsPerFrame;
  for(int ring=0;ring<=R;ring++)for(int z=cz-ring;z<=cz+ring;z++)for(int x=cx-ring;x<=cx+ring;x+=(abs(z-cz)==ring||!ring)?1:2*ring){
    const float d=std::max(0.f,len(v2{(x+.5f)*vgCell,(z+.5f)*vgCell}-e)-vgCell*.5f); if(d>=vgTurfRange)continue;
    VegCell&c=f.cell[(z&15)*16+(x&15)];
    if(c.x!=x||c.z!=z){if(!budget){f.pending++;continue;}budget--;vgClassify(c,x,z);}
    vgPutCell(c,d);
  }
}
static void vgDrawTurf(v2 e){
  VegMeadow&f=vgMeadow; if(gCam.eye.y>vgTurfRange||gWorld.snowCover>.45f)return;
  static int season=-1; if(!f.mesh[0][0]||season!=stSeasonNow()){season=stSeasonNow();for(int t=0;t<VT_COUNT;t++)for(int p=0;p<VP_COUNT;p++){Mesh m;if(p<VP_FIELD)vgTurfMesh(m,t,p);else if(t==VT_MEADOW)vgFieldMesh(m);if(f.mesh[t][p])rdFree(f.mesh[t][p]);f.mesh[t][p]=rdUpload(m);}}
  if(f.pending||len(e-f.eye)>.6f)vgGatherTurf(e);
  for(int t=0;t<VT_COUNT;t++)for(int p=0;p<VP_COUNT;p++)if(f.count[t][p])rdInst(f.mesh[t][p],f.at[t][p],f.tint[t][p],f.count[t][p]);
}
void vegInit(){
  vgForest.plants.swap(vgPlanted); vgPlanted.clear(); if(gMapId==MAP_TIERGARTEN)vgPlantWoods(vgForest.plants);
  const size_t n=vgForest.plants.size(); vgForest.at.resize(n);vgForest.tint.resize(n);vgForest.bucket.resize(n); vgForest.eye=vgMeadow.eye={1e9f,1e9f};
  for(VegCell&c:vgMeadow.cell)c.x=INT32_MAX;
  for(VegField&c:vgMeadow.field)c.x=INT16_MAX;
  LOGI("veg: %d plants",(int)n);
}
void vegDraw(){
  if(gPass==PS_SHADOW_DYN)return; VegForest&f=vgForest; const v2 e{gCam.eye.x,gCam.eye.z};
  if(gPass==PS_MAIN&&f.season!=stSeasonNow()){vgBuildForest();f.eye={1e9f,1e9f};}
  if(len(e-f.eye)>5)vgGatherForest(e);
  for(int k=0;k<VG_KINDS;k++)for(int l=0;l<VG_LODS;l++){
    const int b=k*VG_LODS+l,n=f.start[b+1]-f.start[b]; if(n&&(gPass==PS_MAIN||l<VL_HORIZON))rdInst(gPass==PS_MAIN?f.mesh[k][l]:f.caster[k]?f.caster[k]:f.mesh[k][std::min(l+1,(int)VL_FAR)],&f.at[f.start[b]],&f.tint[f.start[b]],n);
  }
  if(gPass==PS_MAIN&&!rdRefl&&gState!=GS_LOOK)vgDrawTurf(e);
}
