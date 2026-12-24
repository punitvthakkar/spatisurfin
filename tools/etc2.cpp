// clang++ -std=c++20 -O3 -w tools/etc2.cpp -framework OpenGL -o etc2 && ./etc2 <dir with *_diff/_nor/_arm.bmp> <assets dir> [preview.bmp]
#include "../src/00_core.inc"
struct Img{int w=0,h=0;std::vector<uint8_t>p;void mk(int W,int H){w=W;h=H;p.assign(W*H*3,0);}uint8_t*at(int x,int y){return&p[(y*w+x)*3];}};
static Img rdBmp(const std::string&f){Img o;FILE*F=fopen(f.c_str(),"rb");if(!F){fprintf(stderr,"missing %s\n",f.c_str());exit(1);}fseek(F,0,SEEK_END);std::vector<uint8_t>b(ftell(F));rewind(F);fread(b.data(),1,b.size(),F);fclose(F);
  int off=*(int*)&b[10],w=*(int*)&b[18],h=*(int*)&b[22],bp=*(uint16_t*)&b[28]/8;bool up=h>0;h=abs(h);int st=(w*bp+3)&~3;o.mk(1024,1024);
  for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){int sx=x*w/1024,sy=y*h/1024;uint8_t*s=&b[off+(up?h-1-sy:sy)*st+sx*bp],*d=o.at(x,y);d[0]=s[2];d[1]=s[1];d[2]=s[0];}return o;}
static void wrBmp(const char*f,Img&m){int st=(m.w*3+3)&~3;std::vector<uint8_t>b(54+st*m.h);b[0]='B';b[1]='M';*(int*)&b[2]=b.size();*(int*)&b[10]=54;*(int*)&b[14]=40;*(int*)&b[18]=m.w;*(int*)&b[22]=-m.h;*(uint16_t*)&b[26]=1;*(uint16_t*)&b[28]=24;
  for(int y=0;y<m.h;y++)for(int x=0;x<m.w;x++){uint8_t*s=m.at(x,y),*d=&b[54+y*st+x*3];d[0]=s[2];d[1]=s[1];d[2]=s[0];}FILE*F=fopen(f,"wb");fwrite(b.data(),1,b.size(),F);fclose(F);}
static Img half(Img&a){Img o;o.mk(std::max(1,a.w/2),std::max(1,a.h/2));for(int y=0;y<o.h;y++)for(int x=0;x<o.w;x++)for(int c=0;c<3;c++)o.at(x,y)[c]=(a.at(x*2,y*2)[c]+a.at(x*2+1,y*2)[c]+a.at(x*2,y*2+1)[c]+a.at(x*2+1,y*2+1)[c]+2)/4;return o;}
static const int MT[8][2]={{2,8},{5,17},{9,29},{13,42},{18,60},{24,80},{33,106},{47,183}};
static inline int cl(int v){return v<0?0:v>255?255:v;}
// best table + selectors for 8 pixels around a base colour
static int sub(const uint8_t px[16][3],const int*ix,const int*b,int&tab,uint8_t*sel){int best=1<<30;for(int t=0;t<8;t++){int m[4]={MT[t][0],MT[t][1],-MT[t][0],-MT[t][1]},e=0;uint8_t s[8];int pc[4][3];for(int k=0;k<4;k++)for(int c=0;c<3;c++)pc[k][c]=cl(b[c]+m[k]);
    for(int i=0;i<8&&e<best;i++){const uint8_t*p=px[ix[i]];int be=1<<30;for(int k=0;k<4;k++){int r=p[0]-pc[k][0],g=p[1]-pc[k][1],l=p[2]-pc[k][2],d=r*r*3+g*g*5+l*l*2;if(d<be){be=d;s[i]=k;}}e+=be;}
    if(e<best){best=e;tab=t;memcpy(sel,s,8);}}return best;}
static void enc(const uint8_t px[16][3],uint8_t*out){   // px in column-major order: index = x*4+y
  static const int IX[2][2][8]={{{0,1,2,3,4,5,6,7},{8,9,10,11,12,13,14,15}},{{0,1,4,5,8,9,12,13},{2,3,6,7,10,11,14,15}}};int best=1<<30;
  for(int fl=0;fl<2;fl++){float av[2][3]={};for(int s=0;s<2;s++)for(int i=0;i<8;i++)for(int c=0;c<3;c++)av[s][c]+=px[IX[fl][s][i]][c]/8.f;
    int q5[2][3],b[2][3];bool df=true;for(int c=0;c<3;c++){for(int s=0;s<2;s++)q5[s][c]=(int)lrintf(av[s][c]*31/255);int d=q5[1][c]-q5[0][c];if(d<-4||d>3)df=false;}
    int q4[2][3];for(int s=0;s<2;s++)for(int c=0;c<3;c++){if(df)b[s][c]=q5[s][c]<<3|q5[s][c]>>2;else{q4[s][c]=(int)lrintf(av[s][c]*15/255);b[s][c]=q4[s][c]*17;}}
    int t[2];uint8_t se[2][8];int e=sub(px,IX[fl][0],b[0],t[0],se[0]);if(e<best)e+=sub(px,IX[fl][1],b[1],t[1],se[1]);if(e>=best)continue;best=e;
    for(int c=0;c<3;c++)out[c]=df?q5[0][c]<<3|((q5[1][c]-q5[0][c])&7):q4[0][c]<<4|q4[1][c];out[3]=t[0]<<5|t[1]<<2|(df?2:0)|fl;
    uint32_t bits=0;for(int s=0;s<2;s++)for(int i=0;i<8;i++){int p=IX[fl][s][i],k=se[s][i];bits|=(uint32_t)(k&1)<<p|(uint32_t)(k>>1)<<(p+16);}out[4]=bits>>24;out[5]=bits>>16;out[6]=bits>>8;out[7]=bits;}}
static void dec(const uint8_t*in,uint8_t px[16][3]){int b[2][3];bool df=in[3]&2,fl=in[3]&1;for(int c=0;c<3;c++){if(df){int a=in[c]>>3,d=in[c]&7;if(d>3)d-=8;int e=a+d;b[0][c]=a<<3|a>>2;b[1][c]=e<<3|e>>2;}else{b[0][c]=(in[c]>>4)*17;b[1][c]=(in[c]&15)*17;}}
  int t[2]={in[3]>>5,in[3]>>2&7};uint32_t bi=in[4]<<24|in[5]<<16|in[6]<<8|in[7];for(int p=0;p<16;p++){int x=p/4,y=p%4,s=fl?y>1:x>1,k=(bi>>p&1)|(bi>>(p+16)&1)<<1,m=MT[t[s]][k&1]*(k&2?-1:1);for(int c=0;c<3;c++)px[p][c]=cl(b[s][c]+m);}}
