// Sculpting: blended solids become one smooth mesh (surface nets), with carved detail and cavity shading.
// Units: metres on a figure about 1.8 tall, feet at y=0, facing +z, its right hand at -x. Everything is C++ maths, nothing is loaded.
enum ScDetail:uint8_t{ SD_NONE,SD_FOLDS,SD_HAIR,SD_CURLS,SD_FEATHER,SD_MAIL,SD_FUR,SD_ROUGH };
enum ScShape:uint8_t{ SC_BONE,SC_BALL,SC_BLOCK };
struct ScPrim{ v3 a,b,side,up; float r0,r1,wide,k,amp,freq; uint8_t shape,tag,detail; bool cut;
  ScPrim&carve(uint8_t d,float amplitude,float frequency){ detail=d; amp=amplitude; freq=frequency; return *this; } };
struct ScLook{ uint8_t mat; uint32_t col; };
static const float scK=16;

static float scNoise(v3 p){
  int x=(int)floorf(p.x),y=(int)floorf(p.y),z=(int)floorf(p.z); float fx=p.x-x,fy=p.y-y,fz=p.z-z; fx=fx*fx*(3-2*fx); fy=fy*fy*(3-2*fy); fz=fz*fz*(3-2*fz);
  auto H=[&](int i,int j,int k){ return (hash2(x+i+(z+k)*57,y+j)&1023)/1023.f; };
  auto L=[&](int k){ return lerp(lerp(H(0,0,k),H(1,0,k),fx),lerp(H(0,1,k),H(1,1,k),fx),fy); };
  return lerp(L(0),L(1),fz); }

struct Sculpt{
  std::vector<ScPrim> p; ScLook look[12]={}; int looks=1; float kMax=.001f,aMax=0;
  Sculpt(uint8_t mat,uint32_t col){ look[0]={mat,col}; }
  int tag(uint8_t mat,uint32_t col){ if(looks>=12)return 11; look[looks]={mat,col}; return looks++; }
  ScPrim&put(const ScPrim&q){ p.push_back(q); kMax=std::max(kMax,q.k); return p.back(); }
  // tapered limb from a to b; wide>1 broadens it along `side`
  ScPrim&bone(v3 a,v3 b,float r0,float r1,float k=.02f,int t=0,float wide=1,v3 side={1,0,0}){ return put({a,b,norm(side),{0,1,0},r0,r1,wide,k,0,0,SC_BONE,(uint8_t)t,SD_NONE,false}); }
  // ellipsoid with radii r along side, up and side x up
  ScPrim&ball(v3 c,v3 r,float k=.02f,int t=0,v3 up={0,1,0},v3 side={1,0,0}){ up=norm(up); side=norm(side-up*dot(side,up)); return put({c,r,side,up,0,0,1,k,0,0,SC_BALL,(uint8_t)t,SD_NONE,false}); }
  // box with half sizes h and rounded edges
  ScPrim&block(v3 c,v3 h,float r,float k=.01f,int t=0,v3 up={0,1,0},v3 side={1,0,0}){ up=norm(up); side=norm(side-up*dot(side,up)); return put({c,h,side,up,r,0,1,k,0,0,SC_BLOCK,(uint8_t)t,SD_NONE,false}); }
  ScPrim&cutBall(v3 c,v3 r,float k=.01f,int t=0){ ScPrim&q=ball(c,r,k,t); q.cut=true; return q; }
  ScPrim&cutBone(v3 a,v3 b,float r0,float r1,float k=.01f,int t=0){ ScPrim&q=bone(a,b,r0,r1,k,t); q.cut=true; return q; }

  static float one(const ScPrim&q,v3 x){
    v3 d=x-q.a;
    if(q.shape==SC_BONE){ v3 e=q.b-q.a; float t=saturate(dot(d,e)/std::max(1e-9f,dot(e,e))); v3 w=d-e*t; if(q.wide!=1){ float s=dot(w,q.side); w+=q.side*(s/q.wide-s); } return (len(w)-lerp(q.r0,q.r1,t))*std::min(1.f,q.wide); }
    v3 f=cross(q.side,q.up),l{dot(d,q.side),dot(d,q.up),dot(d,f)};
    if(q.shape==SC_BALL){ v3 u{l.x/q.b.x,l.y/q.b.y,l.z/q.b.z},w{u.x/q.b.x,u.y/q.b.y,u.z/q.b.z}; float a=len(u),b=len(w); const float deep=-std::min(q.b.x,std::min(q.b.y,q.b.z)); return b<1e-6f?deep:std::max(deep,a*(a-1)/b); }
    v3 o{fabsf(l.x)-q.b.x+q.r0,fabsf(l.y)-q.b.y+q.r0,fabsf(l.z)-q.b.z+q.r0};
    return len(v3{std::max(o.x,0.f),std::max(o.y,0.f),std::max(o.z,0.f)})+std::min(std::max(o.x,std::max(o.y,o.z)),0.f)-q.r0; }

