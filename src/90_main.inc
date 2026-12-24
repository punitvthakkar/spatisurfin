// ==== 90_main: streaming, frame loop, U8 travel, save ====
int streetRideNear(v3 p,float r,int&kind,char*name,int n); bool streetRideTake(int id,v3&p,float&yaw,int&kind,uint32_t&tint); void vehTintSet(int v,uint32_t c);
Input gIn{}; int gState=GS_MENU; char gPrompt[48]=""; std::vector<uint8_t> gSpaetiSeen; int gSpaetiCount=0,gSpaetiFound=0; bool gSound=true; float gLoad=0;
const float mnT=128,mnC=512; float mnNear=80,mnDrop=140;
bool placeOwns(int b){return kottiOwns(b)||prenzlOwns(b)||oranienOwns(b);} bool placeRoadside(v2 p){return kottiOwnsRoadside(p)||prenzlOwnsRoadside(p)||oranienOwnsRoadside(p);}
struct MnTile{GpuMesh g[2]; uint8_t st[2];};   // st: 0 none 1 queued 2 ready
struct MnJob{int kind,idx,lod; Mesh*m; int epoch;};      // kind 0 tile, 1 chunk
std::vector<MnTile> mnTiles; std::vector<MnTile> mnChunks; int mnW,mnH,mnCW,mnCH; v2 mnLo;
std::mutex mnMx; std::condition_variable mnCv; std::vector<MnJob> mnIn,mnOut; std::atomic<bool> mnBusy{false}; int mnPending=0; bool mnThread=false;
std::vector<uint8_t> mnSeen[2]; std::vector<int> mnSpaeti; int mnArea=-1; float mnLoadT=0,mnLoadMin=0; int mnNextArea=-1; bool mnRide=false; double mnMenuT=0; bool mnFixedCam=false; char gPromptKind=0; v3 gPromptPos{0,0,0}; int mnPromptIdx=-1;
// Parts of the rectangle have no map data: plain Berlin blocks close the view there (invented, generic, solid)
bool mnEmpty(v2 c,float R=58){ static thread_local std::vector<int> b,r,a,n; mapNear(c,R,b,r,a,n); return b.empty()&&r.empty()&&!mapWater(c.x,c.y)&&!mapWater(c.x+45,c.y+45)&&!mapWater(c.x-45,c.y-45)&&!mapWater(c.x+45,c.y-45)&&!mapWater(c.x-45,c.y+45); }
void mnFill(Mesh&m,v2 lo,v2 hi,int lod){ static const uint32_t C[8]={rgb(232,226,210),rgb(214,206,190),rgb(196,200,196),rgb(226,206,170),rgb(206,184,166),rgb(188,190,186),rgb(236,232,224),rgb(200,176,150)};
  for(float z=lo.y;z<hi.y-1;z+=mnT)for(float x=lo.x;x<hi.x-1;x+=mnT)for(int sub=0;sub<5;sub++){ v2 c{x+64,z+64}; bool whole=mnEmpty(c); if(sub==0?!whole:whole)continue; if(sub){c={x+32+64*((sub-1)&1),z+32+64*((sub-1)>>1)};if(!mnEmpty(c,34))continue;} Rng q{hash2((int)c.x,(int)c.y)}; const float R=sub?25.f:50.f,D=sub?11.f:13.f,SG=R*.4f;
    for(int s=0;s<4;s++){ float yw=s*PI*.5f; v3 f=yawFwd(yw),r=yawRight(yw),o{c.x,0,c.y}; if(!lod)mapSolid({c.x+f.x*(R-D*.5f),c.y+f.z*(R-D*.5f)},{R,D*.5f},yw,0,20,0);
      for(int k=0;k<5;k++){ float a=-R+k*SG,H=18.5f+q.r(0,4.5f); uint32_t col=C[q.i(8)]; v3 A=o+f*R+r*(a+SG),B=o+f*R+r*a,u{0,H,0},w=f*-D; m.quad(A,B,B+u,A+u,M_PLASTER,col,{0,0},{20,H}); m.quad(B+w,A+w,A+w+u,B+w+u,M_PLASTER,shade(col,.85f),{0,0},{20,H}); v3 t{0,3.2f,0}; m.quad(A+u,B+u,B+u+t+w*.5f,A+u+t+w*.5f,M_ROOF_TILE,rgb(190,150,135),{0,0},{20,7}); m.quad(B+u+w,A+u+w,A+u+t+w*.5f,B+u+t+w*.5f,M_ROOF_TILE,rgb(170,135,122),{0,0},{20,7}); m.quad(B,B+w,B+w+u,B+u,M_PLASTER,shade(col,.9f),{0,0},{D,H}); m.quad(A+w,A,A+u,A+w+u,M_PLASTER,shade(col,.9f),{0,0},{D,H});
        if(!lod){ m.box(o+f*(R+.25f)+r*(a+SG*.5f)+v3{0,H-.2f,0},{SG*.5f,.28f,.35f},yw,M_PLASTER,shade(col,1.05f)); m.box(o+f*(R+.08f)+r*(a+SG*.5f)+v3{0,4.1f,0},{SG*.5f,.16f,.12f},yw,M_PLASTER,shade(col,1.04f)); }
        int nx=lod?1:sub?4:7; float cw=SG/nx,ww=lod?SG-1.4f:1.25f; for(int j=0;j<5;j++)for(int i=0;i<nx;i++){ float X=a+cw*(i+.5f),y=1.1f+j*(H-1.6f)/5,h=lod?1.5f:2.05f; v3 P=o+f*(R+.05f)+r*X+v3{0,y,0},e=r*(ww*.5f),v{0,h,0}; if(!lod){v3 g=r*(ww*.5f+.13f);m.quad(P+g-v3{0,.12f,0},P-g-v3{0,.12f,0},P-g+v+v3{0,.14f,0},P+g+v+v3{0,.14f,0},M_PLASTER,rgb(244,242,236),{0,0},{1,1});} P+=f*.03f; m.quad(P+e,P-e,P-e+v,P+e+v,M_WINDOW,0xffffffff,{X+60,y},{X+60+ww,y+h}); } } } } }
