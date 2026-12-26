struct TgwRing{ v3 p; float rx,ry,fold; };
struct TgwFig{ Mesh*m; LmF f; float s; uint8_t mat; uint32_t col; int seg;
  v3 at(float x,float y,float z)const{ return f.at(x*s,y*s,z*s); } };
struct TgwPose{ bool robe; v3 elbowL,handL,elbowR,handR; int hat; bool cape,beard; };
struct TgwStatue{ v2 p; float yaw,scale,base; uint8_t kind; uint32_t tint; };
struct TgwLamp{ v2 p; float yaw; uint8_t type; };
struct TgwFloat{ v2 p; float phase,reach; uint8_t kind; };
enum TgwKind{ TK_MARSHAL,TK_CHANCELLOR,TK_QUEEN,TK_KING,TK_NYMPH,TK_POET,TK_SEATED,TK_HUNTER,TK_BISON,TK_BOAR,TK_HOUND,TK_FOX,TK_HARE,TK_LION,TK_RIVER,TK_COUNT };
enum TgwFloatKind{ TF_BOAT,TF_SWAN,TF_DUCK,TF_KINDS };
const int TGW_LAMPS=6;

static const v2 tgwColumn{-365.1f,-56.5f};
static const float tgwAxisYaw=-1.676f,tgwHi=16,tgwWaterY=-2.5f;
static const v2 tgwTemple[4]={{-487.8f,-77.1f},{-479.9f,-9.1f},{-244.6f,-34.6f},{-251.7f,-102.1f}};
static const v2 tgwPalace{-187.f,-390.6f},tgwOval{-294.6f,-251.8f},tgwTank{-1481.f,161.f},tgwTeahouse{-493.9f,-348.f},tgwLoeweA{-659.f,179.1f},tgwLoeweB{-676.f,171.1f},tgwCafe{-745.f,390.f};
static const uint32_t tgwRedGranite=rgb(196,120,104),tgwBronze=rgb(96,84,62),tgwPatina=rgb(108,138,118),tgwMarbleCol=rgb(240,238,232),tgwGold=rgb(246,178,44),tgwIron=rgb(44,52,48),tgwWhite=rgb(250,248,242);
static const TgwStatue tgwStatues[]={
  {{-389.6f,-208.9f},2.98f,3.35f,7.2f,TK_CHANCELLOR,tgwPatina},{{-329.f,-159.7f},3.48f,2.75f,4.6f,TK_KING,tgwMarbleCol},{{-429.5f,-145.7f},2.51f,2.2f,4.2f,TK_MARSHAL,tgwPatina},
  {{613.1f,353.4f},.1f,1.45f,3.4f,TK_QUEEN,tgwMarbleCol},{{608.9f,268.9f},3.1f,1.5f,3.6f,TK_KING,tgwMarbleCol},{{665.4f,393.4f},-.9f,1.4f,2.2f,TK_MARSHAL,tgwMarbleCol},
  {{66.2f,-12.2f},2.2f,1.25f,1.7f,TK_NYMPH,tgwMarbleCol},{{138.f,130.9f},2.4f,1.5f,2.2f,TK_POET,tgwMarbleCol},{{431.5f,435.f},3.14f,1.4f,1.5f,TK_SEATED,tgwMarbleCol},
  {{-489.f,460.6f},.4f,1.5f,1.5f,TK_POET,tgwMarbleCol},{{-357.3f,420.8f},.3f,1.4f,1.4f,TK_NYMPH,tgwMarbleCol},
  {{-474.f,74.7f},.8f,1.35f,1.5f,TK_BISON,tgwBronze},{{-466.f,81.f},.8f,1.3f,1.5f,TK_BOAR,tgwBronze},{{-464.4f,82.6f},.8f,1.3f,1.5f,TK_HUNTER,tgwBronze},{{-475.6f,73.2f},.8f,1.3f,1.5f,TK_HUNTER,tgwBronze},
  {{-622.5f,269.7f},-2.3f,1.5f,1.5f,TK_FOX,tgwBronze},{{-621.f,268.2f},-2.3f,1.3f,1.5f,TK_HUNTER,tgwBronze},{{-613.2f,276.4f},-2.3f,1.6f,1.5f,TK_HARE,tgwBronze},{{-611.8f,275.f},-2.3f,1.3f,1.5f,TK_HOUND,tgwBronze},
  {{239.4f,-327.7f},2.6f,1.4f,1.5f,TK_RIVER,tgwMarbleCol},{{251.7f,-324.3f},3.1f,1.4f,1.5f,TK_RIVER,tgwMarbleCol},{{266.2f,-329.f},-2.7f,1.4f,1.5f,TK_RIVER,tgwMarbleCol},{{272.2f,-337.4f},-1.9f,1.4f,1.5f,TK_RIVER,tgwMarbleCol},
  {{407.1f,-300.4f},2.6f,1.35f,1.8f,TK_HUNTER,tgwMarbleCol},{{420.4f,-293.5f},-1.4f,1.35f,1.8f,TK_MARSHAL,tgwMarbleCol},{{410.9f,-275.8f},-.2f,1.35f,1.8f,TK_NYMPH,tgwMarbleCol},{{396.9f,-283.8f},1.4f,1.35f,1.8f,TK_HUNTER,tgwMarbleCol},
  {{624.9f,-226.9f},.6f,1.4f,1.4f,TK_HUNTER,tgwPatina},{{-332.9f,-338.4f},1.f,1.1f,.9f,TK_HOUND,tgwBronze}};
static const v2 tgwLawns[]={{-560,-230},{-548,-222},{-600,-260},{-610,-282},{-530,120},{-520,132},{-545,118},{-150,60},{-140,72},{60,300},{72,292},{230,60},{250,66},{420,60},{436,70},{-250,130},{-262,138}};

struct TgwWorld{ int map=-1,cafe=-1; std::vector<uint8_t> owned; std::vector<TgwLamp> lamps; std::vector<TgwFloat> floats; };
static TgwWorld tgwW;
static GpuMesh tgwStatueMesh[TK_COUNT],tgwFloatMesh[TF_KINDS],tgwLampPost[TGW_LAMPS],tgwLampGlass[TGW_LAMPS],tgwRabbitMesh;

static void tgwLoft(Mesh&m,const TgwRing*r,int n,v3 side,int seg,uint8_t mat,uint32_t col,int folds=0){
  v3 P[20][33]; seg=std::min(seg,32); n=std::min(n,20);
  for(int i=0;i<n;i++){
    v3 d=norm(r[std::min(i+1,n-1)].p-r[std::max(i-1,0)].p),x=norm(side-d*dot(d,side)),y=cross(d,x);
    for(int s=0;s<=seg;s++){ float t=2*PI*(s%seg)/seg,k=1+r[i].fold*sinf(folds*t+i*.55f); P[i][s]=r[i].p+x*(cosf(t)*r[i].rx*k)+y*(sinf(t)*r[i].ry*k); } }
  uint32_t base=(uint32_t)m.v.size();
  for(int i=0;i<n;i++)for(int s=0;s<=seg;s++){
    v3 du=P[i][(s%seg)+1]-P[i][(s+seg-1)%seg],dv=P[std::min(i+1,n-1)][s]-P[std::max(i-1,0)][s];
    m.vert(P[i][s],norm(cross(du,dv)),mat,col,{(float)s/seg*4,(float)i*.25f}); }
  for(int i=0;i+1<n;i++)for(int s=0;s<seg;s++){ uint32_t a=base+i*(seg+1)+s,b=a+seg+1; m.tri(a,a+1,b+1); m.tri(a,b+1,b); } }

static void tgwDisc(Mesh&m,v3 c,float r,int seg,uint8_t mat,uint32_t col,float k=.5f){
  uint32_t b=m.vert(c,{0,1,0},mat,col,{r*k,r*k}); for(int i=0;i<=seg;i++){ float a=2*PI*i/seg; v2 d{cosf(a)*r,-sinf(a)*r}; m.vert(c+v3{d.x,0,d.y},{0,1,0},mat,col,{(d.x+r)*k,(d.y+r)*k}); if(i)m.tri(b,b+i,b+i+1); } }

static void tgwLimb(const TgwFig&g,v3 a,v3 b,v3 c,float r0,float r1,float r2){
  v3 e=lerp(a,b,.5f),h=c+norm(c-b)*(r2*2.6f);
  TgwRing q[7]={{g.at(a.x,a.y,a.z),r0*.7f*g.s,r0*.7f*g.s,0},{g.at(e.x,e.y,e.z),r0*g.s,r0*g.s,0},{g.at(b.x,b.y,b.z),r1*g.s,r1*g.s,0},{g.at(lerp(b.x,c.x,.4f),lerp(b.y,c.y,.4f),lerp(b.z,c.z,.4f)),r1*1.05f*g.s,r1*g.s,0},{g.at(c.x,c.y,c.z),r2*g.s,r2*g.s,0},{g.at(lerp(c.x,h.x,.5f),lerp(c.y,h.y,.5f),lerp(c.z,h.z,.5f)),r2*1.35f*g.s,r2*.9f*g.s,0},{g.at(h.x,h.y,h.z),r2*.3f*g.s,r2*.3f*g.s,0}};
  tgwLoft(*g.m,q,7,g.f.r,std::max(5,g.seg/2),g.mat,g.col); }

static void tgwColumnLoft(const TgwFig&g,const float(*q)[5],int n,float x,int seg,int folds){
  TgwRing r[20]; for(int i=0;i<n;i++)r[i]={g.at(x,q[i][0],q[i][1]),q[i][2]*g.s,q[i][3]*g.s,q[i][4]};
  tgwLoft(*g.m,r,n,g.f.r,seg,g.mat,g.col,folds); }

static void tgwHead(const TgwFig&g,float y,float z,int hat,bool beard){
  const float q[9][5]={{y-.07f,z-.01f,.056f,.058f,0},{y,z,.052f,.056f,0},{y+.03f,z+.02f,.062f,.076f,0},{y+.08f,z+.018f,.074f,.092f,0},{y+.14f,z+.01f,.079f,.099f,0},{y+.19f,z,.078f,.099f,0},{y+.235f,z-.005f,.062f,.08f,0},{y+.262f,z-.006f,.034f,.044f,0},{y+.268f,z-.006f,.002f,.002f,0}};
  tgwColumnLoft(g,q,9,0,g.seg,0);
  const float hair[6][5]={{y+.03f,z-.045f,.05f,.04f,.08f},{y+.1f,z-.035f,.088f,.075f,.06f},{y+.17f,z-.022f,.092f,.092f,.05f},{y+.225f,z-.012f,.078f,.09f,.05f},{y+.268f,z-.008f,.042f,.05f,.04f},{y+.278f,z-.008f,.002f,.002f,0}};
  tgwColumnLoft(g,hair,6,0,g.seg,7);
  TgwRing nose[3]={{g.at(0,y+.135f,z+.1f),.009f*g.s,.006f*g.s,0},{g.at(0,y+.1f,z+.122f),.015f*g.s,.012f*g.s,0},{g.at(0,y+.088f,z+.108f),.004f*g.s,.004f*g.s,0}};
  tgwLoft(*g.m,nose,3,g.f.r,5,g.mat,g.col);
  if(beard){ const float b[4][5]={{y-.05f,z+.075f,.01f,.008f,0},{y,z+.07f,.05f,.035f,.1f},{y+.05f,z+.065f,.062f,.045f,.08f},{y+.075f,z+.07f,.03f,.02f,0}}; tgwColumnLoft(g,b,4,0,g.seg,6); }
  if(hat==1){ const float h[7][5]={{y+.13f,z+.0f,.115f,.145f,0},{y+.15f,z,.1f,.122f,0},{y+.2f,z,.095f,.115f,0},{y+.27f,z,.07f,.082f,0},{y+.3f,z,.02f,.02f,0},{y+.36f,z,.012f,.012f,0},{y+.44f,z,.002f,.002f,0}}; tgwColumnLoft(g,h,7,0,g.seg,0); }
  if(hat==2)for(int i=0;i<18;i++){ float a=2*PI*i/18; v3 c=g.at(cosf(a)*.09f,y+.18f,z+sinf(a)*.112f),t=g.at(cosf(a+.45f)*.108f,y+.215f,z+sinf(a+.45f)*.13f); TgwRing l[3]={{c,.004f*g.s,.004f*g.s,0},{lerp(c,t,.5f),.02f*g.s,.008f*g.s,0},{t,.002f*g.s,.002f*g.s,0}}; tgwLoft(*g.m,l,3,g.f.r,4,g.mat,g.col); } }

