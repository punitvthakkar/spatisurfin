int gW=2316,gH=1080; float gDp=2.8f,gInsetL=0,gInsetR=0,gTime=0; Touch gTouch[10]; bool gBackPressed=false,gShotMode=false;
double plNow(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
unsigned rdTarget=0; float plTargetMs=8.33f;
void plQuit();
static std::string plDir;
static bool plReadFd(const std::string&p,std::vector<uint8_t>&o){ FILE*f=fopen(p.c_str(),"rb");if(!f)return false;fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);o.resize(n>0?n:0);bool ok=n>=0&&fread(o.data(),1,o.size(),f)==o.size();fclose(f);return ok; }
bool plSave(const char*name,const void*d,size_t n){ std::string p=plDir+"/"+name,t=p+".tmp"; FILE*f=fopen(t.c_str(),"wb");if(!f)return false;bool ok=fwrite(d,1,n,f)==n;ok=fclose(f)==0&&ok;ok=ok&&rename(t.c_str(),p.c_str())==0;
#ifdef __EMSCRIPTEN__
  EM_ASM({FS.syncfs(false,function(){})});
#endif
  return ok; }
bool plLoad(const char*name,std::vector<uint8_t>&o){ return plReadFd(plDir+"/"+name,o); }
static void plStats(double t0,float dt){ gStats.cpuMs=lerp(gStats.cpuMs,(float)((plNow()-t0)*1000),.1f); if(dt>0)gStats.fps=lerp(gStats.fps,1/dt,.05f); }
#ifdef __ANDROID__
struct PlEv{int type,id;float x,y;double t;};
static ANativeActivity*plAct; static std::mutex plMx; static std::condition_variable plCv; static ANativeWindow*plWin,*plWinCur; static bool plRun,plEnd; static std::vector<PlEv> plEvs; static std::thread plTh; static AInputQueue*plQ;
void plQuit(){ ANativeActivity_finish(plAct); }
bool plAsset(const char*name,std::vector<uint8_t>&o){ AAsset*a=AAssetManager_open(plAct->assetManager,name,AASSET_MODE_STREAMING);if(!a)return false;o.resize((size_t)AAsset_getLength64(a));size_t k=0;while(k<o.size()){int r=AAsset_read(a,o.data()+k,o.size()-k);if(r<=0)break;k+=r;}AAsset_close(a);return k==o.size(); }
static void plTouches(){
  for(auto&t:gTouch){ if(t.ended)t=Touch{-1}; t.began=false; }
  static std::vector<PlEv> ev; ev.clear(); {std::lock_guard<std::mutex> l(plMx);ev.swap(plEvs);}
  gBackPressed=false;
  for(auto&e:ev){ if(e.type==4){gBackPressed=true;continue;}
    if(e.type==0){ for(auto&t:gTouch)if(!t.down&&!t.ended){t=Touch{e.id,e.x,e.y,e.x,e.y,e.t,true,true,false};break;} continue; }
    for(auto&t:gTouch)if(t.down&&(e.type==3||t.id==e.id)){ if(e.type!=3){t.x=e.x;t.y=e.y;} if(e.type>=2){t.down=false;t.ended=true;} } } }
static int plInput(int,int,void*){ AInputEvent*e; while(plQ&&AInputQueue_getEvent(plQ,&e)>=0){ if(AInputQueue_preDispatchEvent(plQ,e))continue; int used=0;
    if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY){ if(AKeyEvent_getKeyCode(e)==AKEYCODE_BACK){used=1;if(AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_UP){std::lock_guard<std::mutex> l(plMx);plEvs.push_back({4,0,0,0,0});}} }
    else if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_MOTION){ used=1; int a=AMotionEvent_getAction(e),k=(a>>8)&255;a&=255; double t=plNow(); std::lock_guard<std::mutex> l(plMx);
      auto P=[&](int ty,int i){plEvs.push_back({ty,AMotionEvent_getPointerId(e,i),AMotionEvent_getX(e,i),AMotionEvent_getY(e,i),t});};
      if(a==AMOTION_EVENT_ACTION_DOWN||a==AMOTION_EVENT_ACTION_POINTER_DOWN)P(0,k); else if(a==AMOTION_EVENT_ACTION_UP||a==AMOTION_EVENT_ACTION_POINTER_UP)P(2,k);
      else if(a==AMOTION_EVENT_ACTION_CANCEL)P(3,0); else if(a==AMOTION_EVENT_ACTION_MOVE&&plEvs.size()<4000)for(int i=0;i<(int)AMotionEvent_getPointerCount(e);i++)P(1,i); }
    AInputQueue_finishEvent(plQ,e,used); } return 1; }
static void plImmersive(){ JNIEnv*E=plAct->env; jobject A=plAct->clazz; auto M=[&](jobject o,const char*n,const char*s){jclass c=E->GetObjectClass(o);jmethodID m=E->GetMethodID(c,n,s);if(E->ExceptionCheck()){E->ExceptionClear();m=nullptr;}E->DeleteLocalRef(c);return m;};
  E->PushLocalFrame(24); jmethodID m=M(A,"getWindow","()Landroid/view/Window;"); jobject w=m?E->CallObjectMethod(A,m):nullptr;
  if(w){ if((m=M(w,"getAttributes","()Landroid/view/WindowManager$LayoutParams;"))){ jobject p=E->CallObjectMethod(w,m); if(p){jfieldID f=E->GetFieldID(E->GetObjectClass(p),"layoutInDisplayCutoutMode","I");if(E->ExceptionCheck())E->ExceptionClear();else{E->SetIntField(p,f,3);if((m=M(w,"setAttributes","(Landroid/view/WindowManager$LayoutParams;)V")))E->CallVoidMethod(w,m,p);}} }
    m=M(w,"getDecorView","()Landroid/view/View;"); jobject d=m?E->CallObjectMethod(w,m):nullptr;
    if(d){ if((m=M(d,"setSystemUiVisibility","(I)V")))E->CallVoidMethod(d,m,5894);
      if((m=M(d,"getRootWindowInsets","()Landroid/view/WindowInsets;"))){ jobject in=E->CallObjectMethod(d,m); if(in&&(m=M(in,"getDisplayCutout","()Landroid/view/DisplayCutout;"))){ jobject c=E->CallObjectMethod(in,m); if(c){ jmethodID l=M(c,"getSafeInsetLeft","()I"),r=M(c,"getSafeInsetRight","()I"); if(l&&r){gInsetL=(float)E->CallIntMethod(c,l);gInsetR=(float)E->CallIntMethod(c,r);} } } } } }
  if(E->ExceptionCheck())E->ExceptionClear(); E->PopLocalFrame(nullptr); }