void mnWorker(bool once=false){ for(;;){ MnJob j; { std::unique_lock<std::mutex> l(mnMx); if(once&&mnIn.empty())return; mnCv.wait(l,[]{return !mnIn.empty();}); j=mnIn.front(); mnIn.erase(mnIn.begin()); mnBusy=true; }
    float S=j.kind?mnC:mnT; int w=j.kind?mnCW:mnW; v2 lo{mnLo.x+(j.idx%w)*S,mnLo.y+(j.idx/w)*S},hi{lo.x+S,lo.y+S}; v3 o{(lo.x+hi.x)*.5f,0,(lo.y+hi.y)*.5f};
    j.m=new Mesh; j.m->org=o; if(j.lod==0){j.m->v.reserve(120000);j.m->i.reserve(200000);}
    streetTile(*j.m,lo,hi,o,j.lod); cityTile(*j.m,lo,hi,o,j.lod); landmarkTile(*j.m,lo,hi,o,j.lod); kottiTile(*j.m,lo,hi,o,j.lod); prenzlTile(*j.m,lo,hi,o,j.lod); oranienTile(*j.m,lo,hi,o,j.lod); mnFill(*j.m,lo,hi,j.lod);
    { std::lock_guard<std::mutex> l(mnMx); mnOut.push_back(j); mnBusy=false; } if(once)return; } }
v3 mnOrg(int k,int i){float S=k?mnC:mnT;int w=k?mnCW:mnW;return{mnLo.x+(i%w+.5f)*S,0,mnLo.y+(i/w+.5f)*S};}
float mnDist(int k,int i,v3 p){float S=(k?mnC:mnT)*.5f;v3 o=mnOrg(k,i);float x=std::max(0.f,fabsf(p.x-o.x)-S),z=std::max(0.f,fabsf(p.z-o.z)-S);return sqrtf(x*x+z*z);}
void mnQueue(int k,int i,int lod){ (k?mnChunks:mnTiles)[i].st[lod]=1; { std::lock_guard<std::mutex> l(mnMx); mnIn.push_back({k,i,lod,nullptr,0}); } mnPending++; mnCv.notify_one(); }
bool mnChunkNear(int c,v3 p){return mnDist(1,c,p)<mnNear;}
// picks work and uploads. returns number of things still missing that matter for loading
int mnStream(bool all){
#ifdef __EMSCRIPTEN__
  { double t0=plNow(); do mnWorker(true); while(all&&!mnIn.empty()&&plNow()-t0<.03); }
#endif
  v3 p=mnFixedCam?gCam.eye:gPl.p; int budget=all?1000:1;
  for(;budget>0;budget--){ MnJob j; { std::lock_guard<std::mutex> l(mnMx); if(mnOut.empty())break; j=mnOut.front(); mnOut.erase(mnOut.begin()); }
    MnTile&t=(j.kind?mnChunks:mnTiles)[j.idx]; t.g[j.lod]=j.m->i.empty()?0:rdUpload(*j.m); t.st[j.lod]=2; delete j.m; mnPending--; }
  int miss=0; float bd=1e9; int bk=-1,bi=0,bl=0; auto want=[&](int k,int i,int l,float d,bool need){ uint8_t s=(k?mnChunks:mnTiles)[i].st[l]; if(s==2)return; if(need)miss++; if(s==0&&d<bd){bd=d;bk=k;bi=i;bl=l;} };
  for(int round=0;round<3;round++){ bd=1e9;bk=-1;miss=0;
    for(int c=0;c<mnCW*mnCH;c++){ float d=mnDist(1,c,p); want(1,c,1,d+60,true); }
    for(int i=0;i<mnW*mnH;i++){ float d=mnDist(0,i,p); MnTile&t=mnTiles[i];
      if(d<mnNear)want(0,i,0,d,d<70);
      else if(d>mnDrop&&t.st[0]==2){rdFree(t.g[0]);t.g[0]=0;t.st[0]=0;}
      int c=(i%mnW)/4+((i/mnW)/4)*mnCW; bool cn=mnChunkNear(c,p); if(cn)want(0,i,1,d*.5f+80,false); else if(t.st[1]==2&&mnDist(1,c,p)>mnDrop){rdFree(t.g[1]);t.g[1]=0;t.st[1]=0;} }
    if(bk>=0&&mnPending<3)mnQueue(bk,bi,bl); else break; }
  return miss; }
struct MnDr{float d;GpuMesh g;v3 o;}; void mnDrawTiles(){ v3 p=mnFixedCam?gCam.eye:gPl.p; static MnDr L[1024]; int n=0; auto add=[&](GpuMesh g,int k,int i){ if(n<1024)L[n++]={mnDist(k,i,gCam.eye),g,mnOrg(k,i)}; };   // near to far, so hidden pixels are skipped
 
  for(int c=0;c<mnCW*mnCH;c++){ int cx=c%mnCW,cz=c/mnCW; bool split=mnChunkNear(c,p),any=false; 
    for(int k=0;k<16&&split;k++){int x=cx*4+k%4,z=cz*4+k/4;if(x>=mnW||z>=mnH)continue;MnTile&t=mnTiles[z*mnW+x];if(t.st[0]!=2&&t.st[1]!=2)split=false;any=true;}
    if(!split||!any){ if(mnChunks[c].g[1])add(mnChunks[c].g[1],1,c); continue; }
    for(int k=0;k<16;k++){int x=cx*4+k%4,z=cz*4+k/4;if(x>=mnW||z>=mnH)continue;int i=z*mnW+x;MnTile&t=mnTiles[i];GpuMesh g=t.st[0]==2?t.g[0]:t.g[1];if(g)add(g,0,i);} }
  std::sort(L,L+n,[](const MnDr&a,const MnDr&b){return a.d<b.d;}); for(int i=0;i<n;i++)rdDraw(L[i].g,L[i].o); }
