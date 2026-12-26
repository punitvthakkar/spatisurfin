// Ducks and swans on every river, canal and lake. The map is divided into squares; each square of quiet water always holds the same family, which exists
// only while the player is near. They wander, dabble, sleep at night, come begging when somebody stands at the bank and scatter when somebody rushes by.
const float wbY=-2.5f,wbCell=44; const int WB_MAX=9;
#if defined(__ANDROID__)||defined(__EMSCRIPTEN__)
const float wbFar=85; const int WB_GROUPS=9;
#else
const float wbFar=135; const int WB_GROUPS=20;
#endif
enum WbKind:uint8_t{ WB_DRAKE,WB_HEN,WB_DUCKLING,WB_SWAN,WB_CYGNET };
struct WbBird{ v3 p; float yaw,sp,tip,wait,ph,ring; uint8_t kind; bool down,sleepy; };
struct WbGroup{ int cx,cy,n; v2 home,goal; float t; bool swan,chain,tame; WbBird b[WB_MAX]; };
static WbGroup wbG[WB_GROUPS]; static int wbN=0; static float wbScan=0; static Rng wbR{4711}; const int WB_MESH=11; static GpuMesh wbM[WB_MESH]={}; // drake, hen, both asleep, swan, six necks
void wbInit(){ wbN=0; wbScan=0; }

static bool wbOpen(v2 p,float r){ if(!mapWater(p.x,p.y))return false; for(int i=0;i<8;i++)if(!mapWater(p.x+cosf(i*PI/4)*r,p.y+sinf(i*PI/4)*r))return false; return true; }
static float wbShore(v2 p){ for(float r=2;r<18;r+=2)for(int i=0;i<8;i++)if(!mapWater(p.x+cosf(i*PI/4)*r,p.y+sinf(i*PI/4)*r))return r; return 18; }
// A basin or a swimming pool is small or has only a few straight sides; rivers, canals and lakes do not.
static bool wbNatural(v2 p){ for(const Area&a:gMap.a){ if(a.kind!=AR_WATER||!mpIn(a.p,a.n,p.x,p.y))continue; float A=0; for(int k=0;k<a.n;k++){const v2 e=a.p[k],f=a.p[(k+1)%a.n];A+=e.x*f.y-f.x*e.y;} A=fabsf(A)*.5f; return A>700&&(a.n>7||A>4000); } return false; }
static bool wbPlan(int cx,int cy,WbGroup&g){ const uint32_t h=hash2(cx*131+gMapId*7919,cy*17+3); Rng r{h}; r.f(); const v2 lo{gMap.lo.x+cx*wbCell,gMap.lo.y+cy*wbCell}; v2 at{0,0}; bool ok=false; for(int i=0;i<7&&!ok;i++){ at=lo+v2{r.f(),r.f()}*wbCell; ok=wbOpen(at,2.f)&&wbShore(at)<15; } if(!ok||!wbNatural(at))return false;
  const int mo=gWorld.month; const int u=r.i(100),swans=gMapId==MAP_KREUZBERG?40:gMapId==MAP_TIERGARTEN?26:20; g=WbGroup{}; g.cx=cx;g.cy=cy;g.home=g.goal=at; g.swan=u<swans; if(!g.swan&&u>=swans+52)return false; g.tame=(h>>9)%4!=0; g.t=r.r(0,6);
  if(g.swan){ g.chain=mo>=6&&mo<=10&&(h>>12)%3; g.n=g.chain?2+2+r.i(4):gMapId==MAP_KREUZBERG?2+r.i(4):2; } else { g.chain=mo>=4&&mo<=7&&(h>>12)%5<2; g.n=g.chain?1+4+r.i(4):2+r.i(5); } g.n=std::min(g.n,WB_MAX);
  for(int i=0;i<g.n;i++){ WbBird&b=g.b[i]; b=WbBird{}; b.kind=g.swan?(g.chain&&i>1?WB_CYGNET:WB_SWAN):g.chain?(i?WB_DUCKLING:WB_HEN):(i%5==1||i%5==3?WB_HEN:WB_DRAKE); v2 q=at; for(int k=0;k<6;k++){ const float a=r.f()*6.28f,d=r.r(.4f,g.swan?3.f:2.f); const v2 z=at+v2{cosf(a),sinf(a)}*d; if(mapWater(z.x,z.y)){q=z;break;} } b.p={q.x,wbY,q.y}; b.yaw=r.f()*6.28f; b.ph=r.f()*6.28f; b.wait=r.r(1,14); b.sleepy=r.f()<.75f; } return true; }

