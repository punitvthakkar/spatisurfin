MapData gMap; int gMapId=-1;
struct MpWall{v2 a,b,n;float y0,y1;int id;uint8_t kind;};
struct MpSeg{v2 a,b;float hw;uint8_t kind,surface,bridge;};
struct MpSolid{v2 c,half,r,f;float y0,y1;uint8_t kind;};
struct MpLink{int item,next;};
struct MpCsr{std::vector<int>st,it; void clear(){st.clear();it.clear();}};
static const float mpC=32,mpPad=96; static const int mpMaxSol=1<<16,mpMaxLink=1<<18;
static std::vector<uint8_t> mpBin; static std::vector<MpWall> mpWall; static std::vector<MpSeg> mpSeg; static std::vector<v4> mpBB; static std::vector<uint8_t> mpWet,mpNB;
static MpCsr mpGB,mpGR,mpGA,mpGN,mpGW,mpGS; static int mpW=0,mpH=0; static v2 mpO{0,0}; static std::atomic<uint32_t> mpGen{1};
static MpSolid*mpSol=nullptr; static Rail*mpRl=nullptr; static MpLink*mpLk[2]={nullptr,nullptr}; static std::atomic<int>*mpHead[2]={nullptr,nullptr}; static uint64_t*mpHash=nullptr;
static int mpNSol=0,mpNRl=0,mpNLk[2]={0,0},mpNHash=0; static std::mutex mpMx;
static inline int mpCx(float x){int i=(int)floorf((x-mpO.x)/mpC);return i<0?0:i>=mpW?mpW-1:i;}
static inline int mpCz(float z){int i=(int)floorf((z-mpO.y)/mpC);return i<0?0:i>=mpH?mpH-1:i;}
static inline int mpCell(float x,float z){return mpCz(z)*mpW+mpCx(x);}
static inline bool mpIn(const v2*p,int n,float x,float z){bool c=false;for(int i=0,j=n-1;i<n;j=i++)if((p[i].y>z)!=(p[j].y>z)&&x<(p[j].x-p[i].x)*(z-p[i].y)/(p[j].y-p[i].y)+p[i].x)c=!c;return c;}
static inline v2 mpClosest(v2 p,v2 a,v2 b){v2 e=b-a;return a+e*saturate(dot(p-a,e)/std::max(1e-6f,dot(e,e)));}
static void mpBuild(MpCsr&g,std::vector<std::pair<int,int>>&v){std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());g.st.assign(mpW*mpH+1,0);g.it.resize(v.size());for(size_t i=0;i<v.size();i++){g.st[v[i].first+1]++;g.it[i]=v[i].second;}for(int i=0;i<mpW*mpH;i++)g.st[i+1]+=g.st[i];}
template<class F>static inline void mpBox(v2 lo,v2 hi,F f){int x0=mpCx(lo.x),x1=mpCx(hi.x),z0=mpCz(lo.y),z1=mpCz(hi.y);for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)f(z*mpW+x);}
static inline v2 mpMin(v2 a,v2 b){return{std::min(a.x,b.x),std::min(a.y,b.y)};} static inline v2 mpMax(v2 a,v2 b){return{std::max(a.x,b.x),std::max(a.y,b.y)};}
static inline bool mpAreaWet(float x,float z){int c=mpCell(x,z);for(int k=mpGA.st[c];k<mpGA.st[c+1];k++){const Area&a=gMap.a[mpGA.it[k]];if(a.kind==AR_WATER&&mpIn(a.p,a.n,x,z))return true;}return false;}
static inline bool mpWetAt(float x,float z){if(!mpW)return false;uint8_t w=mpWet[mpCell(x,z)];return w==2?mpAreaWet(x,z):w!=0;}
static inline float mpDeckHalf(const MpSeg&s){return s.hw+(s.kind<=RD_SERVICE?2.5f:.5f);}
static bool mpOnBridge(float x,float z){int c=mpCell(x,z);for(int k=mpGS.st[c];k<mpGS.st[c+1];k++){const MpSeg&s=mpSeg[mpGS.it[k]];if(!s.bridge)continue;v2 d=v2{x,z}-mpClosest({x,z},s.a,s.b);float h=mpDeckHalf(s);if(dot(d,d)<h*h)return true;}return false;}