static std::vector<uint8_t> encImg(Img&m){int bw=std::max(1,m.w/4),bh=std::max(1,m.h/4);std::vector<uint8_t>o(bw*bh*8);for(int by=0;by<bh;by++)for(int bx=0;bx<bw;bx++){uint8_t px[16][3];for(int i=0;i<16;i++)memcpy(px[i],m.at(std::min(m.w-1,bx*4+i/4),std::min(m.h-1,by*4+i%4)),3);enc(px,&o[(by*bw+bx)*8]);}return o;}
// ---- painter for the signs atlas ----
static Img S;static const int SS=2;static int CX,CY,CW=128;typedef uint32_t U;
static void px(float x,float y,U c,float a=1){int X=(int)(x*SS),Y=(int)(y*SS);if(X<SS||Y<SS||X>=(CW-1)*SS||Y>=(CW-1)*SS||a<=0)return;uint8_t*d=S.at(CX*SS+X,CY*SS+Y);a=saturate(a);for(int k=0;k<3;k++)d[k]=(uint8_t)lerp(d[k],(c>>(16-8*k))&255,a);}
template<class F>static void shape(U c,F f){for(int j=SS;j<(CW-1)*SS;j++)for(int i=SS;i<(CW-1)*SS;i++){v2 p{(i+.5f)/SS,(j+.5f)/SS};float d=f(p);if(d<0)px(p.x,p.y,c);}}
static float sdSeg(v2 p,v2 a,v2 b){v2 q=p-a,e=b-a;return len(q-e*saturate(dot(q,e)/std::max(1e-4f,dot(e,e))));}
static void disc(float x,float y,float r,U c){shape(c,[=](v2 p){return len(p-v2{x,y})-r;});}
static void rect(float x0,float y0,float x1,float y1,U c){shape(c,[=](v2 p){return p.x>x0&&p.x<x1&&p.y>y0&&p.y<y1?-1.f:1.f;});}
static void line(float x0,float y0,float x1,float y1,float w,U c){shape(c,[=](v2 p){return sdSeg(p,{x0,y0},{x1,y1})-w;});}
static void ngon(float x,float y,float r,int n,float rot,U c){shape(c,[=](v2 p){v2 q=p-v2{x,y};float m=-1e9;for(int i=0;i<n;i++){float a=rot+2*PI*i/n;m=std::max(m,q.x*cosf(a)+q.y*sinf(a)-r);}return m;});}

// stroke letters on a 4 x 6 grid (pairs of digits x y, space = new stroke)
static const char*GL_(int c){static const char*L[26]={"062046 1434","06003041423303 3344453606","41301001051636 3645","06002042442606","40000646 0333","400006 0333","413010010516364543 4323","0006 4046 0343","2026","4045361605","0006 400346","000646","0600234046","06004640","103041453616050110","06003041423303","103041453616050110 2446","06003041423303 2346","413010010213334445361605","0040 2026","000516364540","002640","0016233640","0046 4006","002340 2326","00400646"};
  static const char*D[10]={"103041453616050110","112026 1636","011030414206 0646","0040234445361605","3633 300444","400003334445361605","401001051636454433 3303","004016","130201103041423313040516364544 4433","433302011030414536"};if(c>='a'&&c<='z')c-=32;if(c>='A'&&c<='Z')return L[c-'A'];if(c>='0'&&c<='9')return D[c-'0'];switch(c){case'!':return"2024 2626";case'?':return"0110304142332324 2626";case'.':return"2626";case':':return"2222 2525";case'-':return"0343";case'+':return"0343 2145";case'%':return"4006 0101 4545";}return"";}
struct Ltr{std::vector<v2> a,b;float ox,oy,sc,rot,sl;};   // segments
static float sdL(const Ltr&l,v2 p){v2 q=p-v2{l.ox,l.oy};float c=cosf(l.rot),s=sinf(l.rot);q={(q.x*c+q.y*s)/l.sc,(-q.x*s+q.y*c)/l.sc};q.x+=q.y*l.sl;float d=1e9;for(size_t i=0;i<l.a.size();i++)d=std::min(d,sdSeg(q,l.a[i],l.b[i]));return d*l.sc;}
static std::vector<Ltr> lay(const char*s,float cx,float cy,float sc,float adv,float slant,Rng*r,float jit){std::vector<Ltr>o;std::vector<int>g;std::vector<int>um;while(*s){int c=(uint8_t)*s++,u=0;if(c==0xC3){int d=(uint8_t)*s++;u=1;c=d==0x84||d==0xA4?'A':d==0x96||d==0xB6?'O':d==0x9C||d==0xBC?'U':'S';if(c=='S')u=0;}g.push_back(c);um.push_back(u);}float x=cx-((g.size()-1)*adv*.5f+0)*sc;
  for(size_t i=0;i<g.size();i++){Ltr l;const char*t=GL_(g[i]);v2 pv{};bool h=false;auto P=[&](v2 q){v2 k=q-v2{2,3};if(h){l.a.push_back(pv);l.b.push_back(k);}pv=k;h=true;};v2 lp{};bool lh=false;
      for(;*t;){if(*t==' '){t++;h=false;continue;}v2 q{float(t[0]-'0'),float(t[1]-'0')};t+=2;P(q);if(!*t||*t==' '){if(l.a.empty()||0){}l.a.push_back(pv);l.b.push_back(pv);}}
      if(um[i]){l.a.push_back({-1,-4.4f});l.b.push_back({-1,-4.4f});l.a.push_back({1,-4.4f});l.b.push_back({1,-4.4f});}
      l.ox=x+i*adv*sc;l.oy=cy+(r?r->r(-jit,jit)*sc:0);l.sc=sc*(r?r->r(.92f,1.14f):1);l.rot=r?r->r(-.13f,.13f)*jit:0;l.sl=slant;o.push_back(l);}return o;}