static bool plHdrOk=false;
static void plAskHdr(ANativeActivity*a){ JNIEnv*E=a->env; if(E->PushLocalFrame(16))return; auto call=[&](jobject o,const char*n,const char*sg)->jobject{ if(!o)return nullptr; jmethodID m=E->GetMethodID(E->GetObjectClass(o),n,sg); if(!m||E->ExceptionCheck()){E->ExceptionClear();return nullptr;} return E->CallObjectMethod(o,m); }; jobject d=call(call(a->clazz,"getWindowManager","()Landroid/view/WindowManager;"),"getDefaultDisplay","()Landroid/view/Display;"); if(d){ jmethodID m=E->GetMethodID(E->GetObjectClass(d),"isHdr","()Z"); if(m)plHdrOk=E->CallBooleanMethod(d,m); } if(E->ExceptionCheck())E->ExceptionClear(); E->PopLocalFrame(nullptr); }
static void plMain(){
  EGLDisplay D=eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(D,nullptr,nullptr); EGLConfig cf=nullptr; EGLint n=0;
  const EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,0,EGL_SAMPLES,0,EGL_NONE};
  if(plHdrOk){ const char*x=eglQueryString(D,EGL_EXTENSIONS); const EGLint hb[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,10,EGL_GREEN_SIZE,10,EGL_BLUE_SIZE,10,EGL_ALPHA_SIZE,2,EGL_DEPTH_SIZE,0,EGL_SAMPLES,0,EGL_NONE}; EGLConfig cs[32]; EGLint k=0; if(x&&strstr(x,"EGL_EXT_gl_colorspace_bt2020_pq")&&eglChooseConfig(D,hb,cs,32,&k))for(int i=0;i<k&&!gHdr;i++){ EGLint b=0,a=0;eglGetConfigAttrib(D,cs[i],EGL_RED_SIZE,&b);eglGetConfigAttrib(D,cs[i],EGL_ALPHA_SIZE,&a); if(b==10&&a==2){cf=cs[i];n=1;gHdr=1;} } }
  if(!gHdr)eglChooseConfig(D,ca,&cf,1,&n); LOGI("screen output: %s",gHdr?"HDR10, 10 bit":"8 bit"); EGLContext C=EGL_NO_CONTEXT; for(int minor=2;minor>=0&&C==EGL_NO_CONTEXT;minor--){ const EGLint xa[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,minor,EGL_NONE}; C=eglCreateContext(D,cf,EGL_NO_CONTEXT,xa); }
  if(!n||C==EGL_NO_CONTEXT){LOGI("no ES 3 context");return;}
  EGLSurface S=EGL_NO_SURFACE; bool inited=false,active=false; double last=0,next=0,moved=0; int hz=0;
  while(1){ ANativeWindow*w; bool run,end; { std::unique_lock<std::mutex> l(plMx); plCv.wait(l,[&]{return plEnd||plWin!=plWinCur||plRun!=active||(plRun&&plWinCur);}); w=plWin;run=plRun;end=plEnd; }
    if((end||!run)&&active){active=false;if(inited)appPause();}
    if(end||w!=plWinCur){ if(S!=EGL_NO_SURFACE){eglMakeCurrent(D,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroySurface(D,S);S=EGL_NO_SURFACE;}
      if(!end&&w){ ANativeWindow_setBuffersGeometry(w,0,0,gHdr?AHARDWAREBUFFER_FORMAT_R10G10B10A2_UNORM:AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM); const EGLint pq[]={0x309D,0x3340,EGL_NONE}; S=eglCreateWindowSurface(D,cf,w,gHdr?pq:nullptr); if(gHdr&&S!=EGL_NO_SURFACE){eglSurfaceAttrib(D,S,0x3360,812*50000);eglSurfaceAttrib(D,S,0x3361,203*50000);} if(S==EGL_NO_SURFACE||!eglMakeCurrent(D,S,S,C))LOGI("surface failed %x",eglGetError()); eglSwapInterval(D,1); hz=0; }
      {std::lock_guard<std::mutex> l(plMx);plWinCur=end?nullptr:w;} plCv.notify_all(); }
    if(end)break;
    if(run&&!active){active=true;last=0;if(inited)appResume();}
    if(!active||S==EGL_NO_SURFACE)continue;
    EGLint W=0,H=0; eglQuerySurface(D,S,EGL_WIDTH,&W);eglQuerySurface(D,S,EGL_HEIGHT,&H); if(W>0&&H>0){gW=W;gH=H;}
    if(!inited){ if(!rdInit())LOGI("rdInit failed"); appInit(); inited=true; }
    double t=plNow(); plTouches(); bool touch=false; for(auto&q:gTouch)touch|=q.down||q.ended; if(touch||fabsf(gPl.speed)>.15f||gTour||gState==GS_LOAD||moved==0)moved=t;
    const int want=gGfxMode==2?60:120;
    if(want!=hz){hz=want;ANativeWindow_setFrameRate(plWin==w?w:plWinCur,(float)hz,ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT);next=0;} plTargetMs=1000.f/hz;
    if(hz<120){ if(next>t&&next-t<.05){usleep((useconds_t)((next-t)*1e6));t=plNow();} next=std::max(next+1.0/hz,t+.5/hz); }
    float dt=last?(float)(t-last):1/120.f; last=t; float cd=clampf(dt,.001f,.05f); gTime+=cd;
    appFrame(cd); plStats(t,dt); gBackPressed=false;
    if(!eglSwapBuffers(D,S)){ EGLint e=eglGetError(); if(e==EGL_CONTEXT_LOST){LOGI("context lost");_exit(0);} } }
  eglDestroyContext(D,C); eglTerminate(D); }