static void tgwHuman(const TgwFig&g,const TgwPose&P){
  if(P.robe){
    const float q[12][5]={{0,.02f,.31f,.27f,.13f},{.06f,.02f,.30f,.26f,.13f},{.3f,.03f,.245f,.215f,.11f},{.55f,.05f,.215f,.19f,.09f},{.8f,.02f,.205f,.165f,.06f},{.97f,0,.195f,.15f,.05f},{1.1f,0,.145f,.115f,.03f},{1.22f,.01f,.16f,.125f,.02f},{1.34f,.025f,.18f,.135f,.015f},{1.45f,0,.17f,.105f,0},{1.52f,-.01f,.09f,.07f,0},{1.57f,0,.054f,.056f,0}};
    tgwColumnLoft(g,q,12,0,g.seg*2,11);
    const float sash[6][5]={{.9f,.0f,.215f,.17f,.05f},{1.f,.01f,.21f,.165f,.09f},{1.06f,.01f,.18f,.145f,.09f},{1.1f,0,.16f,.13f,.06f},{1.14f,0,.158f,.128f,.04f},{1.16f,0,.14f,.11f,0}};
    tgwColumnLoft(g,sash,6,0,g.seg,8);
  } else {
    for(int k=-1;k<=1;k+=2){ float x=k*.105f,z=k>0?.09f:-.02f;
      const float leg[9][5]={{.0f,z+.06f,.052f,.13f,0},{.05f,z+.055f,.052f,.125f,0},{.1f,z+.01f,.05f,.062f,0},{.28f,z,.062f,.068f,0},{.42f,z,.07f,.072f,0},{.5f,z+.015f,.064f,.07f,0},{.52f,z+.01f,.072f,.078f,0},{.75f,z*.5f,.088f,.095f,0},{.98f,0,.1f,.11f,0}};
      tgwColumnLoft(g,leg,9,x,g.seg,0); }
    const float coat[13][5]={{.56f,-.01f,.25f,.2f,.06f},{.6f,-.01f,.245f,.195f,.06f},{.8f,-.005f,.22f,.17f,.04f},{.96f,0,.195f,.15f,.02f},{1.06f,0,.165f,.13f,0},{1.08f,0,.176f,.14f,0},{1.13f,0,.176f,.14f,0},{1.15f,0,.166f,.13f,0},{1.28f,.015f,.19f,.14f,0},{1.38f,.015f,.205f,.138f,0},{1.46f,0,.19f,.11f,0},{1.52f,-.01f,.085f,.075f,0},{1.57f,0,.062f,.064f,0}};
    tgwColumnLoft(g,coat,13,0,g.seg*2,9);
    for(int k=-1;k<=1;k+=2){ TgwRing ep[3]={{g.at(k*.13f,1.475f,0),.03f*g.s,.06f*g.s,0},{g.at(k*.2f,1.48f,0),.03f*g.s,.075f*g.s,0},{g.at(k*.255f,1.45f,0),.01f*g.s,.03f*g.s,0}}; tgwLoft(*g.m,ep,3,{0,1,0},8,g.mat,g.col); }
  }
  tgwLimb(g,{-.185f,1.45f,0},P.elbowL,P.handL,P.robe?.056f:.072f,P.robe?.043f:.058f,.032f);
  tgwLimb(g,{.185f,1.45f,0},P.elbowR,P.handR,P.robe?.056f:.072f,P.robe?.043f:.058f,.032f);
  if(P.cape){ const float c[7][5]={{.05f,-.24f,.33f,.05f,.2f},{.35f,-.22f,.31f,.055f,.17f},{.8f,-.17f,.28f,.055f,.12f},{1.15f,-.11f,.25f,.06f,.07f},{1.38f,-.06f,.235f,.075f,.03f},{1.49f,-.03f,.18f,.07f,0},{1.53f,-.01f,.1f,.06f,0}}; tgwColumnLoft(g,c,7,0,g.seg*2,10); }
  tgwHead(g,1.6f,.015f,P.hat,P.beard); }

static void tgwRod(const TgwFig&g,v3 a,v3 b,float r){ g.m->tube(g.at(a.x,a.y,a.z),g.at(b.x,b.y,b.z),r*g.s,std::max(5,g.seg/2),g.mat,g.col); }

static void tgwWing(const TgwFig&g,float side){
  for(int layer=0;layer<2;layer++)for(int i=0;i<12;i++){
    float t=i/11.f,a=lerp(-1.25f,1.15f,t),L=(layer?.42f:.95f)*lerp(.62f,1.15f,t);
    v3 root{side*lerp(.08f,.5f,t),lerp(1.28f,1.86f,sqrtf(t)),lerp(-.12f,-.36f,t)-layer*-.035f},dir{side*cosf(a)*.72f,sinf(a),-.42f*cosf(a)};
    v3 p[4]={root,root+dir*(L*.35f),root+dir*(L*.8f)+v3{0,.02f,-.03f},root+dir*L+v3{0,.05f,-.05f}};
    const float w[4]={.035f,.062f,.055f,.006f}; TgwRing r[4];
    for(int k=0;k<4;k++)r[k]={g.at(p[k].x,p[k].y,p[k].z),w[k]*g.s,.012f*g.s,0};
    v3 flat=norm(g.f.r*(-sinf(a)*side)+v3{0,cosf(a)*.8f,0}); tgwLoft(*g.m,r,4,flat,6,g.mat,g.col); } }

static void tgwVictoria(const LmF&F,float y,float scale,int lod){
  TgwFig g{F.m,lmSub(F,0,y,0,0),scale,M_CARPAINT,tgwGold,lod?7:14};
  tgwHuman(g,{true,{-.42f,1.3f,.12f},{-.5f,1.52f,.3f},{.36f,1.72f,.1f},{.42f,2.06f,.2f},1,true,false});
  tgwWing(g,-1); tgwWing(g,1);
  int n=lod?8:20; for(int i=0;i<n;i++){ float a=2*PI*i/n,b=2*PI*(i+1)/n; tgwRod(g,{.44f+cosf(a)*.13f,2.26f+sinf(a)*.13f,.22f},{.44f+cosf(b)*.13f,2.26f+sinf(b)*.13f,.22f},.026f); }
  tgwRod(g,{-.52f,.1f,.24f},{-.5f,2.3f,.34f},.018f); tgwRod(g,{-.62f,2.42f,.34f},{-.38f,2.42f,.34f},.03f); tgwRod(g,{-.5f,2.3f,.34f},{-.5f,2.54f,.34f},.03f);
  for(int k=0;k<4;k++){ float w=.12f*(1-k*.18f); v3 a{(k&1?1.f:-1.f)*.12f,.5f-k*.06f,-.2f},b{(k&1?1.f:-1.f)*(.3f+k*.03f),.2f,-.55f-k*.07f}; TgwRing r[3]={{g.at(a.x,a.y,a.z),w*g.s,.05f*g.s,0},{g.at((a.x+b.x)*.5f,.42f,-.4f),w*1.1f*g.s,.035f*g.s,.1f},{g.at(b.x,b.y,b.z),.01f*g.s,.01f*g.s,0}}; tgwLoft(*g.m,r,3,F.r,8,g.mat,g.col,3); } }

static void tgwCannon(const LmF&F,float y,float r,float angle,float h,int lod){
  v3 o=F.o+v3{cosf(angle)*r,y,sinf(angle)*r};
  if(lod){ F.m->cyl(o,.27f,.17f,h,4,M_CARPAINT,tgwGold,false); return; }
  const v2 q[13]={{.02f,0},{.1f,.06f},{.06f,.16f},{.27f,.24f},{.29f,.42f},{.26f,.5f},{.25f,h*.36f},{.28f,h*.38f},{.23f,h*.42f},{.19f,h*.86f},{.2f,h*.9f},{.26f,h*.96f},{.15f,h}};
  F.m->lathe(o,q,13,8,M_CARPAINT,tgwGold); }

static void tgwRelief(const LmF&F,float hz,float y,int lod){
  lmBox(F,0,y-.15f,hz+.02f,6.4f,2.5f,.1f,M_COPPER,tgwBronze); if(lod)return;
  for(int i=0;i<22;i++){ uint32_t h=hash2(i,(int)(F.yaw*100)); float x=-5.9f+i*.56f+((h&7)-3)*.03f,lean=((int)(h>>4&7)-3)*.05f,s=1.12f+(h>>8&3)*.05f;
    TgwRing b[7]={{F.at(x-lean,y,hz+.12f),.16f*s,.1f,.1f},{F.at(x-lean*.5f,y+.5f*s,hz+.14f),.15f*s,.1f,.1f},{F.at(x,y+.95f*s,hz+.15f),.15f*s,.1f,0},{F.at(x+lean*.5f,y+1.35f*s,hz+.16f),.2f*s,.1f,0},{F.at(x+lean*.7f,y+1.5f*s,hz+.15f),.07f*s,.07f,0},{F.at(x+lean,y+1.68f*s,hz+.17f),.09f*s,.09f,0},{F.at(x+lean,y+1.82f*s,hz+.15f),.02f*s,.02f,0}};
    tgwLoft(*F.m,b,7,F.r,7,M_COPPER,tgwBronze,5);
    F.m->tube(F.at(x+lean*.5f,y+1.35f*s,hz+.2f),F.at(x+lean*.5f+((h>>12&1)?.42f:-.42f),y+(1.05f+(h>>14&3)*.22f)*s,hz+.2f),.05f,5,M_COPPER,tgwBronze);
    if(h>>16&1)F.m->tube(F.at(x+.2f,y+.2f,hz+.16f),F.at(x+.32f+lean,y+2.2f,hz+.16f),.02f,4,M_COPPER,tgwBronze); } }

static void tgwRailing(const LmF&F,float y,float r,int n){
  for(int i=0;i<n;i++){ float a=2*PI*i/n,b=2*PI*(i+1)/n; v3 p=F.o+v3{cosf(a)*r,y,sinf(a)*r},q=F.o+v3{cosf(b)*r,y,sinf(b)*r}; F.m->tube(p,p+v3{0,1.15f,0},.03f,5,M_STEEL_PAINT,tgwIron);
    for(float h:{.15f,.65f,1.15f})F.m->tube(p+v3{0,h,0},q+v3{0,h,0},.025f,4,M_STEEL_PAINT,tgwIron); } }