static U mixc(U a,U b,float t){t=saturate(t);U o=0;for(int k=0;k<24;k+=8)o|=(U)lerp((a>>k)&255,(b>>k)&255,t)<<k;return o;}
template<class F>static void each(F f){for(int j=SS;j<(CW-1)*SS;j++)for(int i=SS;i<(CW-1)*SS;i++)f(v2{(i+.5f)/SS,(j+.5f)/SS});}
static float nz(float x,float y){int X=(int)floorf(x),Y=(int)floorf(y);float u=x-X,v=y-Y;u=u*u*(3-2*u);v=v*v*(3-2*v);auto h=[](int a,int b){return(hash2(a,b)&1023)/1023.f;};return lerp(lerp(h(X,Y),h(X+1,Y),u),lerp(h(X,Y+1),h(X+1,Y+1),u),v);}
static float fbm(float x,float y){return nz(x,y)*.5f+nz(x*2.1f,y*2.1f)*.3f+nz(x*4.3f,y*4.3f)*.2f;}
static void text(const char*s,float cx,float cy,float sc,U c,float bold=0,float slant=0,float=0){auto L=lay(s,cx,cy,sc*1.05f,5.5f,slant,nullptr,0);float w=sc*.42f+bold*.75f;for(auto&l:L)each([&](v2 p){if(fabsf(p.x-l.ox)>sc*6||fabsf(p.y-l.oy)>sc*7)return;float d=sdL(l,p)-w;px(p.x,p.y,c,.5f-d*SS);});}
static void drips(std::vector<Ltr>&L,Rng&r,U c,float w,int n){for(int i=0;i<n;i++){Ltr&l=L[r.i((int)L.size())];float x=l.ox+r.r(-1.8f,1.8f)*l.sc,y=l.oy+l.sc*2.6f,e=y+r.r(6,24);each([&](v2 p){float d=sdSeg(p,{x,y},{x,e})-w*(p.y>e-2?1.35f:1);px(p.x,p.y,c,(.5f-d*SS)*.9f);});}}
static void graf(int c){Rng r{(uint32_t)c*7919u+77};for(int i=0;i<9;i++)r.f();
  static const U P[][3]={{0xd9327a,0xf4a8c8,0x2a1030},{0x2f8fc4,0xa8def0,0x101c30},{0xe0b420,0xf6ecb0,0x28200e},{0xc8ccd0,0xf4f6f6,0x18181c},{0x3f9a4c,0xc2e08a,0x10200f},{0xd05020,0xf2c060,0x24100c},{0x6a3fa8,0xd8a8ec,0x160c26},{0xb8bcc2,0xe8ecee,0x781c22},{0x30a89a,0xc0f0dc,0x0e2024}};
  static const char*W[]={"KREW","KOTTI","36","BESK","SPREE","U8","OSER","ROLLO","FUX","KRAK","TOYS","1UPPA","MITTE","GOZE","NEKO","RAGE","KIEZ","SLEK","BÄR","EMOK","DIZE","ORKA","SKATE","AKUT"};
  const U*p=P[(c*4+1)%9];U ink=p[2];int kind=c&3;const char*w=W[(c*5+3)%24];int n=0;for(const char*q=w;*q;q++)if((*q&0xC0)!=0x80)n++;
  if(kind<2){float adv=3.9f,sc=std::min(11.f,104.f/((n-1)*adv+6.2f));auto L=lay(w,64,60,sc,adv,.1f,&r,.75f);float R=sc*(kind?.74f:.64f);
    for(int i=0;i<5;i++){float x=r.r(20,108),y=r.r(44,80),q=r.r(12,24);U bc=P[(c+5)%9][0];each([&](v2 v){float d=len((v-v2{x,y})*v2{1,1}.x)-q+7*fbm(v.x*.12f+c,v.y*.12f);px(v.x,v.y,bc,(.3f-d*.22f)*(.55f+.45f*nz(v.x*1.7f,v.y*1.7f)));});}
    auto wob=[&](v2 v){return v2{v.x+3*(nz(v.x*.05f+c,v.y*.05f)-.5f),v.y+4*(nz(v.x*.05f+9,v.y*.05f+c)-.5f)};};
    drips(L,r,ink,1.1f,3);
    each([&](v2 v){v2 q=wob(v);float d=1e9;for(auto&l:L)d=std::min(d,std::min(sdL(l,q),sdL(l,q-v2{2,2.5f})));px(v.x,v.y,p[1],.5f-(d-R-sc*.62f-2)*1.2f);});         // outer glow line
    each([&](v2 v){v2 q=wob(v);float d=1e9;for(int k=0;k<=5;k++)for(auto&l:L)d=std::min(d,sdL(l,q-v2{k*.9f,k*1.1f}));px(v.x,v.y,ink,.5f-(d-R-sc*.3f)*SS);});       // block shadow + outline
    for(auto&l:L)each([&](v2 v){v2 q=wob(v);if(fabsf(q.x-l.ox)>sc*6||fabsf(q.y-l.oy)>sc*8)return;float d=sdL(l,q);px(v.x,v.y,ink,.5f-(d-R-sc*.22f)*SS);float t=(v.y-l.oy)/(sc*7)+.5f+.35f*(fbm(v.x*.09f,v.y*.09f+c)-.5f);U f=mixc(p[1],p[0],smoothstep(.15f,.75f,t));if(kind)f=mixc(f,ink,.16f*(fmodf(v.x+v.y,5)<1.2f&&t>.6f));f=mixc(f,0,.16f*nz(v.x*2.3f,v.y*2.3f));px(v.x,v.y,f,.5f-(d-R)*SS);
        float hl=sdL(l,q+v2{R*.5f,R*.55f});px(v.x,v.y,0xf6f4ee,(d<R*.8f&&hl<R*.52f&&hl>R*.32f&&nz(v.x*.15f,v.y*.15f+c)>.45f)?.9f:0);});
    drips(L,r,p[0],.8f,3);text(W[(c*7+2)%24],r.r(34,94),112,1.3f,ink,.3f,.35f);}
  else if(kind==2){U col=(c>>2)%3==0?0xe6e6e2:(c>>2)%3==1?0x2c2c34:p[0];auto L=lay(w,62,54,std::min(10.f,92.f/((n-1)*3.3f+5)),3.3f,.38f,&r,1.1f);   // hand tag, marker: varying width, flourishes
    each([&](v2 v){v2 q{v.x+7*(nz(v.x*.045f+c,v.y*.045f)-.5f),v.y+7*(nz(v.x*.045f+3,v.y*.045f+c)-.5f)};float d=1e9;for(auto&l:L)d=std::min(d,sdL(l,q));d=std::min(d,fabsf(q.y-92-10*sinf(q.x*.045f+c))+(q.x<14||q.x>108?9:0));float t=1.5f+1.5f*nz(q.x*.08f,q.y*.08f+c);px(v.x,v.y,col,(.5f-(d-t)*1.1f)*(.72f+.28f*nz(v.x*1.9f,v.y*1.9f)));});
    drips(L,r,col,.8f,5);for(int k=0;k<3;k++)disc(100+k*7,28-k*2,2,col);}
  else{int k=(c>>2)%4;float s=k*3.1f+c;if(k&1){   // several layers of small tags and stickers
      for(int i=0;i<7;i++){U q=i%3==0?0xdcdcd6:i%3==1?0x26262e:P[(c+i)%9][0];const char*z=W[(c+i*5)%24];auto L=lay(z,r.r(34,94),r.r(20,108),r.r(2.2f,4.6f),3.4f,r.r(.1f,.5f),&r,1);float w0=r.r(.9f,1.7f);each([&](v2 v){float d=1e9;for(auto&l:L)if(fabsf(v.x-l.ox)<30)d=std::min(d,sdL(l,v));px(v.x,v.y,q,(.5f-(d-w0)*1.3f)*.88f);});if(i<3)drips(L,r,q,.7f,2);}
      rect(22,74,58,96,0xe8e4da);rect(24,76,56,82,0xb02028);text("HALLO",40,89,1.f,0x222222,.2f);disc(96,40,13,0xe4e0d4);disc(96,40,11,0x2a6048);text("SO36",96,40,1.f,0xf0ece0,.2f);}
    else{   // stencil bear / paste-up
      U q=k?0x22222a:0xa82430;auto E=[&](float x,float y,float a,float b,U cc){each([&](v2 v){float d=(len(v2{(v.x-x)/a,(v.y-y)/b})-1)*std::min(a,b);px(v.x,v.y,cc,(.5f-d*.9f)*(nz(v.x*.6f+s,v.y*.6f)>.17f?1:.35f));});};
      if(k==0){rect(18,10,110,118,0xd8d2c4);}E(40,34,12,12,q);E(88,34,12,12,q);E(64,60,38,34,q);E(64,100,30,18,q);U l=k?0xc8c8c4:0xd8d2c4;E(50,52,5,4,l);E(78,52,5,4,l);E(64,72,15,11,l);E(64,67,6,4,q);line(64,70,64,78,1.2f,q);line(64,78,57,81,1.2f,q);line(64,78,71,81,1.2f,q);text("BERLIN",64,109,1.8f,l,.4f);}}}