static int plHp[2]={-1,-1};
static int plHapticCb(int fd,int,void*){ uint8_t b[16]; int n=(int)read(fd,b,16); if(n<=0||!plAct)return 1; JNIEnv*E=plAct->env; static jobject view=nullptr; static jobject owner=nullptr; static jmethodID pf=nullptr;
  if(owner!=plAct->clazz){ owner=plAct->clazz; if(view){E->DeleteGlobalRef(view);view=nullptr;} jclass ac=E->GetObjectClass(plAct->clazz); jmethodID gw=E->GetMethodID(ac,"getWindow","()Landroid/view/Window;"); jobject w=gw?E->CallObjectMethod(plAct->clazz,gw):nullptr; if(w){ jclass wc=E->GetObjectClass(w); jmethodID gd=E->GetMethodID(wc,"getDecorView","()Landroid/view/View;"); jobject v=gd?E->CallObjectMethod(w,gd):nullptr; if(v){ view=E->NewGlobalRef(v); pf=E->GetMethodID(E->GetObjectClass(v),"performHapticFeedback","(II)Z"); } } if(E->ExceptionCheck())E->ExceptionClear(); }
  static const int C[4]={4,3,1,0}; uint8_t k=0; for(int i=0;i<n;i++)k=std::max(k,b[i]); if(view&&pf){ E->CallBooleanMethod(view,pf,C[k&3],1); if(E->ExceptionCheck())E->ExceptionClear(); } return 1; }
void plHaptic(Haptic h){ if(!gFun.hap)return; static double last=0; double t=plNow(); if(t-last<.018&&h<HP_POP)return; last=t; if(plHp[1]>=0){uint8_t b=(uint8_t)h;(void)!write(plHp[1],&b,1);} }
extern "C" __attribute__((visibility("default"))) void ANativeActivity_onCreate(ANativeActivity*a,void*,size_t){
  if(plHp[0]<0&&pipe2(plHp,O_NONBLOCK|O_CLOEXEC)==0){ ALooper*l=ALooper_forThread(); if(l)ALooper_addFd(l,plHp[0],ALOOPER_POLL_CALLBACK,ALOOPER_EVENT_INPUT,plHapticCb,nullptr); }
  plAct=a; if(!gHdr)plAskHdr(a); plDir=a->internalDataPath?a->internalDataPath:"."; for(auto&t:gTouch)t=Touch{-1};
  AConfiguration*c=AConfiguration_new();AConfiguration_fromAssetManager(c,a->assetManager);int d=AConfiguration_getDensity(c);AConfiguration_delete(c);gDp=d>60&&d<2000?d/160.f:2.8f;
  ANativeActivity_setWindowFlags(a,AWINDOW_FLAG_FULLSCREEN|AWINDOW_FLAG_KEEP_SCREEN_ON|AWINDOW_FLAG_LAYOUT_IN_SCREEN|AWINDOW_FLAG_LAYOUT_NO_LIMITS,0);
  auto*k=a->callbacks;
  k->onResume=[](ANativeActivity*){{std::lock_guard<std::mutex> l(plMx);plRun=true;}plCv.notify_all();};
  k->onPause=[](ANativeActivity*){{std::lock_guard<std::mutex> l(plMx);plRun=false;}plCv.notify_all();};
  k->onNativeWindowCreated=[](ANativeActivity*,ANativeWindow*w){{std::lock_guard<std::mutex> l(plMx);plWin=w;}plCv.notify_all();};
  k->onNativeWindowDestroyed=[](ANativeActivity*,ANativeWindow*){std::unique_lock<std::mutex> l(plMx);plWin=nullptr;plCv.notify_all();plCv.wait_for(l,std::chrono::seconds(4),[]{return !plWinCur;});};
  k->onWindowFocusChanged=[](ANativeActivity*,int f){if(f)plImmersive();};
  k->onContentRectChanged=[](ANativeActivity*,const ARect*r){ if(r->left>0&&r->left<300)gInsetL=std::max(gInsetL,(float)r->left); };
  k->onInputQueueCreated=[](ANativeActivity*,AInputQueue*q){plQ=q;AInputQueue_attachLooper(q,ALooper_forThread(),1,plInput,nullptr);};
  k->onInputQueueDestroyed=[](ANativeActivity*,AInputQueue*q){AInputQueue_detachLooper(q);plQ=nullptr;};
  k->onDestroy=[](ANativeActivity*){{std::lock_guard<std::mutex> l(plMx);plEnd=true;}plCv.notify_all();if(plTh.joinable())plTh.join();_exit(0);};
  plTh=std::thread(plMain); }
#elif defined(__EMSCRIPTEN__)
void plQuit(){}
void plHaptic(Haptic h){ if(gFun.hap)EM_ASM({if(navigator.vibrate)try{navigator.vibrate($0)}catch(e){}},h==HP_TICK?4:h==HP_SOFT?7:h==HP_POP?12:22); }
bool plAsset(const char*name,std::vector<uint8_t>&o){ std::string p=std::string("assets/")+name; bool ok=plReadFd(p,o); if(ok&&strncmp(name,"map",3))unlink(p.c_str()); return ok; }
static bool plRunning=true;
extern "C" {
EMSCRIPTEN_KEEPALIVE void webTouch(int type,int id,float x,float y){ if(type==0){ for(auto&t:gTouch)if(!t.down&&!t.ended){t=Touch{id,x,y,x,y,plNow(),true,true,false};return;} return; } for(auto&t:gTouch)if(t.down&&t.id==id){ t.x=x;t.y=y; if(type==2){t.down=false;t.ended=true;} } }
EMSCRIPTEN_KEEPALIVE void webSize(int w,int h,float dp,float l,float r){ gW=w;gH=h;gDp=dp;gInsetL=l;gInsetR=r; }
EMSCRIPTEN_KEEPALIVE void webWheel(float dy,float x,float y){ gWheel.dy-=dy; gWheel.at={x,y}; }
EMSCRIPTEN_KEEPALIVE void webBack(){ gBackPressed=true; }
EMSCRIPTEN_KEEPALIVE void webVisible(int v){ if(plRunning==(v!=0))return; plRunning=v!=0; if(v)appResume(); else appPause(); }
EMSCRIPTEN_KEEPALIVE int webFps(){ return (int)gStats.fps; }
}
static void plWebFrame(){ static double last=0,acc=0; static int n=0; static float best=16.7f; static bool first=true; if(!plRunning){last=0;return;}
  if(first){ first=false; EM_ASM({if(window.gameReady)window.gameReady()}); }
  double t=plNow(); float dt=last?(float)(t-last):1/60.f; last=t; if(dt<.05f){acc+=dt;if(++n==40){best=std::min(best,(float)(acc*1000/40));acc=0;n=0;}} plTargetMs=clampf(best,8.33f,16.7f);
  float cd=clampf(dt,.001f,.05f); gTime+=cd; bool e[10]; for(int i=0;i<10;i++)e[i]=gTouch[i].ended; appFrame(cd); plStats(t,dt); gBackPressed=false; for(int i=0;i<10;i++){gTouch[i].began=false;if(e[i]&&gTouch[i].ended)gTouch[i]=Touch{-1};} }