void mnDrain(){ for(;;){ { std::lock_guard<std::mutex> l(mnMx); mnPending-=(int)mnIn.size(); mnIn.clear(); for(auto&j:mnOut){delete j.m;mnPending--;} mnOut.clear(); if(!mnBusy&&mnPending<=0)break; } usleep(500); } mnPending=0; }
// seasonal things (market, foliage, parasols) are built into tiles: rebuild them when the user travels to another season
void mnSeason(){ static int key=-1; if(gState==GS_WORLD)return; int k=(gWorld.xmas>.5f)|(int)(gWorld.leaf*3.f)<<1|(gWorld.silvester?16:0)|(gWorld.night>.5f?32:0); if(k==key)return; bool first=key<0; key=k; if(first||mnTiles.empty())return; mnDrain(); for(auto*a:{&mnTiles,&mnChunks})for(auto&t:*a)for(int l=0;l<2;l++)if(t.g[l]&&l==0){rdFree(t.g[l]);t.g[l]=0;t.st[l]=0;}else if(t.st[l]==1)t.st[l]=0; for(auto*a:{&mnTiles,&mnChunks})for(auto&t:*a)if(t.st[0]==1)t.st[0]=0; }
void mnCount(){ gSpaetiFound=0; for(uint8_t s:gSpaetiSeen)gSpaetiFound+=s!=0; }
void mnLoadMap(int id){ mnDrain(); for(auto*a:{&mnTiles,&mnChunks})for(auto&t:*a)for(int l=0;l<2;l++)if(t.g[l])rdFree(t.g[l]);
  if(gMapId>=0&&gMapId<2&&!gSpaetiSeen.empty()&&mnArea>=0)mnSeen[gMapId]=gSpaetiSeen;
  mapLoad(id); rdLightClear(); landmarkInit(); kottiInit(); prenzlInit(); oranienInit(); mnLo=gMap.lo; mnW=(int)ceilf((gMap.hi.x-gMap.lo.x)/mnT);mnH=(int)ceilf((gMap.hi.y-gMap.lo.y)/mnT);mnW=std::max(1,std::min(mnW,64));mnH=std::max(1,std::min(mnH,64));mnCW=(mnW+3)/4;mnCH=(mnH+3)/4;
  mnTiles.assign(mnW*mnH,MnTile{});mnChunks.assign(mnCW*mnCH,MnTile{});
  mnSpaeti.clear(); for(int i=0;i<(int)gMap.n.size();i++)if(gMap.n[i].kind==ND_SPAETI)mnSpaeti.push_back(i);
  gSpaetiSeen=mnSeen[id]; gSpaetiSeen.resize(mnSpaeti.size(),0); gSpaetiCount=(int)mnSpaeti.size(); mnCount();
  streetInit(); vehInit(); trInit(); meInit(); }
v3 mnStart(int a,float&yaw){ v2 p,t; if(a==0){p=geo(0,52.5186,13.3995);t=geo(0,52.5191,13.4010);} else if(a==1){p=geo(0,52.52155,13.41455);t=geo(0,52.5210,13.4110);} else if(a==3){p=geo(0,52.5406,13.41205);t=geo(0,52.5416,13.4123);} else {p=geo(1,52.49925,13.41775);t=geo(1,52.49995,13.4179);}
  yaw=yawOf({t.x-p.x,0,t.y-p.y}); return{p.x,mapGround(p.x,p.y,1),p.y}; }
void mnEnter(int area,bool ride){ mnNextArea=area; mnRide=ride; mnLoadT=0; mnLoadMin=ride?4.f:0.f; gLoad=0; gState=GS_LOAD; }
void mnDoLoad(){ int area=mnNextArea; mnNextArea=-1; int id=area==2; if(mnArea<0||gMapId!=id)mnLoadMap(id); mnArea=area; float y; v3 p=mnStart(area,y);
  if(mnRide){ const char*nm=id?"Kottbusser Tor":"Alexanderplatz"; for(auto&n:gMap.n)if(n.kind==ND_STATION&&n.name>=0&&strstr(gMap.str+n.name,nm)){p={n.p.x+3,mapGround(n.p.x+3,n.p.y+3,1),n.p.y+3};break;} }
  mapPush(p,.4f,1.8f); playerInit(p,y); gPl.mode=mnRide?MD_FOOT:MD_SKATE; mnRide=false; }