static void wear(int c,bool poster){Rng r{(uint32_t)c*997u+3};float a=c*13.7f;each([&](v2 v){uint8_t*d=S.at(CX*SS+(int)(v.x*SS),CY*SS+(int)(v.y*SS));if(d[0]+d[1]+d[2]<20)return;float n=fbm(v.x*.07f+a,v.y*.07f),f=nz(v.x*1.3f+a,v.y*1.3f),k=poster?.8f+.22f*n+.07f*(f-.5f):.86f+.14f*n;float g=(d[0]+d[1]+d[2])/3.f,add=0;
    if(poster){float w=fabsf(fbm(v.x*.035f+a,v.y*.05f+3)-.5f);if(w<.012f)k*=1.18f;else if(w<.03f)k*=.86f;float e=std::min(std::min(v.x-7,121-v.x),std::min(v.y-3,125-v.y)),tr=fbm(v.x*.11f+a,v.y*.11f+7);if(e<tr*13-6.5f){d[0]=d[1]=d[2]=0;return;}if(e<tr*13-5){d[0]=205;d[1]=200;d[2]=190;return;}if(tr>.76f){d[0]=188;d[1]=182;d[2]=170;return;}add=9;}
    for(int q=0;q<3;q++)d[q]=(uint8_t)clampf(lerp(d[q],g,poster?.26f:.12f)*k+add,8,255);});}
// ---- shop products: 4x4 cells of 256 units, lit from the upper left ----
static void lit(float x,float y,U c,float nx,float gl){float s=.38f+.68f*sqrtf(std::max(0.f,1-nx*nx))-.14f*nx;U o=0;for(int k=0;k<24;k+=8)o|=(U)clampf(((c>>k)&255)*s+gl*255*expf(-90*(nx+.48f)*(nx+.48f))+gl*90*expf(-160*(nx-.7f)*(nx-.7f)),0,255)<<k;px(x,y,o);}
static const char*BR[]={"KIEZ","SPREE","MATE","KOTTI","FUX","NORD","BÄR","ALEX","PANKE","LIMO","OSTEN","HOPFEN"};
static void bottle(float x,float b,float w,float h,U gl,U lb,U cap,int br,bool wine=false){float R=w/2;each([&](v2 v){float t=(b-v.y)/h,dx=v.x-x;if(t<0||t>1||fabsf(dx)>R)return;float sh=wine?.62f:.55f,nk=wine?.8f:.84f,r=t<sh?1:t<nk?lerp(1,.36f,smoothstep(sh,nk,t)):.36f;if(t>.94f)r=.42f;if(t<.02f)r=.93f;r*=R;if(fabsf(dx)>r)return;float n=dx/r;U c=t>.94f||(wine&&t>.8f)?cap:gl;bool L=t>.14f&&t<(wine?.46f:.44f);if(L){c=lb;if(t<.18f||t>.40f)c=mixc(lb,0x101010,.55f);}else if(!wine&&t>.68f&&t<.78f)c=lb;else if(t<.62f)c=mixc(c,0xffffff,.10f*nz(v.x*.4f,v.y*.1f));lit(v.x,v.y,c,n,L?.12f:.62f);});
  int l=fontLen(BR[br%12]);text(BR[br%12],x,b-h*.29f,std::min(w*.8f/(l*5.5f),2.4f),(lb&0xff00)>0x9000?0x1c1c1c:0xf4f0e4,.12f);}
static void can(float x,float b,float w,float h,U c,U c2,int br){float R=w/2;each([&](v2 v){float t=(b-v.y)/h,dx=v.x-x;if(t<0||t>1)return;float r=R*(t>.93f?.86f:t<.05f?.88f:1);if(fabsf(dx)>r)return;U q=t>.93f||t<.05f?0xb8bcc0:(t<.38f+.12f*sinf(dx*.22f+br))?c2:c;lit(v.x,v.y,q,dx/r,.5f);});int l=fontLen(BR[br%12]);text(BR[br%12],x,b-h*.62f,std::min(w*.82f/(l*5.5f),2.6f),0xf6f4ee,.25f);disc(x,b-h*.28f,w*.14f,mixc(c,0xffffff,.55f));}
static void bag(float x,float b,float w,float h,U c,int br,Rng&r){float s=r.r(0,99);each([&](v2 v){float t=(b-v.y)/h,dx=(v.x-x)/(w/2);if(t<0||t>1)return;float e=.93f+.05f*sinf(t*PI)-(t>.93f||t<.07f?.03f:0);if(fabsf(dx)>e)return;float cr=fbm(v.x*.09f+s,v.y*.06f),cx=fbm(v.x*.09f+s+.35f,v.y*.06f+.25f);float g=clampf(1+(cr-cx)*1.7f,.72f,1.4f);U q=t>.93f||t<.07f?mixc(c,0xdddddd,.35f+.25f*(fmodf(v.x,2)<1)):c;if(t>.1f&&t<.42f)q=mixc(q,0xe8b040,smoothstep(.75f,.35f,len(v2{dx*1.1f,(t-.26f)*6})));float n=dx*.75f;U o=0;for(int k=0;k<24;k+=8)o|=(U)clampf(((q>>k)&255)*(.55f+.5f*sqrtf(1-n*n))*g+70*std::max(0.f,g-1.25f),0,255)<<k;px(v.x,v.y,o);});
  for(int i=0;i<7;i++){float a=r.r(-.3f,.3f)*w,y=b-h*r.r(.16f,.36f);U q=mixc(0xf0c050,0xc88020,r.f());each([&](v2 v){float d=len(v2{(v.x-x-a)/(w*.13f),(v.y-y)/(h*.055f)});px(v.x,v.y,mixc(q,0x7a4a10,d*d*.5f),(1-d)*8);});}
  int l=fontLen(BR[br%12]);text(BR[br%12],x,b-h*.66f,w*.82f/(l*5.5f),0x101014,.9f);text(BR[br%12],x-.8f,b-h*.66f-1,w*.82f/(l*5.5f),0xfaf6e8,.35f);text(br&1?"PAPRIKA":"SALZ",x,b-h*.5f,w*.012f,0xfaf6e8,.1f);}
