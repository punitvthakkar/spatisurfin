// ======== 10_platform: window, input, files, main loop ========
int gW=2316,gH=1080; float gDp=2.8f,gInsetL=0,gInsetR=0,gTime=0; Touch gTouch[10]; bool gBackPressed=false,gShotMode=false;
double plNow(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
unsigned rdTarget=0; float plTargetMs=8.33f;      // framebuffer that receives the final image; current frame budget
void plQuit();                                    // leave the app (menu + back)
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
struct PlEv{int type,id;float x,y;double t;};    // 0 down 1 move 2 up 3 cancel 4 back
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
static void plMain(){
  EGLDisplay D=eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(D,nullptr,nullptr); EGLConfig cf=nullptr; EGLint n=0;
  const EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,0,EGL_SAMPLES,0,EGL_NONE};
  eglChooseConfig(D,ca,&cf,1,&n); const EGLint xa[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,2,EGL_NONE}; EGLContext C=eglCreateContext(D,cf,EGL_NO_CONTEXT,xa);
  if(!n||C==EGL_NO_CONTEXT){LOGI("no ES 3.2 context");return;}
  EGLSurface S=EGL_NO_SURFACE; bool inited=false,active=false; double last=0,next=0,moved=0; int hz=0;
  while(1){ ANativeWindow*w; bool run,end; { std::unique_lock<std::mutex> l(plMx); plCv.wait(l,[&]{return plEnd||plWin!=plWinCur||plRun!=active||(plRun&&plWinCur);}); w=plWin;run=plRun;end=plEnd; }
    if((end||!run)&&active){active=false;if(inited)appPause();}
    if(end||w!=plWinCur){ if(S!=EGL_NO_SURFACE){eglMakeCurrent(D,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroySurface(D,S);S=EGL_NO_SURFACE;}
      if(!end&&w){ ANativeWindow_setBuffersGeometry(w,0,0,AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM); S=eglCreateWindowSurface(D,cf,w,nullptr); if(S==EGL_NO_SURFACE||!eglMakeCurrent(D,S,S,C))LOGI("surface failed %x",eglGetError()); eglSwapInterval(D,1); hz=0; }
      {std::lock_guard<std::mutex> l(plMx);plWinCur=end?nullptr:w;} plCv.notify_all(); }
    if(end)break;
    if(run&&!active){active=true;last=0;if(inited)appResume();}
    if(!active||S==EGL_NO_SURFACE)continue;
    EGLint W=0,H=0; eglQuerySurface(D,S,EGL_WIDTH,&W);eglQuerySurface(D,S,EGL_HEIGHT,&H); if(W>0&&H>0){gW=W;gH=H;}
    if(!inited){ if(!rdInit())LOGI("rdInit failed"); appInit(); inited=true; }
    double t=plNow(); plTouches(); bool touch=false; for(auto&q:gTouch)touch|=q.down||q.ended; if(touch||fabsf(gPl.speed)>.15f||gState==GS_LOAD||moved==0)moved=t;
    int want=gState==GS_PAUSE&&!touch?30:gGfxMode==2?60:(t-moved<3||(gFun.fast&&gState==GS_PLAY))?120:60;
    if(want!=hz){hz=want;ANativeWindow_setFrameRate(plWin==w?w:plWinCur,(float)hz,ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT);next=0;} plTargetMs=1000.f/hz;
    if(hz<120){ if(next>t&&next-t<.05){usleep((useconds_t)((next-t)*1e6));t=plNow();} next=std::max(next+1.0/hz,t+.5/hz); }
    float dt=last?(float)(t-last):1/120.f; last=t; float cd=clampf(dt,.001f,.05f); gTime+=cd;
    appFrame(cd); plStats(t,dt); gBackPressed=false;
    if(!eglSwapBuffers(D,S)){ EGLint e=eglGetError(); if(e==EGL_CONTEXT_LOST){LOGI("context lost");_exit(0);} } }
  eglDestroyContext(D,C); eglTerminate(D); }
// haptics: the render thread writes a byte, the UI thread asks the window's root view for its feedback (needs no permission)
static int plHp[2]={-1,-1};
static int plHapticCb(int fd,int,void*){ uint8_t b[16]; int n=(int)read(fd,b,16); if(n<=0||!plAct)return 1; JNIEnv*E=plAct->env; static jobject view=nullptr; static jobject owner=nullptr; static jmethodID pf=nullptr;
  if(owner!=plAct->clazz){ owner=plAct->clazz; if(view){E->DeleteGlobalRef(view);view=nullptr;} jclass ac=E->GetObjectClass(plAct->clazz); jmethodID gw=E->GetMethodID(ac,"getWindow","()Landroid/view/Window;"); jobject w=gw?E->CallObjectMethod(plAct->clazz,gw):nullptr; if(w){ jclass wc=E->GetObjectClass(w); jmethodID gd=E->GetMethodID(wc,"getDecorView","()Landroid/view/View;"); jobject v=gd?E->CallObjectMethod(w,gd):nullptr; if(v){ view=E->NewGlobalRef(v); pf=E->GetMethodID(E->GetObjectClass(v),"performHapticFeedback","(II)Z"); } } if(E->ExceptionCheck())E->ExceptionClear(); }
  static const int C[4]={4,3,1,0}; uint8_t k=0; for(int i=0;i<n;i++)k=std::max(k,b[i]); if(view&&pf){ E->CallBooleanMethod(view,pf,C[k&3],1); if(E->ExceptionCheck())E->ExceptionClear(); } return 1; }
void plHaptic(Haptic h){ if(!gFun.hap)return; static double last=0; double t=plNow(); if(t-last<.018&&h<HP_POP)return; last=t; if(plHp[1]>=0){uint8_t b=(uint8_t)h;(void)!write(plHp[1],&b,1);} }
extern "C" __attribute__((visibility("default"))) void ANativeActivity_onCreate(ANativeActivity*a,void*,size_t){
  if(plHp[0]<0&&pipe2(plHp,O_NONBLOCK|O_CLOEXEC)==0){ ALooper*l=ALooper_forThread(); if(l)ALooper_addFd(l,plHp[0],ALOOPER_POLL_CALLBACK,ALOOPER_EVENT_INPUT,plHapticCb,nullptr); }
  plAct=a; plDir=a->internalDataPath?a->internalDataPath:"."; for(auto&t:gTouch)t=Touch{-1};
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
// ---- browser: the page (index.html) sends touches, size and audio pulls; everything else is the same game ----
void plQuit(){}
void plHaptic(Haptic h){ if(gFun.hap)EM_ASM({if(navigator.vibrate)try{navigator.vibrate($0)}catch(e){}},h==HP_TICK?4:h==HP_SOFT?7:h==HP_POP?12:22); }
bool plAsset(const char*name,std::vector<uint8_t>&o){ std::string p=std::string("assets/")+name; bool ok=plReadFd(p,o); if(ok&&strncmp(name,"map",3))unlink(p.c_str()); return ok; }   // textures are read once: give the memory back
static bool plRunning=true;
extern "C" {
EMSCRIPTEN_KEEPALIVE void webTouch(int type,int id,float x,float y){ if(type==0){ for(auto&t:gTouch)if(!t.down&&!t.ended){t=Touch{id,x,y,x,y,plNow(),true,true,false};return;} return; } for(auto&t:gTouch)if(t.down&&t.id==id){ t.x=x;t.y=y; if(type==2){t.down=false;t.ended=true;} } }
EMSCRIPTEN_KEEPALIVE void webSize(int w,int h,float dp,float l,float r){ gW=w;gH=h;gDp=dp;gInsetL=l;gInsetR=r; }
EMSCRIPTEN_KEEPALIVE void webBack(){ gBackPressed=true; }
EMSCRIPTEN_KEEPALIVE void webVisible(int v){ if(plRunning==(v!=0))return; plRunning=v!=0; if(v)appResume(); else appPause(); }
EMSCRIPTEN_KEEPALIVE int webFps(){ return (int)gStats.fps; }
}
static void plWebFrame(){ static double last=0,acc=0; static int n=0; static float best=16.7f; static bool first=true; if(!plRunning){last=0;return;}
  if(first){ first=false; EM_ASM({if(window.gameReady)window.gameReady()}); }
  double t=plNow(); float dt=last?(float)(t-last):1/60.f; last=t; if(dt<.05f){acc+=dt;if(++n==40){best=std::min(best,(float)(acc*1000/40));acc=0;n=0;}} plTargetMs=clampf(best,8.33f,16.7f);   // the screen's own rate, measured
  float cd=clampf(dt,.001f,.05f); gTime+=cd; bool e[10]; for(int i=0;i<10;i++)e[i]=gTouch[i].ended; appFrame(cd); plStats(t,dt); gBackPressed=false; for(int i=0;i<10;i++){gTouch[i].began=false;if(e[i]&&gTouch[i].ended)gTouch[i]=Touch{-1};} }
int main(){ plDir="/save"; for(auto&t:gTouch)t=Touch{-1}; EmscriptenWebGLContextAttributes a; emscripten_webgl_init_context_attributes(&a); a.majorVersion=2;a.alpha=false;a.depth=false;a.stencil=false;a.antialias=false;a.powerPreference=EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE; a.enableExtensionsByDefault=true;
  EMSCRIPTEN_WEBGL_CONTEXT_HANDLE c=emscripten_webgl_create_context("#canvas",&a); if(c<=0){EM_ASM({window.gameFail&&window.gameFail('This browser has no WebGL 2.')});return 1;} emscripten_webgl_make_context_current(c); EM_ASM({window.gameSize&&window.gameSize()});
  if(!rdInit())LOGI("rdInit failed"); appInit(); emscripten_set_main_loop(plWebFrame,0,0); return 0; }
#else
void plHaptic(Haptic){}
void plQuit(){ exit(0); }
bool plAsset(const char*name,std::vector<uint8_t>&o){ return plReadFd(std::string("assets/")+name,o); }
static void plPng(const char*path,const uint8_t*rgba,int w,int h){      // rows bottom-up, stored deflate
  static uint32_t T[256]; if(!T[1])for(uint32_t i=0;i<256;i++){uint32_t c=i;for(int k=0;k<8;k++)c=c&1?0xEDB88320u^(c>>1):c>>1;T[i]=c;}
  std::vector<uint8_t> raw,z; raw.reserve((size_t)h*(w*3+1)); for(int y=h-1;y>=0;y--){raw.push_back(0);for(int x=0;x<w;x++){const uint8_t*p=rgba+((size_t)y*w+x)*4;raw.insert(raw.end(),p,p+3);}}
  z={0x78,1}; for(size_t i=0;i<raw.size();){unsigned n=(unsigned)std::min<size_t>(65535,raw.size()-i);uint8_t q[5]={(uint8_t)(i+n==raw.size()),(uint8_t)n,(uint8_t)(n>>8),(uint8_t)~n,(uint8_t)(~n>>8)};z.insert(z.end(),q,q+5);z.insert(z.end(),raw.begin()+i,raw.begin()+i+n);i+=n;}
  uint32_t a=1,b=0;for(uint8_t c:raw){a=(a+c)%65521;b=(b+a)%65521;} uint32_t ad=b<<16|a; for(int s=24;s>=0;s-=8)z.push_back((uint8_t)(ad>>s));
  FILE*f=fopen(path,"wb");if(!f)return; auto be=[](uint8_t*p,uint32_t v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(24-8*i));};
  auto ch=[&](const char*t,const uint8_t*d,size_t n){uint8_t q[4];be(q,(uint32_t)n);fwrite(q,1,4,f);uint32_t c=~0u;for(int i=0;i<4;i++)c=T[(c^(uint8_t)t[i])&255]^(c>>8);for(size_t i=0;i<n;i++)c=T[(c^d[i])&255]^(c>>8);fwrite(t,1,4,f);if(n)fwrite(d,1,n,f);be(q,~c);fwrite(q,1,4,f);};
  fwrite("\x89PNG\r\n\x1a\n",1,8,f); uint8_t hd[13]={};be(hd,w);be(hd+4,h);hd[8]=8;hd[9]=2;ch("IHDR",hd,13);ch("IDAT",z.data(),z.size());ch("IEND",nullptr,0);fclose(f); }
int main(int c,char**v){
  mkdir("shots",0755);mkdir("build",0755);plDir="build"; for(auto&t:gTouch)t=Touch{-1}; gShotMode=true; gInsetL=60;
  CGLPixelFormatAttribute at[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core,kCGLPFAAccelerated,kCGLPFAAllowOfflineRenderers,(CGLPixelFormatAttribute)0}; CGLPixelFormatObj pf=nullptr;GLint n=0;CGLContextObj cx=nullptr;
  if(CGLChoosePixelFormat(at,&pf,&n)||!pf||CGLCreateContext(pf,nullptr,&cx)){fprintf(stderr,"no GL 4.1 context\n");return 1;} CGLSetCurrentContext(cx);
  GLuint rb;glGenRenderbuffers(1,&rb);glBindRenderbuffer(GL_RENDERBUFFER,rb);glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,gW,gH);glGenFramebuffers(1,&rdTarget);glBindFramebuffer(GL_FRAMEBUFFER,rdTarget);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
  double t=plNow(); if(!rdInit())return 2; appInit(); printf("init %.2f s\n",plNow()-t); std::vector<uint8_t> px((size_t)gW*gH*4); int bad=0;
  for(int k=1;k<c;k++){ if(v[k][0]=='-')continue; if(!appShot(v[k])){printf("%s: unknown shot\n",v[k]);bad=1;continue;}
    double f0=0; for(int i=0;i<5;i++){f0=plNow();gTime+=1/60.f;appFrame(1/60.f);plStats(f0,1/60.f);} glFinish();
    glBindFramebuffer(GL_READ_FRAMEBUFFER,rdTarget);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,gW,gH,GL_RGBA,GL_UNSIGNED_BYTE,px.data()); std::string o=std::string("shots/")+v[k]+".png";plPng(o.c_str(),px.data(),gW,gH);
    printf("%s: draws %d tris %d tex %.1f MB mesh %.1f MB cpu %.2f ms glerr %x\n",o.c_str(),gStats.draws,gStats.tris,gStats.texBytes/1048576.,gStats.meshBytes/1048576.,(plNow()-f0)*1000,glGetError()); fflush(stdout); }
  fflush(stdout); _exit(bad); }
#endif
