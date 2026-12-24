// ==== 12_world: Berlin's clock, sky positions, projected weather, city rhythm ====
World gWorld;
struct WdWx{float cloud,rain,snow,fog,wind,temp,storm,dir;};
static double wdSim=0,wdGlideD=0; static float wdGlide=1,wdWetG=0,wdSnowG=0; static World wdFrom; static bool wdOk=false;
static float wdFlash=0,wdFlashT=9,wdNextL=5,wdThunder[4]={-1,-1,-1,-1},wdThVol[4]; static Rng wdR{77u};
static const double wdRad=3.14159265358979/180;
static double wdNow(){timespec t;clock_gettime(CLOCK_REALTIME,&t);return (double)t.tv_sec+t.tv_nsec*1e-9;}
static int64_t wdDays(int y,int m,int d){y-=m<=2;int64_t e=(y>=0?y:y-399)/400;unsigned a=(unsigned)(y-e*400),b=(153*(m+(m>2?-3:9))+2)/5+d-1,c=a*365+a/4-a/100+b;return e*146097+(int64_t)c-719468;}
static void wdCivil(int64_t z,int&y,int&m,int&d){z+=719468;int64_t e=(z>=0?z:z-146096)/146097;unsigned a=(unsigned)(z-e*146097),b=(a-a/1460+a/36524-a/146096)/365,c=a-(365*b+b/4-b/100),p=(5*c+2)/153;d=c-(153*p+2)/5+1;m=p<10?p+3:p-9;y=(int)(b+e*400)+(m<=2);}
static int wdWday(int64_t z){int w=(int)((z+4)%7);return w<0?w+7:w;}
static double wdOff(double utc){int y,m,d;wdCivil((int64_t)floor(utc/86400),y,m,d);int64_t a=wdDays(y,3,31),b=wdDays(y,10,31);a-=wdWday(a);b-=wdWday(b);return utc>=a*86400.+3600&&utc<b*86400.+3600?7200:3600;}
static double wdToUtc(int y,int m,int d,double h){double l=wdDays(y,m,d)*86400.+h*3600;double u=l-3600;return l-wdOff(u)>=0&&wdOff(l-7200)==7200?l-7200:u;}
static v3 wdHoriz(double jd,double ra,double dec){double g=280.46061837+360.98564736629*(jd-2451545.0)+13.405,H=g*wdRad-ra,la=52.52*wdRad;   // x east, y up, z south
  return{(float)(-cos(dec)*sin(H)),(float)(sin(la)*sin(dec)+cos(la)*cos(dec)*cos(H)),(float)(-(cos(la)*sin(dec)-sin(la)*cos(dec)*cos(H)))};}
static double wdSunLon(double T){double M=(357.52911+35999.05029*T)*wdRad;return (280.46646+36000.76983*T+(1.914602-.004817*T)*sin(M)+.019993*sin(2*M)+.000289*sin(3*M)-.00569)*wdRad;}
static void wdAstro(double utc,v3&sun,v3&moon,float&ph){double jd=utc/86400+2440587.5,T=(jd-2451545)/36525,ep=(23.43929-.0130042*T)*wdRad,L=wdSunLon(T);
  sun=norm(wdHoriz(jd,atan2(cos(ep)*sin(L),cos(L)),asin(sin(ep)*sin(L))));
  double Lp=218.3164477+481267.88123421*T,D=(297.8501921+445267.1114034*T)*wdRad,M=(357.5291092+35999.0502909*T)*wdRad,N=(134.9633964+477198.8675055*T)*wdRad,F=(93.272095+483202.0175233*T)*wdRad;
  double l=(Lp+6.288774*sin(N)+1.274027*sin(2*D-N)+.658314*sin(2*D)+.213618*sin(2*N)-.185116*sin(M)-.114332*sin(2*F)+.058793*sin(2*D-2*N)+.057066*sin(2*D-M-N)+.053322*sin(2*D+N)+.045758*sin(2*D-M)-.040923*sin(M-N)-.03472*sin(D)-.030383*sin(M+N))*wdRad;
  double b=(5.128122*sin(F)+.280602*sin(N+F)+.277693*sin(N-F)+.173237*sin(2*D-F)+.055413*sin(2*D-N+F)+.046271*sin(2*D-N-F))*wdRad;
  moon=wdHoriz(jd,atan2(sin(l)*cos(ep)-tan(b)*sin(ep),cos(l)),asin(sin(b)*cos(ep)+cos(b)*sin(ep)*sin(l)));moon.y-=.0165f*sqrtf(std::max(0.f,1-moon.y*moon.y));moon=norm(moon);
  double e=(l-L)/(2*3.14159265358979);ph=(float)(e-floor(e));}