static void tgwSiegessaeule(Mesh&m,int lod){
  LmF F{&m,{tgwColumn.x,0,tgwColumn.y},tgwAxisYaw,yawRight(tgwAxisYaw),yawFwd(tgwAxisYaw),0,0,0,lod};
  const int seg=lod?20:48; const uint32_t sand=rgb(226,204,170);
  const v2 plaza[3]={{29.7f,0},{29.7f,.2f},{29.4f,.22f}}; m.lathe(F.o,plaza,3,seg,M_GRANITE,rgb(214,206,196)); tgwDisc(m,F.o+v3{0,.22f,0},29.4f,seg,M_SLABS,rgb(214,206,196));
  v2 steps[14]; for(int i=0;i<7;i++){ steps[i*2]={17.6f-i*.42f,.22f+i*.19f}; steps[i*2+1]={17.6f-i*.42f,.41f+i*.19f}; }
  m.lathe(F.o,steps,14,seg,M_GRANITE,rgb(188,160,150)); tgwDisc(m,F.o+v3{0,1.55f,0},15.08f,seg,M_GRANITE,rgb(188,160,150));
  lmBox(F,0,1.5f,0,9.9f,.9f,9.9f,M_GRANITE,shade(tgwRedGranite,.9f)); lmBox(F,0,2.4f,0,9.4f,5.7f,9.4f,M_GRANITE,tgwRedGranite); lmBox(F,0,8.1f,0,9.75f,.28f,9.75f,M_GRANITE,tgwRedGranite); lmBox(F,0,8.38f,0,10.05f,.36f,10.05f,M_GRANITE,shade(tgwRedGranite,1.05f));
  for(int k=0;k<4;k++){ LmF S=lmSub(F,0,0,0,k*PI*.5f); tgwRelief(S,9.4f,4.1f,lod); if(!lod){ lmBox(S,0,6.5f,9.42f,6.6f,.18f,.16f,M_GRANITE,shade(tgwRedGranite,1.08f)); lmBox(S,0,3.72f,9.42f,6.6f,.2f,.2f,M_GRANITE,shade(tgwRedGranite,1.08f)); for(int s=-1;s<=1;s+=2)lmBox(S,s*8.4f,2.4f,9.42f,.8f,5.7f,.16f,M_GRANITE,shade(tgwRedGranite,.94f)); } }
  const v2 hall[4]={{8.9f,8.7f},{8.9f,9.f},{8.5f,9.02f},{8.5f,9.35f}}; m.lathe(F.o,hall,4,seg,M_GRANITE,rgb(200,170,160)); tgwDisc(m,F.o+v3{0,9.35f,0},8.5f,seg,M_GRANITE,rgb(200,170,160));
  m.cyl(F.o+v3{0,9.35f,0},5.4f,5.4f,4.5f,seg,M_MOSAIC,rgb(236,190,96),false);
  if(!lod){ const uint32_t robes[6]={rgb(170,44,40),rgb(48,76,140),rgb(236,226,206),rgb(60,104,70),rgb(120,60,110),rgb(214,150,50)};
    for(int i=0;i<44;i++){ float a=2*PI*i/44,s=1.55f+.12f*(hash2(i,5)&3); v3 d{cosf(a),0,sinf(a)},o=F.o+d*5.42f+v3{0,9.7f,0},side{-d.z,0,d.x};
      TgwRing b[6]={{o,.24f,.05f,.1f},{o+v3{0,.8f*s,0},.18f,.06f,.08f},{o+v3{0,1.3f*s,0},.24f,.06f,0},{o+v3{0,1.48f*s,0},.07f,.05f,0},{o+v3{0,1.65f*s,0},.16f,.08f,0},{o+v3{0,1.8f*s,0},.01f,.01f,0}};
      tgwLoft(m,b,4,side,8,M_MOSAIC,robes[hash2(i,9)%6],5); tgwLoft(m,b+3,3,side,7,M_MOSAIC,rgb(226,178,140)); } }
  for(int i=0;i<16;i++){ float a=2*PI*(i+.5f)/16; v3 c=F.o+v3{cosf(a)*7.5f,9.35f,sinf(a)*7.5f}; const v2 q[9]={{.62f,0},{.62f,.16f},{.5f,.24f},{.54f,.34f},{.44f,.42f},{.37f,3.85f},{.42f,3.9f},{.58f,4.25f},{.58f,4.45f}}; m.lathe(c,q,9,lod?5:14,M_GRANITE,rgb(206,132,116)); }
  const v2 roof[9]={{5.4f,13.8f},{8.2f,13.8f},{8.2f,14.5f},{8.35f,14.55f},{8.35f,14.9f},{8.7f,15.1f},{8.7f,15.3f},{5.2f,16.5f},{4.3f,16.6f}}; m.lathe(F.o,roof,9,seg,M_SANDSTONE,sand);
  const v2 torus[6]={{4.3f,16.4f},{4.3f,17.f},{4.05f,17.2f},{4.12f,17.5f},{3.75f,17.7f},{3.5f,18.f}}; m.lathe(F.o,torus,6,seg,M_SANDSTONE,sand);
  for(int k=0;k<4;k++){ float y=18.f+k*7.55f,r=3.42f-k*.2f; const v2 q[8]={{r,y},{r-.12f,y+6.7f},{r-.02f,y+6.8f},{r+.14f,y+7.f},{r+.14f,y+7.18f},{r-.02f,y+7.3f},{r-.1f,y+7.4f},{r-.2f,y+7.55f}}; m.lathe(F.o,q,8,seg,M_SANDSTONE,sand);
    for(int i=0;i<20;i++){ float a=2*PI*i/20,b=2*PI*(i+.5f)/20;
      if(!lod)m.box(F.o+v3{cosf(b)*(r+.02f),y+3.4f,sinf(b)*(r+.02f)},{.12f,3.1f,.14f},PI*.5f+b,M_SANDSTONE,shade(sand,1.05f));
      if(k<3)tgwCannon(F,y+.9f,r+.08f,a,4.9f,lod);
      else for(int s=0;s<(lod?1:5);s++){ float t0=(s-2.5f)/5*2*PI/20,t1=(s-1.5f)/5*2*PI/20,h0=5.4f-1.1f*cosf(t0*10),h1=5.4f-1.1f*cosf(t1*10); if(lod){t0=0;t1=2*PI/20;h0=h1=4.8f;} m.tube(F.o+v3{cosf(a+t0)*(r+.05f),y+h0,sinf(a+t0)*(r+.05f)},F.o+v3{cosf(a+t1)*(r+.05f),y+h1,sinf(a+t1)*(r+.05f)},.17f,lod?4:6,M_CARPAINT,tgwGold); } } }
  const v2 cap[8]={{2.55f,48.2f},{2.8f,48.5f},{2.8f,48.8f},{3.1f,49.2f},{3.9f,50.1f},{4.25f,50.2f},{4.25f,50.66f},{0,50.68f}}; m.lathe(F.o,cap,8,seg,M_SANDSTONE,sand);
  if(!lod)for(int i=0;i<8;i++){ float a=2*PI*i/8; v3 d{cosf(a),0,sinf(a)},s{-d.z,0,d.x},o=F.o+d*3.15f+v3{0,48.5f,0}; TgwRing e[5]={{o,.05f,.05f,0},{o+d*.15f+v3{0,.4f,0},.28f,.2f,0},{o+d*.3f+v3{0,.9f,0},.22f,.18f,0},{o+d*.4f+v3{0,1.15f,0},.11f,.12f,0},{o+d*.55f+v3{0,1.2f,0},.02f,.02f,0}}; tgwLoft(m,e,5,s,7,M_CARPAINT,tgwGold); for(int k=-1;k<=1;k+=2){ TgwRing w[4]={{o+v3{0,.85f,0}+d*.2f,.1f,.05f,0},{o+v3{0,1.05f,0}+s*(k*.45f)+d*.25f,.24f,.05f,0},{o+v3{0,.6f,0}+s*(k*.8f)+d*.2f,.18f,.04f,0},{o+v3{0,.1f,0}+s*(k*.95f)+d*.15f,.02f,.02f,0}}; tgwLoft(m,w,4,{0,1,0},6,M_CARPAINT,tgwGold); } }
  tgwRailing(F,50.66f,4.05f,lod?10:28);
  const v2 lantern[13]={{2.1f,50.66f},{2.1f,51.f},{1.85f,51.1f},{1.8f,54.f},{2.15f,54.2f},{2.15f,54.5f},{1.7f,54.7f},{1.5f,55.6f},{1.1f,56.4f},{1.25f,56.7f},{1.25f,57.1f},{.95f,57.4f},{.9f,58.3f}}; m.lathe(F.o,lantern,13,lod?12:28,M_SANDSTONE,sand); const v2 lid[2]={{.9f,58.3f},{0,58.3f}}; m.lathe(F.o,lid,2,12,M_CARPAINT,tgwGold);
  tgwVictoria(F,58.3f,3.6f,lod);
  if(!lod){ lmSolid(F,0,0,9.9f,9.9f,0,9); mapSolid(tgwColumn,{3.6f,3.6f},tgwAxisYaw,9,50.66f,0); mapSolid(tgwColumn,{12.f,12.f},tgwAxisYaw,0,1.55f,0); } }

static void tgwTunnelTemple(Mesh&m,int k,int lod){
  v2 c=tgwTemple[k],to=norm(tgwColumn-c); float yaw=to.x>0?PI*.5f+.1057f:-PI*.5f+.1057f; LmF F{&m,{c.x,0,c.y},yaw,yawRight(yaw),yawFwd(yaw),0,0,0,lod}; const uint32_t s=rgb(232,214,184);
  lmBox(F,0,0,0,7.5f,.25f,4.3f,M_GRANITE,rgb(196,190,182)); lmBox(F,0,.25f,0,7.15f,.22f,3.95f,M_GRANITE,rgb(204,198,190));
  lmBox(F,0,.47f,-1.3f,6.5f,4.3f,2.2f,M_SANDSTONE,s); lmBox(F,-6.f,.47f,1.6f,.55f,4.3f,1.7f,M_SANDSTONE,s); lmBox(F,6.f,.47f,1.6f,.55f,4.3f,1.7f,M_SANDSTONE,s);
  for(int i=0;i<5;i++)lmBox(F,-5.6f+i*2.8f,.47f,-3.53f,.42f,4.3f,.09f,M_SANDSTONE,shade(s,1.06f)); for(int e=-1;e<=1;e+=2)for(int i=0;i<3;i++)lmBox(F,e*6.58f,.47f,-2.9f+i*2.9f,.09f,4.3f,.42f,M_SANDSTONE,shade(s,1.06f));
  for(int i=0;i<4;i++){ v3 b=F.at(-3.75f+i*2.5f,.47f,2.85f); const v2 q[6]={{.42f,0},{.35f,3.7f},{.38f,3.78f},{.52f,4.f},{.52f,4.05f},{.52f,4.3f}}; m.lathe(b,q,6,lod?6:16,M_SANDSTONE,s); }
  lmBox(F,0,4.77f,0,6.9f,.62f,3.7f,M_SANDSTONE,s); lmBox(F,0,5.39f,0,7.3f,.24f,4.1f,M_SANDSTONE,shade(s,1.05f)); lmPediment(F,0,5.63f,-4.1f,4.1f,7.3f,1.5f,M_ROOF_BITUMEN,rgb(120,124,122),M_SANDSTONE,s);
  if(!lod){ for(int i=0;i<3;i++)lmBox(F,-2.5f+i*2.5f,.5f,.92f,.85f,3.f,.03f,M_FLAT,rgb(22,22,24)); lmBox(F,0,4.95f,3.72f,1.f,.28f,.02f,M_STEEL_PAINT,rgb(30,72,150)); lmSolid(F,0,-1.3f,6.5f,2.2f,0,6); lmSolid(F,-6,1.6f,.55f,1.7f,0,6); lmSolid(F,6,1.6f,.55f,1.7f,0,6); } }

static void tgwFacade(const LmF&F,float x0,float x1,float z,int axes,int lod,float eaves){
  v3 a=F.at(x1,0,z),b=F.at(x0,0,z); if(dot(cross(b-a,v3{0,1,0}),F.f)*(z>=0?1:-1)<0)std::swap(a,b);
  lmWindowGrid(*F.m,a,b,1.f,5.4f,axes,1,.36f,.62f,lod,tgwWhite); lmWindowGrid(*F.m,a,b,5.8f,eaves-.8f,axes,1,.34f,.5f,lod,tgwWhite);
  if(lod)return; float w=(x1-x0)/axes,s=z>=0?1:-1; for(int i=0;i<=axes;i++)lmBox(F,x0+i*w,.9f,z+s*.1f,.32f,eaves-1.3f,.12f,M_PLASTER,tgwWhite);
  lmBox(F,(x0+x1)*.5f,0,z+s*.12f,(x1-x0)*.5f,.9f,.18f,M_SANDSTONE,rgb(224,218,206)); }

static void tgwPalaceBlock(const LmF&F,float x,float z,float hx,float hz,int axX,int axZ,float eaves){
  LmF S=lmSub(F,x,0,z,0); lmBox(S,0,0,0,hx,eaves,hz,M_PLASTER,tgwWhite); lmCornice(S,0,0,hx,hz,eaves-.5f,tgwWhite,M_PLASTER); lmHip(S,0,eaves+.4f,0,hx+.3f,hz+.3f,4.2f,.25f,M_ROOF_TILE,rgb(206,186,176));
  tgwFacade(S,-hx,hx,hz,axX,F.lod,eaves); tgwFacade(S,-hx,hx,-hz,axX,F.lod,eaves);
  LmF T=lmSub(S,0,0,0,PI*.5f); tgwFacade(T,-hz,hz,hx,axZ,F.lod,eaves); tgwFacade(T,-hz,hz,-hx,axZ,F.lod,eaves); lmSolid(S,0,0,hx,hz,0,eaves+4); }

static void tgwBellevue(Mesh&m,int lod){
  const float yaw=2.217f; LmF F{&m,{tgwPalace.x,0,tgwPalace.y},yaw,yawRight(yaw),yawFwd(yaw),0,0,0,lod};
  tgwPalaceBlock(F,-1.7f,0,36.5f,7.8f,19,4,11.2f); tgwPalaceBlock(F,40.8f,34,6.2f,41,3,20,9.6f); tgwPalaceBlock(F,-44.2f,34,6.2f,41,3,20,9.6f);
  LmF C=lmSub(F,-1.7f,0,8.4f,0); lmBox(C,0,0,0,7.6f,11.4f,.9f,M_PLASTER,tgwWhite); lmBox(C,0,11.4f,0,8.1f,.7f,1.5f,M_PLASTER,tgwWhite); lmPediment(C,0,12.1f,-7,1.5f,8.2f,2.9f,M_ROOF_TILE,rgb(206,186,176),M_PLASTER,tgwWhite);
  for(int i=0;i<4;i++){ v3 b=C.at(-6.3f+i*4.2f,.9f,1.1f); const v2 q[7]={{.62f,0},{.62f,.25f},{.5f,.4f},{.43f,8.9f},{.5f,9.1f},{.72f,9.9f},{.72f,10.5f}}; m.lathe(b,q,7,lod?6:18,M_PLASTER,tgwWhite); }
  for(int i=0;i<3;i++){ lmBox(C,-4.2f+i*4.2f,.9f,.92f,1.15f,3.9f,.04f,M_WINDOW,rgb(180,196,206)); lmBox(C,-4.2f+i*4.2f,6.2f,.92f,1.05f,2.9f,.04f,M_WINDOW,rgb(180,196,206)); }
  lmBox(C,0,0,2.4f,8,.3f,2.2f,M_SANDSTONE,rgb(222,214,200)); lmBox(C,0,.3f,2.f,7.6f,.3f,1.7f,M_SANDSTONE,rgb(222,214,200)); lmBox(C,0,.6f,1.6f,7.2f,.3f,1.2f,M_SANDSTONE,rgb(222,214,200));
  for(int i=0;i<3;i++){ TgwFig g{&m,lmSub(C,(i-1)*6.6f,i==1?15.f:12.4f,.9f,(i-1)*.3f),1.45f,M_SANDSTONE,rgb(230,222,206),lod?6:10}; tgwHuman(g,{true,{-.36f,1.2f,.1f},{-.25f,1.05f,.28f},{.4f,1.3f,.1f},{.55f,1.55f,.2f},2,i==1,false}); }
  v3 pole=lmSub(F,-1.7f,0,0,0).at(0,15.f,-1); m.tube(pole,pole+v3{0,9,0},.09f,6,M_STEEL_PAINT,rgb(240,240,240));
  const uint32_t flag[3]={rgb(24,24,24),rgb(196,24,28),rgb(246,196,20)}; v3 fx=F.r;
  for(int k=0;k<3;k++)for(int s=0;s<6;s++)for(int side=0;side<2;side++){ auto P=[&](int i,float y){ return pole+fx*(i*.55f)+F.f*(sinf(i*1.1f)*.16f*i*.3f)+v3{0,8.8f-y-i*.05f,0}; }; v3 a=P(s,(k+1)*.7f),b=P(s+1,(k+1)*.7f),c=P(s+1,k*.7f),d=P(s,k*.7f); if(side)m.quad(b,a,d,c,M_FABRIC,flag[k],{0,0},{1,1}); else m.quad(a,b,c,d,M_FABRIC,flag[k],{0,0},{1,1}); }
  if(lod)return; v3 lawn=F.at(-1.7f,.13f,48); tgwDisc(m,lawn+v3{0,.06f,0},26,48,M_GRASS,rgb(150,178,120),.25f); const v2 kerb[4]={{26.25f,0},{26.25f,.1f},{26,.1f},{26,.06f}}; m.lathe(lawn,kerb,4,48,M_GRANITE,rgb(200,196,188));
  for(int i=0;i<28;i++){ float x=-1.7f+(i-13.5f)*3.4f; if(fabsf(x+1.7f)<4)continue; v3 p=F.at(x,0,82); m.box(p+v3{0,1.1f,0},{.05f,1.1f,.05f},yaw,M_STEEL_PAINT,tgwIron); m.box(p+v3{0,1.9f,0}+F.r*1.7f,{1.7f,.03f,.03f},yaw,M_STEEL_PAINT,tgwIron); m.box(p+v3{0,.35f,0}+F.r*1.7f,{1.7f,.03f,.03f},yaw,M_STEEL_PAINT,tgwIron); for(int k=1;k<12;k++)m.box(p+v3{0,1.1f,0}+F.r*(k*.283f),{.012f,1.f,.012f},yaw,M_STEEL_PAINT,tgwIron); } }