void wbStep(float dt){ if(dt<=0)return; const v2 me{gPl.p.x,gPl.p.z}; wbScan-=dt; if(wbScan<=0){ wbScan=.5f; for(int i=0;i<wbN;i++)if(len(wbG[i].home-me)>wbFar+25)wbG[i--]=wbG[--wbN];
    const int R=(int)(wbFar/wbCell)+1,x0=(int)floorf((me.x-gMap.lo.x)/wbCell),y0=(int)floorf((me.y-gMap.lo.y)/wbCell); for(int q=0;q<=R;q++)for(int y=y0-q;y<=y0+q;y++)for(int x=x0-q;x<=x0+q;x++){ if((abs(x-x0)<q&&abs(y-y0)<q)||wbN>=WB_GROUPS)continue; bool have=false; for(int i=0;i<wbN;i++)have|=wbG[i].cx==x&&wbG[i].cy==y; if(have)continue; WbGroup g; if(wbPlan(x,y,g)&&len(g.home-me)<wbFar)wbG[wbN++]=g; } }
  const bool night=gWorld.night>.72f; const float mine=fabsf(gPl.speed);
  for(int k=0;k<wbN;k++){ WbGroup&g=wbG[k]; WbBird&L=g.b[0]; const v2 lp{L.p.x,L.p.z}; const float dm=len(lp-me); const bool flee=dm<7&&mine>4.5f,beg=!flee&&g.tame&&!night&&dm<19&&mine<1.8f; g.t-=dt;
    if(flee){ const v2 d=norm(lp-me); for(float r:{13.f,9.f,6.f,3.f}){ const v2 q=lp+d*r; if(wbOpen(q,1)){g.goal=q;break;} } g.t=2.5f; }
    else if(beg){ if(g.t<=0){ g.t=1.2f; const v2 d=norm(lp-me); for(float r=.6f;r<12;r+=.5f){ const v2 q=me+d*(r+1.3f); if(wbOpen(q,.8f)){g.goal=q;break;} } } }
    else if(g.t<=0){ g.t=wbR.r(6,17); for(int i=0;i<8;i++){ const float a=wbR.f()*6.28f; const v2 q=g.home+v2{cosf(a),sinf(a)}*wbR.r(2,13); if(wbOpen(q,1.3f)&&wbOpen(lerp(lp,q,.5f),1)&&wbShore(q)<16){g.goal=q;break;} } }
    for(int i=0;i<g.n;i++){ WbBird&b=g.b[i]; const bool small=b.kind==WB_DUCKLING||b.kind==WB_CYGNET,sleep=night&&b.sleepy&&!flee; v2 p{b.p.x,b.p.z},to; float gap=0; b.ph+=dt;
      if(!i)to=g.goal; else if(g.chain){ const WbBird&f=g.b[i-1]; gap=g.swan?(i==1?1.5f:.8f):.34f; to={f.p.x,f.p.z}; } else { const float a=i*2.4f+g.cx,r=(g.swan?1.5f:.75f)*sqrtf((float)i)*(beg?.8f:1.7f)+.35f*sinf(b.ph*.21f+i); to=g.goal+v2{cosf(a),sinf(a)}*r; }
      b.wait-=dt; if(b.down){ if(b.wait<=0||flee){b.down=false;b.wait=wbR.r(beg?14.f:5.f,24);} } else if(b.wait<=0&&!sleep&&!flee&&!small){ b.down=true;b.wait=g.swan?wbR.r(3,6):wbR.r(1.6f,3.4f); int busy=0; for(int j=0;j<g.n;j++)busy+=g.b[j].down; if(busy*3>g.n+2){b.down=false;b.wait=wbR.r(2,6);} if(dm<16)auPlayAt(SN_SPLASH,b.p,.05f); }
      const v2 d=to-p; const float D=std::max(0.f,len(d)-gap),top=flee?2.7f:beg?1.05f:g.chain&&i?.95f:g.swan?.5f:.42f,want=sleep||b.down?0.f:std::min(top,D*.7f); b.sp+=(want-b.sp)*std::min(1.f,dt*(flee?4.f:1.6f)); b.tip+=((b.down?1.f:sleep?-1.f:0.f)-b.tip)*std::min(1.f,dt*3);
      if(D>.12f&&!sleep){ const float w=wrapPi(yawOf({d.x,0,d.y})-b.yaw),m=dt*(flee?5.f:small?3.f:1.5f); b.yaw=wrapPi(b.yaw+clampf(w,-m,m)); } else if(beg&&!sleep){ const float w=wrapPi(yawOf({me.x-p.x,0,me.y-p.y})-b.yaw); b.yaw=wrapPi(b.yaw+clampf(w,-dt,dt)); }
      const v3 f=yawFwd(b.yaw); v2 q=p+v2{f.x,f.z}*(b.sp*dt); for(int j=0;j<g.n;j++)if(j!=i){ const v2 e=q-v2{g.b[j].p.x,g.b[j].p.z}; const float l=len(e),r=g.swan?(small||g.b[j].kind==WB_CYGNET?.6f:1.2f):small?.2f:.36f; if(l<r&&l>1e-4f)q=q+e*((r-l)*std::min(1.f,dt*2.5f)/l); }
      const float nose=g.swan?.62f:.3f; if(mapWater(q.x,q.y)&&mapWater(q.x+f.x*nose,q.y+f.z*nose))b.p={q.x,wbY,q.y}; else { b.sp=0; const v2 h=g.home-p; const float w=wrapPi(yawOf({h.x,0,h.y})-b.yaw); b.yaw=wrapPi(b.yaw+clampf(w,-2.2f*dt,2.2f*dt)); if(!i)g.t=std::min(g.t,.3f); }
      if(b.sp>.12f&&(b.ring-=dt*b.sp)<0&&len(b.p-gCam.eye)<34){ b.ring=small?1.4f:.55f; plRing({b.p.x,-2.46f,b.p.z},g.swan&&!small?.75f:.4f); if(flee)fxEmit(FX_SPLASH,b.p,{0,.8f,0},.2f); } } } }