static void pack(float x0,float y0,float x1,float y1,U c,int br,bool txt=true){each([&](v2 v){if(v.x<x0||v.x>x1||v.y<y0||v.y>y1)return;float u=(v.x-x0)/(x1-x0),t=(v.y-y0)/(y1-y0);U q=mixc(c,0xffffff,.16f*(1-t)+.12f*smoothstep(.06f,0,fabsf(u-.25f-t*.1f)));if(v.y-y0<1.2f||v.x-x0<.8f)q=mixc(q,0xffffff,.4f);if(y1-v.y<1.5f||x1-v.x<1.f)q=mixc(q,0,.5f);px(v.x,v.y,q);});if(txt){int l=fontLen(BR[br%12]);text(BR[br%12],(x0+x1)/2,(y0+y1)/2,std::min((x1-x0)*.82f/(l*5.5f),(y1-y0)*.085f),0xfaf4e6,.35f);}}
static void products(){S.mk(1024*SS,1024*SS);CW=256;static const U Q[]={0xb01e28,0x1d5a9c,0x2c7a40,0xd89018,0x702c7c,0xe0d8c4,0x1c8a90,0xc04c80,0x30343c,0xd8602c};
  for(int c=0;c<16;c++){CX=(c&3)*256;CY=(c>>2)*256;Rng r{(uint32_t)c*7717u+9};r.f();bool cold=c<6||c==13;each([&](v2 v){float t=v.y/256;px(v.x,v.y,mixc(cold?0x38444c:0x2c2620,0x0e0e10,.35f+.5f*fabsf(t-.5f)));});
    int rows=c==11?5:c==8?5:(c==6||c==7||c==9||c==10||c==12)?2:c==3?2:3;float H=256.f/rows;
    for(int s=0;s<rows;s++){float b=(s+1)*H-13;   // back row first, darker, then the front row
      for(int bk=1;bk>=0;bk--){float y=b-bk*5;if(c==11){for(float x=4;x<250;x+=17){U q=Q[r.i(10)];pack(x,y-34,x+15,y,q,r.i(12),false);rect(x+1,y-14,x+14,y-1,0xe4e0d8);rect(x+2,y-12,x+13,y-7,0x30302e);rect(x+2,y-5,x+11,y-4,0x605c58);text(BR[(int)(x/17)%12],x+7.5f,y-26,.45f,0xf4f0e4,.1f);}if(bk)continue;}
        else if(c==8){for(float x=4;x<232;){float w=r.r(26,40);pack(x,y-r.r(26,35),x+w-1.5f,y,Q[r.i(10)],r.i(12));x+=w;}}
        else if(c==10){for(float x=6;x<230;x+=49){if(bk)continue;U q=Q[r.i(10)];pack(x,y-104,x+46,y,q,0,false);float sx=r.r(0,50);each([&](v2 v){if(v.x<x+2||v.x>x+44||v.y<y-82||v.y>y-8)return;float n=fbm(v.x*.06f+sx,v.y*.05f);px(v.x,v.y,mixc(mixc(q,0xe8dcc8,n),0x1c2030,smoothstep(.5f,1,(v.y-y+82)/90)));});each([&](v2 v){float d=len(v2{(v.x-x-23)/11,(v.y-y+52)/14});px(v.x,v.y,mixc(0xd8a888,0x8a5a44,saturate(d*.7f+(v.x-x-23)*.03f)),(1-d)*9);d=len(v2{(v.x-x-23)/22,(v.y-y+16)/20});px(v.x,v.y,mixc(q,0x181820,.5f),(1-d)*9);d=len(v2{(v.x-x-23)/12.5f,(v.y-y+60)/10});px(v.x,v.y,0x2c1c14,v.y<y-58?(1-d)*9:0);});text(BR[(int)(x/49+s*5)%12],x+23,y-93,1.35f,0xfaf6ea,.5f);for(int k=0;k<4;k++)rect(x+4,y-26+k*4,x+r.r(20,40),y-24.6f+k*4,0xe8e4d8);}}
        else if(c==12){for(int k=0;k<3;k++){float x0=4+k*84.f;static const U fr[]={0xd87818,0xc02820,0xd8c030,0x6a9a28,0x582c60,0xd09848};U q=fr[(k+s*3)%6];if(bk){rect(x0,b-52,x0+80,b,0x1a1410);for(int i=0;i<46;i++){float x=x0+8+r.f()*64,yy=b-22-r.f()*(36-i*.55f)+i*.25f,R=r.r(8,10);U z=mixc(q,0x60a030,r.f()*.18f);each([&](v2 v){float d=len(v-v2{x,yy})/R;if(d>1)return;float n=std::max(0.f,1-len(v-v2{x-R*.35f,yy-R*.4f})/R);U o=mixc(mixc(z,0x100804,d*d*.65f),0xffffff,n*n*.5f);px(v.x,v.y,o);});}}else{for(int i=0;i<2;i++)pack(x0,b-20+i*10,x0+80,b-11+i*10,0x8a6238,0,false);}}}
        else if(c==6||c==7||c==9){float w=c==9?38:58;for(float x=w/2+3-bk*w*.3f;x<256;x+=w+2)bag(x,y,w,c==9?74:H-24-bk*4,Q[r.i(9)],r.i(12),r);}
        else if(c==4||c==5||c==14){float w=c==14?34:26;int k=r.i(5);for(float x=w/2+2+bk*w*.5f;x<254;x+=w+1){int q=((int)(x/(w*2.9f))+k+s*3)%9;can(x,y,w,c==14?46:H-26,Q[q],Q[(q+5)%9],q+s*4);}}
        else if(c==15){for(float x=30;x<250;x+=62){U q=mixc(0xc88a48,0xa86428,r.f());each([&](v2 v){float d=len(v2{(v.x-x)/29,(v.y-y+18)/19});if(d>1)return;float cut=fabsf(fmodf(v.x-x+(v.y-y)*.5f+90,15)-7);U o=mixc(q,0x3a1c08,d*d*.6f);if(cut<1.7f&&v.y<y-14)o=0xe8c890;px(v.x,v.y,mixc(o,0xffffff,.08f*nz(v.x,v.y)));});}}
        else{bool wine=c==3;float w=wine?32:c==13?30:27;int k=r.i(6);for(float x=w/2+2+bk*w*.5f;x<254;x+=w+1){int g=(int)(x/(w*2.7f))+k+s*2;static const U gm[]={0xc87a20,0xd8c060,0xc03428,0x60a838,0xd8e0e0,0xe08020};U gl=c==0?(g%4==3?0x1e4a24:0x54290e):c==1?0xb87c28:c==2?gm[g%6]:c==3?(g%3==0?0x18301a:g%3==1?0xc8d0d0:0x8a4a18):c==13?0x9cc4d8:0x54290e;bottle(x,y,w,H-22,gl,c==1?0x204a90:Q[(g*3+c)%10],Q[(g*5+2)%9],g+c,wine);}}
      }
      rect(0,b,256,b+3,0xa8acae);each([&](v2 v){if(v.y>b+3&&v.y<b+13)px(v.x,v.y,mixc(0xc8ccce,0x70767a,(v.y-b-3)/10));});for(float x=14;x<250;x+=r.r(30,52)){rect(x,b+3.5f,x+20,b+12,0xf2eee0);char t[8];snprintf(t,8,"%d.%d9",1+r.i(3),r.i(9));text(t,x+10,b+8,.75f,0xa81820,.15f);}
      each([&](v2 v){float d=v.y-(b+13);if(d>0&&d<22&&s<rows-1){uint8_t*q=S.at(CX*SS+(int)(v.x*SS),CY*SS+(int)(v.y*SS));for(int k=0;k<3;k++)q[k]*=.45f+.55f*d/22;}});}}
  CW=128;}