static void tgwPresidentOffice(Mesh&m,int lod){
  v3 axis=norm(v3{75,0,33}),side=cross(axis,v3{0,1,0}),o{tgwOval.x,0,tgwOval.y}; const int n=lod?24:64; const float H=15.6f; const uint32_t dark=rgb(70,72,76);
  auto P=[&](int i,float k,float y){ float a=2*PI*i/n; return o+axis*(cosf(a)*41*k)+side*(sinf(a)*21.5f*k)+v3{0,y,0}; };
  for(int i=0;i<n;i++){ v3 a=P(i,1,0),b=P(i+1,1,0); if(dot(cross(b-a,v3{0,1,0}),a-o)<0)std::swap(a,b); v3 u{0,H,0}; float w=len(b-a); m.quad(a,b,b+u,a+u,M_GRANITE,dark,{i*2.f,0},{i*2.f+w*.5f,H*.5f});
    lmWindowGrid(m,a,b,.8f,H-.9f,lod?1:2,4,.42f,.6f,lod); v3 r0=P(i,1,H),r1=P(i+1,1,H),q0=P(i,.62f,H),q1=P(i+1,.62f,H),t{0,3.2f,0}; bool f=cross(r1-r0,q0-r0).y>0;
    if(f){ m.quad(r0,r1,q1,q0,M_ROOF_BITUMEN,rgb(150,152,154),{0,0},{2,2}); m.quad(q0,q1,q1+t,q0+t,M_WINDOW,rgb(160,184,196),{0,0},{2,2}); } else { m.quad(r1,r0,q0,q1,M_ROOF_BITUMEN,rgb(150,152,154),{0,0},{2,2}); m.quad(q1,q0,q0+t,q1+t,M_WINDOW,rgb(160,184,196),{0,0},{2,2}); }
    uint32_t k=(uint32_t)m.v.size(); v3 top=o+v3{0,H+5,0}; v3 c0=f?q0+t:q1+t,c1=f?q1+t:q0+t; v3 nn=norm(cross(c1-c0,top-c0)); m.vert(c0,nn,M_WINDOW,rgb(180,200,210),{0,0}); m.vert(c1,nn,M_WINDOW,rgb(180,200,210),{1,0}); m.vert(top,nn,M_WINDOW,rgb(180,200,210),{.5f,2}); m.tri(k,k+1,k+2); }
  if(!lod){ float yaw=yawOf(axis); mapSolid(tgwOval,{19,30},yaw,0,H,0); mapSolid(tgwOval,{11,39},yaw,0,H,0); } }

static void tgwUmlauftank(Mesh&m,int lod){
  v3 d=norm(v3{44,0,11}),o{tgwTank.x,0,tgwTank.y}; float yaw=yawOf(cross(d,v3{0,1,0})); const uint32_t pink=rgb(236,120,160),blue=rgb(44,92,176); TgwRing r[20]; const int n=20;
  for(int i=0;i<n;i++){ float t=i/(n-1.f)*2*PI; v3 p=o+d*(copysignf(powf(fabsf(cosf(t)),.55f),cosf(t))*18.f)+v3{0,9.8f+copysignf(powf(fabsf(sinf(t)),.7f),sinf(t))*5.8f,0}; float rr=3.3f+.7f*sinf(t); r[i]={p,rr,rr,0}; }
  tgwLoft(m,r,n,cross(d,v3{0,1,0}),lod?10:28,M_CARPAINT,pink);
  LmF F{&m,o,yaw,yawRight(yaw),yawFwd(yaw),0,0,0,lod}; float bx=dot(d,F.r)>0?7.f:-7.f; lmBox(F,bx,13.5f,0,11.5f,10.8f,6.2f,M_PANEL,blue); lmBox(F,bx,24.3f,0,11.8f,.5f,6.5f,M_METAL,rgb(190,196,204)); lmFourGrids(F,bx,0,11.5f,6.2f,14.5f,23.6f,9,4,3,.7f,.42f);
  for(int i=-1;i<=1;i++)for(int k=-1;k<=1;k+=2){ v3 p=F.at(bx+i*8.f,0,k*5.2f); m.tube(p,p+v3{0,13.5f,0},.32f,8,M_STEEL_PAINT,blue); }
  if(!lod){ lmSolid(F,0,0,22,4.2f,0,9); for(int i=0;i<9;i++){ v3 p=o+d*(-16+i*4.f); m.box(p+v3{0,.9f,0},{2.2f,.9f,.35f},yawOf(d),M_CONCRETE,rgb(200,200,196)); } } }

static void tgwTables(Mesh&m,v2 c,float yaw,int cols,int rows,bool shades){
  v3 r=yawRight(yaw),f=yawFwd(yaw); const uint32_t wood=rgb(214,170,110);
  for(int i=0;i<cols;i++)for(int j=0;j<rows;j++){ v3 p=v3{c.x,.12f,c.y}+r*((i-(cols-1)*.5f)*3.6f)+f*((j-(rows-1)*.5f)*3.2f); if(mapWater(p.x,p.z))continue;
    m.box(p+v3{0,.76f,0},{1.1f,.03f,.32f},yaw,M_PLANKS,wood); for(int s=-1;s<=1;s+=2){ m.box(p+v3{0,.46f,0}+f*(s*.62f),{1.1f,.025f,.14f},yaw,M_PLANKS,wood); for(int k=-1;k<=1;k+=2){ m.box(p+v3{0,.37f,0}+r*(k*.85f)+f*(s*.2f),{.02f,.37f,.02f},yaw,M_STEEL_PAINT,rgb(40,70,50)); m.box(p+v3{0,.22f,0}+r*(k*.85f)+f*(s*.62f),{.02f,.22f,.1f},yaw,M_STEEL_PAINT,rgb(40,70,50)); } }
    uint32_t h=hash2(i*31+j,(int)c.x); for(int k=0;k<(int)(h&3);k++){ v3 g=p+v3{0,.79f,0}+r*(-.8f+k*.6f)+f*((h>>(4+k)&1)?.12f:-.14f); m.cyl(g,.035f,.045f,.15f,7,M_CARGLASS,rgb(232,170,50)); m.cyl(g+v3{0,.15f,0},.045f,.04f,.03f,7,M_FLAT,rgb(250,248,238)); }
    if(shades&&(i+j)%2==0){ m.tube(p,p+v3{0,2.5f,0},.025f,5,M_WOOD,wood); const v2 u[3]={{1.6f,2.15f},{.8f,2.42f},{0,2.62f}}; m.lathe(p,u,3,8,M_FABRIC,rgb(236,228,204)); const v2 w[2]={{0,2.58f},{1.6f,2.13f}}; m.lathe(p,w,2,8,M_FABRIC,rgb(190,180,156)); } } }

static void tgwThatchedTeahouse(Mesh&m,int lod){
  LmF F{&m,{tgwTeahouse.x,0,tgwTeahouse.y},.335f,yawRight(.335f),yawFwd(.335f),0,0,0,lod}; const uint32_t reed=rgb(158,136,98);
  lmBox(F,0,0,0,16.2f,3.2f,6.4f,M_BRICK_RED,rgb(222,190,170)); lmFourGrids(F,0,0,16.2f,6.4f,.6f,2.9f,10,4,1,.62f,.8f,rgb(240,238,230));
  for(int s=0;s<4;s++)lmHip(F,0,2.6f+s*.16f,0,17.4f-s*.05f,7.6f-s*.05f,6.6f,.35f,M_LEAFLITTER,shade(reed,.82f+s*.06f)); lmSolid(F,0,0,16.2f,6.4f,0,6);
  if(!lod)tgwTables(m,{F.at(0,0,-13).x,F.at(0,0,-13).z},.335f,6,3,true); }

static void tgwBulbString(Mesh&m,v3 a,v3 b){
  const int n=14; v3 q=a; for(int i=1;i<=n;i++){ float t=(float)i/n; v3 p=lerp(a,b,t)-v3{0,3.2f*t*(1-t),0}; m.tube(q,p,.012f,3,M_RUBBER,rgb(30,30,30)); m.cyl(p-v3{0,.12f,0},.04f,.065f,.13f,6,M_EMISSIVE,rgb(255,206,130)); q=p; } }

static void tgwBeerGarden(Mesh&m,int lod){
  if(lod)return; tgwTables(m,{-797,409},.68f,5,8,false); tgwTables(m,{-783,426},.68f,4,5,true); tgwTables(m,{-779,389},.2f,3,4,false);
  const v2 poles[6]={{-815,399},{-800,424},{-790,397},{-776,415},{-772,383},{-764,398}}; for(v2 p:poles)m.tube({p.x,0,p.y},{p.x,4.4f,p.y},.05f,6,M_WOOD,rgb(120,86,56));
  for(int i=0;i+2<6;i++)tgwBulbString(m,{poles[i].x,4.3f,poles[i].y},{poles[i+2].x,4.3f,poles[i+2].y}); for(int i=0;i<6;i+=2)tgwBulbString(m,{poles[i].x,4.3f,poles[i].y},{poles[i+1].x,4.3f,poles[i+1].y});
  LmF K{&m,{-808,0,413},.68f+PI*.5f,yawRight(.68f+PI*.5f),yawFwd(.68f+PI*.5f),0,0,0,0}; lmBox(K,0,0,0,3.2f,1.1f,1.3f,M_PLANKS,rgb(150,108,70)); lmBox(K,0,2.6f,0,3.6f,.14f,1.8f,M_PLANKS,rgb(90,70,50)); for(int s=-1;s<=1;s+=2)for(int k=-1;k<=1;k+=2)lmBox(K,s*3.f,0,k*1.2f,.07f,2.6f,.07f,M_WOOD,rgb(120,86,56)); lmSolid(K,0,0,3.2f,1.3f,0,2.7f);
  m.box({-801.f,-.1f,393.f},{7.f,.12f,1.2f},.35f,M_PLANKS,rgb(176,146,110)); }

static float tgwDeck(v2 p){ return std::max(.12f,mapGround(p.x,p.y,4)); }

static void tgwLoewenbruecke(Mesh&m,int lod){
  v3 A{tgwLoeweA.x,0,tgwLoeweA.y},B{tgwLoeweB.x,0,tgwLoeweB.y},d=norm(B-A),n=cross(d,v3{0,1,0}); float L=len(B-A),y=tgwDeck(lerp(tgwLoeweA,tgwLoeweB,.5f)); const uint32_t white=rgb(238,238,232);
  m.box(lerp(A,B,.5f)+v3{0,y+.02f,0},{L*.5f,.07f,1.05f},yawOf(d)-PI*.5f,M_PLANKS,rgb(176,150,120));
  for(int s=-1;s<=1;s+=2){ v3 o=n*(s*1.25f); auto C=[&](float t){ return lerp(A,B,t)+o+v3{0,y+.75f+1.55f*powf(fabsf(2*t-1),2.f),0}; };
    int k=lod?6:22; for(int i=0;i<k;i++){ m.tube(C((float)i/k),C((i+1.f)/k),.045f,lod?4:7,M_STEEL_PAINT,tgwIron); v3 a=C((float)i/k),b=a; b.y=y; if(i)m.tube(b,a,.014f,4,M_STEEL_PAINT,tgwIron); } m.tube(A+o+v3{0,y+1.f,0},B+o+v3{0,y+1.f,0},.03f,5,M_STEEL_PAINT,tgwIron);
    for(int e=0;e<2;e++){ v3 p=(e?B+d*1.1f:A-d*1.1f)+n*(s*1.75f); m.box(p+v3{0,.7f,0},{.55f,.7f,1.f},yawOf(d),M_SANDSTONE,white); m.box(p+v3{0,1.44f,0},{.64f,.06f,1.1f},yawOf(d),M_SANDSTONE,white); if(!lod)mapSolid({p.x,p.z},{.55f,1.f},yawOf(d),0,2.6f,0); } } }