  static float relief(const ScPrim&q,v3 x){
    if(q.detail==SD_NONE)return 0;
    v3 along=q.shape==SC_BONE?norm(q.b-q.a):q.up,d=x-q.a; float t=dot(d,along); v3 w=d-along*t,u=norm(cross(along,fabsf(along.z)<.9f?v3{0,0,1}:v3{1,0,0})); float a=atan2f(dot(w,cross(along,u)),dot(w,u)),n;
    switch(q.detail){
      case SD_FOLDS: n=scNoise(x*3.1f+v3{7,0,3}); a+=(n-.5f)*1.5f+t*.35f; { float s=sinf(a*q.freq+4*n),r=1-fabsf(s); return q.amp*(r*r*1.5f-.6f+.35f*sinf(a*q.freq*2.3f+9*n)); }
      case SD_HAIR: n=scNoise(x*9.f); { float s=sinf(a*q.freq+t*22+n*7); return q.amp*(1-1.7f*fabsf(s))*(.6f+.6f*n); }
      case SD_CURLS: { v3 y=x*q.freq,c{floorf(y.x),floorf(y.y),floorf(y.z)}; float best=9; for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){ v3 g=c+v3{(float)i,(float)j,(float)k}; uint32_t h=hash2((int)g.x+(int)g.z*131,(int)g.y); v3 o=g+v3{(h&255)/255.f,(h>>8&255)/255.f,(h>>16&255)/255.f}; best=std::min(best,len(y-o)); } return q.amp*(1.1f-1.9f*best+.45f*sinf(best*15)); }
      case SD_FEATHER: { float row=t*q.freq,r=floorf(row),f=row-r,c=a*3.f*(1+.0f*r)+.5f*fmodf(r,2.f); return q.amp*(f*1.2f-.6f+.5f*fabsf(sinf(c*3.14159f))); }
      case SD_MAIL: return q.amp*sinf(t*q.freq*6.28f)*sinf(a*q.freq*.9f);
      case SD_FUR: n=scNoise(v3{x.x*q.freq,x.y*q.freq*.35f,x.z*q.freq}); return q.amp*(2.2f*fabsf(n-.5f)*2-.8f);
      default: return q.amp*(scNoise(x*q.freq)*2-1); } }

  // distance to the blended solid; list holds the prims that matter near x (nullptr: all)
  float dist(v3 x,const std::vector<int>*list=nullptr,int*tagOut=nullptr)const{
    float d=1e9f,near=1e9f; const ScPrim*best=nullptr; int n=list?(int)list->size():(int)p.size();
    for(int i=0;i<n;i++){ const ScPrim&q=p[list?(*list)[i]:i]; float e=one(q,x);
      if(q.cut){ float h=saturate(.5f-.5f*(d+e)/q.k); d=lerp(d,-e,h)+q.k*h*(1-h); continue; }
      if(e<near){ near=e; best=&q; }
      if(d>1e8f)d=e; else { float h=saturate(.5f+.5f*(d-e)/q.k); d=lerp(d,e,h)-q.k*h*(1-h); } }
    if(best){ if(tagOut)*tagOut=best->tag; if(best->detail&&fabsf(d)<best->amp*5+.05f)d-=relief(*best,x)*smoothstep(best->amp*6+.02f,0,fabsf(near-d)); }
    return d; }

  void bounds(v3&lo,v3&hi)const{ lo={1e9f,1e9f,1e9f}; hi=-lo;
    for(auto&q:p){ if(q.cut)continue; float r=q.shape==SC_BONE?std::max(q.r0,q.r1)*std::max(1.f,q.wide):len(q.b); v3 e{r,r,r}; for(int i=0;i<(q.shape==SC_BONE?2:1);i++){ v3 c=i?q.b:q.a; lo={std::min(lo.x,c.x-e.x),std::min(lo.y,c.y-e.y),std::min(lo.z,c.z-e.z)}; hi={std::max(hi.x,c.x+e.x),std::max(hi.y,c.y+e.y),std::max(hi.z,c.z+e.z)}; } } }
};