// a smooth body through a few points (x, y, z, radius); the bird looks towards -z
#if defined(__ANDROID__)||defined(__EMSCRIPTEN__)
const int wbSub=2,wbSeg=8;
#else
const int wbSub=4,wbSeg=14;
#endif
static void wbLimb(Mesh&m,std::initializer_list<v4> pts,uint32_t c,uint8_t mat=M_CLOTH,int seg=wbSeg){ const v4*q=pts.begin(); const int n=(int)pts.size(); v3 P[48]; float R[48]; int k=0; auto at=[&](int i){return q[i<0?0:i>=n?n-1:i];}; auto cr=[](float a,float b,float c,float d,float t){return .5f*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t*t*t);};
  for(int i=0;i+1<n;i++)for(int e=0;e<wbSub+(i+2==n);e++){ const float t=(float)e/wbSub; const v4 a=at(i-1),b=at(i),d=at(i+1),f=at(i+2); P[k]=v3{cr(a.x,b.x,d.x,f.x,t),cr(a.y,b.y,d.y,f.y,t),cr(a.z,b.z,d.z,f.z,t)}*8.f; R[k++]=std::max(.002f,cr(a.w,b.w,d.w,f.w,t))*8; } inLimb(m,P,R,k,seg,mat,c); }
// The neck in steps from awake (0) to asleep (1): asleep it curls over the back, the head lies on the wings and the bill is tucked into the feathers.
const int wbNeck=6;
static void wbSwan(Mesh&m,bool neck,float t=0){ m.org={0,0,0}; const uint32_t w=rgb(238,236,229),k=rgb(24,22,22); auto L=[&](v4 a,v4 b){ const float arch=.10f*sinf(PI*t); return v4{lerp(a.x,b.x,t),lerp(a.y,b.y,t)+(b.z>.02f?arch:0),lerp(a.z,b.z,t),lerp(a.w,b.w,t)}; };
  if(neck){ wbLimb(m,{L({0,-.06f,.06f,.120f},{0,-.06f,.06f,.120f}),L({0,.05f,-.05f,.086f},{0,.05f,-.045f,.088f}),L({0,.18f,-.13f,.060f},{0,.155f,-.095f,.064f}),L({0,.33f,-.15f,.048f},{0,.245f,-.060f,.052f}),L({0,.47f,-.11f,.044f},{.015f,.275f,.045f,.047f}),L({0,.59f,-.075f,.044f},{.035f,.250f,.150f,.046f}),L({0,.665f,-.105f,.050f},{.060f,.215f,.245f,.050f}),L({0,.672f,-.17f,.049f},{.075f,.200f,.315f,.049f}),L({0,.645f,-.225f,.034f},{.085f,.180f,.375f,.034f}),L({0,.632f,-.245f,.010f},{.090f,.165f,.400f,.010f})},w);
    wbLimb(m,{L({0,.645f,-.215f,.022f},{.083f,.182f,.362f,.022f}),L({0,.628f,-.265f,.022f},{.095f,.160f,.405f,.022f}),L({0,.606f,-.325f,.019f},{.108f,.135f,.455f,.019f}),L({0,.594f,-.358f,.005f},{.115f,.120f,.485f,.005f})},rgb(226,98,32),M_CLOTH,8);
    wbLimb(m,{L({0,.668f,-.215f,.014f},{.082f,.212f,.355f,.014f}),L({0,.674f,-.240f,.018f},{.088f,.205f,.378f,.018f}),L({0,.655f,-.262f,.008f},{.094f,.180f,.395f,.008f})},k,M_CLOTH,7);
    for(int e=-1;e<=1;e+=2){ const float x=(float)e; wbLimb(m,{L({.030f*x,.655f,-.185f,.006f},{.083f-.030f*x,.190f,.335f,.006f}),L({.031f*x,.648f,-.215f,.010f},{.086f-.031f*x,.183f,.362f,.010f}),L({.020f*x,.640f,-.240f,.004f},{.090f-.020f*x,.175f,.385f,.004f})},k,M_CLOTH,6); const v4 y=L({.043f*x,.668f,-.178f,0},{.078f-.043f*x,.203f,.325f,0}); m.cyl(v3{y.x,y.y,y.z}*8.f,.062f,.062f,.07f,6,M_RUBBER,rgb(16,14,14)); } return; }
  wbLimb(m,{{0,.13f,-.43f,.012f},{0,.12f,-.37f,.095f},{0,.09f,-.24f,.172f},{0,.075f,-.04f,.205f},{0,.095f,.17f,.182f},{0,.15f,.35f,.112f},{0,.205f,.47f,.050f},{0,.235f,.55f,.006f}},w);
  for(int e=-1;e<=1;e+=2){ const float x=(float)e; wbLimb(m,{{.085f*x,.13f,-.29f,.010f},{.130f*x,.165f,-.19f,.072f},{.150f*x,.195f,-.01f,.096f},{.125f*x,.225f,.17f,.086f},{.075f*x,.250f,.34f,.050f},{.028f*x,.262f,.49f,.006f}},shade(w,.97f)); for(int k=0;k<4;k++){ const float a=.17f-.028f*k,y=.215f+.022f*k,z=.08f+.045f*k; wbLimb(m,{{(a+.045f)*x,y-.02f,z-.12f,.006f},{(a+.030f)*x,y,z,.034f},{(a-.010f)*x,y+.020f,z+.14f,.030f},{(a-.055f)*x,y+.032f,z+.27f,.004f}},shade(w,k&1?.985f:.945f),M_CLOTH,8); } } }