static void tgwFlowerBed(Mesh&m,v3 c,float r0,float r1,uint32_t seed,const uint32_t*cols,int nc){
  Rng R{seed}; int n=(int)((r1*r1-r0*r0)*44);
  for(int i=0;i<n;i++){ float a=R.f()*2*PI,r=sqrtf(lerp(r0*r0,r1*r1,R.f())),h=R.r(.24f,.44f),turn=R.f()*2*PI; v3 p=c+v3{cosf(a)*r,.08f,sinf(a)*r},q=p+v3{R.r(-.05f,.05f),h,R.r(-.05f,.05f)};
    uint32_t green=rgb(66+R.i(26),108+R.i(30),44),petal=shade(cols[R.i(nc)],R.r(.86f,1.1f));
    for(int k=0;k<3;k++){ float t=turn+k*2.1f; v3 s=yawRight(t)*.05f,o=yawFwd(t)*.14f,n=norm(yawFwd(t)+v3{0,1.2f,0}); uint32_t b=m.vert(p-s,n,M_CLOTH,shade(green,.6f),{0,0},170); m.vert(p+s,n,M_CLOTH,shade(green,.6f),{0,0},170); m.vert(p+o+v3{0,h*.8f,0},n,M_CLOTH,green,{0,0}); m.tri(b,b+1,b+2); m.tri(b,b+2,b+1); }
    float w=R.r(.055f,.1f); uint32_t b=m.vert(q,{0,1,0},M_CLOTH,shade(petal,.7f),{0,0}); for(int k=0;k<=6;k++){ float t=turn-k*PI/3; v3 d=yawFwd(t); m.vert(q+d*w+v3{0,.028f,0},norm(v3{0,1,0}-d*.5f),M_CLOTH,petal,{0,0}); if(k)m.tri(b,b+k,b+k+1); } } }

static void tgwGardens(Mesh&m,v2 lo,v2 hi,int lod){
  if(lod)return; struct Bed{v2 p;float r0,r1;int pal;}; static const Bed beds[]={{{613.1f,353.4f},2.2f,3.9f,0},{{632,372},.0f,3.2f,1},{{622,384},.0f,2.4f,2},{{645,380},.0f,2.4f,0},{{608.9f,268.9f},2.4f,3.8f,2},{{66.2f,-12.2f},1.8f,3.6f,3},{{82,-2},0,2.6f,3},{{92,8},0,2.6f,4},{{102,18},0,2.6f,3},{{112,28},0,2.6f,4},{{76,14},0,2.6f,4},{{88,26},0,2.6f,3},{{138,130.9f},2.2f,3.2f,1},{{-329.4f,-326.9f},0,4.5f,3},{{-338,-322},0,2.6f,2}};
  static const uint32_t pal[5][3]={{rgb(226,40,60),rgb(250,240,240),rgb(240,120,150)},{rgb(250,180,30),rgb(240,110,30),rgb(250,220,90)},{rgb(130,90,200),rgb(210,170,240),rgb(250,250,250)},{rgb(214,30,70),rgb(240,130,160),rgb(250,220,226)},{rgb(250,236,190),rgb(250,190,120),rgb(240,240,236)}};
  int i=0; for(const Bed&b:beds){ i++; if(b.p.x<lo.x||b.p.x>=hi.x||b.p.y<lo.y||b.p.y>=hi.y)continue; v3 c{b.p.x,.1f,b.p.y}; const v2 rim[3]={{b.r1+.15f,0},{b.r1+.12f,.1f},{b.r1,.1f}}; m.lathe(c,rim,3,28,M_SANDSTONE,rgb(206,196,176)); tgwDisc(m,c+v3{0,.09f,0},b.r1,28,M_LEAFLITTER,rgb(120,98,76)); tgwFlowerBed(m,c,b.r0,b.r1,(uint32_t)i*977,pal[b.pal],3); } }

static void tgwPedestal(Mesh&m,const TgwStatue&s,int lod){
  LmF F{&m,{s.p.x,0,s.p.y},s.yaw,yawRight(s.yaw),yawFwd(s.yaw),0,0,0,lod}; float h=s.base,w=std::max(.55f,s.scale*.42f); bool red=s.kind==TK_CHANCELLOR; uint8_t mt=red?M_GRANITE:s.tint==tgwMarbleCol?M_STONE:M_SANDSTONE; uint32_t c=red?tgwRedGranite:s.tint==tgwMarbleCol?rgb(232,228,220):rgb(214,200,178);
  lmBox(F,0,0,0,w*1.9f,.22f,w*1.9f,mt,shade(c,.86f)); lmBox(F,0,.22f,0,w*1.6f,.2f,w*1.6f,mt,shade(c,.9f)); lmBox(F,0,.42f,0,w*1.28f,h*.12f,w*1.28f,mt,c); lmBox(F,0,.42f+h*.12f,0,w*1.05f,h*.88f-.8f,w*1.05f,mt,c); lmBox(F,0,h-.38f,0,w*1.16f,.14f,w*1.16f,mt,c); lmBox(F,0,h-.24f,0,w*1.26f,.24f,w*1.26f,mt,shade(c,1.04f));
  if(!lod){ lmSolid(F,0,0,w*1.28f,w*1.28f,0,h); const char*t=red?"BISMARCK":s.kind==TK_QUEEN?"LUISE":s.kind==TK_SEATED?"RICHARD WAGNER":nullptr; if(t)textMesh(m,F.at(0,h*.62f,w*1.05f+.03f),F.f,red?.42f:.16f,rgb(150,120,60),t,M_COPPER,w*1.9f); }
  if(red)for(int k=0;k<4;k++){ LmF S=lmSub(F,0,0,0,k*PI*.5f); lmBox(S,0,.42f,w*1.9f,w*.72f,1.35f,w*.62f,M_GRANITE,shade(tgwRedGranite,.94f)); if(lod)continue; lmSolid(S,0,w*1.9f,w*.72f,w*.62f,0,1.8f); TgwFig g{&m,lmSub(S,0,1.77f,w*1.95f,0),1.75f,M_COPPER,tgwPatina,10};
    if(k==0)tgwHuman(g,{false,{-.42f,1.62f,0},{-.22f,1.92f,.05f},{.42f,1.62f,0},{.22f,1.92f,.05f},0,false,true}); else if(k==1)tgwHuman(g,{true,{-.36f,1.2f,.12f},{-.18f,1.05f,.3f},{.36f,1.2f,.12f},{.16f,1.1f,.32f},0,true,false}); else tgwHuman(g,{k==3,{-.38f,1.22f,.1f},{-.42f,1.f,.25f},{.4f,1.6f,.05f},{.45f,1.92f,.12f},k==3?2:0,true,false});
    if(k==0)m.lathe(g.at(0,2.12f,.05f),(const v2[9]){{0,-.5f},{.25f,-.43f},{.43f,-.25f},{.5f,0},{.43f,.25f},{.25f,.43f},{.12f,.48f},{.05f,.5f},{0,.5f}},9,18,M_COPPER,tgwPatina); } }

static void tgwExtras(Mesh&m,v2 lo,v2 hi,int lod){
  auto in=[&](v2 p){ return p.x>=lo.x&&p.x<hi.x&&p.y>=lo.y&&p.y<hi.y; };
  if(in({160.4f,184.9f})){ const v2 q[12]={{.75f,0},{.75f,.4f},{.5f,.5f},{.5f,1.5f},{.62f,1.6f},{.3f,1.8f},{.24f,4.2f},{.36f,4.4f},{.12f,4.55f},{.32f,4.95f},{.36f,5.2f},{.05f,5.35f}}; m.lathe({160.4f,.12f,184.9f},q,12,lod?7:18,M_SANDSTONE,rgb(226,214,190)); if(!lod)mapSolid({160.4f,184.9f},{.6f,.6f},0,0,5,0); }
  if(in({252.2f,-338.6f})&&!lod){ v3 c{252.2f,.1f,-338.6f}; const v2 q[5]={{2.9f,0},{2.9f,.55f},{2.6f,.6f},{2.55f,.35f},{0,.35f}}; m.lathe(c,q,4,32,M_SANDSTONE,rgb(222,212,192)); const v2 w[2]={{2.56f,.42f},{0,.42f}}; m.lathe(c,w,2,32,M_WATER,rgb(120,150,150)); const v2 b[7]={{.5f,.3f},{.3f,.8f},{.25f,1.5f},{.9f,1.75f},{1.f,1.9f},{.2f,1.8f},{0,2.f}}; m.lathe(c,b,7,20,M_SANDSTONE,rgb(222,212,192)); mapSolid({252.2f,-338.6f},{2.4f,2.4f},0,0,.7f,0); }
  if(in({163.1f,240.3f})){ m.box({163.1f,1.2f,240.3f},{1.7f,1.2f,.5f},.4f,M_STONE,rgb(222,214,196)); if(!lod)mapSolid({163.1f,240.3f},{1.7f,.5f},.4f,0,2.4f,0); }
  if(in({-1334.f,310.f})&&!lod){ tgwTables(m,{-1343,308},-.5f,4,4,true); tgwBulbString(m,{-1354,4,296},{-1338,4,319}); tgwBulbString(m,{-1338,4,319},{-1322,4,309}); }
  if(!lod)for(const v2&l:tgwLawns)if(in(l)){ uint32_t h=hash2((int)l.x,(int)l.y); const uint32_t c[4]={rgb(214,70,60),rgb(60,120,190),rgb(240,214,120),rgb(236,232,222)}; m.box({l.x,.135f,l.y},{.95f,.012f,.75f},(h&63)*.1f,M_FABRIC,c[h>>8&3]); m.box({l.x+1.1f,.27f,l.y+.3f},{.18f,.14f,.12f},.6f,M_FABRIC,c[h>>10&3]); } }

static float tgwAvenueZ(float x){ return -92.95f-.1057f*x; }
static bool tgwGasGarden(v2 p){ return p.x>-1287&&p.x<-1226&&p.y>92&&p.y<227; }
static bool tgwAvenueLamp(v2 p){ if(p.x>745||p.x<-1330)return false; float r=len(p-tgwColumn); return r<112?r>38:fabsf(fabsf(p.y-tgwAvenueZ(p.x))-17.f)<7; }

static float tgwKerbGap(v2 p,v2&away){
  static thread_local std::vector<int> b,r,a,n; mapNear(p,20,b,r,a,n); float best=1e9f;
  for(int i:r){ const Road&w=gMap.r[i]; if(w.kind!=RD_MAIN||w.tunnel)continue;
    for(int k=0;k+1<w.n;k++){ v2 e=w.p[k+1]-w.p[k],q=w.p[k]+e*saturate(dot(p-w.p[k],e)/std::max(1e-4f,dot(e,e))); float g=len(p-q)-stHalf(w); if(g<best){best=g;away=norm(p-q);} } }
  return best; }

bool tgwOwns(int b){ return gMapId==MAP_TIERGARTEN&&(size_t)b<tgwW.owned.size()&&tgwW.owned[b]; }

bool tgwOwnsRoadside(v2 p){
  if(gMapId!=MAP_TIERGARTEN)return false;
  if(len(p-tgwColumn)<30.5f)return true;
  for(v2 t:tgwTemple)if(len(p-t)<8)return true;
  for(const TgwStatue&s:tgwStatues)if(len(p-s.p)<s.scale*1.6f)return true;
  if(!tgwAvenueLamp(p)&&!tgwGasGarden(p))return false;
  for(const TgwLamp&l:tgwW.lamps)if(len(l.p-p)<.7f)return true;
  v2 away; return tgwAvenueLamp(p)&&fabsf(tgwKerbGap(p,away)-.55f)<.04f; }

void tgwTile(Mesh&m,v2 lo,v2 hi,v3,int lod){
  if(gMapId!=MAP_TIERGARTEN)return;
  auto in=[&](v2 p){ return p.x>=lo.x&&p.x<hi.x&&p.y>=lo.y&&p.y<hi.y; };
  if(in(tgwColumn))tgwSiegessaeule(m,lod);
  for(int k=0;k<4;k++)if(in(tgwTemple[k]))tgwTunnelTemple(m,k,lod);
  if(in(tgwPalace))tgwBellevue(m,lod);
  if(in(tgwOval))tgwPresidentOffice(m,lod);
  if(in(tgwTank))tgwUmlauftank(m,lod);
  if(in(tgwTeahouse))tgwThatchedTeahouse(m,lod);
  if(in({-797,409}))tgwBeerGarden(m,lod);
  if(in(tgwCafe)&&tgwW.cafe>=0){ const Bld&b=gMap.b[tgwW.cafe]; lmExtrude(m,b.p,b.n,0,4.3f,M_BRICK_RED,rgb(232,206,190),M_ROOF_TILE,rgb(206,190,180),1,2.6f,lod,.66f,.72f,rgb(244,242,234)); }
  if(in(tgwLoeweA))tgwLoewenbruecke(m,lod);
  for(const TgwStatue&s:tgwStatues)if(in(s.p))tgwPedestal(m,s,lod);
  tgwGardens(m,lo,hi,lod); tgwExtras(m,lo,hi,lod); }