static float wdH(int64_t i,int s){return (hash2((int)i,s*7919+13)>>8)/16777216.f;}
static float wdN(double t,int s){int64_t i=(int64_t)floor(t);float f=(float)(t-i);f=f*f*(3-2*f);return lerp(wdH(i,s),wdH(i+1,s),f);}
static float wdMon(const float*a,float doy){float x=doy/30.4375f-.5f+12;int i=(int)x;return lerp(a[i%12],a[(i+1)%12],x-i);}
static WdWx wdWxAt(double utc,int force){
  static const float Tm[12]={1,1.9f,5,9.9f,14.6f,18,20,19.4f,15.1f,10,5.2f,2.1f},Ta[12]={1.9f,2.6f,3.8f,5.2f,5.6f,5.6f,5.6f,5.5f,4.9f,3.6f,2.1f,1.7f},Cl[12]={.13f,.08f,.02f,-.03f,-.05f,-.05f,-.05f,-.06f,-.03f,.02f,.13f,.15f};
  double loc=utc+wdOff(utc),d=loc/86400;int64_t day=(int64_t)floor(d);float h=(float)((d-day)*24);int y,m,dd;wdCivil(day,y,m,dd);float doy=(float)(d-wdDays(y,1,1));
  float c=wdN(d*.62,1)*.52f+wdN(d*2.3,2)*.33f+wdN(d*9,3)*.15f+wdMon(Cl,doy),an=(wdN(d*.24,4)-.5f)*11+(wdN(d*.8,5)-.5f)*4; WdWx w{};
  w.cloud=smoothstep(.24f,.66f,c); float front=smoothstep(.58f,.76f,c),sh=smoothstep(.3f,.62f,wdN(d*13,6)); w.rain=front*(.25f+.75f*sh)*(.35f+.65f*wdN(d*31,7));
  w.wind=2+4.5f*wdN(d*1.4,8)+3*front+1.3f*wdN(d*20,9)+(doy<80||doy>310?1.2f:0); w.dir=(200+130*(wdN(d*.7,10)))*(float)wdRad;
  w.temp=wdMon(Tm,doy)+an+wdMon(Ta,doy)*cosf((h-15)*PI/12)*(1.25f-.8f*w.cloud)-front*1.5f;
  float hot=smoothstep(17,24,wdMon(Tm,doy)+an+3)*(wdH(day,11)>.55f?1:0),hs=16+4.5f*wdH(day,12); w.storm=hot*smoothstep(1.6f,.4f,fabsf(h-hs)); w.cloud=std::max(w.cloud,hot*smoothstep(4,1,fabsf(h-hs))*.96f); w.rain=std::max(w.rain,w.storm*(.6f+.4f*wdN(d*60,13))); w.wind+=w.storm*7; w.temp-=hot*(h>hs?4*smoothstep(0,1,h-hs):0);
  float sea=smoothstep(235,290,doy)*(1-smoothstep(335,365,doy)*.45f)+(doy<60?.4f:0); w.fog=std::min(1.f,sea)*smoothstep(.55f,.85f,wdH(day,14))*smoothstep(1.5f,5,h)*(1-smoothstep(8.5f,11.5f,h))*(1-front)*smoothstep(7,3.5f,w.wind)+w.rain*.06f;
  if(force==WX_LIVE){ w.cloud=.10f+.38f*w.cloud; w.storm=0; w.fog*=.12f; w.wind=std::min(w.wind,4.5f); w.rain=w.rain>.62f?(w.rain-.62f)*.45f:0; }   // live days stay calm and clear: the city is the subject, not the weather
  float q=.75f+.25f*wdN(d*40,18); switch(force){
    case WX_CLEAR:w.cloud=.06f+.1f*q;w.rain=w.fog=w.storm=0;w.wind=std::min(w.wind,4.f);break; case WX_CLOUDY:w.cloud=.45f+.12f*q;w.rain=w.fog=w.storm=0;break; case WX_OVERCAST:w.cloud=.97f;w.rain=w.storm=0;w.fog=.06f;break;
    case WX_DRIZZLE:w.cloud=.95f;w.rain=.26f*q;w.fog=.1f;w.storm=0;w.temp=std::max(w.temp,3.f);break; case WX_RAIN:w.cloud=1;w.rain=.78f*q;w.fog=.06f;w.storm=0;w.temp=std::max(w.temp,4.f);w.wind=std::max(w.wind,4.5f);break;
    case WX_STORM:w.cloud=1;w.rain=q;w.storm=1;w.fog=.1f;w.wind=std::max(w.wind,11.f);w.temp=std::max(w.temp,9.f);break; case WX_FOG:w.cloud=.7f;w.rain=w.storm=0;w.fog=.9f*q;w.wind=.8f;break;
    case WX_SNOW:w.cloud=.95f;w.rain=.72f*q;w.fog=.06f;w.storm=0;w.temp=std::min(w.temp,-1.5f);w.wind=std::min(w.wind,3.f);break; default:break;}
  float s=smoothstep(1.5f,.2f,w.temp); w.snow=w.rain*s; w.rain*=1-s; if(w.snow<.02f)w.snow=0; if(w.rain<.02f)w.rain=0; w.fog=saturate(w.fog); return w;}