// Turns a sculpt into a mesh, a slice at a time, so browsers without threads never stutter.
struct ScJob{
  Sculpt s; float cell; Mesh out; v3 lo; int nx,ny,nz,z=0,phase=0; std::vector<float> d; std::vector<int> id; std::vector<uint8_t> tagOf;
  ScJob(Sculpt&&in,float cellSize):s(std::move(in)),cell(cellSize){ v3 hi; const float thin=cell*.82f; for(auto&q:s.p){ // nothing thinner than the grid can hold, no carving finer than it can show
      if(!q.cut){ if(q.shape==SC_BONE){ q.r0=std::max(q.r0,thin*(q.r0<.002f?.55f:1)); q.r1=std::max(q.r1,thin*(q.r1<.002f?.55f:1)); if(q.wide<1)q.wide=std::max(q.wide,std::min(1.f,thin/std::min(q.r0,q.r1))); } else { q.b={std::max(q.b.x,thin),std::max(q.b.y,thin),std::max(q.b.z,thin)}; } }
      if(q.detail){ float least=1e9f; if(q.shape!=SC_BONE)least=std::min(q.b.x,std::min(q.b.y,q.b.z)); else least=std::min(q.r0,q.r1)*std::min(1.f,q.wide)+.4f*q.amp; q.amp=std::min(q.amp,std::max(least-thin*.5f,0.f)*.75f)*smoothstep(.062f,.024f,cell); if(q.amp<.0008f)q.detail=SD_NONE; }
      s.aMax=std::max(s.aMax,q.amp); } s.bounds(lo,hi); float pad=cell*2+s.aMax+s.kMax*.25f; lo-=v3{pad,pad,pad}; hi+=v3{pad,pad,pad}; v3 e=(hi-lo)/cell; nx=((int)e.x/4+1)*4+1; ny=((int)e.y/4+1)*4+1; nz=((int)e.z/4+1)*4+1; d.assign((size_t)nx*ny*nz,1.f); }
  size_t at(int i,int j,int k)const{ return ((size_t)k*ny+j)*nx+i; }
  v3 pos(float i,float j,float k)const{ return lo+v3{i,j,k}*cell; }
  void nearList(v3 c,float reach,std::vector<int>&l)const{ static thread_local std::vector<float> e; e.resize(s.p.size()); float m=1e9f; for(size_t i=0;i<s.p.size();i++){ e[i]=Sculpt::one(s.p[i],c); if(!s.p[i].cut)m=std::min(m,e[i]); } l.clear(); for(size_t i=0;i<s.p.size();i++)if(e[i]<(s.p[i].cut?reach*2+.05f:m+reach*2+s.p[i].k*1.5f+.03f))l.push_back((int)i); }
  void slab(int k0){ std::vector<int> l; const float reach=cell*3.6f; for(int j0=0;j0<ny;j0+=4)for(int i0=0;i0<nx;i0+=4){ v3 c=pos(i0+1.5f,j0+1.5f,k0+1.5f); nearList(c,reach,l); float far=s.dist(c,&l); bool skip=fabsf(far)>reach*1.7f+s.aMax*2;
      for(int k=k0;k<std::min(k0+4,nz);k++)for(int j=j0;j<std::min(j0+4,ny);j++)for(int i=i0;i<std::min(i0+4,nx);i++)d[at(i,j,k)]=skip?far:s.dist(pos((float)i,(float)j,(float)k),&l); } }
  void verts(int k){ std::vector<int> l; for(int j=0;j+1<ny;j++)for(int i=0;i+1<nx;i++){ float v[8]; int in=0; for(int c=0;c<8;c++){ v[c]=d[at(i+(c&1),j+(c>>1&1),k+(c>>2))]; in|=(v[c]<0)<<c; } if(in==0||in==255)continue;
      v3 q{0,0,0}; int n=0; static const uint8_t E[12][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}}; for(auto&e:E){ float a=v[e[0]],b=v[e[1]]; if((a<0)==(b<0))continue; float t=a/(a-b); q+=lerp(v3{(float)(e[0]&1),(float)(e[0]>>1&1),(float)(e[0]>>2)},v3{(float)(e[1]&1),(float)(e[1]>>1&1),(float)(e[1]>>2)},t); n++; }
      v3 x=pos(i+q.x/n,j+q.y/n,k+q.z/n); nearList(x,cell*2,l); int t=0; const float h=std::min(cell*.35f,.006f); static const v3 T[4]={{1,-1,-1},{-1,-1,1},{-1,1,-1},{1,1,1}};
      for(int pass=0;pass<2;pass++){ v3 g{0,0,0}; for(auto&u:T)g+=u*s.dist(x+u*h,&l); g=norm(g); float e=s.dist(x,&l,&t); if(!pass){ x-=g*clampf(e,-cell*.7f,cell*.7f); continue; }
        float open=0; for(float r:{.02f,.06f,.15f})open+=std::max(0.f,r-s.dist(x+g*r))/r; const ScLook&m=s.look[t]; id[at(i,j,k)]=(int)out.vert(x*scK,g,m.mat,m.col,{(x.x+x.z+4)*1.f,x.y+4},(uint8_t)clampf(255*(1-open*.40f),36,255)); } } }
  void faces(int k){ auto quad=[&](int a,int b,int c,int e,bool flip){ if(a<0||b<0||c<0||e<0)return; if(flip)std::swap(b,e); out.tri(a,b,c); out.tri(a,c,e); };
    for(int j=0;j+1<ny;j++)for(int i=0;i+1<nx;i++){ float o=d[at(i,j,k)]; bool in=o<0;
      if(j&&k&&in!=(d[at(i+1,j,k)]<0))quad(id[at(i,j-1,k-1)],id[at(i,j,k-1)],id[at(i,j,k)],id[at(i,j-1,k)],!in);
      if(i&&k&&in!=(d[at(i,j+1,k)]<0))quad(id[at(i-1,j,k-1)],id[at(i-1,j,k)],id[at(i,j,k)],id[at(i,j,k-1)],!in);
      if(i&&j&&in!=(d[at(i,j,k+1)]<0))quad(id[at(i-1,j-1,k)],id[at(i,j-1,k)],id[at(i,j,k)],id[at(i-1,j,k)],!in); } }
  bool step(double seconds){ double t0=plNow(); do{
      if(phase==0){ slab(z); if((z+=4)>=nz){ z=0; phase=1; id.assign(d.size(),-1); } }
      else if(phase==1){ verts(z); if(++z+1>=nz){ z=0; phase=2; } }
      else if(phase==2){ faces(z); if(++z+1>=nz){ phase=3; std::vector<float>().swap(d); std::vector<int>().swap(id); } }
    }while(phase<3&&plNow()-t0<seconds); return phase==3; }
};