int main(){ plDir="/tin"; for(auto&t:gTouch)t=Touch{-1}; EmscriptenWebGLContextAttributes a; emscripten_webgl_init_context_attributes(&a); a.majorVersion=2;a.alpha=false;a.depth=false;a.stencil=false;a.antialias=false;a.powerPreference=EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE; a.enableExtensionsByDefault=true;
  EMSCRIPTEN_WEBGL_CONTEXT_HANDLE c=emscripten_webgl_create_context("#canvas",&a); if(c<=0){EM_ASM({window.gameFail&&window.gameFail('This browser has no WebGL 2.')});return 1;} emscripten_webgl_make_context_current(c); EM_ASM({window.gameSize&&window.gameSize()});
  if(!rdInit())LOGI("rdInit failed"); appInit(); emscripten_set_main_loop(plWebFrame,0,0); return 0; }
#elif defined(SPATI_MACAPP)
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <GameController/GameController.h>
#import <IOKit/pwr_mgt/IOPMLib.h>
void plQuit(){ [NSApp terminate:nil]; }
void plHaptic(Haptic h){ if(!gFun.hap)return; static double last=0; double t=plNow(); if(t-last<.03&&h<HP_POP)return; last=t; [[NSHapticFeedbackManager defaultPerformer] performFeedbackPattern:h>=HP_POP?NSHapticFeedbackPatternLevelChange:NSHapticFeedbackPatternAlignment performanceTime:NSHapticFeedbackPerformanceTimeNow]; }
bool plAsset(const char*name,std::vector<uint8_t>&o){ static std::string base=std::string([[[NSBundle mainBundle] resourcePath] UTF8String]); return plReadFd(base+"/assets/"+name,o)||plReadFd(std::string("assets/")+name,o); }
static void plPng(const char*path,const uint8_t*rgba,int w,int h){
  static uint32_t T[256]; if(!T[1])for(uint32_t i=0;i<256;i++){uint32_t c=i;for(int k=0;k<8;k++)c=c&1?0xEDB88320u^(c>>1):c>>1;T[i]=c;}
  std::vector<uint8_t> raw,z; raw.reserve((size_t)h*(w*3+1)); for(int y=h-1;y>=0;y--){raw.push_back(0);for(int x=0;x<w;x++){const uint8_t*p=rgba+((size_t)y*w+x)*4;raw.insert(raw.end(),p,p+3);}}
  z={0x78,1}; for(size_t i=0;i<raw.size();){unsigned n=(unsigned)std::min<size_t>(65535,raw.size()-i);uint8_t q[5]={(uint8_t)(i+n==raw.size()),(uint8_t)n,(uint8_t)(n>>8),(uint8_t)~n,(uint8_t)(~n>>8)};z.insert(z.end(),q,q+5);z.insert(z.end(),raw.begin()+i,raw.begin()+i+n);i+=n;}
  uint32_t a=1,b=0;for(uint8_t c:raw){a=(a+c)%65521;b=(b+a)%65521;} uint32_t ad=b<<16|a; for(int s=24;s>=0;s-=8)z.push_back((uint8_t)(ad>>s));
  FILE*f=fopen(path,"wb");if(!f)return; auto be=[](uint8_t*p,uint32_t v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(24-8*i));};
  auto ch=[&](const char*t,const uint8_t*d,size_t n){uint8_t q[4];be(q,(uint32_t)n);fwrite(q,1,4,f);uint32_t c=~0u;for(int i=0;i<4;i++)c=T[(c^(uint8_t)t[i])&255]^(c>>8);for(size_t i=0;i<n;i++)c=T[(c^d[i])&255]^(c>>8);fwrite(t,1,4,f);if(n)fwrite(d,1,n,f);be(q,~c);fwrite(q,1,4,f);};
  fwrite("\x89PNG\r\n\x1a\n",1,8,f); uint8_t hd[13]={};be(hd,w);be(hd+4,h);hd[8]=8;hd[9]=2;ch("IHDR",hd,13);ch("IDAT",z.data(),z.size());ch("IEND",nullptr,0);fclose(f); }