static void wdGround(const WdWx&w,float el,float hrs,float&wet,float&sn){float sun=saturate(el/40)*(1-w.cloud*.8f),melt=std::max(0.f,w.temp)*.035f+w.rain*.22f+(w.temp>-3?sun*.1f:0);
  float dm=std::min(sn,melt*hrs); sn=saturate(sn-dm+w.snow*.17f*hrs*(w.temp<.8f?1:.4f)); float dry=.16f+sun*1.2f+w.wind*.035f+std::max(0.f,w.temp)*.018f; float tgt=saturate(w.rain*2.6f); if(tgt>wet)wet+=(tgt-wet)*(1-expf(-hrs*9)); else wet+=(tgt-wet)*(1-expf(-hrs*dry)); wet=saturate(wet+dm*1.5f);}
static float wdCurve(const uint8_t*a,float h){int i=(int)h%24;return lerp(a[i],a[(i+1)%24],h-floorf(h))*.01f;}
static void wdCompute(double utc,World&W){
  double loc=utc+wdOff(utc);int64_t day=(int64_t)floor(loc/86400);int y,m,d;wdCivil(day,y,m,d);float h=(float)((loc/86400-day)*24);W.year=y;W.month=m;W.day=d;W.wday=wdWday(day);W.hour=h;W.doy=(float)(day-wdDays(y,1,1))+h/24;
  wdAstro(utc,W.sun,W.moon,W.moonPhase);W.sunEl=asinf(clampf(W.sun.y,-1,1))/(float)wdRad;W.moonEl=asinf(clampf(W.moon.y,-1,1))/(float)wdRad;W.night=smoothstep(1,-7,W.sunEl);
  WdWx w=wdWxAt(utc,W.wx);W.cloud=w.cloud;W.rain=w.rain;W.snow=w.snow;W.fog=w.fog;W.wind=w.wind;W.tempC=w.temp;W.windDir={sinf(w.dir+PI),-cosf(w.dir+PI)};
  float q=W.doy;W.leaf=smoothstep(103,128,q)*(1-smoothstep(292,328,q));W.autumn=smoothstep(262,300,q)*(q<340);
  // photocells: dark clouds switch the lamps on a little earlier; a short flicker while they warm up
  float x=W.sunEl+W.cloud*-2.2f-W.fog*1.5f,on=smoothstep(-.6f,-2.4f,x);if(on>.02f&&on<.75f&&W.timeScale<20)on*=.55f+.45f*(wdH((int64_t)(loc*9),21)>.42f?1:0);W.lamps=on;
  static const uint8_t tw[24]={14,8,5,5,9,22,48,82,92,74,62,62,66,68,74,86,96,98,84,62,46,38,31,22},te[24]={30,24,17,12,9,9,12,18,28,42,56,64,68,66,64,64,64,62,58,50,44,40,38,34},
    pw[24]={14,8,5,3,3,9,28,58,72,56,54,62,76,74,68,76,86,95,92,78,60,46,34,22},pe[24]={44,38,30,22,15,10,9,12,22,40,60,76,84,88,90,90,86,80,74,68,62,58,56,50},
    ho[24]={30,16,8,5,4,8,26,44,38,24,18,16,17,17,18,24,38,58,74,84,88,84,70,50},of[24]={5,4,4,4,5,9,22,48,76,86,88,86,80,86,88,86,78,62,42,27,18,12,8,6},ni[24]={82,74,58,40,24,12,4,2,1,1,2,4,7,8,8,9,13,22,36,52,66,78,86,88};
  auto free=[&](int64_t z){int a,b,c;wdCivil(z,a,b,c);int wd=wdWday(z);return wd==0||(b==12&&c>=25&&c<=26)||(b==1&&c==1)||(b==5&&c==1)||(b==10&&c==3)?2:(wd==6||(b==12&&(c==24||c==31))?1:0);};
  int f=free(day),fn=free(day+1);bool eve=h>17&&fn>0,early=h<6&&f>0;W.traffic=wdCurve(f?te:tw,h);W.people=wdCurve(f?pe:pw,h);W.homes=wdCurve(ho,h);W.offices=wdCurve(of,h)*(f==2?.1f:f==1?.25f:1);W.nightlife=wdCurve(ni,h)*(eve||early?1:.5f);
  if(f==2)W.traffic*=.75f;if(m==12&&d==24&&h>14){float k=smoothstep(14,18,h);W.traffic*=1-.75f*k;W.people*=1-.62f*k;W.nightlife*=.45f;W.homes=std::max(W.homes,.95f*k*(h<23?1:.7f));}if(m==12&&d==25){W.traffic*=.5f;W.people*=.7f;}
  W.silvester=(m==12&&d==31&&h>=18)||(m==1&&d==1&&h<3);if(W.silvester){W.people=std::max(W.people,.85f);W.homes=.95f;W.nightlife=1;}if(m==5&&d==1&&h>11)W.people=1;
  W.people*=(1-.55f*std::max(W.rain,w.storm))*(1-.2f*W.snow)*(W.tempC<0?.85f:1)*(W.tempC>18&&W.tempC<30?1.15f:1);W.people=saturate(W.people);W.traffic=saturate(W.traffic*(1+.1f*W.rain));
  W.xmas=(m==11&&d>=24)||m==12||(m==1&&d<=6)?1:0;}