static void tgwQuadruped(const TgwFig&g,float L,float H,float girth,float headY,float headZ,float headR,float hump,float tail){
  float z=L*.5f; TgwRing b[8]={{g.at(0,H,-z),.02f*g.s,.02f*g.s,0},{g.at(0,H-.01f,-z*.92f),girth*.6f*g.s,girth*.62f*g.s,0},{g.at(0,H-.02f,-z*.55f),girth*.92f*g.s,girth*g.s,0},{g.at(0,H-.02f,0),girth*.95f*g.s,girth*1.02f*g.s,0},{g.at(0,H+hump*.5f,z*.5f),girth*g.s,(girth*1.12f+hump*.5f)*g.s,.03f},{g.at(0,H+.03f+hump*.3f,z*.88f),girth*.72f*g.s,girth*.85f*g.s,.04f},{g.at(0,lerp(H,headY,.6f),lerp(z,headZ,.55f)),girth*.5f*g.s,girth*.58f*g.s,.04f},{g.at(0,headY,headZ),headR*.9f*g.s,headR*g.s,0}};
  tgwLoft(*g.m,b,8,g.f.r,g.seg,g.mat,g.col,6);
  TgwRing h[5]={{g.at(0,headY+headR*.3f,headZ-headR*1.1f),headR*.4f*g.s,headR*.4f*g.s,0},{g.at(0,headY+headR*.1f,headZ),headR*g.s,headR*1.1f*g.s,0},{g.at(0,headY-headR*.35f,headZ+headR*1.3f),headR*.66f*g.s,headR*.7f*g.s,0},{g.at(0,headY-headR*.7f,headZ+headR*2.3f),headR*.42f*g.s,headR*.42f*g.s,0},{g.at(0,headY-headR*.8f,headZ+headR*2.5f),headR*.1f*g.s,headR*.1f*g.s,0}}; tgwLoft(*g.m,h,5,g.f.r,g.seg,g.mat,g.col);
  for(int s=-1;s<=1;s+=2){ for(int e=0;e<2;e++){ float lz=e?z*.62f:-z*.72f,k=(s>0)==(e>0)?.12f*L:-.06f*L; TgwRing l[6]={{g.at(s*girth*.55f,H-girth*.2f,lz),girth*.42f*g.s,girth*.5f*g.s,0},{g.at(s*girth*.6f,H*.62f,lz+(e?0:-.03f*L)),girth*.3f*g.s,girth*.34f*g.s,0},{g.at(s*girth*.58f,H*.38f,lz+k*.5f+(e?.02f:-.05f)*L),girth*.17f*g.s,girth*.19f*g.s,0},{g.at(s*girth*.58f,H*.12f,lz+k),girth*.12f*g.s,girth*.13f*g.s,0},{g.at(s*girth*.58f,.02f,lz+k+.02f),girth*.17f*g.s,girth*.22f*g.s,0},{g.at(s*girth*.58f,0,lz+k+.02f),.01f*g.s,.01f*g.s,0}}; tgwLoft(*g.m,l,6,g.f.r,std::max(6,g.seg/2),g.mat,g.col); }
    TgwRing ear[3]={{g.at(s*headR*.6f,headY+headR*.7f,headZ-headR*.3f),headR*.28f*g.s,headR*.14f*g.s,0},{g.at(s*headR*.95f,headY+headR*1.3f,headZ-headR*.4f),headR*.24f*g.s,headR*.1f*g.s,0},{g.at(s*headR*1.1f,headY+headR*1.8f,headZ-headR*.4f),headR*.04f*g.s,headR*.04f*g.s,0}}; tgwLoft(*g.m,ear,3,g.f.r,5,g.mat,g.col); }
  TgwRing t[4]={{g.at(0,H+girth*.3f,-z*.95f),girth*.14f*g.s,girth*.14f*g.s,0},{g.at(0,H+tail*.3f,-z-tail*.45f),girth*.16f*g.s,girth*.16f*g.s,0},{g.at(0,H-tail*.2f,-z-tail*.85f),girth*.16f*g.s,girth*.16f*g.s,0},{g.at(0,H-tail*.5f,-z-tail),.004f*g.s,.004f*g.s,0}}; tgwLoft(*g.m,t,4,g.f.r,7,g.mat,g.col); }

static void tgwLion(const TgwFig&g){
  TgwRing b[7]={{g.at(0,.16f,-.52f),.05f*g.s,.05f*g.s,0},{g.at(0,.26f,-.42f),.25f*g.s,.22f*g.s,0},{g.at(0,.42f,-.24f),.25f*g.s,.27f*g.s,0},{g.at(0,.64f,-.04f),.2f*g.s,.24f*g.s,0},{g.at(0,.86f,.1f),.22f*g.s,.23f*g.s,0},{g.at(0,1.04f,.14f),.18f*g.s,.18f*g.s,0},{g.at(0,1.2f,.14f),.1f*g.s,.1f*g.s,0}}; tgwLoft(*g.m,b,7,g.f.r,g.seg,g.mat,g.col);
  TgwRing mane[9]={{g.at(0,.52f,.34f),.03f*g.s,.03f*g.s,.2f},{g.at(0,.64f,.3f),.17f*g.s,.12f*g.s,.16f},{g.at(0,.82f,.25f),.29f*g.s,.22f*g.s,.14f},{g.at(0,1.f,.22f),.35f*g.s,.29f*g.s,.13f},{g.at(0,1.18f,.2f),.36f*g.s,.31f*g.s,.13f},{g.at(0,1.34f,.19f),.31f*g.s,.28f*g.s,.13f},{g.at(0,1.46f,.19f),.21f*g.s,.2f*g.s,.14f},{g.at(0,1.53f,.18f),.09f*g.s,.09f*g.s,.12f},{g.at(0,1.55f,.18f),.004f*g.s,.004f*g.s,0}}; tgwLoft(*g.m,mane,9,g.f.r,32,g.mat,g.col,9);
  TgwRing h[6]={{g.at(0,1.22f,.22f),.2f*g.s,.21f*g.s,0},{g.at(0,1.22f,.4f),.195f*g.s,.19f*g.s,0},{g.at(0,1.18f,.5f),.155f*g.s,.145f*g.s,0},{g.at(0,1.14f,.57f),.125f*g.s,.11f*g.s,0},{g.at(0,1.13f,.65f),.1f*g.s,.08f*g.s,0},{g.at(0,1.13f,.67f),.004f*g.s,.004f*g.s,0}}; tgwLoft(*g.m,h,6,g.f.r,g.seg,g.mat,g.col);
  TgwRing jaw[4]={{g.at(0,1.04f,.36f),.12f*g.s,.06f*g.s,0},{g.at(0,1.f,.5f),.1f*g.s,.045f*g.s,0},{g.at(0,1.f,.6f),.07f*g.s,.035f*g.s,0},{g.at(0,1.f,.62f),.004f*g.s,.004f*g.s,0}}; tgwLoft(*g.m,jaw,4,g.f.r,g.seg,g.mat,g.col); tgwRod(g,{-.1f,1.3f,.52f},{.1f,1.3f,.52f},.034f); tgwRod(g,{0,1.31f,.48f},{0,1.18f,.65f},.036f);
  for(int s=-1;s<=1;s+=2){ TgwRing l[6]={{g.at(s*.15f,.85f,.2f),.1f*g.s,.12f*g.s,0},{g.at(s*.16f,.5f,.27f),.075f*g.s,.085f*g.s,0},{g.at(s*.16f,.14f,.3f),.06f*g.s,.07f*g.s,0},{g.at(s*.16f,.06f,.36f),.085f*g.s,.1f*g.s,0},{g.at(s*.16f,.01f,.38f),.08f*g.s,.12f*g.s,0},{g.at(s*.16f,0,.38f),.01f*g.s,.01f*g.s,0}}; tgwLoft(*g.m,l,6,g.f.r,g.seg,g.mat,g.col);
    TgwRing q[5]={{g.at(s*.2f,.42f,-.3f),.06f*g.s,.1f*g.s,0},{g.at(s*.27f,.34f,-.12f),.12f*g.s,.2f*g.s,0},{g.at(s*.28f,.16f,.04f),.1f*g.s,.12f*g.s,0},{g.at(s*.28f,.06f,.16f),.08f*g.s,.06f*g.s,0},{g.at(s*.28f,.04f,.28f),.02f*g.s,.02f*g.s,0}}; tgwLoft(*g.m,q,5,g.f.r,g.seg,g.mat,g.col);
    TgwRing e[3]={{g.at(s*.17f,1.38f,.4f),.06f*g.s,.035f*g.s,0},{g.at(s*.21f,1.45f,.41f),.055f*g.s,.025f*g.s,0},{g.at(s*.22f,1.5f,.41f),.005f*g.s,.005f*g.s,0}}; tgwLoft(*g.m,e,3,g.f.r,6,g.mat,g.col); }
  tgwRod(g,{0,.12f,-.5f},{.3f,.06f,-.35f},.035f); tgwRod(g,{.3f,.06f,-.35f},{.36f,.08f,.02f},.035f); }

static Mesh tgwSculpt(int kind){
  Mesh m; bool metal=kind==TK_MARSHAL||kind==TK_CHANCELLOR||(kind>=TK_HUNTER&&kind<=TK_LION); LmF F{&m,{0,0,0},0,yawRight(0),yawFwd(0),0,0,0,0}; TgwFig g{&m,F,tgwHi,(uint8_t)(kind==TK_LION?M_CARPAINT:metal?M_COPPER:M_STONE),0xffffffff,16};
  switch(kind){
    case TK_MARSHAL: tgwHuman(g,{false,{-.4f,1.2f,-.02f},{-.28f,1.02f,.2f},{.37f,1.19f,.02f},{.26f,.98f,.22f},1,true,false}); tgwRod(g,{-.3f,1.05f,.24f},{-.34f,.1f,-.12f},.016f); break;
    case TK_CHANCELLOR: tgwHuman(g,{false,{-.39f,1.21f,.0f},{-.27f,1.02f,.2f},{.4f,1.2f,.06f},{.36f,.99f,.27f},0,true,true}); tgwRod(g,{-.27f,1.04f,.23f},{-.3f,.04f,.1f},.018f); { const float s[4][5]={{0,.2f,.1f,.1f,0},{.02f,.2f,.1f,.1f,0},{.9f,.24f,.075f,.075f,0},{.96f,.24f,.01f,.01f,0}}; tgwColumnLoft(g,s,4,.36f,12,0); } break;
    case TK_QUEEN: tgwHuman(g,{true,{-.35f,1.2f,.06f},{-.13f,1.13f,.23f},{.34f,1.19f,.08f},{.12f,1.05f,.25f},2,true,false}); break;
    case TK_KING: tgwHuman(g,{false,{-.37f,1.2f,.02f},{-.1f,1.02f,.22f},{.37f,1.2f,.04f},{.14f,1.f,.24f},0,true,false}); break;
    case TK_NYMPH: tgwHuman(g,{true,{-.38f,1.24f,.1f},{-.28f,1.1f,.3f},{.38f,1.55f,.08f},{.3f,1.82f,.14f},2,false,false}); for(int i=0;i<9;i++)tgwRod(g,{-.28f+cosf(i*.7f)*.05f,1.12f,.33f+sinf(i*.7f)*.05f},{-.28f+cosf(i*.7f)*.13f,1.3f,.35f+sinf(i*.7f)*.12f},.02f); break;
    case TK_POET: tgwHuman(g,{false,{-.36f,1.19f,.05f},{-.16f,1.18f,.27f},{.37f,1.19f,.02f},{.3f,.93f,.14f},0,true,true}); { TgwRing b[3]={{g.at(-.2f,1.2f,.3f),.11f*g.s,.02f*g.s,0},{g.at(-.18f,1.27f,.36f),.11f*g.s,.02f*g.s,0},{g.at(-.16f,1.35f,.42f),.1f*g.s,.01f*g.s,0}}; tgwLoft(m,b,3,F.r,8,g.mat,g.col); } break;
    case TK_SEATED: case TK_RIVER: { m.box(g.at(0,.24f,-.12f),{.34f*tgwHi,.24f*tgwHi,.3f*tgwHi},0,M_STONE,0xffffffff); if(kind==TK_SEATED)m.box(g.at(0,.75f,-.42f),{.36f*tgwHi,.55f*tgwHi,.05f*tgwHi},0,M_STONE,0xffffffff);
      TgwFig u=g; u.f=lmSub(F,0,-.46f*tgwHi,-.1f*tgwHi,0); const float torso[9][5]={{.9f,.0f,.2f,.17f,.05f},{.98f,0,.2f,.165f,.04f},{1.1f,0,.165f,.13f,.02f},{1.24f,.01f,.18f,.135f,.01f},{1.36f,.015f,.2f,.135f,0},{1.45f,0,.185f,.11f,0},{1.52f,-.01f,.085f,.075f,0},{1.55f,0,.062f,.064f,0},{1.6f,0,.055f,.058f,0}}; tgwColumnLoft(u,torso,9,0,24,9);
      for(int s=-1;s<=1;s+=2){ TgwRing l[7]={{g.at(s*.1f,.52f,-.12f),.09f*g.s,.1f*g.s,0},{g.at(s*.12f,.54f,.1f),.105f*g.s,.1f*g.s,.06f},{g.at(s*.13f,.52f,.32f),.09f*g.s,.09f*g.s,.06f},{g.at(s*.13f,.34f,.38f),.075f*g.s,.08f*g.s,.05f},{g.at(s*.13f,.12f,.36f),.055f*g.s,.06f*g.s,0},{g.at(s*.13f,.04f,.42f),.05f*g.s,.1f*g.s,0},{g.at(s*.13f,0,.44f),.02f*g.s,.04f*g.s,0}}; tgwLoft(m,l,7,F.r,14,g.mat,g.col,7); }
      TgwRing lap[7]={{g.at(0,.6f,-.2f),.2f*g.s,.1f*g.s,.04f},{g.at(0,.6f,-.02f),.25f*g.s,.12f*g.s,.07f},{g.at(0,.59f,.2f),.27f*g.s,.12f*g.s,.09f},{g.at(0,.53f,.38f),.275f*g.s,.11f*g.s,.1f},{g.at(0,.36f,.46f),.27f*g.s,.09f*g.s,.12f},{g.at(0,.16f,.47f),.28f*g.s,.08f*g.s,.14f},{g.at(0,.09f,.46f),.26f*g.s,.05f*g.s,.14f}}; tgwLoft(m,lap,7,F.r,30,g.mat,g.col,11);
      const float mantle[6][5]={{.88f,-.05f,.3f,.17f,.1f},{1.05f,-.05f,.28f,.16f,.1f},{1.22f,-.04f,.27f,.15f,.08f},{1.38f,-.03f,.255f,.135f,.05f},{1.48f,-.02f,.19f,.1f,.02f},{1.54f,-.01f,.09f,.075f,0}}; tgwColumnLoft(u,mantle,6,0,30,12);
      tgwLimb(u,{-.185f,1.45f,0},{-.34f,1.18f,.08f},{-.24f,1.04f,.3f},.07f,.056f,.032f); tgwLimb(u,{.185f,1.45f,0},{.36f,1.2f,.06f},{.3f,1.06f,.32f},.07f,.056f,.032f); tgwHead(u,1.6f,.02f,kind==TK_RIVER?2:0,true); if(kind==TK_RIVER)tgwRod(g,{.3f,0,.34f},{.34f,1.35f,.2f},.02f); break; }
    case TK_HUNTER: tgwHuman(g,{false,{-.42f,1.38f,.2f},{-.38f,1.42f,.46f},{.4f,1.5f,-.1f},{.3f,1.62f,.12f},1,true,false}); tgwRod(g,{.3f,1.68f,-.7f},{-.42f,1.36f,1.05f},.016f); break;
    case TK_BISON: tgwQuadruped(g,1.9f,1.05f,.36f,.78f,1.25f,.21f,.32f,.5f); for(int s=-1;s<=1;s+=2)tgwRod(g,{s*.16f,.95f,1.2f},{s*.34f,1.16f,1.24f},.03f); break;
    case TK_BOAR: tgwQuadruped(g,1.35f,.66f,.25f,.52f,.88f,.15f,.12f,.25f); break;
    case TK_HOUND: tgwQuadruped(g,.85f,.62f,.13f,.82f,.6f,.085f,0,.4f); break;
    case TK_FOX: tgwQuadruped(g,.75f,.38f,.12f,.42f,.52f,.08f,0,.55f); break;
    case TK_HARE: tgwQuadruped(g,.44f,.24f,.1f,.34f,.26f,.055f,.03f,.08f); for(int s=-1;s<=1;s+=2)tgwRod(g,{s*.03f,.38f,.23f},{s*.05f,.52f,.15f},.014f); break;
    case TK_LION: tgwLion(g); break;
  }
  return m; }