bool macKey[256]={},macHit[256]={},macShift=false; float macMx=0,macMy=0; bool macCap=false; static bool macArmed=false,macClickCap=false;
static NSWindow*macWin; static NSOpenGLContext*macCtx; static bool macRun=false,macSized=true; static int macHz=120; static double macMoved=0;
static void macTouch(int type,int id,float x,float y){ if(type==0){ for(auto&t:gTouch)if(!t.down&&!t.ended){t=Touch{id,x,y,x,y,plNow(),true,true,false};return;} return; } for(auto&t:gTouch)if(t.down&&t.id==id){t.x=x;t.y=y;if(type==2){t.down=false;t.ended=true;}} }
static void macCapture(bool on){ if(on==macCap)return; macCap=on; CGAssociateMouseAndMouseCursorPosition(!on); if(on)[NSCursor hide]; else [NSCursor unhide]; macMx=macMy=0; }
static bool macLive(){ return (gState==GS_PLAY||gState==GS_SHOP); }
@interface SpatiView:NSView @end
@implementation SpatiView
- (BOOL)acceptsFirstResponder{return YES;} - (BOOL)acceptsFirstMouse:(NSEvent*)e{(void)e;return YES;} - (BOOL)isOpaque{return YES;} - (BOOL)wantsUpdateLayer{return NO;}
- (NSPoint)px:(NSEvent*)e{ NSPoint q=[self convertPointToBacking:[self convertPoint:e.locationInWindow fromView:nil]]; q.y=gH-q.y; return q; }
- (void)setFrameSize:(NSSize)z{ [super setFrameSize:z]; macSized=true; } - (void)viewDidChangeBackingProperties{ [super viewDidChangeBackingProperties]; macSized=true; }
- (void)drawRect:(NSRect)r{ (void)r; }
- (void)mouseDown:(NSEvent*)e{ macArmed=true; if(macLive()){ if(!macCap){macCapture(true);macClickCap=true;return;} macHit[250]=true; return; } NSPoint q=[self px:e]; macTouch(0,1,q.x,q.y); }
- (void)mouseDragged:(NSEvent*)e{ if(macCap){macMx+=e.deltaX;macMy+=e.deltaY;return;} NSPoint q=[self px:e]; macTouch(1,1,q.x,q.y); }
- (void)mouseUp:(NSEvent*)e{ if(macClickCap){macClickCap=false;return;} NSPoint q=[self px:e]; macTouch(2,1,q.x,q.y); }
- (void)mouseMoved:(NSEvent*)e{ if(macCap){macMx+=e.deltaX;macMy+=e.deltaY;} } - (void)rightMouseDragged:(NSEvent*)e{ [self mouseMoved:e]; } - (void)otherMouseDragged:(NSEvent*)e{ [self mouseMoved:e]; }
- (void)scrollWheel:(NSEvent*)e{ NSPoint q=[self px:e]; gWheel.dy+=(float)(e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?self.window.backingScaleFactor:48)); gWheel.at={(float)q.x,(float)q.y}; }
- (void)rightMouseDown:(NSEvent*)e{ (void)e; if(macCap)macHit[251]=true; }
- (void)keyDown:(NSEvent*)e{ if(e.isARepeat||(e.modifierFlags&NSEventModifierFlagCommand))return; int k=e.keyCode&255; macKey[k]=macHit[k]=true; macArmed=true; }
- (void)keyUp:(NSEvent*)e{ macKey[e.keyCode&255]=false; } - (void)flagsChanged:(NSEvent*)e{ macShift=(e.modifierFlags&NSEventModifierFlagShift)!=0; }
@end
static SpatiView*macView; static CADisplayLink*macLink;
static void macSnap(){
  static double t0=plNow(); double t=plNow()-t0; static std::vector<std::pair<float,std::string>> sn,ke; static bool init=false; if(!init){ init=true; auto sp=[](const char*e,std::vector<std::pair<float,std::string>>&o){ if(!e)return; std::string s=e; size_t a=0; while(a<s.size()){size_t b=s.find(',',a);if(b==std::string::npos)b=s.size();std::string q=s.substr(a,b-a);size_t c=q.find_first_of(":+-*~");if(c!=std::string::npos)o.push_back({(float)atof(q.c_str()),q.substr(c)});a=b+1;} }; sp(getenv("SPATI_SNAP"),sn);sp(getenv("SPATI_KEYS"),ke); }
  for(auto&q:ke)if(q.first>=0&&t>=q.first){ q.first=-1; int k=atoi(q.second.c_str()+1)&255; if(q.second[0]=='~'){ CGEventRef wheel=CGEventCreateScrollWheelEvent(nullptr,kCGScrollEventUnitPixel,1,atoi(q.second.c_str()+1)); [macView scrollWheel:[NSEvent eventWithCGEvent:wheel]]; CFRelease(wheel); } else if(q.second[0]=='*'){macMx+=atoi(q.second.c_str()+1);} else {macKey[k]=q.second[0]=='+';if(macKey[k])macHit[k]=true;macArmed=true;} }
  for(auto&q:sn)if(q.first>=0&&t>=q.first){ q.first=-1; std::vector<uint8_t> px((size_t)gW*gH*4); glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,gW,gH,GL_RGBA,GL_UNSIGNED_BYTE,px.data()); plPng(q.second.c_str()+1,px.data(),gW,gH); LOGI("snap %s %dx%d fps %.0f rh %d cpu %.1f state %d mode %d speed %.1f glerr %x",q.second.c_str()+1,gW,gH,gStats.fps,gStats.rh,gStats.cpuMs,gState,gPl.mode,gPl.mode==MD_VEHICLE?vehSpeed(gPl.veh):gPl.speed,glGetError()); }
  static float e=getenv("SPATI_END")?atof(getenv("SPATI_END")):0; if(e>0&&t>e)[NSApp terminate:nil]; }
static void macFrame(){ if(!macRun)return; [macCtx makeCurrentContext];
  if(macSized){ macSized=false; NSRect b=[macView convertRectToBacking:macView.bounds]; gW=std::max(320,(int)b.size.width);gH=std::max(200,(int)b.size.height); gDp=clampf(gH/540.f,1.f,6.f); [macCtx update]; }
  static double last=0; double t=plNow(); float dt=last?(float)(t-last):1/120.f; last=t; bool any=macMx||macMy||macArmed&&false; for(int i=0;i<256;i++)any|=macKey[i]||macHit[i]; for(auto&q:gTouch)any|=q.down; if(any||fabsf(gPl.speed)>.15f||(gPl.mode==MD_VEHICLE&&fabsf(vehSpeed(gPl.veh))>.2f)||trRiding()||gTour||gState==GS_LOAD||!macMoved)macMoved=t;
  const int want=120; if(want!=macHz){ macHz=want; macLink.preferredFrameRateRange=CAFrameRateRangeMake(want==120?80:30,want,want); }
  static float best=16.7f; if(dt>.004f&&dt<.03f&&macHz==120)best=lerp(best,dt*1000,.02f); plTargetMs=macHz==60?16.7f:clampf(best,8.33f,16.7f);
  if(macCap&&!macLive())macCapture(false); else if(!macCap&&macArmed&&macLive()&&macWin.isKeyWindow&&NSApp.isActive&&!getenv("SPATI_END"))macCapture(true);
  bool e[10]; for(int i=0;i<10;i++)e[i]=gTouch[i].ended; float cd=clampf(dt,.001f,.05f); gTime+=cd; appFrame(cd); plStats(t,dt); gBackPressed=false; for(int i=0;i<10;i++){gTouch[i].began=false;if(e[i]&&gTouch[i].ended)gTouch[i]=Touch{-1};} memset(macHit,0,sizeof macHit); macMx=macMy=0;
  if(getenv("SPATI_END")||getenv("SPATI_SNAP"))macSnap(); [macCtx flushBuffer]; }