static void wdSpin(){wdWetG=0;wdSnowG=0;WdWx w;v3 s,mo;float p;for(int i=144;i>0;i--){double t=wdSim-i*1200.;w=wdWxAt(t,i<18?gWorld.wx:0);wdAstro(t,s,mo,p);wdGround(w,asinf(s.y)*57.3f,1/3.f,wdWetG,wdSnowG);}if(gWorld.wx==WX_SNOW)wdSnowG=std::max(wdSnowG,.82f);if(gWorld.wx==WX_RAIN||gWorld.wx==WX_STORM)wdWetG=1;}
void wdInit(){gWorld=World{};gWorld.live=true;gWorld.wx=WX_LIVE;gWorld.timeScale=1;wdSim=wdNow();wdGlide=1;wdSpin();wdCompute(wdSim,gWorld);gWorld.wet=wdWetG;gWorld.snowCover=wdSnowG;wdOk=true;}
static void wdGo(double t){double was=wdSim+wdGlideD*(1-smoothstep(0,1,wdGlide));wdFrom=gWorld;wdSim=t;double a=fmod((was+wdOff(was))-(t+wdOff(t)),86400);if(a>43200)a-=86400;if(a<-43200)a+=86400;wdGlideD=a;wdGlide=gShotMode?1:0;wdSpin();if(gShotMode){wdCompute(wdSim,gWorld);gWorld.wet=wdWetG;gWorld.snowCover=wdSnowG;}}
void wdSetLive(){if(!wdOk)wdInit();gWorld.live=true;gWorld.wx=WX_LIVE;gWorld.timeScale=1;wdGo(wdNow());}
void wdSet(float hour,int month,int day,int wx){if(!wdOk)wdInit();int y,m,d;double n=wdNow();wdCivil((int64_t)floor((n+wdOff(n))/86400),y,m,d);if(month<1||month>12)month=gWorld.month;if(day<1)day=gWorld.day;static const int ml[12]={31,28,31,30,31,30,31,31,30,31,30,31};int mx=ml[month-1]+(month==2&&y%4==0);if(day>mx)day=mx;
  gWorld.live=false;gWorld.wx=wx>=0&&wx<WX_COUNT?wx:0;if(gWorld.timeScale<=0)gWorld.timeScale=1;wdGo(wdToUtc(y,month,day,clampf(hour,0,23.9999f)));}