void gameStart(int area){ if(trRiding())trExit(); if(gPl.mode==MD_VEHICLE){vehExit();gPl.mode=MD_FOOT;gPl.veh=-1;} mnFixedCam=false; mnEnter(area,false); }
struct MnSave{uint32_t magic; int area; uint32_t n0,n1; int sound,gfx; Perks pk;};
void mnSaveNow(){ if(mnArea<0||gShotMode)return; mnSeen[gMapId]=gSpaetiSeen; MnSave s{0x53503032,mnArea,(uint32_t)mnSeen[0].size(),(uint32_t)mnSeen[1].size(),gSound,gGfxMode,gPerk}; std::vector<uint8_t> b((uint8_t*)&s,(uint8_t*)(&s+1)); for(auto&v:mnSeen)b.insert(b.end(),v.begin(),v.end()); plSave("save.bin",b.data(),b.size()); }
int mnSaved=-1;
void appInit(){ std::vector<uint8_t> b; if(!gShotMode&&plLoad("save.bin",b)&&b.size()>=sizeof(MnSave)){MnSave s;memcpy(&s,b.data(),sizeof s);if(s.magic==0x53503032&&b.size()==sizeof s+s.n0+s.n1){auto*q=b.data()+sizeof s;mnSeen[0].assign(q,q+s.n0);mnSeen[1].assign(q+s.n0,q+s.n0+s.n1);gSound=s.sound;gGfxMode=s.gfx;gPerk=s.pk;mnSaved=s.area;}}
  if(!gShotMode){std::vector<uint8_t> f;if(plLoad("fun.bin",f)&&f.size()==sizeof gFun)memcpy(&gFun,f.data(),sizeof gFun); } if(gGfxMode==2)gGfxMode=0;
  if(!mnThread){mnThread=true;
#ifndef __EMSCRIPTEN__
    std::thread([]{mnWorker();}).detach();
#endif
  }
  wdInit(); if(!gShotMode){ if(gFun.gold){gFun.gold=0;funSet(6);} else if(gFun.lapse){gFun.lapse=0;funSet(7);} } skyInit(); fxInit(); mnNextArea=mnSaved>=0&&mnSaved<4?mnSaved:0; bool back=mnSaved>=0; mnDoLoad(); mnLoadT=mnLoadMin=0; gState=back?GS_LOAD:GS_MENU; auInit(); if(!gShotMode)meArrive(); }   // coming back: straight into the city where you left it, no menu
double mnAway=0; void appPause(){ mnAway=plNow(); mnSaveNow(); auStop(); if(gState==GS_PLAY)gState=GS_PAUSE; }
void appResume(){ if(mnThread){ auInit(); if(plNow()-mnAway>1200&&mnAway>0)meArrive(); } }   // back after 20 minutes: the city fades in again
void mnPrompts(){ gPrompt[0]=0; gPromptKind=0; if(gPl.mode==MD_VEHICLE){strcpy(gPrompt,"Get out");gPromptKind='x';return;} if(trRiding()){strcpy(gPrompt,"Get off");gPromptKind='o';return;}
  float sd=1e9f;int sk=-1; for(int k=0;k<(int)mnSpaeti.size();k++){auto&n=gMap.n[mnSpaeti[k]];float dx=n.p.x-gPl.p.x,dz=n.p.y-gPl.p.z;if(dx*dx+dz*dz>40*40)continue;v3 d;float y;if(!citySpaetiDoor(mnSpaeti[k],d,y))d={n.p.x,0,n.p.y};d=d-gPl.p;float D=d.x*d.x+d.z*d.z+(gSpaetiSeen[k]?30.f:0.f);if(D-(gSpaetiSeen[k]?30.f:0.f)<4.5f*4.5f&&D<sd){sd=D;sk=k;}}
  if(sk>=0){auto&n=gMap.n[mnSpaeti[sk]];snprintf(gPrompt,48,"Enter %.38s",n.name>=0?gMap.str+n.name:"SPÄTI");{v3 d;float y;if(citySpaetiDoor(mnSpaeti[sk],d,y))gPromptPos=d+yawFwd(y)*1.1f+v3{0,1.25f,0};else gPromptPos={n.p.x,1.3f,n.p.y};} gPromptKind='s';mnPromptIdx=sk;return;}
  { int k; char nm[40]; int b=streetRideNear(gPl.p+yawFwd(gPl.yaw)*clampf(gPl.speed*.35f,0,2.5f),4.5f,k,nm,40); if(b>=0){v2 q=stItems[b].p;gPromptPos={q.x,1.05f,q.y};snprintf(gPrompt,48,"Take %.40s",nm);gPromptKind='b';mnPromptIdx=b;return;} }
  {char tn[40];int t=trNear(gPl.p,tn,40);if(t>=0){snprintf(gPrompt,48,"Ride %.40s",tn);gPromptKind='t';gPromptPos=gPl.p+yawFwd(gPl.yaw)*3.f+v3{0,2.2f,0};mnPromptIdx=t;return;}}
  int v=vehNear(gPl.p,5.f); if(v>=0){gPromptPos=vehPos(v)+v3{0,vehKind(v)<=VK_MOTORBIKE?1.05f:1.35f,0};snprintf(gPrompt,48,"Take %.38s",vehName(v));gPromptKind='v';mnPromptIdx=v;return;}
  const char*nm=gMapId?"Kottbusser Tor":"Alexanderplatz"; static int stI[16],stN=0,stM=-1; if(stM!=gMapId){stM=gMapId;stN=0;for(int i=0;i<(int)gMap.n.size()&&stN<16;i++)if(gMap.n[i].kind==ND_STATION&&gMap.n[i].name>=0&&strstr(gMap.str+gMap.n[i].name,nm))stI[stN++]=i;}
  for(int k=0;k<stN;k++){auto&n=gMap.n[stI[k]];float dx=n.p.x-gPl.p.x,dz=n.p.y-gPl.p.z;if(dx*dx+dz*dz<18*18){strcpy(gPrompt,"Ride U8");gPromptKind='u';gPromptPos={n.p.x,1.6f,n.p.y};return;}} }