static Mesh tgwFloatSculpt(int kind){
  Mesh m; LmF F{&m,{0,0,0},0,yawRight(0),yawFwd(0),0,0,0,0};
  if(kind==TF_BOAT){ const uint32_t hull=rgb(196,150,96); const int n=9; const float K=8; v3 P[9][7];
    for(int i=0;i<n;i++){ float t=i/8.f,z=lerp(-2.1f,2.2f,t),b=.72f*powf(std::max(0.f,1-powf(fabsf(t*2-.85f)/1.15f,2.6f)),.6f)+.015f,sh=.42f+.2f*powf(fabsf(t*2-1),2.5f); const float px[7]={-1,-.94f,-.62f,0,.62f,.94f,1},py[7]={1,.45f,.06f,0,.06f,.45f,1}; for(int k=0;k<7;k++)P[i][k]=v3{px[k]*b,py[k]*sh-.16f,-z}*K; }
    for(int i=0;i+1<n;i++)for(int k=0;k<6;k++){ m.quad(P[i][k+1],P[i][k],P[i+1][k],P[i+1][k+1],M_STEEL_PAINT,rgb(60,104,84),{0,0},{1,1}); v3 u{0,.03f*K,0}; m.quad(P[i][k]+u,P[i][k+1]+u,P[i+1][k+1]+u,P[i+1][k]+u,M_PLANKS,hull,{0,0},{1,1}); }
    for(int i=0;i+1<n;i++)for(int k:{0,6})m.tube(P[i][k],P[i+1][k],.035f*K,5,M_WOOD,hull); for(float z:{-1.1f,.1f,1.2f})m.box(v3{0,.16f,z}*K,v3{.6f,.02f,.13f}*K,0,M_PLANKS,hull);
    for(int s=-1;s<=1;s+=2){ m.tube(v3{s*.3f,.34f,.35f}*K,v3{s*2.f,-.06f,-.25f}*K,.022f*K,6,M_WOOD,rgb(226,190,130)); m.box(v3{s*2.15f,-.1f,-.3f}*K,v3{.24f,.012f,.07f}*K,s*.33f,M_WOOD,rgb(226,190,130)); } return m; }
  bool swan=kind==TF_SWAN; const float k=swan?16:30,s=k; uint32_t body=swan?rgb(250,250,248):rgb(128,112,96),head=swan?rgb(250,250,248):rgb(34,92,62); TgwFig g{&m,F,s,M_CLOTH,body,14}; float L=swan?.55f:.24f,R=swan?.2f:.09f;
  TgwRing b[7]={{g.at(0,R*.9f,-L*1.1f),.004f*s,.004f*s,0},{g.at(0,R*.62f,-L*.8f),R*.45f*s,R*.35f*s,0},{g.at(0,R*.4f,-L*.35f),R*.95f*s,R*.85f*s,0},{g.at(0,R*.35f,L*.15f),R*s,R*.9f*s,0},{g.at(0,R*.35f,L*.55f),R*.8f*s,R*.75f*s,0},{g.at(0,R*.5f,L*.8f),R*.4f*s,R*.45f*s,0},{g.at(0,R*.6f,L*.9f),.01f*s,.01f*s,0}}; tgwLoft(m,b,7,F.r,16,M_CLOTH,body);
  float hy=swan?.62f:.2f,hz=swan?.5f:.24f; TgwRing n[7]={{g.at(0,R*.5f,L*.62f),R*.42f*s,R*.42f*s,0},{g.at(0,R+hy*.12f,L*.92f),R*.28f*s,R*.28f*s,0},{g.at(0,hy*.55f,L*.84f),R*.22f*s,R*.22f*s,0},{g.at(0,hy*.85f,hz*.9f),R*.2f*s,R*.2f*s,0},{g.at(0,hy,hz),R*.26f*s,R*.26f*s,0},{g.at(0,hy*.99f,hz+R*.35f),R*.22f*s,R*.2f*s,0},{g.at(0,hy*.95f,hz+R*.5f),R*.08f*s,R*.08f*s,0}}; tgwLoft(m,n,7,F.r,10,M_CLOTH,head);
  TgwRing q[3]={{g.at(0,hy*.97f,hz+R*.42f),R*.13f*s,R*.1f*s,0},{g.at(0,hy*.93f,hz+R*.85f),R*.12f*s,R*.05f*s,0},{g.at(0,hy*.92f,hz+R*.95f),.002f*s,.002f*s,0}}; tgwLoft(m,q,3,F.r,7,M_CLOTH,swan?rgb(232,112,40):rgb(214,176,50));
  for(int e=-1;e<=1;e+=2){ TgwRing w[5]={{g.at(e*R*.7f,R*.8f,L*.4f),R*.1f*s,R*.2f*s,0},{g.at(e*R*.85f,R*.95f,0),R*.16f*s,R*.55f*s,.05f},{g.at(e*R*.75f,R*1.05f,-L*.45f),R*.14f*s,R*.45f*s,.08f},{g.at(e*R*.4f,R*1.1f,-L*.85f),R*.08f*s,R*.2f*s,.08f},{g.at(e*R*.2f,R*1.1f,-L*1.05f),.003f*s,.003f*s,0}}; tgwLoft(m,w,5,F.r,10,M_CLOTH,swan?rgb(244,244,242):rgb(146,136,126),5); }
  return m; }

static void tgwLantern(Mesh&iron,Mesh&glass,v3 p,float r,float h,int seg){
  const v2 g[2]={{r*.62f,0},{r,h}}; glass.lathe(p,g,2,seg,M_EMISSIVE,0xffffffff); const v2 lid[7]={{r*1.12f,h},{r*1.1f,h*1.08f},{r*.62f,h*1.34f},{r*.4f,h*1.4f},{r*.42f,h*1.55f},{r*.1f,h*1.66f},{0,h*1.8f}}; iron.lathe(p,lid,7,seg,M_CARPAINT,tgwIron);
  for(int i=0;i<seg;i++){ float a=2*PI*i/seg; v3 d{cosf(a),0,-sinf(a)}; iron.tube(p+d*(r*.63f),p+d*(r*1.01f)+v3{0,h,0},r*.045f,4,M_CARPAINT,tgwIron); } const v2 cup[3]={{r*.2f,-h*.25f},{r*.7f,-h*.04f},{r*.7f,0}}; iron.lathe(p,cup,3,seg,M_CARPAINT,tgwIron); }

static void tgwLampSculpt(int type,Mesh&iron,Mesh&glass){
  if(type==0){ const uint32_t c=rgb(74,82,80); const v2 q[11]={{.42f,0},{.42f,.3f},{.3f,.36f},{.27f,.95f},{.21f,1.05f},{.15f,1.2f},{.115f,5.f},{.17f,5.08f},{.17f,5.2f},{.09f,5.3f},{.08f,5.9f}}; iron.lathe({0,0,0},q,11,16,M_CARPAINT,c); for(int i=0;i<12;i++){ float a=2*PI*i/12; iron.tube({cosf(a)*.15f,1.25f,sinf(a)*.15f},{cosf(a)*.115f,4.95f,sinf(a)*.115f},.018f,4,M_CARPAINT,c); }
    iron.box({0,5.35f,0},{.72f,.055f,.07f},0,M_CARPAINT,c); for(int s=-1;s<=1;s+=2){ v3 p{s*.72f,5.3f,0}; const v2 g[2]={{.2f,.2f},{.22f,1.3f}}; glass.lathe(p,g,2,14,M_EMISSIVE,0xffffffff); const v2 a[5]={{0,0},{.1f,.02f},{.24f,.14f},{.24f,.22f},{.2f,.22f}}; iron.lathe(p,a,5,14,M_CARPAINT,c); const v2 b[5]={{.27f,1.28f},{.27f,1.38f},{.16f,1.48f},{.05f,1.52f},{0,1.62f}}; iron.lathe(p,b,5,14,M_CARPAINT,c); for(int i=0;i<6;i++){ float t=2*PI*i/6; iron.tube(p+v3{cosf(t)*.215f,.2f,sinf(t)*.215f},p+v3{cosf(t)*.235f,1.3f,sinf(t)*.235f},.012f,4,M_CARPAINT,c); } } return; }
  float H=type==3?4.6f:3.3f+type*.12f; const v2 q[12]={{.24f,0},{.24f,.18f},{.17f,.26f},{.15f,.8f},{.2f,.88f},{.1f,1.f},{.07f,1.5f},{.09f,1.56f},{.06f,1.62f},{.05f,H-.25f},{.08f,H-.18f},{.04f,H}}; iron.lathe({0,0,0},q,12,type==2?8:12,M_CARPAINT,tgwIron);
  if(type==1){ tgwLantern(iron,glass,{0,H,0},.24f,.5f,6); iron.tube({-.35f,H-.35f,0},{.35f,H-.35f,0},.018f,5,M_CARPAINT,tgwIron); }
  else if(type==2){ for(int i=0;i<4;i++){ float a=PI*.5f*i; v3 d{cosf(a),0,sinf(a)}; iron.tube({0,H-.5f,0},d*.55f+v3{0,H-.25f,0},.03f,6,M_CARPAINT,tgwIron); tgwLantern(iron,glass,d*.55f+v3{0,H-.15f,0},.17f,.36f,6); } tgwLantern(iron,glass,{0,H+.1f,0},.21f,.44f,6); }
  else if(type==3){ v3 o{0,H,0}; for(int i=0;i<10;i++){ float a=PI*i/10,b=PI*(i+1)/10; iron.tube(o+v3{.4f-.4f*cosf(a),.4f*sinf(a),0},o+v3{.4f-.4f*cosf(b),.4f*sinf(b),0},.03f,6,M_CARPAINT,tgwIron); } v3 p=o+v3{.8f,-.55f,0}; const v2 g[6]={{0,-.1f},{.1f,-.07f},{.17f,.05f},{.19f,.2f},{.16f,.32f},{.12f,.36f}}; glass.lathe(p,g,6,14,M_EMISSIVE,0xffffffff); const v2 c[5]={{.3f,.28f},{.24f,.36f},{.12f,.42f},{.1f,.55f},{0,.6f}}; iron.lathe(p,c,5,14,M_CARPAINT,tgwIron); }
  else if(type==4){ const v2 g[7]={{.1f,0},{.2f,.08f},{.25f,.22f},{.22f,.38f},{.12f,.47f},{.08f,.5f},{0,.5f}}; glass.lathe({0,H,0},g,7,16,M_EMISSIVE,0xffffffff); const v2 c[4]={{.16f,.45f},{.1f,.55f},{.03f,.6f},{0,.72f}}; iron.lathe({0,H,0},c,4,12,M_CARPAINT,tgwIron); }
  else { for(int s=-1;s<=1;s+=2){ iron.tube({0,H-.3f,0},{s*.5f,H,0},.028f,6,M_CARPAINT,tgwIron); tgwLantern(iron,glass,{s*.5f,H+.1f,0},.2f,.42f,4); } } }