static void man(U c,bool go){if(go){disc(66,26,13,c);rect(44,14,86,20,c);rect(54,6,80,16,c);line(64,46,62,76,12,c);line(66,46,98,58,5,c);line(60,46,34,64,5,c);line(66,80,92,112,7,c);line(58,80,34,112,7,c);}
  else{disc(64,28,13,c);rect(42,16,86,22,c);rect(52,8,76,18,c);line(64,50,64,80,13,c);line(14,52,114,52,6,c);line(56,84,56,116,7,c);line(72,84,72,116,7,c);}}
static void paint(){S.mk(1024*SS,1024*SS);const U Wt=0xf4f4f0,Rd=0xd01c24,Bl=0x1550a8,K=0x1a1a1e;for(int c=0;c<64;c++){CX=(c&7)*128;CY=(c>>3)*128;Rng r{(uint32_t)c*31337u+5};r.f();
  if(c<32){graf(c);continue;}switch(c){
  case 32:ngon(64,64,60,8,PI/8,Wt);ngon(64,64,56,8,PI/8,Rd);text("STOP",64,64,4.4f,Wt,.8f);break; case 33:disc(64,64,61,Wt);disc(64,64,58,Rd);rect(20,52,108,76,Wt);break;
  case 34:rect(4,4,124,124,Wt);rect(8,8,120,120,Bl);text("P",64,64,13,Wt,1.5f);break; case 35:rect(4,4,124,124,Wt);disc(64,58,46,Rd);disc(64,58,36,Wt);text("30",64,58,6,K,1);text("ZONE",64,114,2,K,.4f);break;
  case 36:ngon(64,46,37,3,-PI/2,Rd);ngon(64,46,23,3,-PI/2,Wt);break; case 37:rect(4,4,124,124,Wt);rect(8,8,120,120,Bl);ngon(64,76,26,3,PI/2,Wt);disc(66,54,5,K);line(66,62,62,78,4,K);line(62,78,54,94,2.5f,K);line(62,78,74,94,2.5f,K);line(66,64,78,72,2,K);for(int i=0;i<4;i++)rect(38+i*14,97,46+i*14,101,K);break;
  case 38:disc(64,64,60,0x0a8a3c);disc(64,64,53,0xffd800);text("H",64,64,11,0x0a8a3c,1.5f);break; case 39:rect(4,4,124,124,0x115d91);text("U",64,64,14,Wt,2);break;
  case 40:rect(8,4,120,124,0xff3d7f);disc(64,54,34,0xffe11a);text("RAVE",64,54,4,K,1);text("SA 23 UHR",64,104,1.8f,Wt,.4f);break; case 41:rect(8,4,120,124,0x14213d);for(int i=0;i<7;i++)line(20+i*14,96,20+i*14,96-r.r(10,60),4,0xfca311);text("JAZZ",64,24,4,Wt,.7f);text("IM KELLER",64,112,1.7f,Wt,.3f);break;
  case 42:rect(8,4,120,124,0xf1ede0);text("WOHNUNG",64,24,2.2f,K,.5f);text("GESUCHT",64,44,2.2f,Rd,.5f);for(int i=0;i<4;i++)rect(18,60+i*10,110-r.i(40),63+i*10,0x777777);for(int i=0;i<8;i++)rect(12+i*13.5f,104,23+i*13.5f,123,0xd8d2c0);break;
  case 43:rect(8,4,120,124,0x0f9d76);disc(64,60,30,Wt);disc(64,60,24,0x0f9d76);line(44,80,84,40,4,Wt);text("FLOHMARKT",64,106,1.8f,Wt,.5f);text("SONNTAG",64,18,2,0xffe11a,.4f);break;
  case 44:rect(8,4,120,124,0xffd800);ngon(64,62,24,5,-PI/2,K);text("KINO",64,20,3.4f,K,.7f);text("OPEN AIR",64,108,2,K,.5f);break; case 45:rect(8,4,120,124,0x6a2cff);for(int i=5;i>0;i--)disc(64,58,i*8,i&1?0x19d3ff:0x2a0f70);text("TECHNO",64,108,2.6f,Wt,.6f);break;
  case 46:rect(8,4,120,124,Wt);rect(8,4,120,60,Rd);text("MIETEN",64,22,2.8f,Wt,.6f);text("RUNTER!",64,44,2.4f,Wt,.6f);text("DEMO 1. MAI",64,84,1.6f,K,.3f);text("KOTTI 18 H",64,104,1.7f,K,.3f);break; case 47:rect(8,4,120,124,0x19a7e0);disc(88,34,16,0xffe11a);rect(8,84,120,124,0x0d5f8a);ngon(50,70,14,3,PI/2,Wt);text("SPREEFAHRT",64,106,1.6f,Wt,.4f);break;
  case 48:disc(64,64,60,0x0b7d3e);text("S",64,64,12,Wt,2);break;
  case 49:rect(4,2,124,126,0x2a3036);rect(8,6,120,122,0xdcecf2);{U q[]={0x3f7d2a,0x8a4b12,0xe0a020,0xc02030,0x2a6fc0,0x2c8f5a,0xf0f0f0};for(int s=0;s<4;s++){rect(8,32+s*30-2,120,32+s*30+1,0x8b98a0);for(int i=0;i<9;i++){float x=16+i*12;U b=q[(i/2+s*2)%7];rect(x-4,14+s*30,x+4,30+s*30,b);rect(x-1.6f,8+s*30,x+1.6f,15+s*30,b);rect(x-4,19+s*30,x+4,24+s*30,Wt);}}}break;
  case 50:disc(64,64,62,0x121214);man(0xff2a20,false);break; case 51:disc(64,64,62,0x121214);man(0x20f070,true);break;
  case 52:rect(10,4,118,124,Wt);text("A",64,64,14,Rd,2.5f);break;
  case 53:rect(2,2,126,126,0x4a3222);for(int s=0;s<2;s++){float o=6+s*59.f;rect(o,6,o+56,124,0x7a5233);rect(o+6,12,o+50,60,0x35424a);rect(o+9,15,o+47,57,0x5d7480);rect(o+6,68,o+50,90,0x634026);rect(o+6,96,o+50,118,0x634026);}disc(59,74,3,0xd8b860);disc(70,74,3,0xd8b860);break;
  case 54:rect(1,1,127,127,0x3a2c22);for(int s=0;s<5;s++){float y=24+s*25.f;rect(1,y,127,y+3,0xb08a5a);for(float x=4;x<122;){float w=r.r(5,12),h=r.r(10,20);U q=(U)(80+r.i(170))<<16|(U)(60+r.i(180))<<8|(U)(50+r.i(170));rect(x,y-h,x+w,y,q);rect(x+1,y-h*.6f,x+w-1,y-h*.35f,Wt);x+=w+1;}}break;
  case 55:for(int y=1;y<127;y+=6)for(int x=1;x<127;x+=6){static const U q[]={0x1f6fa8,0xd8a030,0xc04830,0xe8dcc0,0x3a8a6a,0x223a5a};float w=sinf(x*.06f)*18+64;int k=fabsf(y-w)<14?1:fabsf(y-w)<24?2:len(v2{x-64.f,y-34.f})<18?3:y>w?4:0;if(r.f()<.15f)k=5;rect(x-.2f,y-.2f,x+5,y+5,q[k]);}break;
  case 56:disc(64,64,61,K);disc(64,64,56,Wt);for(int i=0;i<12;i++){float a=i*PI/6;line(64+46*sinf(a),64-46*cosf(a),64+52*sinf(a),64-52*cosf(a),i%3?1.5f:3,K);}line(64,64,40,46,4,K);line(64,64,88,30,2.6f,K);disc(64,64,5,Rd);break;
  case 57:shape(Wt,[](v2){return -1.f;});shape(Rd,[](v2 p){return fmodf(p.x+p.y,64)<32?-1.f:1.f;});break;
  case 58:rect(6,2,122,126,0x2c5a3c);for(int s=0;s<3;s++)for(int i=0;i<3;i++){float x=11+i*36.f,y=8+s*40.f;rect(x,y,x+33,y+34,Wt);rect(x+2,y+2,x+31,y+9,r.f()<.5f?Rd:Bl);rect(x+2,y+12,x+18,y+25,(U)(0x606060+r.i(0x7f7f7f)));for(int k=0;k<4;k++)rect(x+20,y+12+k*4,x+31,y+14+k*4,0x888888);}break;
  case 59:rect(10,2,118,126,0x7a5233);rect(15,7,113,121,0x20262a);text("DÖNER",64,22,2.6f,0xffe11a,.5f);for(int i=0;i<6;i++){rect(22,40+i*13,70+r.i(16),43+i*13,Wt);text(i&1?"4.5":"7.0",98,42+i*13.f,1.2f,0xffe11a,.2f);}break;
  default:{static const U q[]={0xc8202c,0x1c7a44,0x1d5aa8,0xe08a1a};U a=q[c-60];shape(Wt,[](v2){return -1.f;});shape(a,[](v2 p){return ((int)(p.x/16))&1?1.f:-1.f;});}break;}
  wear(c,c>=40&&c<48);}}