void wdStep(float dt){if(!wdOk)wdInit();World&W=gWorld;if(W.live){double n=wdNow();if(fabs(n-wdSim)>600&&wdGlide>=1)wdGo(n);wdSim=n;}else wdSim+=dt*W.timeScale;
  float g=1;double t=wdSim;if(wdGlide<1){wdGlide=std::min(1.f,wdGlide+dt/2.2f);g=smoothstep(0,1,wdGlide);t+=wdGlideD*(1-g);}
  float fl=W.lightning;wdCompute(t,W);WdWx cur=wdWxAt(wdSim,W.wx);wdGround(cur,W.sunEl,dt*(W.live?1:W.timeScale)/3600,wdWetG,wdSnowG);W.wet=wdWetG;W.snowCover=wdSnowG;
  if(g<1){const World&F=wdFrom;
#define WL(x) W.x=lerp(F.x,W.x,g)
    WL(cloud);WL(rain);WL(snow);WL(fog);WL(wind);WL(tempC);WL(wet);WL(snowCover);WL(leaf);WL(autumn);WL(traffic);WL(people);WL(homes);WL(offices);WL(nightlife);WL(xmas);
#undef WL
    W.windDir=norm(lerp(F.windDir,W.windDir,g));}
  // lightning: a doubled flash, thunder follows at the speed of sound
  float storm=cur.storm*W.rain;wdFlashT+=dt;if(storm>.3f&&(wdNextL-=dt)<0){wdNextL=wdR.r(5,17);wdFlash=wdR.r(.45f,1);wdFlashT=0;float km=wdR.r(.4f,3.2f);for(int i=0;i<4;i++)if(wdThunder[i]<0){wdThunder[i]=km*2.9f;wdThVol[i]=clampf(1.15f-km*.28f,.2f,1);break;}}
  fl=wdFlashT<.7f?wdFlash*(expf(-wdFlashT*16)+.8f*(wdFlashT>.13f?expf(-(wdFlashT-.13f)*9):0)):0;W.lightning=saturate(fl);
  for(int i=0;i<4;i++)if(wdThunder[i]>=0){wdThunder[i]-=dt;if(wdThunder[i]<0){wdThunder[i]=-1;auPlay(SN_THUNDER,wdThVol[i]);}}}
static int wdClass(const WdWx&w){return w.storm>.4f?WX_STORM:w.snow>.03f?WX_SNOW:w.rain>.3f?WX_RAIN:w.rain>.03f?WX_DRIZZLE:w.fog>.4f?WX_FOG:w.cloud>.82f?WX_OVERCAST:w.cloud>.3f?WX_CLOUDY:WX_CLEAR;}
void wdForecast(int ha,float&tc,int&wx){WdWx w=wdWxAt(wdSim+ha*3600.,gWorld.wx);tc=w.temp;wx=wdClass(w);}
void wdText(char*out,int n){static const char*wd[7]={"Sonntag","Montag","Dienstag","Mittwoch","Donnerstag","Freitag","Samstag"},*mo[12]={"Januar","Februar","März","April","Mai","Juni","Juli","August","September","Oktober","November","Dezember"};
  const World&W=gWorld;WdWx w=wdWxAt(wdSim,W.wx);bool nt=W.sunEl<-4,mn=W.moonEl>5&&W.moonPhase>.2f&&W.moonPhase<.8f,full=W.moonPhase>.46f&&W.moonPhase<.54f;const char*s="";
  switch(wdClass(w)){case WX_STORM:s="Gewitter über der Stadt";break;case WX_SNOW:s=W.snow>.6f?"dichtes Schneetreiben":W.snow>.3f?"Schnee fällt":"leichter Schnee";break;case WX_RAIN:s=W.wind>9?"Regen, vom Wind getrieben":w.rain>.65f?"kräftiger Regen":"Regen";break;case WX_DRIZZLE:s="Nieselregen";break;case WX_FOG:s=nt?"Nebel um die Laternen":"dichter Nebel";break;
    case WX_OVERCAST:s=W.month>=11||W.month<=2?(nt?"tiefe Wolken, Stadtlicht":"Berliner Grau"):"bedeckt";break;case WX_CLOUDY:s=nt?(mn?"Wolken vor dem Mond":"ziehende Wolken"):W.sunEl<8?"Abendlicht zwischen Wolken":"Sonne und Wolken";if(!nt&&W.sunEl<8&&W.hour<12)s="Morgenlicht zwischen Wolken";break;
    default:s=nt?(mn?(full?"klare Nacht, Vollmond":"klare Nacht, Mond"):"klare Nacht"):W.sunEl<0?(W.hour<12?"erstes Licht":"blaue Stunde"):W.sunEl<9?(W.hour<12?"goldener Morgen":"goldenes Licht"):W.tempC>27?"Sommerhitze":W.tempC<0?"klarer Frost":"Sonne";}
  if(W.wet>.5f&&w.rain<=.03f&&w.snow<=.03f&&w.cloud>.3f&&w.fog<.4f&&W.tempC>0)s=w.cloud>.82f?"nasse Straßen":"nasse Straßen, es klart auf";
  int tc=(int)lrintf(W.tempC);snprintf(out,n,"%s, %d. %s · %d:%02d · %d° %s",wd[W.wday],W.day,mo[W.month-1],(int)W.hour,(int)(W.hour*60)%60,tc,s);}