static void wbDuck(Mesh&m,bool drake,bool asleep){ m.org={0,0,0}; auto H=[&](v4 a){return asleep?v4{-a.x,a.y-.028f,-.298f-a.z,a.w}:a;}; const uint32_t body=drake?rgb(146,143,138):rgb(134,101,69),wing=drake?rgb(108,99,90):rgb(98,72,49),head=drake?rgb(16,82,52):rgb(140,110,78),dark=rgb(26,25,28);
  wbLimb(m,{{0,.112f,.235f,.010f},{0,.092f,.185f,.050f},{0,.066f,.08f,.090f},{0,.060f,-.03f,.099f},{0,.070f,-.12f,.083f},{0,.086f,-.170f,.046f},{0,.092f,-.192f,.008f}},body);
  wbLimb(m,{{0,.060f,-.045f,.050f},{0,.061f,-.066f,.101f},{0,.070f,-.122f,.0865f},{0,.086f,-.171f,.0495f},{0,.093f,-.196f,.008f}},drake?rgb(88,48,34):rgb(150,116,82));
  if(drake){ wbLimb(m,{{0,.080f,.105f,.045f},{0,.082f,.128f,.0800f},{0,.096f,.178f,.0540f},{0,.110f,.215f,.018f}},dark); wbLimb(m,{{0,.128f,.185f,.012f},{0,.150f,.212f,.013f},{0,.166f,.196f,.009f},{0,.160f,.178f,.003f}},dark,M_CLOTH,7); } wbLimb(m,{{0,.104f,.18f,.034f},{0,.116f,.235f,.022f},{0,.122f,.280f,.004f}},drake?rgb(226,224,216):rgb(176,146,110),M_CLOTH,8);
  wbLimb(m,{H({0,.080f,-.145f,.044f}),H({0,.130f,-.176f,.033f}),H({0,.172f,-.186f,.034f}),H({0,.204f,-.194f,.043f}),H({0,.218f,-.216f,.035f}),H({0,.214f,-.240f,.012f})},head); if(drake)wbLimb(m,{H({0,.106f,-.162f,.030f}),H({0,.115f,-.167f,.0375f}),H({0,.124f,-.172f,.030f})},rgb(236,234,226)); else for(int e=-1;e<=1;e+=2)wbLimb(m,{H({.024f*e,.214f,-.232f,.003f}),H({.0375f*e,.213f,-.202f,.0050f}),H({.034f*e,.206f,-.168f,.003f})},rgb(84,60,42),M_CLOTH,6);
  wbLimb(m,{H({0,.207f,-.232f,.018f}),H({0,.199f,-.260f,.0165f}),H({0,.196f,-.284f,.0150f}),H({0,.196f,-.299f,.004f})},drake?rgb(214,178,46):rgb(204,122,48),M_CLOTH,8);
  for(int e=-1;e<=1;e+=2){ const float x=(float)e; wbLimb(m,{{.050f*x,.092f,-.105f,.008f},{.068f*x,.098f,-.055f,.036f},{.070f*x,.106f,.035f,.041f},{.050f*x,.116f,.125f,.028f},{.022f*x,.124f,.205f,.005f}},wing); for(int k=0;k<3;k++)wbLimb(m,{{(.104f-.018f*k)*x,.098f+.016f*k,-.03f+.02f*k,.003f},{(.100f-.020f*k)*x,.107f+.014f*k,.03f+.025f*k,.014f},{(.070f-.018f*k)*x,.120f+.010f*k,.12f+.025f*k,.003f}},shade(wing,1.12f+.13f*k),M_CLOTH,6);
    wbLimb(m,{{.099f*x,.092f,.040f,.003f},{.096f*x,.095f,.072f,.0130f},{.076f*x,.102f,.106f,.003f}},rgb(40,62,156),M_CLOTH,7); wbLimb(m,{H({.034f*x,.216f,-.209f,.004f}),H({.0385f*x,.216f,-.209f,.0082f}),H({.0425f*x,.216f,-.209f,.003f})},rgb(14,12,12),M_RUBBER,7); } }