// recolour photo layers that would fight the vertex tint: {layer, target mean r,g,b, saturation kept}
static void grade(Img&m,int l){static const float G[][5]={{M_PLASTER,222,220,214,.3f},{M_PLASTER_WORN,205,200,190,.6f},{M_METAL,165,168,170,0},{M_COPPER,112,168,146,.1f},{M_SANDSTONE,168,150,120,.6f},{M_CONCRETE,165,163,158,.5f},{M_GRASS,92,106,58,.45f},{M_WOOD,128,104,80,.3f},{M_ASPHALT,98,97,96,.4f},{M_ASPHALT_WORN,104,102,99,.3f},{M_STUCCO_DIRTY,196,184,164,.9f},{M_GRANITE,142,140,136,.35f},{M_PANEL,176,172,163,.5f},{M_FABRIC,170,168,164,.2f},{M_PLANKS,120,92,66,.8f},{M_TILES,205,204,198,.3f},{M_LEAFLITTER,112,92,58,.9f}};
  for(auto&g:G)if((int)g[0]==l){double a[3]={},Y=0;for(size_t i=0;i<m.p.size();i++)a[i%3]+=m.p[i];for(double&x:a)x/=m.p.size()/3;Y=(a[0]+a[1]+a[2])/3;
    for(size_t i=0;i<m.p.size();i+=3){float y=(m.p[i]+m.p[i+1]+m.p[i+2])/3.f;for(int c=0;c<3;c++)m.p[i+c]=(uint8_t)clampf(g[1+c]*lerp(y/(float)Y,m.p[i+c]/(float)a[c],g[4]),4,255);}}}

static const char*NM[]={"asphalt","cobble","mosaic","slabs","gravel","grass","plaster","plaster_worn","brick_red","brick_yellow","sandstone","stone_smooth","roof_tile","roof_bitumen","concrete","metal","copper","bark","wood","","asphalt_worn","stucco_dirty","granite","panel","steel_paint","fabric","planks","leaflitter","tiles","facade_a","facade_b",""};
static Img gProd;
static float tnz(float x,float y,int P,int s){int X=(int)floorf(x),Y=(int)floorf(y);float u=x-X,v=y-Y;u=u*u*(3-2*u);v=v*v*(3-2*v);auto h=[&](int a,int b){return(hash2(((a%P)+P)%P+s*131,((b%P)+P)%P)&1023)/1023.f;};return lerp(lerp(h(X,Y),h(X+1,Y),u),lerp(h(X,Y+1),h(X+1,Y+1),u),v);}   // tiles
static float tfb(int x,int y,int P,int s){float u=x/1024.f*P,v=y/1024.f*P;return tnz(u,v,P,s)*.5f+tnz(u*2,v*2,P*2,s+1)*.3f+tnz(u*4,v*4,P*4,s+2)*.2f;}
static void sandCrop(Img&m,bool col){Img o=m;const float y0=.205f,y1=.69f;for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){int sy=(int)((y0+(y1-y0)*y/1024.f)*1024);for(int q=0;q<3;q++)m.at(x,y)[q]=o.at(x,sy)[q];}   // leave out the cornice and plinth, keep whole courses
  if(col){double a[3]={};for(size_t i=0;i<m.p.size();i++)a[i%3]+=m.p[i];for(size_t i=0;i<m.p.size();i++){float A=a[i%3]/(1024*1024);m.p[i]=cl(A*powf(std::max(1.f,(float)m.p[i])/A,.5f));}}}