@interface SpatiApp:NSObject<NSApplicationDelegate,NSWindowDelegate> @end
@implementation SpatiApp{ int was; bool ready; IOPMAssertionID awake; }
- (void)tick:(CADisplayLink*)l{ (void)l; @autoreleasepool{ macFrame(); } }
- (void)wake:(bool)on{ if(!ready||on==macRun)return; if(on){ macRun=true; appResume(); if(gState==GS_PAUSE&&was>=0)gState=was; was=-1; macLink.paused=NO; } else { was=gState; macCapture(false); memset(macKey,0,sizeof macKey); [macCtx makeCurrentContext]; appPause(); macRun=false; macLink.paused=YES; } }
- (void)applicationDidFinishLaunching:(NSNotification*)n{ (void)n; was=-1;
  NSMenu*bar=[NSMenu new],*app=[NSMenu new],*win=[[NSMenu alloc] initWithTitle:@"Window"]; NSMenuItem*a=[NSMenuItem new],*w=[NSMenuItem new]; [bar addItem:a];[bar addItem:w];a.submenu=app;w.submenu=win; [app addItemWithTitle:@"About Spätisurfintin" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""]; [app addItem:[NSMenuItem separatorItem]]; [app addItemWithTitle:@"Hide Spätisurfintin" action:@selector(hide:) keyEquivalent:@"h"]; [app addItemWithTitle:@"Quit Spätisurfintin" action:@selector(terminate:) keyEquivalent:@"q"];
  [win addItemWithTitle:@"Minimise" action:@selector(performMiniaturize:) keyEquivalent:@"m"]; NSMenuItem*fs=[win addItemWithTitle:@"Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"]; fs.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagControl; NSApp.mainMenu=bar; NSApp.windowsMenu=win;
  NSRect v=NSScreen.mainScreen.visibleFrame; CGFloat W=std::min<CGFloat>(v.size.width*.86,1760),H=std::min<CGFloat>(W*10/16,v.size.height*.88); macWin=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,W,H) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
  macWin.title=@"Spätisurfintin"; macWin.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary; macWin.minSize=NSMakeSize(720,450); macWin.backgroundColor=NSColor.blackColor; macWin.releasedWhenClosed=NO; macWin.acceptsMouseMovedEvents=YES; macWin.delegate=self; [macWin center]; [macWin setFrameAutosaveName:@"main"]; if([NSProcessInfo.processInfo.arguments containsObject:@"--second"])for(NSScreen*q in NSScreen.screens)if(q!=NSScreen.screens.firstObject){ NSRect f=q.visibleFrame; [macWin setFrameAutosaveName:@"second"]; [macWin setFrame:NSInsetRect(f,f.size.width*.08,f.size.height*.08) display:NO]; break; }
  macView=[[SpatiView alloc] initWithFrame:NSMakeRect(0,0,W,H)]; macView.wantsBestResolutionOpenGLSurface=YES; macWin.contentView=macView; [macWin makeFirstResponder:macView];
  NSOpenGLPixelFormatAttribute at[]={NSOpenGLPFAOpenGLProfile,NSOpenGLProfileVersion4_1Core,NSOpenGLPFAAccelerated,NSOpenGLPFADoubleBuffer,NSOpenGLPFAColorSize,24,0}; NSOpenGLPixelFormat*pf=nil;
  if((macWin.screen?:NSScreen.mainScreen).maximumPotentialExtendedDynamicRangeColorComponentValue>1.5&&!getenv("SPATI_SDR")){ NSOpenGLPixelFormatAttribute hd[]={NSOpenGLPFAOpenGLProfile,NSOpenGLProfileVersion4_1Core,NSOpenGLPFAAccelerated,NSOpenGLPFADoubleBuffer,NSOpenGLPFAColorFloat,NSOpenGLPFAColorSize,64,NSOpenGLPFAAlphaSize,16,0}; pf=[[NSOpenGLPixelFormat alloc] initWithAttributes:hd]; if(pf){gHdr=2;macView.wantsExtendedDynamicRangeOpenGLSurface=YES;macWin.colorSpace=NSColorSpace.extendedSRGBColorSpace;} } LOGI("screen output: %s",gHdr?"extended range, float":"8 bit");
  if(!pf)pf=[[NSOpenGLPixelFormat alloc] initWithAttributes:at]; macCtx=pf?[[NSOpenGLContext alloc] initWithFormat:pf shareContext:nil]:nil;
  if(!macCtx){ NSAlert*x=[NSAlert new]; x.messageText=@"Spätisurfintin needs OpenGL 4.1"; [x runModal]; [NSApp terminate:nil]; return; }
  macWin.restorable=NO; [macWin makeKeyAndOrderFront:nil]; if([NSProcessInfo.processInfo.arguments containsObject:@"--full"])dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(.8*NSEC_PER_SEC)),dispatch_get_main_queue(),^{ if(!(macWin.styleMask&NSWindowStyleMaskFullScreen))[macWin toggleFullScreen:nil]; }); [NSApp activateIgnoringOtherApps:YES]; macCtx.view=macView; [macCtx makeCurrentContext]; GLint iv=0; [macCtx setValues:&iv forParameter:NSOpenGLContextParameterSwapInterval];
  NSString*d=[[NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,NSUserDomainMask,YES) firstObject] stringByAppendingPathComponent:getenv("SPATI_END")?@"SpatiSurfinTin/test":@"SpatiSurfinTin"]; [[NSFileManager defaultManager] createDirectoryAtPath:d withIntermediateDirectories:YES attributes:nil error:nil]; plDir=d.UTF8String;
  NSRect b=[macView convertRectToBacking:macView.bounds]; gW=(int)b.size.width;gH=(int)b.size.height;gDp=clampf(gH/540.f,1.f,6.f); [macCtx update]; for(auto&t:gTouch)t=Touch{-1};
  if(!rdInit())LOGI("rdInit failed"); appInit(); ready=true; if([NSProcessInfo.processInfo.arguments containsObject:@"--explore"]){ extern bool mnTourWant; if(gState==GS_MENU)gameStart(5); else mnTourWant=true; } if(getenv("SPATI_END")&&getenv("SPATI_AREA"))gameStart(atoi(getenv("SPATI_AREA"))); macRun=true; IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleDisplaySleep,kIOPMAssertionLevelOn,CFSTR("Spätisurfintin"),&awake);
  macLink=[macView displayLinkWithTarget:self selector:@selector(tick:)]; macLink.preferredFrameRateRange=CAFrameRateRangeMake(80,120,120); [macLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes]; }