// Stairwells cut into the pavement (U-Bahn entrances): p = middle of the top edge, d = the way down. 14 steps, then a landing.
struct MpPit{v2 p,r,d;MpSolid lid;}; static MpPit mpPit[128]; static std::atomic<int> mpNPit{0}; static const float mpPitW=1.25f,mpPitL=6.6f,mpPitRun=.3f,mpPitRise=.17f; static const int mpPitN=14;
static inline float mpPitY(float z){return .12f-mpPitRise*std::min(mpPitN,(int)(std::max(z,0.f)/mpPitRun)+1);}
static std::vector<uint8_t> mpPitNear;
int mapPitAt(v2 q,float e){if(!mpNPit.load(std::memory_order_relaxed)||(e<3&&!mpPitNear[mpCell(q.x,q.y)]))return -1;for(int i=0,n=mpNPit.load(std::memory_order_acquire);i<n;i++){const MpPit&s=mpPit[i];v2 k=q-s.p;float z=dot(k,s.d);if(z>-e&&z<mpPitL+e&&fabsf(dot(k,s.r))<mpPitW+e)return i;}return -1;}
struct MpSlope{v2 c,half,r,f;float y0,y1;}; static MpSlope mpSl[24]; static std::atomic<int> mpNSl{0}; static v2 mpSlLo{0,0},mpSlHi{0,0};
static inline int mpSlopeAt(float x,float z,float&y){int n=mpNSl.load(std::memory_order_acquire);if(!n||x<mpSlLo.x||z<mpSlLo.y||x>mpSlHi.x||z>mpSlHi.y)return -1;
  int b=-1;for(int i=0;i<n;i++){const MpSlope&s=mpSl[i];v2 d=v2{x,z}-s.c;float u=dot(d,s.f);if(fabsf(u)>s.half.y||fabsf(dot(d,s.r))>s.half.x)continue;float h=lerp(s.y0,s.y1,.5f+.5f*u/s.half.y);if(b<0||h>y){b=i;y=h;}}return b;}
void mapNoBlock(int bld){if(bld>=0&&bld<(int)mpNB.size())mpNB[bld]=1;}

// The map data describes one real building as several outlines inside each other. Drawing them all puts two walls and two roofs in the same place, which
// flickers. An outline inside a building at least as tall is not drawn; one that rises out of a lower building starts at that building's roof.
static std::vector<uint8_t> mpNudge; bool mapNudged(int b){ return b>=0&&b<(int)mpNudge.size()&&mpNudge[b]; }
static void mpNest(){ mpNudge.assign(gMap.b.size(),0); struct Q{v2 lo,hi;float ar;int i;}; std::vector<Q> q; q.reserve(gMap.b.size()); for(size_t i=0;i<gMap.b.size();i++){ const Bld&b=gMap.b[i]; v2 lo=b.p[0],hi=lo; float ar=0; for(int k=0;k<b.n;k++){ lo=mpMin(lo,b.p[k]);hi=mpMax(hi,b.p[k]); const v2 e=b.p[k],f=b.p[(k+1)%b.n]; ar+=e.x*f.y-f.x*e.y; } q.push_back({lo,hi,fabsf(ar)*.5f,(int)i}); }
  std::sort(q.begin(),q.end(),[](const Q&a,const Q&b){return a.lo.x<b.lo.x;}); int gone=0,up=0,near=0;
  for(size_t a=0;a<q.size();a++)for(size_t e=a+1;e<q.size()&&q[e].lo.x<q[a].hi.x;e++){ if(q[e].lo.y>=q[a].hi.y||q[e].hi.y<=q[a].lo.y)continue; const Q&S=q[a].ar<=q[e].ar?q[a]:q[e],&L=&S==&q[a]?q[e]:q[a]; const float ix=std::min(S.hi.x,L.hi.x)-std::max(S.lo.x,L.lo.x),iy=std::min(S.hi.y,L.hi.y)-std::max(S.lo.y,L.lo.y); if(ix*iy<.8f*(S.hi.x-S.lo.x)*(S.hi.y-S.lo.y)){ Bld&s=gMap.b[S.i]; const Bld&l=gMap.b[L.i]; if(ix<1||iy<1||mpNudge[S.i]||mpNudge[L.i]||std::min(s.h,l.h)-std::max(s.minh,l.minh)<.3f)continue; const float x0=std::max(S.lo.x,L.lo.x),y0=std::max(S.lo.y,L.lo.y); int in=0; for(int y=0;y<6&&in<2;y++)for(int x=0;x<6;x++){ const float X=x0+ix*(x+.47f)/6,Y=y0+iy*(y+.53f)/6; in+=mpIn(s.p,s.n,X,Y)&&mpIn(l.p,l.n,X,Y); } if(in>=2){ mpNudge[S.i]=1; if(fabsf(s.h-l.h)<.05f)s.h-=.05f; near++; } continue; }
    Bld&s=gMap.b[S.i]; const Bld&l=gMap.b[L.i]; if(s.h-s.minh<.3f||l.h-l.minh<.3f||l.minh>s.minh+.3f||s.minh>l.h-.35f||s.use==BU_LANDMARK||l.use==BU_LANDMARK)continue;
    int in=0,both=0; for(int y=0;y<9;y++)for(int x=0;x<9;x++){ const float X=lerp(S.lo.x,S.hi.x,(x+.47f)/9),Y=lerp(S.lo.y,S.hi.y,(y+.53f)/9); if(!mpIn(s.p,s.n,X,Y))continue; in++; both+=mpIn(l.p,l.n,X,Y); } if(!in||both<in*.9f)continue;
    if(s.h<=l.h+.4f){ s.h=s.minh=0; gone++; } else if(l.h>4){ s.minh=l.h-.3f; up++; } }
  LOGI("nested outlines: %d hidden, %d start on a roof, %d step back",gone,up,near); }