void wbDraw(){ if(gPass!=PS_MAIN||!wbN)return; if(!wbM[0])for(int i=0;i<WB_MESH;i++){ Mesh m; if(i<4)wbDuck(m,!(i&1),i>1); else wbSwan(m,i>4,i>4?(i-5)/(wbNeck-1.f):0); wbM[i]=rdUpload(m); }
  static m4 M[WB_MESH][WB_GROUPS*WB_MAX]; static uint32_t C[WB_MESH][WB_GROUPS*WB_MAX]; int n[WB_MESH]={}; auto put=[&](int k,const m4&t,uint32_t c){ M[k][n[k]]=t; C[k][n[k]++]=c; };
  for(int k=0;k<wbN;k++){ const WbGroup&g=wbG[k]; if(len(v2{g.b[0].p.x-gCam.eye.x,g.b[0].p.z-gCam.eye.z})>wbFar||!rdVisible(g.b[0].p,9))continue; for(int i=0;i<g.n;i++){ const WbBird&b=g.b[i]; const bool big=b.kind>=WB_SWAN; const float down=std::max(0.f,b.tip),tuck=std::max(0.f,-b.tip),z=(b.kind==WB_CYGNET?.55f:b.kind==WB_DUCKLING?.42f:big?1.05f:1.12f)/8.f,bob=.010f*sinf(b.ph*2.1f)+.004f*sinf(b.ph*5.3f*std::max(.3f,b.sp));
      const float pitch=big?-.10f*down+.02f*sinf(b.ph*1.3f):-1.32f*down+.10f*down*sinf(b.ph*9)+.03f*sinf(b.ph*2.7f); const m4 t=trs(b.p+v3{0,bob-(big?.0f:.045f*down),0},b.yaw,pitch,.035f*sinf(b.ph*1.7f),v3{z,z,z}); const uint32_t c=b.kind==WB_CYGNET?rgb(142,132,122):b.kind==WB_DUCKLING?rgb(255,226,150):0xffffffff;
      if(!big){ put((b.kind==WB_DRAKE?0:1)+(tuck>.5f?2:0),t,c); continue; } put(4,t,c); put(5+(int)lrintf(tuck*(wbNeck-1)),t*translate({0,.17f*8,-.30f*8})*rotX(-1.52f*down+(1-tuck)*(.05f*sinf(b.ph*.9f)-.10f*std::min(1.f,b.sp))),c); } }
  for(int k=0;k<WB_MESH;k++)if(n[k])rdInst(wbM[k],M[k],C[k],n[k]); }