- (void)applicationDidResignActive:(NSNotification*)n{ (void)n; if(!getenv("SPATI_END")&&!(gTour&&NSScreen.screens.count>1))[self wake:false]; } - (void)applicationDidBecomeActive:(NSNotification*)n{ (void)n; [self wake:true]; }
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)a{ (void)a; return YES; } - (BOOL)applicationSupportsSecureRestorableState:(NSApplication*)a{ (void)a; return YES; }
- (void)applicationWillTerminate:(NSNotification*)n{ (void)n; macCapture(false); if(macRun)[self wake:false]; }
@end
int main(){ @autoreleasepool{ [NSUserDefaults.standardUserDefaults setBool:YES forKey:@"ApplePersistenceIgnoreState"]; [NSUserDefaults.standardUserDefaults setBool:NO forKey:@"NSQuitAlwaysKeepsWindows"]; [NSApplication sharedApplication]; NSApp.activationPolicy=NSApplicationActivationPolicyRegular; static SpatiApp*d; d=[SpatiApp new]; NSApp.delegate=d; [NSApp run]; } return 0; }
#else
void plHaptic(Haptic){}
void plQuit(){ exit(0); }
bool plAsset(const char*name,std::vector<uint8_t>&o){ return plReadFd(std::string("assets/")+name,o); }
static void plPng(const char*path,const uint8_t*rgba,int w,int h){
  static uint32_t T[256]; if(!T[1])for(uint32_t i=0;i<256;i++){uint32_t c=i;for(int k=0;k<8;k++)c=c&1?0xEDB88320u^(c>>1):c>>1;T[i]=c;}
  std::vector<uint8_t> raw,z; raw.reserve((size_t)h*(w*3+1)); for(int y=h-1;y>=0;y--){raw.push_back(0);for(int x=0;x<w;x++){const uint8_t*p=rgba+((size_t)y*w+x)*4;raw.insert(raw.end(),p,p+3);}}
  z={0x78,1}; for(size_t i=0;i<raw.size();){unsigned n=(unsigned)std::min<size_t>(65535,raw.size()-i);uint8_t q[5]={(uint8_t)(i+n==raw.size()),(uint8_t)n,(uint8_t)(n>>8),(uint8_t)~n,(uint8_t)(~n>>8)};z.insert(z.end(),q,q+5);z.insert(z.end(),raw.begin()+i,raw.begin()+i+n);i+=n;}
  uint32_t a=1,b=0;for(uint8_t c:raw){a=(a+c)%65521;b=(b+a)%65521;} uint32_t ad=b<<16|a; for(int s=24;s>=0;s-=8)z.push_back((uint8_t)(ad>>s));
  FILE*f=fopen(path,"wb");if(!f)return; auto be=[](uint8_t*p,uint32_t v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(24-8*i));};
  auto ch=[&](const char*t,const uint8_t*d,size_t n){uint8_t q[4];be(q,(uint32_t)n);fwrite(q,1,4,f);uint32_t c=~0u;for(int i=0;i<4;i++)c=T[(c^(uint8_t)t[i])&255]^(c>>8);for(size_t i=0;i<n;i++)c=T[(c^d[i])&255]^(c>>8);fwrite(t,1,4,f);if(n)fwrite(d,1,n,f);be(q,~c);fwrite(q,1,4,f);};
  fwrite("\x89PNG\r\n\x1a\n",1,8,f); uint8_t hd[13]={};be(hd,w);be(hd+4,h);hd[8]=8;hd[9]=2;ch("IHDR",hd,13);ch("IDAT",z.data(),z.size());ch("IEND",nullptr,0);fclose(f); }
// "blink,map,lat,lon,h,lat,lon,h,look lat,lon,h,seconds": the camera walks from the first point to the second while the game runs as it does live.
// A pixel that goes A, B, A in three frames is a blink. Prints the worst frame and the total, and marks the worst frame's blinks red.
static void plBlink(const char*name,std::vector<uint8_t>&px){ int m=0; double a=0,b=0,c=0,d=0,e=0,f=0; float h0=2,h1=2,ht=1,secs=6; sscanf(name+6,"%d,%lf,%lf,%f,%lf,%lf,%f,%lf,%lf,%f,%f",&m,&a,&b,&h0,&c,&d,&h1,&e,&f,&ht,&secs); const bool mt=m>=10; const v2 p0=mt?v2{(float)a,(float)b}:geo(m,a,b),p1=mt?v2{(float)c,(float)d}:geo(m,c,d),q=mt?v2{(float)e,(float)f}:geo(m,e,f); std::vector<uint8_t> o[3],worst; std::vector<uint8_t> mark; size_t total=0,peak=0; int at=0,frames=0,n=(int)(secs*120); gShotMode=false;
  for(int k=0;k<n;k++){ float t=(float)k/n; v2 w=lerp(p0,p1,t); gCam.eye={w.x,lerp(h0,h1,t),w.y}; gCam.at={q.x,ht,q.y}; gPl.p={w.x,0,w.y}; gTime+=1/120.f; appFrame(1/120.f); glFinish(); glBindFramebuffer(GL_READ_FRAMEBUFFER,rdTarget); glPixelStorei(GL_PACK_ALIGNMENT,1); std::vector<uint8_t>&g=o[k%3]; g.resize(px.size()); glReadPixels(0,0,gW,gH,GL_RGBA,GL_UNSIGNED_BYTE,g.data()); if(k<4)continue; frames++;
    const std::vector<uint8_t>&A=o[(k+1)%3],&B=o[(k+2)%3]; static std::vector<uint8_t> hit; hit.assign((size_t)gW*gH,0); for(size_t i=0;i<hit.size();i++){ int x=A[i*4+1],y=B[i*4+1],z=g[i*4+1]; if(abs(y-x)>9&&abs(z-y)>9&&(y>x)!=(z>y)&&abs(z-x)*3<abs(y-x))hit[i]=1; }
    size_t s=0; for(int y=2;y<gH-2;y++)for(int x=2;x<gW-2;x++)if(hit[(size_t)y*gW+x]){ int r=0; for(int v=-2;v<=2;v++)for(int u=-2;u<=2;u++)r+=hit[(size_t)(y+v)*gW+x+u]; if(r>=12)s++; } total+=s; if(s>peak){peak=s;at=k;worst=B;mark=hit;} }
  gShotMode=true; if(peak){ px=worst; for(size_t i=0;i<mark.size();i++){ for(int j=0;j<3;j++)px[i*4+j]=(uint8_t)(px[i*4+j]*.55f+40); if(mark[i]){px[i*4]=255;px[i*4+1]=px[i*4+2]=0;} } } printf("BLINK worst %7zu px at frame %d, %8.0f px per frame on average, %s\n",peak,at,(double)total/std::max(1,frames),name); }