void mapLoad(int id){
  std::lock_guard<std::mutex> lk(mpMx); mpGen++;mpNSl=0;mpNPit=0;
  gMap.b.clear();gMap.r.clear();gMap.a.clear();gMap.n.clear();gMap.str="";mpWall.clear();mpSeg.clear();mpBB.clear();mpWet.clear();mpW=mpH=0;
  std::vector<uint8_t>().swap(mpBin); gMapId=id;
  if(!mpSol){mpSol=new MpSolid[mpMaxSol];mpRl=new Rail[mpMaxSol];mpLk[0]=new MpLink[mpMaxLink];mpLk[1]=new MpLink[mpMaxLink];mpHash=new uint64_t[mpMaxLink];}
  mpNSol=mpNRl=mpNLk[0]=mpNLk[1]=mpNHash=0;memset(mpHash,0,sizeof(uint64_t)*mpMaxLink);
  uint32_t h[7]={};float bb[4]={-100,-100,100,100};
  bool ok=plAsset(("map"+std::to_string(id)+".bin").c_str(),mpBin)&&mpBin.size()>44;
  if(ok){memcpy(h,&mpBin[0],28);memcpy(bb,&mpBin[28],16);ok=h[0]==0x504d5053&&mpBin.size()>=44+(size_t)h[5]*8+(size_t)h[1]*28+(size_t)h[2]*24+(size_t)h[3]*12+(size_t)h[4]*16+h[6];}
  if(!ok){LOGI("mapLoad: map%d.bin missing or bad",id);h[1]=h[2]=h[3]=h[4]=0;}
  gMap.lo={bb[0],bb[1]};gMap.hi={bb[2],bb[3]};
  mpO=gMap.lo-v2{mpPad,mpPad};mpW=(int)ceilf((gMap.hi.x+mpPad-mpO.x)/mpC);mpH=(int)ceilf((gMap.hi.y+mpPad-mpO.y)/mpC);
  const uint8_t*q=ok?&mpBin[44]:nullptr;const v2*P=(const v2*)q;q+=ok?h[5]*8:0;
  auto U=[&](int o){uint32_t v;memcpy(&v,q+o,4);return v;};auto Fl=[&](int o){float v;memcpy(&v,q+o,4);return v;};
  gMap.b.reserve(h[1]);for(uint32_t i=0;i<h[1];i++,q+=28)gMap.b.push_back({P+U(0),(int)U(4),Fl(8),Fl(12),q[16],q[17],q[18],q[19],U(20),(int32_t)U(24)});
  gMap.r.reserve(h[2]);for(uint32_t i=0;i<h[2];i++,q+=24)gMap.r.push_back({P+U(0),(int)U(4),Fl(8),q[12],q[13],q[14],q[15],q[16],q[17],(int32_t)U(20)});
  gMap.a.reserve(h[3]);for(uint32_t i=0;i<h[3];i++,q+=12)gMap.a.push_back({P+U(0),(int)U(4),q[8]});
  gMap.n.reserve(h[4]);for(uint32_t i=0;i<h[4];i++,q+=16)gMap.n.push_back({{Fl(0),Fl(4)},q[8],(int32_t)U(12)});
  if(ok)gMap.str=(const char*)q;
  gMap.b.erase(std::remove_if(gMap.b.begin(),gMap.b.end(),[](const Bld&b){return b.minh>=2.5f&&b.minh<=4.6f&&b.h-b.minh<1.3f&&b.use==BU_SHED;}),gMap.b.end());
  for(Bld&b:gMap.b){ if(b.minh<2.5f||b.minh>4.6f||b.h-b.minh<2.2f||b.use==BU_LANDMARK)continue; v2 lo=b.p[0],hi=lo;for(int k=1;k<b.n;k++){lo=mpMin(lo,b.p[k]);hi=mpMax(hi,b.p[k]);} bool path=false;
    for(const Road&r:gMap.r){ if(path)break; if(r.kind>RD_STEPS)continue; for(int k=0;k+1<r.n&&!path;k++){ v2 A=r.p[k],B=r.p[k+1]; if(std::max(A.x,B.x)<lo.x||std::min(A.x,B.x)>hi.x||std::max(A.y,B.y)<lo.y||std::min(A.y,B.y)>hi.y)continue; int n=1+(int)(len(B-A)*.5f); for(int i=0;i<=n&&!path;i++){v2 q=lerp(A,B,(float)i/n);path=mpIn(b.p,b.n,q.x,q.y);} } } if(!path)b.minh=0; }
  mpNest();
  mpNB.assign(gMap.b.size(),0);
  std::vector<std::pair<int,int>> t; auto add=[&](v2 lo,v2 hi,int i){mpBox(lo,hi,[&](int c){t.push_back({c,i});});};
  for(size_t i=0;i<gMap.b.size();i++){const Bld&b=gMap.b[i];v2 lo=b.p[0],hi=lo;for(int k=1;k<b.n;k++){lo=mpMin(lo,b.p[k]);hi=mpMax(hi,b.p[k]);}mpBB.push_back({lo.x,lo.y,hi.x,hi.y});add(lo,hi,(int)i);} mpBuild(mpGB,t);t.clear();
  for(size_t i=0;i<gMap.r.size();i++){const Road&r=gMap.r[i];for(int k=0;k+1<r.n;k++)add(mpMin(r.p[k],r.p[k+1]),mpMax(r.p[k],r.p[k+1]),(int)i);} mpBuild(mpGR,t);t.clear();
  for(size_t i=0;i<gMap.a.size();i++){const Area&a=gMap.a[i];v2 lo=a.p[0],hi=lo;for(int k=1;k<a.n;k++){lo=mpMin(lo,a.p[k]);hi=mpMax(hi,a.p[k]);}add(lo,hi,(int)i);} mpBuild(mpGA,t);t.clear();
  for(size_t i=0;i<gMap.n.size();i++)t.push_back({mpCell(gMap.n[i].p.x,gMap.n[i].p.y),(int)i}); mpBuild(mpGN,t);t.clear();
  for(size_t i=0;i<gMap.b.size();i++){const Bld&b=gMap.b[i];for(int k=0;k<b.n;k++){v2 A=b.p[k],B=b.p[(k+1)%b.n],d=norm(B-A);v2 n{-d.y,d.x};if(len(B-A)<.02f)continue;
      v2 m=(A+B)*.5f+n*.35f;bool party=false;int c=mpCell(m.x,m.y);for(int j=mpGB.st[c];j<mpGB.st[c+1]&&!party;j++){int o=mpGB.it[j];if(o==(int)i)continue;const Bld&e=gMap.b[o];const v4&x=mpBB[o];if(m.x<x.x||m.y<x.y||m.x>x.z||m.y>x.w)continue;if(e.minh<=b.minh+.1f&&e.h>=b.h-6&&e.h>3&&mpIn(e.p,e.n,m.x,m.y))party=true;}
      if(!party)mpWall.push_back({A,B,n,b.minh,b.h,(int)i,0});}}
  for(size_t i=0;i<gMap.a.size();i++){const Area&a=gMap.a[i];if(a.kind!=AR_WATER)continue;for(int k=0;k<a.n;k++){v2 A=a.p[k],B=a.p[(k+1)%a.n],d=norm(B-A);v2 n{-d.y,d.x};if(len(B-A)<.02f)continue;v2 m=(A+B)*.5f+n*.3f;if(mpAreaWet(m.x,m.y))continue;mpWall.push_back({A,B,n,-3,0,(int)i,1});}}
  const v2 e2{2,2};for(size_t i=0;i<mpWall.size();i++)add(mpMin(mpWall[i].a,mpWall[i].b)-e2,mpMax(mpWall[i].a,mpWall[i].b)+e2,(int)i); mpBuild(mpGW,t);t.clear();
  mpWet.assign(mpW*mpH,0);for(int z=0;z<mpH;z++)for(int x=0;x<mpW;x++){int c=z*mpW+x;bool mix=false;for(int k=mpGW.st[c];k<mpGW.st[c+1];k++)if(mpWall[mpGW.it[k]].kind==1)mix=true;mpWet[c]=mix?2:mpAreaWet(mpO.x+(x+.5f)*mpC,mpO.y+(z+.5f)*mpC)?1:0;}
  for(auto&a:gMap.a)if(a.kind==AR_WATER)for(int k=0;k<a.n;k++){v2 A=a.p[k],B=a.p[(k+1)%a.n];mpBox(mpMin(A,B),mpMax(A,B),[&](int c){mpWet[c]=2;});}
  for(auto&r:gMap.r){if(r.tunnel||r.kind>RD_TRAM)continue;for(int k=0;k+1<r.n;k++){MpSeg s{r.p[k],r.p[k+1],r.width*.5f,r.kind,r.surface,r.bridge};v2 e{s.hw+5,s.hw+5};add(mpMin(s.a,s.b)-e,mpMax(s.a,s.b)+e,(int)mpSeg.size());mpSeg.push_back(s);}} mpBuild(mpGS,t);
  for(int k=0;k<2;k++){delete[] mpHead[k];mpHead[k]=new std::atomic<int>[mpW*mpH];for(int i=0;i<mpW*mpH;i++)mpHead[k][i].store(-1,std::memory_order_relaxed);}
  mpPitNear.assign(mpW*mpH,0);
  LOGI("map%d: %d bld %d roads %d areas %d nodes, %d walls",id,(int)gMap.b.size(),(int)gMap.r.size(),(int)gMap.a.size(),(int)gMap.n.size(),(int)mpWall.size());
}
void mapNear(v2 p,float r,std::vector<int>&B,std::vector<int>&R,std::vector<int>&A,std::vector<int>&N){
  B.clear();R.clear();A.clear();N.clear();if(!mpW)return;
  static thread_local std::vector<uint32_t> st[3];static thread_local uint32_t tick=0,gen=0;uint32_t g=mpGen.load();
  if(gen!=g){gen=g;tick=0;st[0].assign(gMap.b.size(),0);st[1].assign(gMap.r.size(),0);st[2].assign(gMap.a.size(),0);}
  tick++;v2 e{r,r};const MpCsr*G[3]={&mpGB,&mpGR,&mpGA};std::vector<int>*O[3]={&B,&R,&A};
  mpBox(p-e,p+e,[&](int c){for(int k=0;k<3;k++)for(int j=G[k]->st[c];j<G[k]->st[c+1];j++){int i=G[k]->it[j];if(st[k][i]==tick)continue;st[k][i]=tick;if(k==0){const v4&b=mpBB[i];if(b.x>p.x+r||b.z<p.x-r||b.y>p.y+r||b.w<p.y-r)continue;}O[k]->push_back(i);}
    for(int j=mpGN.st[c];j<mpGN.st[c+1];j++){v2 d=gMap.n[mpGN.it[j]].p-p;if(fabsf(d.x)<=r&&fabsf(d.y)<=r)N.push_back(mpGN.it[j]);}});
}
template<class F>static inline void mpSolids(int c,F f){for(int l=mpHead[0][c].load(std::memory_order_acquire);l>=0;l=mpLk[0][l].next)f(mpSol[mpLk[0][l].item]);}
static inline bool mpFooted(const MpSolid&s){return s.y0<-1&&s.y1>-2.4f;}
static bool mpRiver(float x,float z){float s;return mpSlopeAt(x,z,s)<0&&mpWetAt(x,z)&&!mpOnBridge(x,z);}
bool mapWater(float x,float z){if(!mpRiver(x,z))return false;bool dry=false;mpSolids(mpCell(x,z),[&](const MpSolid&s){if(dry||!mpFooted(s))return;v2 d=v2{x,z}-s.c;dry=fabsf(dot(d,s.r))<=s.half.x&&fabsf(dot(d,s.f))<=s.half.y;});return !dry;}
float mapGround(float x,float z,float y,v3*n,uint8_t*mat){
  if(n)*n={0,1,0};uint8_t m=M_SLABS;if(!mpW){if(mat)*mat=m;return 0;}
  if(int k=mapPitAt({x,z},0);k>=0){if(mat)*mat=M_GRANITE;return mpPitY(dot(v2{x,z}-mpPit[k].p,mpPit[k].d));}
  const float lim=y+.6f;float g=-2.5f;int c=mpCell(x,z);bool road=false,br=false;m=M_WATER;v2 p{x,z};int best=99;uint8_t rm=M_SLABS;
  static const uint8_t SM[4]={M_ASPHALT,M_COBBLE,M_SLABS,M_GRAVEL};
  for(int k=mpGS.st[c];k<mpGS.st[c+1];k++){const MpSeg&s=mpSeg[mpGS.it[k]];v2 d=p-mpClosest(p,s.a,s.b);float q=dot(d,d),h=mpDeckHalf(s);if(s.bridge&&q<h*h)br=true;
    if(q<s.hw*s.hw&&s.kind<best&&s.kind<=RD_STEPS){best=s.kind;rm=SM[s.surface&3];if(s.kind<=RD_SERVICE)road=true;}}
  float sy=0;int si=mpSlopeAt(x,z,sy);if(si>=0&&sy>y+1.1f&&mpWetAt(x,z))si=-1;
  bool wet=!br&&mpWetAt(x,z);
  if(si>=0){const MpSlope&s=mpSl[si];float k=(s.y1-s.y0)/(2*s.half.y);g=sy;m=fabsf(k)>.05f?M_GRASS:M_COBBLE;if(n)*n=norm(v3{-s.f.x*k,1,-s.f.y*k});}
  else if(!wet){float l=road?0:.12f;if(l<=lim||!mpWetAt(x,z)){g=l;m=rm;if(best>50)for(int k=mpGA.st[c];k<mpGA.st[c+1];k++){const Area&a=gMap.a[mpGA.it[k]];if((a.kind==AR_GRASS||a.kind==AR_PLAYGROUND)&&mpIn(a.p,a.n,x,z)){m=a.kind==AR_GRASS?M_GRASS:M_GRAVEL;break;}}}}
  if(y>2)for(int k=mpGB.st[c];k<mpGB.st[c+1];k++){int i=mpGB.it[k];const Bld&b=gMap.b[i];const v4&q=mpBB[i];if(!mpNB[i]&&b.h<=lim&&b.h>g&&x>=q.x&&x<=q.z&&z>=q.y&&z<=q.w&&mpIn(b.p,b.n,x,z)){g=b.h;m=M_ROOF_BITUMEN;}}
  mpSolids(c,[&](const MpSolid&s){if(s.y1>lim||s.y1<=g)return;v2 d=p-s.c;if(fabsf(dot(d,s.r))<=s.half.x&&fabsf(dot(d,s.f))<=s.half.y){g=s.y1;m=M_STONE;if(n)*n={0,1,0};}});
  if(mat)*mat=m;return g;
}
bool mapPush(v3&P,float r,float h){
  if(!mpW)return false;bool any=false;const v3 in=P;
  for(int it=0;it<3;it++){v2 p{P.x,P.z};bool hit=false;float bd=1e9f;v2 bp=p;const float lo=P.y+.6f,hi=P.y+h;float sy=0;const bool boat=P.y<-1&&mapPitAt(p,.4f)<0&&!(mpSlopeAt(P.x,P.z,sy)>=0&&P.y>sy-.7f)&&(P.y<-2.2f||mapWater(P.x,P.z));
    auto sol=[&](const MpSolid&s){if(s.y0>=hi||s.y1<=lo)return;v2 d=p-s.c;float x=dot(d,s.r),y=dot(d,s.f),ax=fabsf(x)-s.half.x,ay=fabsf(y)-s.half.y;if(ax>=r||ay>=r)return;
        if(ax<=0&&ay<=0){if(ax>ay)p+=s.r*((x<0?-1.f:1.f)*(r-ax));else p+=s.f*((y<0?-1.f:1.f)*(r-ay));hit=true;return;}
        v2 q=s.c+s.r*clampf(x,-s.half.x,s.half.x)+s.f*clampf(y,-s.half.y,s.half.y),e=p-q;float l=len(e);if(l<r&&l>1e-5f){p=q+e*(r/l);hit=true;}};
    if(r>.42f||h<=1.5f)for(int i=0,n=mpNPit.load(std::memory_order_acquire);i<n;i++)sol(mpPit[i].lid);
    auto cell=[&](int c){
      for(int k=mpGW.st[c];k<mpGW.st[c+1];k++){const MpWall&w=mpWall[mpGW.it[k]];
        if(w.kind==0){if(mpNB[w.id])continue;float top=w.y0>2.5f?std::min(hi,P.y+2.4f):hi;if(w.y0>=top||w.y1<=lo)continue;}else if(!boat)continue;
        v2 e=w.b-w.a;float t=dot(p-w.a,e)/dot(e,e),s=dot(p-w.a,w.n);if(fabsf(s)>std::max(r,1.5f))continue;
        if(w.kind==1){ if(t<0||t>1){v2 q=mpClosest(p,w.a,w.b),d=p-q;float l=len(d);if(l<r&&l>1e-4f&&s<0){p=q+d*(r/l);hit=true;}}else if(s>-r){p=p-w.n*(s+r);hit=true;}continue; }
        if(s<=0){if(t>=0&&t<=1&&-s<bd){const Bld&b=gMap.b[w.id];if(mpIn(b.p,b.n,p.x,p.y)){bd=-s;bp=p+w.n*(r-s);}}continue;}
        v2 q=mpClosest(p,w.a,w.b),d=p-q;float l2=dot(d,d);if(l2>=r*r)continue;float l=sqrtf(l2);p=l>1e-4f?q+d*(r/l):q+w.n*r;hit=true;}
      mpSolids(c,sol);
    };
    int x0=mpCx(p.x),x1=x0,z0=mpCz(p.y),z1=z0;if(r>2){x0=mpCx(p.x-r);x1=mpCx(p.x+r);z0=mpCz(p.y-r);z1=mpCz(p.y+r);}
    for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)cell(z*mpW+x);
    if(!hit&&bd<1e8f){p=bp;hit=true;}
    if(!boat&&mapWater(p.x,p.y)&&mapGround(p.x,p.y,P.y)<-1){
      float b=1e9f;v2 to=p;int c=mpCell(p.x,p.y);
      for(int k=mpGW.st[c];k<mpGW.st[c+1];k++){const MpWall&w=mpWall[mpGW.it[k]];if(w.kind!=1)continue;v2 q=mpClosest(p,w.a,w.b);float l=len(p-q);if(l<b){b=l;to=q+w.n*.05f;}}
      for(int k=mpGS.st[c];k<mpGS.st[c+1];k++){const MpSeg&s=mpSeg[mpGS.it[k]];if(!s.bridge)continue;v2 q=mpClosest(p,s.a,s.b),d=p-q;float l=len(d),e=mpDeckHalf(s);if(l-e<b){b=l-e;to=q+d*((e-.05f)/std::max(l,1e-4f));}}
      for(int i=0,ns=mpNSl.load(std::memory_order_acquire);i<ns;i++){const MpSlope&s=mpSl[i];v2 d=p-s.c;float u=dot(d,s.r),w=dot(d,s.f);v2 q=s.c+s.r*clampf(u,-s.half.x+.05f,s.half.x-.05f)+s.f*clampf(w,-s.half.y+.05f,s.half.y-.05f);float l=len(p-q);if(l<b&&lerp(s.y0,s.y1,.5f+.5f*clampf(w/s.half.y,-1,1))<P.y+1.1f){b=l;to=q;}}
      mpSolids(c,[&](const MpSolid&s){if(!mpFooted(s)||s.y1>P.y+.4f||s.y1<P.y-.6f)return;v2 d=p-s.c;v2 q=s.c+s.r*clampf(dot(d,s.r),.05f-s.half.x,s.half.x-.05f)+s.f*clampf(dot(d,s.f),.05f-s.half.y,s.half.y-.05f);float l=len(p-q);if(l<b){b=l;to=q;}});
      if(b<6){p=to;hit=true;}}
    if(!hit)break;any=true;P.x=p.x;P.z=p.y;}
  (void)in;return any;
}
Hit mapRay(v3 a,v3 dir,float L){
  Hit h{false,a+dir*L,{0,1,0},L,M_SLABS};if(!mpW||L<=0)return h;float T=L;
  auto take=[&](float t,v3 n,uint8_t m){if(t>=0&&t<T){T=t;h.on=true;h.n=n;h.mat=m;}};
  if(dir.y<-1e-5f){float t=(.06f-a.y)/dir.y;if(t>=0&&t<T){v3 q=a+dir*t;if(int k=mapPitAt({q.x,q.z},0);k>=0)take((-2.26f-a.y)/dir.y,{0,1,0},M_GRANITE);else if(!mpRiver(q.x,q.z))take(t,{0,1,0},M_SLABS);else take((-2.5f-a.y)/dir.y,{0,1,0},M_WATER);}else if(t<0)take((-2.5f-a.y)/dir.y,{0,1,0},M_WATER);}
  v2 o{a.x,a.z},d{dir.x,dir.z};
  auto cell=[&](int c){
    for(int k=mpGW.st[c];k<mpGW.st[c+1];k++){const MpWall&w=mpWall[mpGW.it[k]];if(w.kind==0&&mpNB[w.id])continue;float dn=dot(d,w.n);if(dn>=-1e-7f&&w.kind==0)continue;if(fabsf(dn)<1e-7f)continue;float t=dot(w.a-o,w.n)/dn;if(t<0||t>=T)continue;float y=a.y+dir.y*t;if(y<w.y0||y>w.y1)continue;
      v2 q=o+d*t,e=w.b-w.a;float s=dot(q-w.a,e);if(s<0||s>dot(e,e))continue;if(w.kind==1){float sy;if(dn<0||mpSlopeAt(q.x,q.y,sy)>=0)continue;take(t,{-w.n.x,0,-w.n.y},M_STONE);}else take(t,{w.n.x,0,w.n.y},M_PLASTER);}
    if(dir.y<-1e-5f)for(int k=mpGB.st[c];k<mpGB.st[c+1];k++){int i=mpGB.it[k];const Bld&b=gMap.b[i];if(mpNB[i])continue;float t=(b.h-a.y)/dir.y;if(t<0||t>=T)continue;v2 q=o+d*t;const v4&x=mpBB[i];if(q.x>=x.x&&q.x<=x.z&&q.y>=x.y&&q.y<=x.w&&mpIn(b.p,b.n,q.x,q.y))take(t,{0,1,0},M_ROOF_BITUMEN);}
    mpSolids(c,[&](const MpSolid&s){v2 r=o-s.c;float O[3]={dot(r,s.r),a.y-(s.y0+s.y1)*.5f,dot(r,s.f)},D[3]={dot(d,s.r),dir.y,dot(d,s.f)},H[3]={s.half.x,(s.y1-s.y0)*.5f,s.half.y},t0=0,t1=T;int ax=-1;
      for(int i=0;i<3;i++){if(fabsf(D[i])<1e-7f){if(fabsf(O[i])>H[i])return;continue;}float u=(-H[i]-O[i])/D[i],v=(H[i]-O[i])/D[i];if(u>v)std::swap(u,v);if(u>t0){t0=u;ax=i;}t1=std::min(t1,v);if(t0>t1)return;}
      if(ax<0)return;float g=D[ax]>0?-1.f:1.f;v3 n=ax==1?v3{0,g,0}:ax==0?v3{s.r.x*g,0,s.r.y*g}:v3{s.f.x*g,0,s.f.y*g};take(t0,n,M_STONE);});
  };
  int cx=mpCx(o.x),cz=mpCz(o.y),sx=d.x>0?1:-1,sz=d.y>0?1:-1;float tx=fabsf(d.x)<1e-7f?1e9f:(mpO.x+(cx+(sx>0))*mpC-o.x)/d.x,tz=fabsf(d.y)<1e-7f?1e9f:(mpO.y+(cz+(sz>0))*mpC-o.y)/d.y,dx=fabsf(d.x)<1e-7f?1e9f:mpC/fabsf(d.x),dz=fabsf(d.y)<1e-7f?1e9f:mpC/fabsf(d.y);
  for(int i=0;i<400;i++){cell(cz*mpW+cx);float t=std::min(tx,tz);if(t>=T)break;if(tx<tz){cx+=sx;tx+=dx;}else{cz+=sz;tz+=dz;}if(cx<0||cz<0||cx>=mpW||cz>=mpH)break;}
  h.t=T;h.p=a+dir*T;return h;
}
static bool mpSeen(const float*f,int n,uint64_t h){for(int i=0;i<n;i++){int q=(int)lrintf(f[i]*50);h=(h^(uint32_t)q)*0x100000001b3ull;h^=h>>29;}if(!h)h=1;uint32_t k=(uint32_t)(h>>20)&(mpMaxLink-1);while(mpHash[k]){if(mpHash[k]==h)return true;k=(k+1)&(mpMaxLink-1);}if(mpNHash>mpMaxLink*3/4)return true;mpHash[k]=h;mpNHash++;return false;}
static void mpLinkIn(int w,int c,int item){int l=mpNLk[w];if(l>=mpMaxLink)return;mpNLk[w]++;mpLk[w][l]={item,mpHead[w][c].load(std::memory_order_relaxed)};mpHead[w][c].store(l,std::memory_order_release);}
void mapSolid(v2 c,v2 half,float yaw,float y0,float y1,uint8_t kind){
  std::lock_guard<std::mutex> lk(mpMx);if(!mpW||mpNSol>=mpMaxSol)return;float f[7]={c.x,c.y,half.x,half.y,yaw,y0,y1};if(mpSeen(f,7,14695981039346656037ull))return;
  v3 r=yawRight(yaw),w=yawFwd(yaw);int i=mpNSol++;mpSol[i]={c,half,{r.x,r.z},{w.x,w.z},y0,y1,kind};
  v2 e{fabsf(r.x)*half.x+fabsf(w.x)*half.y+2,fabsf(r.z)*half.x+fabsf(w.z)*half.y+2};mpBox(c-e,c+e,[&](int q){mpLinkIn(0,q,i);});
}
void mapRail(v3 a,v3 b){
  std::lock_guard<std::mutex> lk(mpMx);if(!mpW||mpNRl>=mpMaxSol)return;float f[6]={a.x,a.y,a.z,b.x,b.y,b.z};if(mpSeen(f,6,1099511628211ull))return;
  int i=mpNRl++;mpRl[i]={a,b};v2 A{a.x,a.z},B{b.x,b.z},e{2,2};
  mpBox(mpMin(A,B)-e,mpMax(A,B)+e,[&](int q){v2 m{mpO.x+(q%mpW+.5f)*mpC,mpO.y+(q/mpW+.5f)*mpC};if(len(m-mpClosest(m,A,B))<mpC*.7072f+3)mpLinkIn(1,q,i);});
}
bool mapRailNear(v3 p,float r,Rail&out){
  if(!mpW)return false;float b=r*r;bool ok=false;auto cell=[&](int c){for(int l=mpHead[1][c].load(std::memory_order_acquire);l>=0;l=mpLk[1][l].next){const Rail&q=mpRl[mpLk[1][l].item];v3 e=q.b-q.a;float t=saturate(dot(p-q.a,e)/std::max(1e-6f,dot(e,e)));v3 d=p-(q.a+e*t);float s=dot(d,d);if(s<b){b=s;out=q;ok=true;}}};
  if(r<=2)cell(mpCell(p.x,p.z));else mpBox({p.x-r,p.z-r},{p.x+r,p.z+r},cell);return ok;
}
void mapSlope(v2 c,v2 half,float yaw,float y0,float y1){
  std::lock_guard<std::mutex> lk(mpMx);int n=mpNSl.load(std::memory_order_relaxed);v3 r=yawRight(yaw),f=yawFwd(yaw);MpSlope s{c,half,{r.x,r.z},{f.x,f.z},y0,y1};
  for(int i=0;i<n;i++)if(!memcmp(&mpSl[i],&s,sizeof s))return;if(n>=24)return;mpSl[n]=s;
  v2 e{fabsf(r.x)*half.x+fabsf(f.x)*half.y,fabsf(r.z)*half.x+fabsf(f.z)*half.y};mpSlLo=n?mpMin(mpSlLo,c-e):c-e;mpSlHi=n?mpMax(mpSlHi,c+e):c+e;mpNSl.store(n+1,std::memory_order_release);
}
void mapPit(v2 p,v2 d){
  const float yaw=atan2f(d.x,-d.y),w=mpPitW,L=mpPitL,t=.13f;v2 r{-d.y,d.x};{std::lock_guard<std::mutex> lk(mpMx);int n=mpNPit.load(std::memory_order_relaxed);if(n>=128)return;mpPit[n]={p,r,d,{p+d*(L*.5f),{w+.26f,L*.5f+.1f},r,d,-3,1.1f,M_STONE}};v2 c=p+d*(L*.5f),e{8,8};mpBox(c-e,c+e,[&](int q){mpPitNear[q]=1;});mpNPit.store(n+1,std::memory_order_release);}
  for(int k=-1;k<=1;k+=2)mapSolid(p+d*(L*.5f+t)+r*((w+t)*k),{t,L*.5f+t},yaw,-2.8f,1.12f,M_STONE);mapSolid(p+d*(L+t),{w+2*t,t},yaw,-2.8f,1.12f,M_STONE);
}