static void tgwMeshes(){
  if(tgwStatueMesh[0])return;
  for(int k=0;k<TK_COUNT;k++)tgwStatueMesh[k]=rdUpload(tgwSculpt(k));
  for(int k=0;k<TF_KINDS;k++)tgwFloatMesh[k]=rdUpload(tgwFloatSculpt(k));
  for(int k=0;k<TGW_LAMPS;k++){ Mesh a,b; tgwLampSculpt(k,a,b); tgwLampPost[k]=rdUpload(a); tgwLampGlass[k]=rdUpload(b); }
  { Mesh m; LmF F{&m,{0,0,0},0,yawRight(0),yawFwd(0),0,0,0,0}; TgwFig g{&m,F,tgwHi*2,M_CLOTH,rgb(150,124,96),10}; tgwQuadruped(g,.32f,.17f,.085f,.24f,.19f,.045f,.02f,.05f); for(int s=-1;s<=1;s+=2)tgwRod(g,{s*.025f,.27f,.17f},{s*.035f,.37f,.12f},.012f); tgwRabbitMesh=rdUpload(m); } }

static bool tgwOpenWater(v2 p,float r){ for(int i=0;i<8;i++){ float a=i*PI*.25f; if(!mapWater(p.x+cosf(a)*r,p.y+sinf(a)*r))return false; } return mapWater(p.x,p.y); }

static void tgwLaunch(int kind,int want,float reach,uint32_t seed){
  Rng R{seed}; static const v4 lakes[]={{-920,220,150,170},{-830,380,60,50},{-830,320,90,60},{-800,60,230,90},{-600,-360,60,60},{0,110,90,130},{140,110,100,130},{590,250,110,140},{590,-245,80,40}};
  for(int i=0,n=0;i<4000&&n<want;i++){ const v4&l=lakes[kind==TF_BOAT?R.i(3):R.i(9)]; v2 p{l.x+R.f()*l.z,l.y+R.f()*l.w}; if(!tgwOpenWater(p,reach+(kind==TF_BOAT?3.2f:.8f)))continue; bool clash=false; for(const TgwFloat&f:tgwW.floats)if(len(f.p-p)<f.reach+reach+2)clash=true; if(clash)continue; tgwW.floats.push_back({p,R.f()*2*PI,reach,(uint8_t)kind}); n++; } }

void tgwInit(){
  tgwW=TgwWorld{}; tgwW.map=gMapId; if(gMapId!=MAP_TIERGARTEN)return;
  struct Spot{v2 p;float r;}; const Spot own[]={{tgwColumn,12},{tgwTemple[0],6},{tgwTemple[1],6},{tgwTemple[2],6},{tgwTemple[3],6},{{-159,-360},24},{{-150,-410},14},{tgwOval,14},{tgwTank,12},{{-1475,162},12},{tgwTeahouse,14},{tgwCafe,14}};
  tgwW.owned.assign(gMap.b.size(),0);
  for(size_t i=0;i<gMap.b.size();i++){ const Bld&b=gMap.b[i]; v2 a=b.p[0],c=a; for(int k=0;k<b.n;k++){ a={std::min(a.x,b.p[k].x),std::min(a.y,b.p[k].y)}; c={std::max(c.x,b.p[k].x),std::max(c.y,b.p[k].y)}; } v2 o=(a+c)*.5f; if(len(o-tgwCafe)<14)tgwW.cafe=(int)i; for(const Spot&s:own)if(len(o-s.p)<s.r){ tgwW.owned[i]=1; lmNoBlock((int)i,0); } }
  for(const Node&n:gMap.n)if(n.kind==ND_LAMP){
    if(tgwGasGarden(n.p)){ uint8_t type=(uint8_t)(1+hash2((int)(n.p.x*4),(int)(n.p.y*4))%(TGW_LAMPS-1)); tgwW.lamps.push_back({n.p,hash2((int)n.p.x,7)%6*.5f,type}); mapSolid(n.p,{.14f,.14f},0,0,3.4f,M_METAL); rdLightStatic({n.p.x,3.7f,n.p.y},v3{1.f,.74f,.36f}*5.f,11,LK_LAMP); }
    else if(tgwAvenueLamp(n.p)){ v2 p=n.p,d=p-tgwColumn,away{0,0}; for(int k=0;k<3;k++){ float gap=tgwKerbGap(p,away); if(gap<.6f)p+=away*(.62f-gap); }
      float yaw=len(d)<112?atan2f(d.x,-d.y):.1057f; tgwW.lamps.push_back({p,yaw,0}); mapSolid(p,{.24f,.24f},yaw,0,5.f,M_METAL); rdLightStatic({p.x,6.f,p.y},v3{1.f,.86f,.62f}*8.f,20,LK_LAMP); } }
  rdLightStatic({-795,3.6f,410},v3{1.f,.68f,.34f}*7.f,16,LK_LAMP); rdLightStatic({-781,3.6f,398},v3{1.f,.68f,.34f}*7.f,16,LK_LAMP); rdLightStatic({-1338,3.6f,310},v3{1.f,.68f,.34f}*6.f,14,LK_LAMP);
  for(int k=0;k<4;k++){ v3 d=yawFwd(tgwAxisYaw+PI*.25f+k*PI*.5f)*17.f; rdLightStatic({tgwColumn.x+d.x,14.f,tgwColumn.y+d.z},v3{1.f,.84f,.62f}*16.f,34,LK_SHOP); }
  for(int k=0;k<8;k++){ float side=k&1?1.f:-1.f; rdLightStatic({tgwColumn.x+side*8,20.f+(k/2)*14.5f,tgwColumn.y+side*5},v3{1.f,.87f,.66f}*20.f,22,LK_SHOP); }
  tgwLaunch(TF_BOAT,12,5,811); tgwLaunch(TF_SWAN,10,3,517); tgwLaunch(TF_DUCK,34,2.4f,933); }

void tgwStep(float){}

static m4 tgwFloatPose(const TgwFloat&f){
  const float unit[TF_KINDS]={1/8.f,1/16.f,1/30.f},pace[TF_KINDS]={.06f,.07f,.12f}; float a=f.phase+gTime*pace[f.kind],wob=sinf(gTime*.9f+f.phase*3);
  v2 p=f.p+v2{cosf(a),sinf(a*2)*.5f}*f.reach,v=v2{-sinf(a),cosf(a*2)}; float s=unit[f.kind];
  return trs({p.x,tgwWaterY+.015f*wob,p.y},atan2f(v.x,-v.y),.012f*wob,.02f*sinf(gTime*1.1f+f.phase),{s,s,s}); }

static void tgwDrawPeople(){
  static const v2 path[]={{-700,-41},{-560,-56},{-690,3},{-540,-12},{-230,-90},{-20,-113},{-210,-48},{40,-75},{120,-126},{420,-160},{-640,220},{-560,300},{-560,-250},{-520,-330}};
  for(int i=0;i<7;i++)for(int k=0;k<2;k++){ v2 a=path[i*2],b=path[i*2+1]; float L=len(b-a),sp=k?2.9f:1.3f,s=fmodf(gTime*sp+i*37.f+k*61.f,2*L); bool back=s>L; v2 d=norm(b-a),p=a+d*(back?2*L-s:s)+v2{-d.y,d.x}*(k?.7f:-.6f); if(mapWater(p.x,p.y))continue; if(back)d=-d; personDraw(trs({p.x,mapGround(p.x,p.y,1),p.y},atan2f(d.x,-d.y),0,0,{1,1,1}),i*13+k*7+300,gTime*sp*4.f+i,sp,0); }
  if(gWorld.night>.3f||gWorld.rain>.1f||gWorld.tempC<14)return;
  int i=0; for(const v2&l:tgwLawns){ i++; if(len(v3{l.x,0,l.y}-gCam.eye)<60)personDraw(trs({l.x,.2f,l.y},(hash2((int)l.x,(int)l.y)&63)*.1f,PI*.5f,0,{1,1,1}),i*17+900,0,0,3); } }

void tgwDraw(){
  if(gMapId!=MAP_TIERGARTEN||tgwW.map!=gMapId)return;
  tgwMeshes(); v3 e=gCam.eye; bool main=gPass==PS_MAIN;
  if(gPass!=PS_SHADOW_DYN){
    for(const TgwStatue&s:tgwStatues){ v3 p{s.p.x,s.base,s.p.y}; float d=len(p-e); if(d>(main?420.f:130.f)||(main&&!rdVisible(p+v3{0,s.scale,0},s.scale*1.6f)))continue; float k=s.scale/tgwHi; rdDrawAt(tgwStatueMesh[s.kind],trs(p,s.yaw,0,0,{k,k,k}),s.tint); }
    v2 d=norm(tgwLoeweB-tgwLoeweA),n{-d.y,d.x}; for(int i=0;i<4;i++){ v2 c=(i&1?tgwLoeweB+d*1.1f:tgwLoeweA-d*1.1f)+n*((i&2)?1.75f:-1.75f); v3 p{c.x,1.5f,c.y}; if(len(p-e)>260||(main&&!rdVisible(p,2)))continue; v2 look=i&1?-d:d; float k=1.15f/tgwHi; rdDrawAt(tgwStatueMesh[TK_LION],trs(p,atan2f(look.x,-look.y),0,0,{k,k,k}),rgb(62,64,58)); }
    static m4 M[TGW_LAMPS][192]; int c[TGW_LAMPS]={}; for(const TgwLamp&l:tgwW.lamps){ v3 p{l.p.x,.1f,l.p.y}; if(c[l.type]>=192||len(p-e)>(main?460.f:90.f)||(main&&!rdVisible(p+v3{0,3,0},4)))continue; M[l.type][c[l.type]++]=trs(p,l.yaw,0,0,{1,1,1}); }
    float on=gWorld.lamps; static uint32_t T[192]; uint32_t lit=rgb((int)lerp(150,255,on),(int)lerp(150,214,on),(int)lerp(140,140,on)); for(uint32_t&t:T)t=lit;
    for(int k=0;k<TGW_LAMPS;k++)if(c[k]){ rdInst(tgwLampPost[k],M[k],nullptr,c[k]); if(main)rdInst(tgwLampGlass[k],M[k],T,c[k]); } }
  if(main){ for(const TgwFloat&f:tgwW.floats){ v3 p{f.p.x,tgwWaterY,f.p.y}; if(len(p-e)>(f.kind==TF_BOAT?300.f:110.f)||!rdVisible(p,f.reach+3))continue; m4 M=tgwFloatPose(f); rdDrawAt(tgwFloatMesh[f.kind],M); if(f.kind==TF_BOAT&&gWorld.night<.5f&&len(p-e)<70)personDraw(M*scaleM({8,8,8})*translate({0,-.28f,.1f}),(int)(f.phase*91),0,0,2); }
    if(gWorld.night<.8f)for(int i=0;i<10;i++){ v2 h=tgwLawns[i]+v2{6.f+i%3*2.f,5.f-i%4*2.f}; float t=gTime*.35f+i*1.7f,hop=fmodf(t,1.f); v2 q=h+v2{sinf(floorf(t)*2.1f+i),cosf(floorf(t)*1.3f+i)}*1.6f,q1=h+v2{sinf((floorf(t)+1)*2.1f+i),cosf((floorf(t)+1)*1.3f+i)}*1.6f; float u=saturate((hop-.7f)/.3f); v2 p=lerp(q,q1,u),dir=q1-q; v3 w{p.x,.12f+.22f*sinf(u*PI),p.y}; if(len(w-e)>60||!rdVisible(w,.5f))continue; float k=1/(tgwHi*2); rdDrawAt(tgwRabbitMesh,trs(w,atan2f(dir.x,-dir.y),0,0,{k,k,k})); } }
  tgwDrawPeople(); }