// Statues: sculpted once per kind and detail level, then drawn as shared copies wherever a building asks for one.
enum StatueKind:uint8_t{ ST_SAINT,ST_BISHOP,ST_SCHOLAR,ST_KING,ST_MUSE,ST_GODDESS,ST_CARYATID,ST_YOUTH,ST_WARRIOR,ST_FALLEN,ST_ATHENA,ST_VICTORIA,ST_ANGEL,ST_PUTTO,ST_SEATED,ST_ATLAS,
  ST_HORSE_WALK,ST_HORSE_REAR,ST_HORSE_TEAM,ST_RIDER,ST_RIDER_KING,ST_AMAZON,ST_LIONFIGHTER,ST_LION,ST_EAGLE,ST_QUADRIGA,ST_NEPTUNE,ST_TRITON,ST_RIVERGODDESS,ST_NIKE_YOUTH,ST_NIKE_WARRIOR,ST_NIKE_WOUNDED,ST_NIKE_CROWNS,ST_ATHENA_TEACHES,ST_ATHENA_ARMS,ST_ATHENA_FIGHTS,ST_IRIS_FALLEN,ST_DIOSCURI,ST_BEAR,ST_GRIFFIN,ST_COUNT };
Sculpt statueSculpt(int kind); float statueCell(int kind);
struct StatueAt{ v3 p; float yaw,size; uint32_t tint; uint8_t kind; };
struct StatueMesh{ GpuMesh g[3]={0,0,0}; uint8_t st[3]={0,0,0}; float used[3]={0,0,0}; };
static std::vector<StatueAt> scAll; static std::vector<uint64_t> scSeen; static std::mutex scMx; static StatueMesh scMesh[ST_COUNT];
struct StJob{ int kind,lod; ScJob*job; }; static std::vector<StJob> scIn,scOut; static std::condition_variable scCv; static bool scThread=false;
// foot position, heading (0 looks towards -z like yawFwd), scale 1 = a figure 1.8 m tall
void statuePut(int kind,v3 foot,float yaw,float size,uint32_t tint){ uint64_t h=((uint64_t)(int64_t)lrintf(foot.x*8)&0xfffff)|((uint64_t)(int64_t)lrintf(foot.z*8)&0xfffff)<<20|((uint64_t)(int64_t)lrintf(foot.y*8)&0xffff)<<40; std::lock_guard<std::mutex> l(scMx); if(std::find(scSeen.begin(),scSeen.end(),h)!=scSeen.end())return; scSeen.push_back(h); scAll.push_back({foot,yaw,size,tint,(uint8_t)kind}); }
void statueClear(){ std::lock_guard<std::mutex> l(scMx); scAll.clear(); scSeen.clear(); }
static ScJob*scStart(int kind,int lod){ 
#if defined(__ANDROID__)||defined(__EMSCRIPTEN__)
  static const float C[3]={1.6f,3.2f,7};
#else
  static const float C[3]={1,2.6f,6.4f};
#endif
   return new ScJob(statueSculpt(kind),statueCell(kind)*C[lod]); }