static Img layer(const std::string&d,int l,int k){Img m;auto flat=[&]{m.mk(1024,1024);for(int i=0;i<1024*1024;i++)m.p[i*3]=m.p[i*3+1]=128,m.p[i*3+2]=l==31?90:150;};
  if(l==19||l==31){if(k)flat();else m=half(l==19?S:gProd);return m;}
  if(!k){m=rdBmp(d+"/"+NM[l]+"_diff.bmp");
    if(l==M_STEEL_PAINT)for(size_t i=0;i<m.p.size();i+=3){uint8_t*p=&m.p[i];float y=(p[0]+p[1]+p[2])/3.f,rust=saturate((p[0]-p[1])/22.f),q=(size_t(i/3)/1024%1024),n=tfb(i/3%1024,(int)q,6,3);rust*=smoothstep(.5f,.68f,n);float g=.72f+.28f*n;v3 a=v3{52,92,72}*((y*.35f+75)/100*g),b{p[0]*.8f,p[1]*.75f,p[2]*.7f};if(p[0]>p[1])a=v3{50,88,69}*(.93f*g);a=lerp(a,b,rust);p[0]=cl(a.x);p[1]=cl(a.y);p[2]=cl(a.z);}
    if(l==M_SANDSTONE)sandCrop(m,true);
    grade(m,l);
    if(l==M_ASPHALT_WORN){Img c=rdBmp(d+"/patch_diff.bmp");Rng r{77};for(int i=0;i<5;i++){int x0=r.i(1024),y0=r.i(1024),w=60+r.i(300),h=50+r.i(190);float g=r.r(.84f,1.06f);for(int y=-6;y<h+6;y++)for(int x=-6;x<w+6;x++){int X=(x0+x)&1023,Y=(y0+y)&1023;float e=std::min(std::min(x,w-x),std::min(y,h-y))+3*(tfb(X,Y,24,5)-.5f);uint8_t*p=m.at(X,Y);if(e<-3)continue;if(e<3){for(int q=0;q<3;q++)p[q]*=.8f;continue;}float n=c.at(X,Y)[0]/45.f;for(int q=0;q<3;q++)p[q]=cl(p[q]*g*lerp(1,n,.35f));}}   // utility trenches with tar seams
      for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){float a=fabsf(tfb(x,y,5,11)-.5f),b=tfb(x,y,3,17),o=tfb(x,y,7,23);uint8_t*p=m.at(x,y);float g=1;(void)a;g*=.9f+.2f*b;if(o>.7f)g*=1-(o-.7f)*2.2f;for(int q=0;q<3;q++)p[q]=cl(p[q]*g);}}
    if(l==M_PANEL)for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){float e=std::min(std::min(x,1024-x),std::min(y,1024-y)),n=tfb(x,y,6,2),st=tnz(x/1024.f*48,0,48,9)*smoothstep(700,0,y);float g=.88f+.2f*n-.2f*st*st;if(e<9)g*=.3f+.02f*e;else if(e<13)g*=1.12f;if(((x/6)*31+(y/6)*17)%7==0)g*=.95f;uint8_t*p=m.at(x,y);for(int q=0;q<3;q++)p[q]=cl(p[q]*g);}
    if(l==M_STUCCO_DIRTY)for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){float g=.8f+.3f*tfb(x,y,4,31)-.1f*tnz(x/1024.f*40,y/1024.f*3,40,7);uint8_t*p=m.at(x,y);for(int q=0;q<3;q++)p[q]=cl(p[q]*g);}
    return m;}
  m=rdBmp(d+"/"+NM[l]+"_nor.bmp");std::string f=d+"/"+NM[l]+"_arm.bmp";bool arm=!access(f.c_str(),0);Img a=rdBmp(arm?f:d+"/"+NM[l]+"_rough.bmp");for(int i=0;i<1024*1024;i++)m.p[i*3+2]=a.p[i*3+(arm?1:0)];
  if(l==M_SANDSTONE)sandCrop(m,false);
  if(l==M_PANEL)for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){uint8_t*p=m.at(x,y);if(x<12)p[0]=190;if(x>1011)p[0]=66;if(y<12)p[1]=66;if(y>1011)p[1]=190;}
  return m;}
int main(int ac,char**av){std::string d=av[1],o=av[2];const int NL=32;
  products();gProd=std::move(S);paint();static std::vector<uint8_t> out[2][NL][11];std::atomic<int> nx{0};std::vector<std::thread>th;
  for(int t=0;t<(int)std::thread::hardware_concurrency();t++)th.emplace_back([&]{for(int j;(j=nx++)<NL*2;){int l=j/2,k=j&1;Img m=layer(d,l,k);for(int q=0;q<11;q++){out[k][l][q]=encImg(m);if(q<10)m=half(m);}}});
  for(auto&t:th)t.join();
  for(int k=0;k<2;k++){FILE*F=fopen((o+(k?"/texn.bin":"/tex.bin")).c_str(),"wb");uint32_t h[6]={0x58545053,NL,1024,1024,11,0x9274};fwrite(h,4,6,F);for(int q=0;q<11;q++)for(int l=0;l<NL;l++)fwrite(out[k][l][q].data(),1,out[k][l][q].size(),F);fclose(F);}
  if(ac>3){for(int v=0;v<4;v++){Img p;int lv=v<2?0:2,n=v<2?256:64,W=v<2?1024:8*256;p.mk(W,1024);for(int l=v==0?19:v==1?31:0;l<(v==0?20:32);l++)for(int by=0;by<n;by++)for(int bx=0;bx<n;bx++){uint8_t q[16][3];dec(&out[v==3][l][lv][(by*n+bx)*8],q);for(int i=0;i<16;i++)memcpy(p.at((v<2?0:l%8*256)+bx*4+i/4,(v<2?0:l/8*256)+by*4+i%4),q[i],3);}wrBmp((std::string(av[3])+char('0'+v)+".bmp").c_str(),p);}}
  return 0;}