void gameUse(){ switch(gPromptKind){ case 'b':{ v3 p;float y;int k;uint32_t c;if(streetRideTake(mnPromptIdx,p,y,k,c)){int v=vehSpawn(k,p,y);if(v>=0){vehTintSet(v,c);vehEnter(v);gPl.veh=v;gPl.mode=MD_VEHICLE;auPlay(SN_BELL);}} break; } case 't':trEnter(mnPromptIdx);auPlay(SN_CHIME);break; case 'o':trExit();gPl.mode=MD_FOOT;break; case 'x':vehExit();gPl.mode=MD_FOOT;gPl.veh=-1;auPlay(SN_DOOR);break; case 'v':vehEnter(mnPromptIdx);gPl.veh=mnPromptIdx;gPl.mode=MD_VEHICLE;auPlay(vehKind(mnPromptIdx)<=VK_MOTORBIKE?SN_BELL:SN_DOOR);break;
    case 's':if(!gSpaetiSeen[mnPromptIdx]){gSpaetiSeen[mnPromptIdx]=1;mnCount();gScore+=500;gPerk.cash+=500;snprintf(gTrick,64,"Späti %d / %d",gSpaetiFound,gSpaetiCount);gTrickT=2.5f;} auPlay(SN_BELL);mnSaveNow();gPl.speed=0;gPl.v={0,0,0};gPl.mode=MD_FOOT;{v3 d;float y;if(citySpaetiDoor(mnSpaeti[mnPromptIdx],d,y)){gPl.p={d.x,mapGround(d.x,d.z,1),d.z};gPl.yaw=wrapPi(y+PI);}}shopEnter(mnSpaeti[mnPromptIdx]);gState=GS_SHOP;break; case 'u':auPlay(SN_DOOR);mnSaveNow();mnEnter(gMapId?1:2,true);break; } gPromptKind=0; }
float mnT8[10]; int mnTn=0; struct MnTm{int k;double t;MnTm(int i):k(i),t(plNow()){} ~MnTm(){mnT8[k]+=(float)((plNow()-t)*1000);}};   // section timers, logged every 240 frames
// rideable street furniture (41_street): parked bikes, Lime and Bolt
Fun gFun; void funSave(){ if(!gShotMode)plSave("fun.bin",&gFun,sizeof gFun); }
void funSet(int k){ uint8_t*f=(uint8_t*)&gFun; f[k]=!f[k]; if(k==6||k==7){ if(f[k])f[13-k]=0; if(gFun.gold){wdSet(19.4f,6,12,WX_CLEAR);gWorld.timeScale=.001f;} else if(gFun.lapse){wdSet(gWorld.hour,gWorld.month,gWorld.day,WX_CLOUDY);gWorld.timeScale=288;} else wdSetLive(); } funSave(); }
void funStep(){ static float last=0; if(gFun.film)gRdTint={1.13f,.99f,.76f}; else gRdTint={1,1,1}; if(gFun.conf&&gTrickT>last+.05f)for(int i=0;i<5;i++)fxEmit(FX_SPARKLER,gPl.p+v3{0,1.1f,0},{cosf(i*1.26f)*2.5f,3.5f,sinf(i*1.26f)*2.5f},1.f); last=gTrickT; }
bool meBusy(); void mnUi(){ MnTm t(4); if(!meBusy())uiDraw(); if(gState==GS_SHOP)shopUi(); meUi(); }
void mnWorld(){ if(gState==GS_SHOP){shopDraw();return;} {MnTm t(3);if(!(gShotMode&&mnFixedCam)&&!trRiding())playerDraw();} {MnTm t(2);vehDraw();trDraw();meDraw();if(gPass==PS_MAIN&&!trRiding())fxDraw();} {MnTm t(0);mnDrawTiles();} {MnTm t(1);streetDraw();} }
void mnSim(float dt){ int n=std::max(1,std::min(6,(int)lrintf(dt*120))); float h=std::min(dt/n,1/60.f); for(int k=0;k<n;k++){ {MnTm t(5);vehStep(h);trStep(h);} {MnTm t(6);if(!trRiding())playerStep(h);} gIn.actDown=gIn.actUp=gIn.use=gIn.board=false; gIn.flick={0,0}; gIn.look={0,0}; } }
// Tells the phone's governor how long a frame really takes against its target, so clocks rise again after a slow moment (ADPF, Android 13+; found at run time)
void mnHint(){
#ifdef __ANDROID__
  static int st=0; static void*ses=nullptr; static int(*rep)(void*,int64_t)=nullptr; static int(*tgt)(void*,int64_t)=nullptr; static float last=0;
  if(!st){ st=1; void*l=dlopen("libandroid.so",RTLD_NOW); if(l){ auto gm=(void*(*)())dlsym(l,"APerformanceHint_getManager"); auto cs=(void*(*)(void*,const int32_t*,size_t,int64_t))dlsym(l,"APerformanceHint_createSession"); rep=(int(*)(void*,int64_t))dlsym(l,"APerformanceHint_reportActualWorkDuration"); tgt=(int(*)(void*,int64_t))dlsym(l,"APerformanceHint_updateTargetWorkDuration");
      if(gm&&cs&&rep&&tgt){ int32_t id=(int32_t)gettid(); void*m=gm(); if(m)ses=cs(m,&id,1,(int64_t)(plTargetMs*.8e6f)); } } LOGI("performance hint session %d",ses!=nullptr); }
  if(ses){ if(fabsf(last-plTargetMs)>.1f){last=plTargetMs;tgt(ses,(int64_t)(plTargetMs*.8e6f));} float ms=std::max(gStats.cpuMs>plTargetMs?gStats.gpuMs:gStats.cpuMs,gStats.gpuMs); if(ms>.1f)rep(ses,(int64_t)(ms*1e6f)); }
#endif
}
float mnFt[1200]; int mnFn=0;
static int fr=0;
void appFrame(float dt){ if(gState==GS_PLAY||gState==GS_SHOP){ mnFt[mnFn++]=dt; if(mnFn==1200){ std::sort(mnFt,mnFt+1200); float a=0,w=0; for(int i=0;i<1200;i++)a+=mnFt[i]; for(int i=1188;i<1200;i++)w+=mnFt[i]; if(!gShotMode)LOGI("1200 frames: avg %.1f fps, 1%% low %.1f fps, worst %.1f ms",1200/a,12/w,mnFt[1199]*1000); mnFn=0; } }
  dt=clampf(dt,.001f,.1f); {MnTm t(8);if(meBusy())gIn=Input{};else uiInput();} wdStep(dt); skyStep(); if((fr&31)==0)mnSeason(); if(gState==GS_PLAY||gState==GS_MENU||gState==GS_WORLD){fxStep(dt);meStep(dt);} if(gState==GS_WORLD){vehStep(std::min(dt,1/60.f));trStep(dt);} fr++;
  if(gState==GS_LOAD){ mnLoadT+=dt; if(mnNextArea>=0&&fr>2){ if(mnLoadT>.05f)mnDoLoad(); }
    if(mnNextArea<0){ int m=mnStream(true); static int m0=1; if(mnLoadT<.2f||m>m0)m0=std::max(1,m); gLoad=std::min(1.f-m/(float)m0,mnLoadMin>0?mnLoadT/mnLoadMin:1.f); if(m==0&&mnLoadT>=mnLoadMin){gState=GS_PLAY;gLoad=1;} } }
  else if(gState==GS_PLAY){ if(!mnFixedCam){ if((fr&3)==0||gIn.use)mnPrompts(); if(gIn.use){gIn.use=false;gameUse();} if(gState==GS_PLAY)mnSim(dt); } MnTm t(7); mnStream(gShotMode); }
  else if(gState==GS_SHOP){ shopStep(dt); }
  else { if(gState==GS_MENU){ mnMenuT+=dt; v2 c=geo(0,52.5186,13.3995); float a=.95f+sinf((float)mnMenuT*.05f)*.35f; v3 f=yawFwd(a); gCam.eye=v3{c.x,34,c.y}-f*60.f; gCam.at=v3{c.x,30,c.y}+f*60.f; gCam.fov=.95f; if(gMapId==0)vehStep(std::min(dt,1/60.f)); } mnStream(gShotMode); }
  if(gTrickT>0)gTrickT-=0; auStep(); funStep(); mnNear=gFun.fast&&!gShotMode?52:80; mnDrop=mnNear+60; { MnTm t(9); rdFrame(mnWorld,mnUi); } mnHint();
  if(++mnTn>=240){ if(!gShotMode)LOGI("ms tiles %.2f street %.2f veh %.2f player %.2f ui %.2f | vehStep %.2f plStep %.2f stream %.2f input %.2f | rdFrame %.2f | fps %.0f gpu %.1f rh %d draws %d tris %dk",mnT8[0]/mnTn,mnT8[1]/mnTn,mnT8[2]/mnTn,mnT8[3]/mnTn,mnT8[4]/mnTn,mnT8[5]/mnTn,mnT8[6]/mnTn,mnT8[7]/mnTn,mnT8[8]/mnTn,mnT8[9]/mnTn,gStats.fps,gStats.gpuMs,gStats.rh,gStats.draws,gStats.tris/1000); memset(mnT8,0,sizeof mnT8); mnTn=0; } }