// "flick,<cam arguments>": the world stands still and the camera creeps by fractions of a millimetre. A pixel that jumps outside what its
// neighbours showed before is two surfaces fighting for the same place. Prints the share of such pixels and marks them red in the picture.
static void plFlick(const char*name,std::vector<uint8_t>&px){ const int N=7; const Camera c0=gCam; const float t0=gTime; std::vector<uint8_t> lo((size_t)gW*gH*3),hi(lo.size()),ref; std::vector<uint8_t> hit((size_t)gW*gH); v3 f=norm(gCam.at-gCam.eye),r=norm(cross(f,v3{0,1,0}));
  for(int k=0;k<=N;k++){ v3 d=r*(.00045f*k)+f*(.0011f*k)+v3{0,.0003f*(k%3),0}; gCam=c0; gCam.eye=c0.eye+d; gCam.at=c0.at+d; gTime=t0; for(int j=0;j<(k?1:3);j++)appFrame(1e-6f); glFinish(); glBindFramebuffer(GL_READ_FRAMEBUFFER,rdTarget); glPixelStorei(GL_PACK_ALIGNMENT,1); glReadPixels(0,0,gW,gH,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    if(!k){ ref=px; for(int y=0;y<gH;y++)for(int x=0;x<gW;x++)for(int q=0;q<3;q++){ int l=255,h=0; for(int v=std::max(0,y-1);v<=std::min(gH-1,y+1);v++)for(int u=std::max(0,x-1);u<=std::min(gW-1,x+1);u++){ int e=px[((size_t)v*gW+u)*4+q]; l=std::min(l,e); h=std::max(h,e); } size_t i=((size_t)y*gW+x)*3+q; lo[i]=(uint8_t)l; hi[i]=(uint8_t)h; } }
    else for(size_t i=0;i<hit.size();i++)for(int q=0;q<3;q++){ int e=px[i*4+q]; if(e>hi[i*3+q]+10||e<lo[i*3+q]-10){hit[i]=1;break;} } }
  // single pixels are thin leaves and wires; a fight covers an area
  size_t n=0; std::vector<uint8_t> big(hit.size()); for(int y=2;y<gH-2;y++)for(int x=2;x<gW-2;x++)if(hit[(size_t)y*gW+x]){ int m=0; for(int v=-2;v<=2;v++)for(int u=-2;u<=2;u++)m+=hit[(size_t)(y+v)*gW+x+u]; if(m>=9){big[(size_t)y*gW+x]=1;n++;} }
  px=ref; for(size_t i=0;i<hit.size();i++){ for(int q=0;q<3;q++)px[i*4+q]=(uint8_t)(px[i*4+q]*.55f+40); if(big[i]){px[i*4]=255;px[i*4+1]=px[i*4+2]=0;} } printf("FLICK %7zu px %6.3f%% %s\n",n,100.*n/hit.size(),name); gCam=c0; }
int main(int c,char**v){
  mkdir("shots",0755);mkdir("build",0755);plDir="build"; for(auto&t:gTouch)t=Touch{-1}; gShotMode=true; gInsetL=60;
  CGLPixelFormatAttribute at[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core,kCGLPFAAccelerated,kCGLPFAAllowOfflineRenderers,(CGLPixelFormatAttribute)0}; CGLPixelFormatObj pf=nullptr;GLint n=0;CGLContextObj cx=nullptr;
  if(CGLChoosePixelFormat(at,&pf,&n)||!pf||CGLCreateContext(pf,nullptr,&cx)){fprintf(stderr,"no GL 4.1 context\n");return 1;} CGLSetCurrentContext(cx);
  GLuint rb;glGenRenderbuffers(1,&rb);glBindRenderbuffer(GL_RENDERBUFFER,rb);glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,gW,gH);glGenFramebuffers(1,&rdTarget);glBindFramebuffer(GL_FRAMEBUFFER,rdTarget);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
  double t=plNow(); if(!rdInit())return 2; appInit(); printf("init %.2f s\n",plNow()-t); std::vector<uint8_t> px((size_t)gW*gH*4); int bad=0;
  for(int k=1;k<c;k++){ if(v[k][0]=='-')continue; const bool fl=!strncmp(v[k],"flick,",6),bl=!strncmp(v[k],"blink,",6); if(!appShot(fl||bl?(std::string("cam,")+(v[k]+6)).c_str():v[k])){printf("%s: unknown shot\n",v[k]);bad=1;continue;} { gPass=PS_MAIN; for(int q=0;q<4;q++){statueDraw();statueWait();} }
    double f0=0; for(int i=0;i<5;i++){f0=plNow();gTime+=1/60.f;appFrame(1/60.f);plStats(f0,1/60.f);} glFinish();
    glBindFramebuffer(GL_READ_FRAMEBUFFER,rdTarget);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,gW,gH,GL_RGBA,GL_UNSIGNED_BYTE,px.data()); if(fl)plFlick(v[k],px); if(bl)plBlink(v[k],px); std::string o=std::string("shots/")+v[k]+".png";plPng(o.c_str(),px.data(),gW,gH);
    printf("%s: draws %d tris %d tex %.1f MB mesh %.1f MB cpu %.2f ms glerr %x\n",o.c_str(),gStats.draws,gStats.tris,gStats.texBytes/1048576.,gStats.meshBytes/1048576.,(plNow()-f0)*1000,glGetError()); fflush(stdout); }
  fflush(stdout); _exit(bad); }
#endif