static void scWorker(){ for(;;){ StJob j; { std::unique_lock<std::mutex> l(scMx); scCv.wait(l,[]{return !scIn.empty();}); size_t b=0; for(size_t i=1;i<scIn.size();i++)if(scIn[i].lod>scIn[b].lod||(scIn[i].lod==scIn[b].lod&&i>b))b=i; j=scIn[b]; scIn.erase(scIn.begin()+b); } j.job=scStart(j.kind,j.lod); j.job->step(1e9); std::lock_guard<std::mutex> l(scMx); scOut.push_back(j); } }
static void scWant(int kind,int lod){ StatueMesh&m=scMesh[kind]; if(m.st[lod])return; m.st[lod]=1;
#ifdef __EMSCRIPTEN__
  scIn.push_back({kind,lod,nullptr});
#else
  { std::lock_guard<std::mutex> l(scMx); scIn.push_back({kind,lod,nullptr}); if(!scThread){ scThread=true; int n=std::max(1,std::min(4,(int)std::thread::hardware_concurrency()/2-1)); for(int i=0;i<n;i++)std::thread(scWorker).detach(); } } scCv.notify_one();
#endif
}
static void scFeed(){
#ifdef __EMSCRIPTEN__
  if(!scIn.empty()&&scOut.empty()){ StJob&j=scIn.back(); static StJob cur{0,0,nullptr}; if(!cur.job){ cur=j; scIn.pop_back(); cur.job=scStart(cur.kind,cur.lod); } if(cur.job->step(.0025)){ scOut.push_back(cur); cur.job=nullptr; } }
#endif
  StJob j{0,0,nullptr}; { std::lock_guard<std::mutex> l(scMx); if(!scOut.empty()){ j=scOut.back(); scOut.pop_back(); } } if(!j.job)return; scMesh[j.kind].g[j.lod]=rdUpload(j.job->out); scMesh[j.kind].st[j.lod]=2; delete j.job; }
void statueWait(){ for(int k=0;k<20000;k++){ scFeed(); bool busy=false; for(auto&m:scMesh)for(int l=0;l<3;l++)busy|=m.st[l]==1; if(!busy)return; usleep(500); } }
void statueDraw(){ if(gPass==PS_SHADOW_DYN)return; if(gPass==PS_MAIN)scFeed(); static std::vector<m4> at[ST_COUNT][3]; static std::vector<uint32_t> col[ST_COUNT][3]; static std::vector<StatueAt> here; { std::lock_guard<std::mutex> l(scMx); here=scAll; }
  for(auto&k:at)for(auto&v:k)v.clear(); for(auto&k:col)for(auto&v:k)v.clear();
  for(auto&q:here){ float d=len(q.p-gCam.eye)/std::max(.6f,q.size)*(q.kind==ST_QUADRIGA?.22f:1.f); if(d>300)continue; int l=gPass!=PS_MAIN?1:d<13?0:d<55?1:2; StatueMesh&m=scMesh[q.kind]; if(d<150||l==2)scWant(q.kind,l); if(m.st[l]!=2){ scWant(q.kind,2); int a=-1; for(int o:{1,2,0})if(m.st[o]==2){a=o;break;} if(a<0){ scWant(q.kind,2); continue; } l=a; }
    m.used[l]=gTime; float s=q.size/scK; at[q.kind][l].push_back(trs(q.p,q.yaw+PI,0,0,{s,s,s})); col[q.kind][l].push_back(q.tint); }
  if(gPass==PS_MAIN&&!gShotMode)for(auto&m:scMesh)for(int l=0;l<2;l++)if(m.st[l]==2&&gTime-m.used[l]>12){ rdFree(m.g[l]); m.g[l]=0; m.st[l]=0; }
  for(int k=0;k<ST_COUNT;k++)for(int l=0;l<3;l++)if(!at[k][l].empty())rdInst(scMesh[k].g[l],at[k][l].data(),col[k][l].data(),(int)at[k][l].size()); }