struct MnShot{const char*n;int map;double la,lo;float h;double ta,to;float th;float fov;};
const MnShot mnShots[]={{"dom",0,52.51865,13.39965,9,52.5192,13.4013,27,1.1f},{"fischerinsel",0,52.5108,13.4095,38,52.5140,13.4040,12,1.0f},{"alex",0,52.52165,13.41475,7,52.5210,13.4110,38,1.15f},{"eberswalder",0,52.5403,13.41234,1.9f,52.5414,13.41205,8,1.05f},
  {"kotti",1,52.49925,13.41775,2.2f,52.49995,13.4179,10,1.05f},{"oranien",1,52.5003,13.4215,2.5f,52.5013,13.4185,5,1.0f},{"spaeti",1,52.5,13.42,2,52.5,13.42,2,1.0f},{"museum",0,52.5222,13.3935,60,52.5185,13.4000,0,1.0f},{"aerial",0,52.5150,13.4000,140,52.5215,13.4100,30,1.0f}};
bool appShot(const char*nm){ gState=GS_PLAY; { const char*w=getenv("W"); if(w){ int hh=12,mm=0,mo=9,da=15;char wn[24]="";sscanf(w,"%d:%d,%d-%d,%23s",&hh,&mm,&mo,&da,wn); const char*N[]={"live","clear","cloudy","overcast","drizzle","rain","storm","fog","snow"}; int k=WX_CLOUDY; for(int i=0;i<9;i++)if(!strcmp(wn,N[i]))k=i; wdSet(hh+mm/60.f,mo,da,k); } else wdSet(18.1f,9,15,WX_CLOUDY); for(int k=0;k<3000;k++)wdStep(.1f); for(int k=0;k<30;k++)skyStep(); }
  int area=0,want=-1; static MnShot cs; if(!strncmp(nm,"cam,",4)){ int m=0;double a=0,b=0,c=0,d=0;float h=2,th=4,fv=1.05f; sscanf(nm+4,"%d,%lf,%lf,%f,%lf,%lf,%f,%f",&m,&a,&b,&h,&c,&d,&th,&fv); mnFixedCam=true; mnNextArea=m?2:0; mnRide=false; mnDoLoad(); gState=GS_PLAY; v2 e=geo(m,a,b),t=geo(m,c,d); gCam={{e.x,h,e.y},{t.x,th,t.y},fv}; gPl.p={e.x,0,e.y}; for(int k=0;k<60000&&(mnStream(true)>0||mnPending>0);k++)usleep(1000); for(int k=0;k<240;k++){vehStep(1/60.f);trStep(1/60.f);fxStep(1/60.f);meStep(1/60.f);} return true; }
  for(int i=0;i<(int)(sizeof mnShots/sizeof*mnShots);i++)if(!strcmp(nm,mnShots[i].n)){want=i;area=mnShots[i].map?2:0;}
  mnFixedCam=want>=0; mnNextArea=area; mnRide=false; mnDoLoad(); gState=GS_PLAY;
  if(want>=0){auto&s=mnShots[want];v2 e=geo(s.map,s.la,s.lo),t=geo(s.map,s.ta,s.to);gCam={{e.x,s.h,e.y},{t.x,s.th,t.y},s.fov};
    if(!strcmp(nm,"oranien")||!strcmp(nm,"spaeti")){ float best=0;v2 a{},b{};for(auto&r:gMap.r)if(r.kind<=RD_STREET&&r.name>=0&&!strcmp(gMap.str+r.name,"Oranienstraße"))for(int k=0;k+1<r.n;k++){float L=len(r.p[k+1]-r.p[k]);if(L>best){best=L;a=r.p[k];b=r.p[k+1];}}
      if(best>0){e=a;t=b;} if(nm[0]=='s'){float bd=1e9;for(int q:mnSpaeti){v2 n=gMap.n[q].p;for(auto&r:gMap.r)if(r.kind<=RD_STREET&&r.name>=0&&!strcmp(gMap.str+r.name,"Oranienstraße"))for(int k=0;k<r.n;k++){float d=len(r.p[k]-n);if(d>8&&d<bd){bd=d;e=r.p[k];t=n;}}}} gCam={{e.x,2.f,e.y},{t.x,2.6f,t.y},1.05f}; }
    gPl.p={gCam.eye.x,0,gCam.eye.z};}
  for(int k=0;k<60000&&(mnStream(true)>0||mnPending>0);k++)usleep(1000);
  if(want>=0){for(int k=0;k<240;k++){vehStep(1/60.f);trStep(1/60.f);fxStep(1/60.f);meStep(1/60.f);}return true;}
  if(!strcmp(nm,"vehtest")){ v2 tr{},wa=geo(0,52.5190,13.4024),rd{gPl.p.x,gPl.p.z}; float bt=1e9,br=1e9; for(auto&r:gMap.r)for(int k=0;k+1<r.n;k++){v2 q=(r.p[k]+r.p[k+1])*.5f;float d=len(q-v2{gPl.p.x,gPl.p.z}),L=len(r.p[k+1]-r.p[k]);if(r.kind==RD_TRAM&&d<bt){bt=d;tr=q;}if(r.kind==RD_STREET&&L>40&&d<br){br=d;rd=q;}}
    for(int k=0;k<VK_COUNT;k++){ v2 q=k==VK_TRAM?tr:k==VK_BOAT?wa:rd; float yw=0; if(k<VK_TRAM){int want=k*3;for(auto&r:gMap.r){if(r.kind!=RD_STREET||r.bridge||r.tunnel)continue;for(int e=0;e+1<r.n;e++){v2 d=r.p[e+1]-r.p[e];if(len(d)>70&&want--==0){q=r.p[e]+d*.15f;yw=yawOf({d.x,0,d.y});}}}} int v=vehSpawn(k,{q.x,k==VK_BOAT?-2.5f:0.f,q.y},yw); if(v<0){LOGI("vehtest kind %d SPAWN FAILED",k);continue;} vehEnter(v);gPl.veh=v;gPl.mode=MD_VEHICLE; v3 a=vehPos(v); float mx=0; for(int i=0;i<180;i++){gIn=Input{};gIn.move={0,1};gIn.gas=1;mnSim(1/60.f);mx=std::max(mx,len(vehPos(v)-a));} char nmv[48];snprintf(nmv,48,"%s",vehName(v)); vehExit();gPl.mode=MD_FOOT;gPl.veh=-1; LOGI("vehtest %-12s moved %.1f m, left at y %.2f %s",nmv,mx,gPl.p.y,mx>2?"ok":"NOT MOVING"); } return true; }
  if(!strcmp(nm,"biketest")){ mnFixedCam=false; const double sp[6][3]={{0,52.5186,13.3995},{0,52.52155,13.41455},{1,52.49925,13.41775},{0,52.5406,13.41205},{0,52.51612,13.40058},{1,52.5010,13.4190}}; int ok=0,all=0; char seen[400]=""; for(auto&q:sp){ int m=(int)q[0]; if(gMapId!=m||mnTiles.empty()){mnNextArea=m?2:0;mnDoLoad();} gState=GS_PLAY; v2 c=geo(m,q[1],q[2]); int n=0,rode=0; for(int k=0;k<900;k++){ float a=k*2.39996f,R=sqrtf((float)k)*4.f; v3 p{c.x+cosf(a)*R,.12f,c.y+sinf(a)*R}; int kd; char nn[40]; int b=streetRideNear(p,2.6f,kd,nn,40); if(b<0)continue; n++; if(!strstr(seen,nn)&&strlen(seen)<340){strcat(seen,nn);strcat(seen,", ");} if(rode>=6)continue; gPl.p=p;gPl.mode=MD_FOOT;gPl.veh=-1; for(int i=0;i<3000&&(mnStream(true)>0||mnPending>0);i++)usleep(300); gPromptKind='b';mnPromptIdx=b; gameUse(); if(gPl.mode!=MD_VEHICLE)continue; v3 s0=vehPos(gPl.veh); float far=0; for(int i=0;i<240;i++){gIn=Input{};gIn.gas=1;gIn.move={i>120?.3f:0.f,1};mnSim(1/60.f);far=std::max(far,len(vehPos(gPl.veh)-s0));} gPromptKind='x';gameUse(); all++; if(far>5&&gPl.mode==MD_FOOT)ok++; rode++; } LOGI("biketest at %.4f,%.4f: %d bikes and scooters within 120 m, rode %d",q[1],q[2],n,rode); } LOGI("biketest rides ok %d of %d; types: %s",ok,all,seen); return true; }
  if(!strcmp(nm,"worldtest")){ int bad=0,n=0; float mxE=0,mnE=1e9; for(int mo=1;mo<=12;mo++)for(int h=0;h<24;h+=3)for(int w=1;w<WX_COUNT;w++){ wdSet(h+.2f,mo,15,w); for(int k=0;k<40;k++)wdStep(.1f); for(int k=0;k<8;k++)skyStep(); const World&g=gWorld; float v[]={g.hour,g.sunEl,g.night,g.cloud,g.rain,g.snow,g.fog,g.wet,g.snowCover,g.leaf,g.autumn,g.lamps,g.traffic,g.people,gSky.exposure,gSky.keyCol.x,gSky.amb[2].x,gSky.hazeDensity,gSky.keyDir.y}; bool b=false; for(float x:v)if(!(x>-1e4f&&x<1e5f))b=true; if(g.wet<0||g.wet>1.01f||g.night<0||g.night>1.01f||g.hour<0||g.hour>=24.001f)b=true; mxE=std::max(mxE,gSky.exposure);mnE=std::min(mnE,gSky.exposure); if(b&&bad++<5)LOGI("worldtest BAD month %d hour %d wx %d (hour %.1f night %.2f wet %.2f exp %.2f)",mo,h,w,g.hour,g.night,g.wet,gSky.exposure); n++; }
    LOGI("worldtest %d states, %d bad, exposure %.2f..%.2f",n,bad,mnE,mxE); wdSetLive(); for(int k=0;k<100;k++)wdStep(.1f); char t[128];wdText(t,128); LOGI("worldtest live: %s | sun %.1f deg, lamps %.1f, snow %.2f, people %.2f",t,gWorld.sunEl,gWorld.lamps,gWorld.snowCover,gWorld.people);
    char tn[48]; int rides=0; for(int m=0;m<2;m++){ mnFixedCam=false;mnNextArea=m?2:0;mnDoLoad();gState=GS_PLAY; for(auto&nd:gMap.n){ if(nd.kind!=ND_STATION)continue; gPl.p={nd.p.x,mapGround(nd.p.x,nd.p.y,1),nd.p.y};gPl.mode=MD_FOOT; int t=-1; for(int k=0;k<60*50&&t<0;k++){trStep(1/60.f);if(k%20==0)t=trNear(gPl.p,tn,48);} if(t>=0){ trEnter(t); v3 a=gPl.p; float far=0; for(int k=0;k<60*40;k++){trStep(1/60.f);far=std::max(far,len(gPl.p-a));} LOGI("worldtest train at %s: %s, rode %.0f m",nd.name>=0?gMap.str+nd.name:"?",tn,far); trExit(); if(far>20)rides++; if(rides>=(m+1)*2)break; } } } LOGI("worldtest rides %d",rides); return true; }
  if(!strcmp(nm,"selftest")){ mnFixedCam=false; int okd=0,ent=0; for(int m=0;m<2;m++){ mnNextArea=m?2:0;mnDoLoad();gState=GS_PLAY;okd=ent=0;
      for(int k=0;k<(int)mnSpaeti.size();k++){v3 d;float y;if(!citySpaetiDoor(mnSpaeti[k],d,y))continue;okd++;v3 q=d;mapPush(q,.3f,1.75f);float off=len(v2{q.x-d.x,q.z-d.z});gPl.p=q;gPl.mode=MD_FOOT;gPl.veh=-1;mnPrompts();bool e=gPromptKind=='s';if(e){gameUse();e=gState==GS_SHOP;gState=GS_PLAY;}if(e&&off<1.5f)ent++;else LOGI("selftest: spaeti %d pushed %.1f prompt '%s'",k,off,gPrompt);}
      LOGI("selftest map %d: spaetis %d doors %d enterable %d found %d",m,(int)mnSpaeti.size(),okd,ent,gSpaetiFound); }
    for(int m=0;m<2;m++){ const char*nmS=gMapId?"Kottbusser Tor":"Alexanderplatz"; int from=gMapId; bool got=false; for(auto&n:gMap.n)if(n.kind==ND_STATION&&n.name>=0&&strstr(gMap.str+n.name,nmS)){gPl.p={n.p.x+3,0,n.p.y+3};gPl.mode=MD_FOOT;gPl.veh=-1;mnPrompts();if(gPromptKind=='u'){got=true;break;}}
      if(got)gameUse(); for(int k=0;k<2000&&gState==GS_LOAD;k++){appFrame(1/30.f);usleep(2000);} LOGI("selftest U8: prompt %d, map %d -> %d, state %s",got,from,gMapId,gState==GS_PLAY?"play":"STUCK"); }
    return true; }
  if(!strncmp(nm,"shop",4)){ shopEnter(mnSpaeti.empty()?0:mnSpaeti[0]); gState=GS_SHOP; for(int k=0;k<90;k++){gIn=Input{};shopStep(1/60.f);} return true; }
  if(!strcmp(nm,"menu")){gState=GS_MENU;return true;}
  if(!strcmp(nm,"car")){ int v=vehSpawn(VK_TRABANT,gPl.p+yawFwd(gPl.yaw)*2.f,gPl.yaw); if(v>=0){vehEnter(v);gPl.veh=v;gPl.mode=MD_VEHICLE;} }
  for(int k=0;k<240;k++){ gIn=Input{}; gIn.move={0,k<200?1.f:.4f};gIn.gas=1; if(!strcmp(nm,"skate")&&k>215){gIn.act=k<228;gIn.actDown=k==216;gIn.actUp=k==228;} mnSim(1/60.f); }
  for(int k=0;k<60000&&(mnStream(true)>0||mnPending>0);k++)usleep(1000); return true; }
