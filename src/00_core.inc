// Späti Surfin - generated from src/*.inc by build.sh. Map data (c) OpenStreetMap contributors (ODbL).
#include <map>
#include <unordered_map>
#include <functional>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <algorithm>
#include <ctime>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#ifdef __ANDROID__
#include <dlfcn.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/asset_manager.h>
#include <android/configuration.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/looper.h>
#include <android/window.h>
#include <android/log.h>
#include <android/thermal.h>
#include <aaudio/AAudio.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"spati",__VA_ARGS__)
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#include <emscripten/html5.h>
#include <GLES3/gl3.h>
#define glMapBufferRange(...) nullptr   // not in WebGL; the renderer uses its own staging memory there
#define glUnmapBuffer(...) ((void)0)
#define LOGI(...) (printf(__VA_ARGS__),putchar('\n'))
#else
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#define LOGI(...) (fprintf(stderr,__VA_ARGS__),fputc('\n',stderr))
#endif

const float PI=3.14159265f;
struct v2{float x,y;}; struct v3{float x,y,z;}; struct v4{float x,y,z,w;}; struct m4{float m[16];};   // column-major
inline v2 operator+(v2 a,v2 b){return{a.x+b.x,a.y+b.y};} inline v2 operator-(v2 a,v2 b){return{a.x-b.x,a.y-b.y};} inline v2 operator*(v2 a,float s){return{a.x*s,a.y*s};}
inline v2 operator*(float s,v2 a){return a*s;} inline v2 operator/(v2 a,float s){return{a.x/s,a.y/s};} inline v2 operator-(v2 a){return{-a.x,-a.y};}
inline v2&operator+=(v2&a,v2 b){a=a+b;return a;} inline v2&operator-=(v2&a,v2 b){a=a-b;return a;} inline v2&operator*=(v2&a,float s){a=a*s;return a;}
inline v3 operator+(v3 a,v3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline v3 operator-(v3 a,v3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};} inline v3 operator-(v3 a){return{-a.x,-a.y,-a.z};}
inline v3 operator*(v3 a,float s){return{a.x*s,a.y*s,a.z*s};} inline v3 operator*(float s,v3 a){return a*s;} inline v3 operator*(v3 a,v3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};} inline v3 operator/(v3 a,float s){return a*(1.f/s);}
inline v3&operator+=(v3&a,v3 b){a=a+b;return a;} inline v3&operator-=(v3&a,v3 b){a=a-b;return a;} inline v3&operator*=(v3&a,float s){a=a*s;return a;}
inline float dot(v2 a,v2 b){return a.x*b.x+a.y*b.y;} inline float dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float cross(v2 a,v2 b){return a.x*b.y-a.y*b.x;} inline v3 cross(v3 a,v3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(v2 a){return sqrtf(dot(a,a));} inline float len(v3 a){return sqrtf(dot(a,a));}
inline v2 norm(v2 a){float l=len(a);return l>1e-8f?a/l:v2{0,0};} inline v3 norm(v3 a){float l=len(a);return l>1e-8f?a/l:v3{0,1,0};}
inline float lerp(float a,float b,float t){return a+(b-a)*t;} inline v2 lerp(v2 a,v2 b,float t){return a+(b-a)*t;} inline v3 lerp(v3 a,v3 b,float t){return a+(b-a)*t;}
inline float clampf(float x,float a,float b){return x<a?a:x>b?b:x;} inline float saturate(float x){return clampf(x,0,1);}
inline float smoothstep(float a,float b,float x){float t=saturate((x-a)/(b-a));return t*t*(3-2*t);}
inline float wrapPi(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
// YAW: 0 faces north (-z), positive turns right (clockwise from above). All models are built facing -z, +x right, +y up.
inline v3 yawFwd(float y){return{sinf(y),0,-cosf(y)};} inline v3 yawRight(float y){return{cosf(y),0,sinf(y)};} inline float yawOf(v3 d){return atan2f(d.x,-d.z);}
inline m4 mIdent(){return{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};}
inline m4 mul(const m4&a,const m4&b){m4 r;for(int c=0;c<4;c++)for(int i=0;i<4;i++)r.m[c*4+i]=a.m[i]*b.m[c*4]+a.m[4+i]*b.m[c*4+1]+a.m[8+i]*b.m[c*4+2]+a.m[12+i]*b.m[c*4+3];return r;}
inline m4 operator*(const m4&a,const m4&b){return mul(a,b);}
inline v3 mulP(const m4&a,v3 p){return{a.m[0]*p.x+a.m[4]*p.y+a.m[8]*p.z+a.m[12],a.m[1]*p.x+a.m[5]*p.y+a.m[9]*p.z+a.m[13],a.m[2]*p.x+a.m[6]*p.y+a.m[10]*p.z+a.m[14]};}
inline v3 mulD(const m4&a,v3 p){return{a.m[0]*p.x+a.m[4]*p.y+a.m[8]*p.z,a.m[1]*p.x+a.m[5]*p.y+a.m[9]*p.z,a.m[2]*p.x+a.m[6]*p.y+a.m[10]*p.z};}
inline v4 mul4(const m4&a,v4 p){v4 r;float*o=&r.x;for(int i=0;i<4;i++)o[i]=a.m[i]*p.x+a.m[4+i]*p.y+a.m[8+i]*p.z+a.m[12+i]*p.w;return r;}
inline m4 perspective(float fovy,float asp,float n,float f){m4 r{};float t=1/tanf(fovy*.5f);r.m[0]=t/asp;r.m[5]=t;r.m[10]=(f+n)/(n-f);r.m[11]=-1;r.m[14]=2*f*n/(n-f);return r;}
inline m4 ortho(float l,float r,float b,float t,float n,float f){m4 o{};o.m[0]=2/(r-l);o.m[5]=2/(t-b);o.m[10]=-2/(f-n);o.m[12]=-(r+l)/(r-l);o.m[13]=-(t+b)/(t-b);o.m[14]=-(f+n)/(f-n);o.m[15]=1;return o;}
inline m4 lookAt(v3 e,v3 a,v3 up){v3 f=norm(a-e),s=norm(cross(f,up)),u=cross(s,f);return{{s.x,u.x,-f.x,0,s.y,u.y,-f.y,0,s.z,u.z,-f.z,0,-dot(s,e),-dot(u,e),dot(f,e),1}};}
inline m4 translate(v3 p){m4 r=mIdent();r.m[12]=p.x;r.m[13]=p.y;r.m[14]=p.z;return r;}
inline m4 scaleM(v3 s){m4 r=mIdent();r.m[0]=s.x;r.m[5]=s.y;r.m[10]=s.z;return r;}
inline m4 rotY(float a){float c=cosf(a),s=sinf(a);return{{c,0,s,0,0,1,0,0,-s,0,c,0,0,0,0,1}};}          // yaw as above
inline m4 rotX(float a){float c=cosf(a),s=sinf(a);return{{1,0,0,0,0,c,s,0,0,-s,c,0,0,0,0,1}};}          // + = nose up
inline m4 rotZ(float a){float c=cosf(a),s=sinf(a);return{{c,-s,0,0,s,c,0,0,0,0,1,0,0,0,0,1}};}          // + = lean right
inline m4 trs(v3 p,float yaw,float pitch,float roll,v3 s){m4 r=mul(mul(rotY(yaw),rotX(pitch)),rotZ(roll));for(int i=0;i<3;i++){r.m[i]*=s.x;r.m[4+i]*=s.y;r.m[8+i]*=s.z;}r.m[12]=p.x;r.m[13]=p.y;r.m[14]=p.z;return r;}
struct Rng{uint32_t s; float f(){s=s*1664525u+1013904223u;uint32_t x=s;x^=x>>15;x*=0x2c1b3c6du;x^=x>>12;return (x>>8)*(1.f/16777216.f);} int i(int n){int k=(int)(f()*n);return k<n?k:n-1;} float r(float a,float b){return a+(b-a)*f();}};
inline uint32_t hash2(int a,int b){uint32_t h=(uint32_t)a*374761393u+(uint32_t)b*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
// colours: ALWAYS build with rgb()/rgba8(); memory order R,G,B,A. For photo layers colour is a tint (white = texture as is).
inline constexpr uint32_t rgba8(int r,int g,int b,int a){return (uint32_t)r|((uint32_t)g<<8)|((uint32_t)b<<16)|((uint32_t)a<<24);}
inline constexpr uint32_t rgb(int r,int g,int b){return rgba8(r,g,b,255);}
inline uint32_t shade(uint32_t c,float k){return rgba8((int)clampf((c&255)*k,0,255),(int)clampf(((c>>8)&255)*k,0,255),(int)clampf(((c>>16)&255)*k,0,255),c>>24);}

enum Mat:uint8_t{ M_ASPHALT,M_COBBLE,M_MOSAIC,M_SLABS,M_GRAVEL,M_GRASS,M_PLASTER,M_PLASTER_WORN,M_BRICK_RED,M_BRICK_YELLOW,M_SANDSTONE,
  M_STONE,M_ROOF_TILE,M_ROOF_BITUMEN,M_CONCRETE,M_METAL,M_COPPER,M_BARK,M_WOOD,
  M_SIGNS=19,
  M_ASPHALT_WORN=20,M_STUCCO_DIRTY,M_GRANITE,M_PANEL,M_STEEL_PAINT,M_FABRIC,M_PLANKS,M_LEAFLITTER,M_TILES,M_FACADE_A,M_FACADE_B,M_PRODUCTS=31,   // v2 photo layers. FACADE_A/B: photo facade with windows. PRODUCTS: atlas like M_SIGNS (uv 0..1), 4x4 cells of packed shop shelves/bottles/crisps/magazines
  M_WINDOW=32,M_SHOPGLASS,M_CARPAINT,M_CARGLASS,M_CHROME,M_RUBBER,M_SKIN,M_CLOTH,M_LEAF,M_WATER,M_EMISSIVE,M_FLAT };
// M_WINDOW/M_SHOPGLASS uv are METRES on the pane (shader does fake rooms); M_EMISSIVE glows with vertex colour; M_FLAT plain matte vertex colour.
struct Vtx{ int16_t x,y,z; uint8_t mat,ao; int8_t nx,ny,nz,flags; uint16_t u,v; };   // flags bit0 = sways in wind
struct VtxC{ Vtx a; uint32_t rgba; };
static_assert(sizeof(VtxC)==20,"vtx");
// Mesh methods take WORLD coordinates (or model-local for props): `org` is subtracted here. 90_main sets org=origin before the tile calls.
struct Mesh{ std::vector<VtxC> v; std::vector<uint32_t> i; v3 org{0,0,0};
  uint32_t vert(v3 p,v3 n,uint8_t mat,uint32_t rgba,v2 uv,uint8_t ao=255,uint8_t flags=0){
    VtxC q; v3 l=p-org; auto s=[](float f){return (int16_t)lrintf(clampf(f*64,-32767,32767));};
    q.a.x=s(l.x);q.a.y=s(l.y);q.a.z=s(l.z);q.a.mat=mat;q.a.ao=ao;q.a.nx=(int8_t)lrintf(n.x*127);q.a.ny=(int8_t)lrintf(n.y*127);q.a.nz=(int8_t)lrintf(n.z*127);q.a.flags=(int8_t)flags;
    float k=(mat==M_SIGNS||mat==M_PRODUCTS||mat==M_LEAF)?65535.f:256.f; q.a.u=(uint16_t)lrintf(clampf(uv.x*k,0,65535));q.a.v=(uint16_t)lrintf(clampf(uv.y*k,0,65535)); q.rgba=rgba; v.push_back(q); return (uint32_t)v.size()-1; }
  void tri(uint32_t a,uint32_t b,uint32_t c){i.push_back(a);i.push_back(b);i.push_back(c);}
  // a=bottom-left b=bottom-right c=top-right d=top-left seen from outside. uv0 at a, uv1 at c. uv must be >= 0.
  void quad(v3 a,v3 b,v3 c,v3 d,uint8_t mat,uint32_t rgba,v2 uv0,v2 uv1,uint8_t ao=255){
    v3 n=norm(cross(c-a,d-b)); uint32_t k=vert(a,n,mat,rgba,uv0,ao);vert(b,n,mat,rgba,{uv1.x,uv0.y},ao);vert(c,n,mat,rgba,uv1,ao);vert(d,n,mat,rgba,{uv0.x,uv1.y},ao);tri(k,k+1,k+2);tri(k,k+2,k+3);}
  void box(v3 c,v3 h,float yaw,uint8_t mat,uint32_t rgba,float us=1){
    v3 r=yawRight(yaw)*h.x,f=yawFwd(yaw)*h.z,u{0,h.y,0}; float X=2*h.x*us,Y=2*h.y*us,Z=2*h.z*us;
    quad(c-r-f-u,c+r-f-u,c+r-f+u,c-r-f+u,mat,rgba,{0,0},{X,Y}); quad(c+r+f-u,c-r+f-u,c-r+f+u,c+r+f+u,mat,rgba,{0,0},{X,Y});
    quad(c+r-f-u,c+r+f-u,c+r+f+u,c+r-f+u,mat,rgba,{0,0},{Z,Y}); quad(c-r+f-u,c-r-f-u,c-r-f+u,c-r+f+u,mat,rgba,{0,0},{Z,Y});
    quad(c-r-f+u,c+r-f+u,c+r+f+u,c-r+f+u,mat,rgba,{0,0},{X,Z}); quad(c-r+f-u,c+r+f-u,c+r-f-u,c-r-f-u,mat,rgba,{0,0},{X,Z}); }
  void lathe(v3 base,const v2*rh,int n,int seg,uint8_t mat,uint32_t rgba){
    for(int j=0;j+1<n;j++){ v2 A=rh[j],B=rh[j+1]; v2 d=norm(v2{B.y-A.y,A.x-B.x}); uint32_t k=(uint32_t)v.size(); float R=std::max(A.x,B.x);
      for(int s=0;s<=seg;s++){float t=2*PI*s/seg,cs=cosf(t),sn=sinf(t);v3 nn{cs*d.x,d.y,-sn*d.x};float u=2*PI*R*s/seg;
        vert(base+v3{cs*A.x,A.y,-sn*A.x},nn,mat,rgba,{u,std::max(0.f,A.y)});vert(base+v3{cs*B.x,B.y,-sn*B.x},nn,mat,rgba,{u,std::max(0.f,B.y)});}
      for(int s=0;s<seg;s++){uint32_t q=k+s*2;if(A.x>1e-4f)tri(q,q+2,q+3);if(B.x>1e-4f)tri(q,q+3,q+1); if(A.x>1e-4f&&B.x<=1e-4f){} } } }
  void cyl(v3 b,float r0,float r1,float h,int seg,uint8_t mat,uint32_t rgba,bool caps=true){
    v2 p[2]={{r0,0},{r1,h}}; lathe(b,p,2,seg,mat,rgba); if(!caps)return;
    if(r1>1e-4f){v2 q[2]={{r1,h},{0,h}};lathe(b,q,2,seg,mat,rgba);} if(r0>1e-4f){v2 q[2]={{0,0},{r0,0}};lathe(b,q,2,seg,mat,rgba);} }
  void tube(v3 a,v3 b,float r,int seg,uint8_t mat,uint32_t rgba){ v3 d=norm(b-a),x=norm(cross(fabsf(d.y)>.9f?v3{1,0,0}:v3{0,1,0},d)),y=cross(d,x); float L=len(b-a); uint32_t k=(uint32_t)v.size();
    for(int s=0;s<=seg;s++){float t=2*PI*s/seg;v3 n=x*cosf(t)+y*sinf(t);vert(a+n*r,n,mat,rgba,{t*r,0});vert(b+n*r,n,mat,rgba,{t*r,L});} for(int s=0;s<seg;s++){uint32_t q=k+s*2;tri(q,q+2,q+3);tri(q,q+3,q+1);} }
};
typedef int GpuMesh;
// Painted atlas M_SIGNS: 1024 px, 8x8 cells of 128 px, near-black texels are discarded (transparent). cell = row*8+col, v=0 is the top.
// 0..31 graffiti/tags/stickers; 32 stop,33 no-entry,34 parking,35 zone30,36 yield,37 crossing,38 bus/tram H,39 U; 40..47 posters;
// 48 S-Bahn,49 fridge with bottles,50 Ampelmann red,51 Ampelmann green,52 pharmacy A,53 double door,54 shop shelves,55 mosaic band; 56 clock face,57 construction hoarding stripes,58 newspaper rack,59 menu board,60..63 awning stripes
inline void signUV(int cell,v2&uv0,v2&uv1){float x=(cell&7)/8.f,y=(cell>>3)/8.f,e=1/1024.f;uv0={x+e,y+.125f-e};uv1={x+.125f-e,y+e};}   // pass to quad(): bottom-left, top-right
// 5x7 font, columns, bit0 = top. ASCII 32..126, then Ä Ö Ü ä ö ü ß é
inline const uint8_t gFont[103][5]={{0,0,0,0,0},{0,0,0x5f,0,0},{0,7,0,7,0},{0x14,0x7f,0x14,0x7f,0x14},{0x24,0x2a,0x7f,0x2a,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},{0,0x1c,0x22,0x41,0},{0,0x41,0x22,0x1c,0},{0x14,8,0x3e,8,0x14},{8,8,0x3e,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
{0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3e},
{0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},{0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0xc,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43},
{0,0x7f,0x41,0x41,0},{2,4,8,0x10,0x20},{0,0x41,0x41,0x7f,0},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},{0,1,2,4,0},{0x20,0x54,0x54,0x54,0x78},{0x7f,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7f},{0x38,0x54,0x54,0x54,0x18},{8,0x7e,9,1,2},{0xc,0x52,0x52,0x52,0x3e},{0x7f,8,4,4,0x78},{0,0x44,0x7d,0x40,0},{0x20,0x40,0x44,0x3d,0},{0x7f,0x10,0x28,0x44,0},{0,0x41,0x7f,0x40,0},{0x7c,4,0x18,4,0x78},{0x7c,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7c,0x14,0x14,0x14,8},{8,0x14,0x14,0x18,0x7c},{0x7c,8,4,4,8},{0x48,0x54,0x54,0x54,0x20},{4,0x3f,0x44,0x40,0x20},{0x3c,0x40,0x40,0x20,0x7c},{0x1c,0x20,0x40,0x20,0x1c},{0x3c,0x40,0x30,0x40,0x3c},{0x44,0x28,0x10,0x28,0x44},{0xc,0x50,0x50,0x50,0x3c},{0x44,0x64,0x54,0x4c,0x44},{0,8,0x36,0x41,0},{0,0,0x7f,0,0},{0,0x41,0x36,8,0},{8,4,8,0x10,8},
{0x79,0x14,0x12,0x14,0x79},{0x3d,0x42,0x42,0x42,0x3d},{0x3d,0x40,0x40,0x40,0x3d},{0x20,0x55,0x54,0x55,0x78},{0x38,0x45,0x44,0x45,0x38},{0x3c,0x41,0x40,0x21,0x7c},{0x7e,1,0x49,0x49,0x36},{0x38,0x54,0x56,0x55,0x18}};
inline int fontNext(const char*&s){ unsigned c=(uint8_t)*s++; if(!c){s--;return -1;} if(c<128)return c<32?0:(int)c-32; unsigned d=(uint8_t)*s; if(d)s++; if(c==0xC3)switch(d){case 0x84:return 95;case 0x96:return 96;case 0x9C:return 97;case 0xA4:return 98;case 0xB6:return 99;case 0xBC:return 100;case 0x9F:return 101;case 0xA9:return 102;case 0xA8:return 69;} while((*s&0xC0)==0x80)s++; return 14; }
inline int fontLen(const char*s){int n=0;while(fontNext(s)>=0)n++;return n;}
// 3D lettering from quads: centred on p, facing `n`, letter height h metres. Used for shop signs and landmark names.
inline void textMesh(Mesh&m,v3 p,v3 n,float h,uint32_t col,const char*s,uint8_t mat=M_EMISSIVE,float maxW=0){ int L=fontLen(s); if(!L)return; v3 r=norm(cross(v3{0,1,0},n)),u{0,1,0}; float px=h/7,py=px; float w=(L*6-1)*px; if(maxW>0&&w>maxW)px*=maxW/w,w=maxW; v3 o=p-r*(w*.5f)-u*(h*.5f); int k=0;
  while(1){int g=fontNext(s);if(g<0)break;for(int c=0;c<5;c++){int b=gFont[g][c];for(int y=0;y<7;){if(!(b>>y&1)){y++;continue;}int e=y;while(e<7&&(b>>e&1))e++;v3 a=o+r*((k*6+c)*px)+u*((7-e)*py),d=u*((e-y)*py);m.quad(a,a+r*px,a+r*px+d,a+d,mat,col,{0,0},{0,0});y=e;}}k++;} }

// ---- 10_platform (agent B) ----
extern int gW,gH; extern float gDp,gInsetL,gInsetR,gTime;
struct Touch{int id; float x,y,x0,y0; double t0; bool down,began,ended;}; extern Touch gTouch[10];   // began/ended are true for one frame
bool plAsset(const char*name,std::vector<uint8_t>&out);  bool plSave(const char*name,const void*,size_t);  bool plLoad(const char*name,std::vector<uint8_t>&out);
double plNow(); extern bool gBackPressed; extern bool gShotMode;   // main() / the Android loop live in 10_platform and call the five functions below
// ---- 20_render (agent B) ----
bool rdInit();                       // context is current: shaders, textures (assets/tex.bin, texn.bin)
void rdFrame(void(*drawWorld)(),void(*drawUI)());   // whole frame; drawWorld is run once or more (static shadow, moving shadow, main pass), drawUI once at native size
GpuMesh rdUpload(const Mesh&); void rdFree(GpuMesh);   // 0 = invalid. Render thread only
void rdDraw(GpuMesh,v3 origin); void rdDrawAt(GpuMesh,const m4&,uint32_t tint=0xffffffff);
void rdInst(GpuMesh,const m4*,const uint32_t*tint,int n);
enum Pass{PS_MAIN,PS_SHADOW_STATIC,PS_SHADOW_DYN}; extern int gPass;     // rdDraw/rdInst = static, rdDrawAt = moving; the renderer skips the wrong ones per pass
struct UiV{float x,y; float u,v; uint32_t rgba;}; void rdUI(const UiV*,int nVerts);   // triangles in native pixels, origin top left, alpha blended. u,v in [-1,1]: soft disc (alpha=1 inside unit circle, AA edge); u=v=0 = solid
struct Camera{v3 eye,at; float fov;}; extern Camera gCam; bool rdVisible(v3 centre,float radius);   // fov vertical, radians
extern bool gTour; extern v3 gTourDir; extern float gTourM;   // auto explorer: where the feet go while the city takes you along
extern int gHdr;   // 0 normal screen, 1 HDR10 (PQ, BT.2020, 10 bit), 2 extended range (Mac). Set by the platform before rdInit
extern v3 gSunDir; struct Stats{int draws,tris; float cpuMs,gpuMs,fps; size_t texBytes,meshBytes; int rh;}; extern Stats gStats; extern int gGfxMode; // 0 auto,1 120,2 battery saver
// ---- 30_map (agent A) ----
// Building footprint order: CCW seen from above with north up, i.e. sum(x_i*z_{i+1}-x_{i+1}*z_i) < 0. v2 is (x,z). So wall quad (p_i low, p_{i+1} low, p_{i+1} high, p_i high) faces OUT.
struct Bld{ const v2*p; int n; float h,minh; uint8_t levels,use,roof,flags; uint32_t col; int32_t name; };   // name: offset into gMap.str, -1 none. First point is not repeated. roof 0 flat 1 pitched 2 dome/pyramid
struct Road{ const v2*p; int n; float width; uint8_t kind,lanes,oneway,surface,bridge,tunnel; int32_t name; };  // surface 0 asphalt 1 cobble 2 paving 3 gravel
enum RoadKind{RD_MAIN,RD_STREET,RD_SERVICE,RD_CYCLE,RD_FOOT,RD_STEPS,RD_TRAM,RD_SUBWAY,RD_SBAHN}; enum BldUse{BU_ALTBAU,BU_MODERN,BU_PLATTENBAU,BU_OFFICE,BU_CIVIC,BU_CHURCH,BU_SHED,BU_LANDMARK};
struct Area{ const v2*p; int n; uint8_t kind; }; enum AreaKind{AR_WATER,AR_GRASS,AR_PLAZA,AR_PITCH,AR_PLAYGROUND};
struct Node{ v2 p; uint8_t kind; int32_t name; }; enum NodeKind{ND_TREE,ND_LAMP,ND_SIGNAL,ND_SPAETI,ND_SHOP,ND_CAFE,ND_STATION,ND_BENCH};
struct MapData{ std::vector<Bld> b; std::vector<Road> r; std::vector<Area> a; std::vector<Node> n; const char*str; v2 lo,hi; }; extern MapData gMap; extern int gMapId;
inline const float gLat0[2]={52.5290f,52.4995f},gLon0[2]={13.4050f,13.4205f};
inline v2 geo(int map,double lat,double lon){double a=map?52.4995:52.5290,o=map?13.4205:13.4050;return{(float)((lon-o)*111320*cos(a*3.14159265358979/180)),(float)(-(lat-a)*110574)};}
void mapLoad(int id); void mapNear(v2 p,float r,std::vector<int>&blds,std::vector<int>&roads,std::vector<int>&areas,std::vector<int>&nodes);   // thread-safe, each index once, results are cleared first
struct Hit{bool on; v3 p,n; float t; uint8_t mat;};
float mapGround(float x,float z,float y,v3*n=nullptr,uint8_t*mat=nullptr);              // highest walkable surface not above y+0.6; road 0, pavement 0.12, water -2.5
bool mapPush(v3&p,float r,float h);
Hit mapRay(v3 a,v3 dir,float len);
void mapSolid(v2 c,v2 half,float yaw,float y0,float y1,uint8_t kind); struct Rail{v3 a,b;}; void mapRail(v3 a,v3 b); bool mapRailNear(v3 p,float r,Rail&out);   // thread-safe; exact duplicates are ignored (tiles get rebuilt)
bool mapWater(float x,float z);      // true if open water (no bridge above)
// ---- 40_city (C) 41_street (D) 42_landmarks (E): worker thread. lod 0 = full 128 m tile, lod 1 = far version (512 m chunk). An object belongs to the tile that holds its centroid / each road piece to the tile that holds its midpoint ----
void cityTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void streetTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void landmarkTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod);
void birdsInit(); void birdsStep(float dt); void birdsDraw();   // 64: gulls, crows, a flock, pigeons
void jannoTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void jannoInit(); bool jannoOwns(int bld); bool jannoOwnsRoadside(v2 p); void jannoStep(float dt); void jannoDraw();   // 63: Stadtbahn at Jannowitzbruecke, SoVD
void landmarkInit();          // after mapLoad, main thread, before any tile: find buildings, fill the owned set
bool landmarkOwns(int bld);
void streetInit(); void streetDraw();   // streetInit: after every mapLoad on the render thread
// ---- 50_player (F) ----
enum Mode{MD_FOOT,MD_SKATE,MD_VEHICLE,MD_RIDE_U8}; struct Player{ v3 p,v; float yaw; Mode mode; int veh; float speed; }; extern Player gPl;
struct Input{ float hop,hopCharge; float gas,brake; v2 move; v2 look; bool act,actDown,actUp,use,board; v2 flick; }; extern Input gIn;   // move: x right, y UP(+)=forward, length<=1; look: radians this frame, x right y up; act held, actDown/actUp edges; use, board one-frame edges; flick one-frame unit vector or 0
void playerInit(v3 p,float yaw); void playerStep(float dt); void playerDraw(); void personDraw(const m4&root,int look,float phase,float speed,int pose);   // pose 0 walk 1 skate 2 sit/ride 3 idle 4 crouch 5 air. root at the feet
// playerStep also sets gCam every step in all modes; F reads vehPos/vehYaw when driving
extern int gScore; extern char gTrick[64]; extern float gTrickT;   // F writes, H shows
// ---- 60_vehicles (G) ----
int vehNear(v3 p,float r); void vehEnter(int); void vehExit(); void vehInit(); void vehStep(float dt); void vehDraw(); v3 vehPos(int); float vehYaw(int); const char*vehName(int); float vehRpm(int); // vehNear -1 none, rpm 0..1
float vehSpeed(int); int vehKind(int); float vehCamDist(int); int vehSpawn(int kind,v3 p,float yaw);   // kinds in this order:
enum VehKind{VK_BICYCLE,VK_CARGO,VK_ESCOOTER,VK_VESPA,VK_MOTORBIKE,VK_TRABANT,VK_COMPACT,VK_SALOON,VK_TAXI,VK_SUV,VK_VAN,VK_TRUCK,VK_BUS,VK_TRAM,VK_BOAT,VK_COUNT};
// ---- 70_ui_audio (H) ----
void uiInput(); void uiDraw(); void auInit(); void auStep(); void auStop(); enum Snd{SN_PUSH,SN_OLLIE,SN_LAND,SN_GRIND,SN_BAIL,SN_DOOR,SN_BELL,SN_HORN,SN_COIN,SN_CHIME,SN_SPLASH,SN_SKID,SN_THUNDER,SN_SHUTTER,SN_FIREWORK,SN_TRAMBELL,SN_PIGEONS,SN_COUNT}; void auPlay(Snd,float vol=1);
int uiText(float x,float y,float px,uint32_t rgba,const char*utf8,int align=0);         // align 0 left 1 centre 2 right; returns width
// ---- 90_main (lead) ----
enum GameState{GS_MENU,GS_PLAY,GS_PAUSE,GS_LOAD,GS_CREDITS,GS_SHOP,GS_WORLD,GS_ALBUM}; extern int gState;
void gameStart(int area);            // 0 Museum Island, 1 Alex/Eberswalder, 2 Kreuzberg. H calls it from the menu
void gameUse();                      // the second button does its thing (F must NOT handle gIn.use/enter/exit; main does)
extern char gPrompt[48];             // "" or "Take Trabant", "Ride U8", "Visit SPÄTI", "Get out": main fills, H shows it on the second button
extern std::vector<uint8_t> gSpaetiSeen; extern int gSpaetiCount,gSpaetiFound; extern bool gSound; extern float gLoad;
void appInit(); void appFrame(float dt); void appPause(); void appResume(); bool appShot(const char*name);   // called by B's platform loop; appFrame calls rdFrame itself; appShot sets up a preset camera and blocks until its tiles are built
// ==== v2 additions ====
// M_LEAF: uv 0..1 into assets/leaf.bin (RGBA photo leaf-branch cards, 2x2 cells: 0 linden, 1 plane tree, 2 autumn yellow, 3 ivy/hedge). leafUV(cell,uv0,uv1) for quad(): bottom-left, top-right. Alpha tested.
inline void leafUV(int c,v2&a,v2&b){float x=(c&1)*.5f,y=(c>>1)*.5f,e=.002f;a={x+e,y+.5f-e};b={x+.5f-e,y+e};}
inline void prodUV(int c,v2&a,v2&b){float x=(c&3)*.25f,y=(c>>2)*.25f,e=.001f;a={x+e,y+.25f-e};b={x+.25f-e,y+e};}
// CONTROLS v2. foot + skate: gIn.move is where the thumb points RELATIVE TO THE CAMERA (up = away from camera); character/board turns and goes there, length = speed. Vehicles: move.x steers, gIn.gas / gIn.brake 0..1 (brake reverses when stopped), act = handbrake.
// ---- 40_city (C) ---- door of a Spaeti shopfront: p = pavement spot in front of the door (walkable), yaw = facing INTO the shop. idx = index in gMap.n. Pure function of map data, cached, main thread
bool citySpaetiDoor(int idx,v3&p,float&yaw);
// ---- 43_kotti (K) ---- hand-built Kottbusser Tor + Goerlitzer Bahnhof; called like landmarkTile, only draws when gMapId==1
void kottiTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void kottiInit(); bool kottiOwns(int bld); bool kottiOwnsRoadside(v2 p);   // the last: true where D must not place its generic viaduct/station/plaza props
// ---- 65_shop (S) ---- walk-in Spaeti interior (state GS_SHOP): own small world drawn instead of the city
struct Perks{ int cash; float mate,beer; int board,hoodie; uint32_t owned; }; extern Perks gPerk;   // cash in cents. mate>0: seconds of speed boost, beer>0: seconds of wobbly camera (F applies both). board/hoodie: colour index chosen (F applies)
void shopEnter(int idx); void shopStep(float dt); void shopDraw(); void shopUi();   // shopStep reads gIn, sets gCam, sets gState=GS_PLAY on leaving. shopUi called by main instead of uiDraw's HUD (uiDraw still draws stick/buttons)
uint32_t playerHoodie(int i); uint32_t playerBoard(int i);   // F: palette of 6 each
// ==== v3: THE LIVING CITY ====
// The app opens at the phone's real local time and date. Everything derives from gWorld. No network, no dependencies.
// ---- 12_world (W) ----
enum Wx{WX_LIVE,WX_CLEAR,WX_CLOUDY,WX_OVERCAST,WX_DRIZZLE,WX_RAIN,WX_STORM,WX_FOG,WX_SNOW,WX_COUNT};
struct World{ int year,month,day,wday; float hour;          // Berlin local time, hour 0..24 fractional, wday 0=Sunday, month 1..12
  float doy;                 // day of year 0..366
  v3 sun,moon; float sunEl,moonEl,moonPhase;   // true astronomical directions for Berlin (x east,y up,z south), elevations in degrees, phase 0 new .5 full 1 new
  float night;               // 0 full day .. 1 full night (smooth over civil twilight)
  float cloud,rain,snow,fog,wind,tempC; v2 windDir;     // 0..1 intensities; wind m/s
  float wet,snowCover;       // slowly integrating ground state 0..1
  float leaf,autumn;         // tree foliage 0 bare..1 full; 0 green..1 golden
  float lightning;           // flash 0..1 this frame
  float lamps;               // street lamps 0..1 (switch on at dusk with a flicker)
  float traffic,people,homes,offices,nightlife;   // 0..1 by hour, weekday, weather
  float xmas;                // 1 from 24 Nov to 6 Jan: markets, trees, light chains
  bool silvester;            // 31 Dec 18:00 - 1 Jan 03:00: fireworks
  bool live; int wx; float timeScale; };          // live = follows the phone clock; wx = forced weather or WX_LIVE; timeScale 1 = real time
extern World gWorld;
void wdInit(); void wdStep(float dt); void wdSetLive(); void wdSet(float hour,int month,int day,int wx);   // custom time/weather; changes glide over ~2 s
void wdText(char*out,int n);       // "Mittwoch, 23. Dezember · 23:52 · 1° leichter Schnee"
void wdForecast(int hoursAhead,float&tempC,int&wx);   // for the panel
// ---- 15_sky (Y) ---- physically based sky for every time and weather
void skyInit(); void skyStep();                       // CPU: atmosphere LUT, clouds, sun/moon/stars, exposure; call per frame, cheap
extern const char*skyGLSL;                            // GLSL ES 3.2/GL 4.1 snippet: uniforms + `vec3 skyColor(vec3 dir)` (full: sun disc, moon with phase, stars, lit clouds, city glow) and `vec3 skyLow(vec3 dir)` (blurry, cheap, for reflections/haze)
void skyBind(GLuint prog,int texUnit);                // sets its uniforms/textures; B reserves texture units 8 and 9 for the sky
struct Sky{ v3 keyDir; v3 keyCol; v3 amb[6]; float exposure; v3 haze; float hazeDensity; }; extern Sky gSky;   // keyDir/keyCol: sun, or moon at night (linear radiance); amb: +x -x +y -y +z -z irradiance; exposure already eye-adapted. gSunDir = keyDir (B)
// ---- 20_render additions (B) ----
enum LightKind{LK_LAMP,LK_SHOP,LK_ALWAYS,LK_XMAS};     // LAMP follows gWorld.lamps, SHOP on when dark, XMAS when gWorld.xmas
void rdLightStatic(v3 p,v3 rgb,float radius,uint8_t kind);      // worker-thread safe, exact duplicates ignored, cleared by rdLightClear on map change. Typical lamp: {1.0,.62,.30}*6 r 14
void rdLightClear(); void rdLight(v3 p,v3 rgb,float radius);     // the second: transient, call every frame from draw code in PS_MAIN only (headlights as 2-3 blobs ahead of the car, sparklers, trains)
struct FxV{v3 p; float u,v; uint32_t rgba;}; void rdFx(const FxV*,int nVerts,bool additive);   // world-space triangles, buffered, drawn after sky. u,v like UiV (soft disc / solid). PS_MAIN only
void rdPhotoTake(int slot); void rdPhotoQuad(int slot,float x,float y,float w,float h,float angle,float alpha);   // 8 slots of 512x384 copies of the 3D picture without HUD; quad drawn in UI space in call order with rdUI
bool rdPhotoRead(int slot,std::vector<uint8_t>&); void rdPhotoLoad(int slot,const std::vector<uint8_t>&);
extern float gRdBlur,gRdFade,gRdShake; extern v3 gRdTint;   // whole-picture controls: blur 0..1 (dreamy memory blur), fade 0..1 to warm white, tint multiplies (default 1,1,1)
// ---- 22_fx (X) ---- rain, snow, splashes, puddle rings, spray, leaves in the wind, breath, steam, smoke, skid marks, fireworks, birds
void fxInit(); void fxStep(float dt); void fxDraw();
enum FxKind{FX_SPRAY,FX_SMOKE,FX_SPARK,FX_LEAVES,FX_DUST,FX_SPLASH,FX_BREATH,FX_STEAM,FX_SPARKLER}; void fxEmit(FxKind,v3 p,v3 vel,float amount);   // from anyone, main thread
void fxSkid(int track,v3 p,float width,float strength);   // call every step per tyre while sliding; strength 0 lifts the pen
// ---- 45_prenzl (P) and 46_oranien (K) ---- hand-built places like 43_kotti
void prenzlTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void prenzlInit(); bool prenzlOwns(int bld); bool prenzlOwnsRoadside(v2 p);
void oranienTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void oranienInit(); bool oranienOwns(int bld); bool oranienOwnsRoadside(v2 p);
bool placeOwns(int bld); bool placeRoadside(v2 p);        // main: any of the hand-built places. C and D use these
// ---- 50_player additions (F) ---- personDraw poses: 6 sit on bench, 7 dance (couple: phase offset), 8 busker (accordion/cello), 9 feed pigeons, 10 lean on wall with bottle, 11 walk with umbrella, 12 look at phone, 13 wave. look bit 16 = winter clothes, bit 17 = party/night clothes
// ---- 59_models (M) ---- modern, realistic vehicle bodies; used by G
bool mdBody(int kind,int variant,int lod,Mesh&m,float meshScale);   // body without wheels; paint parts white M_CARPAINT for tint. false = not provided, G uses his own
bool mdWheel(int kind,int lod,Mesh&m,float meshScale); int mdWheelPos(int kind,v3 out[8],float&radius);   // wheel centred at origin, axle along x, outside at +x
// ---- 60_vehicles additions (G) ----
struct Feel{ float rpm,load,slip,surf,speed,steer,bump; int gear,kind; bool ground; }; extern Feel gFeel;   // of the ridden thing incl. skateboard (F fills it on the board, kind=-1): rpm,load,slip 0..1, surf 0 smooth .. 1 cobbles, bump impulse
// ---- 62_trains (T) ---- live U1/U3 and U2 on the viaducts, S-Bahn at Alex, trams by timetable, rideable
void trInit(); void trStep(float dt); void trDraw(); int trNear(v3 p,char*name,int n); void trEnter(int); bool trRiding(); void trExit();   // trNear: a train standing at a platform/stop or boarding zone, -1 none. While riding T sets gPl.p and gCam
// ---- 66_memory (R) ---- vignettes, polaroid camera, album, arrival sequence
void meInit(); void meStep(float dt); void meDraw(); void meUi(); void meArrive(); extern int gMemCount,gMemFound; void meCamera(bool on); extern bool gCamMode; void meShoot();
// ---- 72_audio (A2) ---- everything audible, synthesised, spatial
enum Amb{AM_TRAIN,AM_TRAM,AM_BUSKER_ACC,AM_BUSKER_CELLO,AM_CROWD,AM_BELLS,AM_FOUNTAIN,AM_CLUB,AM_MARKET,AM_FOX,AM_CAR,AM_BOAT,AM_COUNT};
void auAmb(int id,int voice,v3 p,float vol,float param=0); void auPlayAt(Snd,v3 p,float vol=1);   // auAmb: call each frame while it sounds (voice 0..3 per id); fades out by itself when not called
extern int gRadio; const char*auRadioName(int); const int RADIO_COUNT=5;     // 0 off; only heard in vehicles
// ==== v5: the screen is the city ====
enum Haptic{HP_TICK,HP_SOFT,HP_POP,HP_HEAVY}; void plHaptic(Haptic);       // 10_platform: real phone haptics, any thread, cheap, silent on the Mac
extern v3 gPromptPos; extern char gPromptKind;                              // main: world position of the thing gPrompt is about (bike saddle, car door, Späti door, train door); kind b bike/scooter, v vehicle, s Späti, u U8, t train, x get out, o get off, 0 none
struct Fun{ uint8_t map=1,hap=1,moon=0,head=0,turbo=0,dance=0,gold=0,lapse=0,film=0,conf=0,fast=1,spare=0; }; extern Fun gFun; void funSave(); void funSet(int k);   // main: the playful settings, saved in fun.bin
// ==== v7 ====
// JUMP for everything: gIn.hopCharge 0..1 while the player is charging a jump in a vehicle (suspension squats), gIn.hop = charge (.25..1) on the one frame of release. In the air gIn.flick = trick, gIn.move = air control. On the board/foot the old act/actDown/actUp stay.
// ---- 30_map (agent I) ---- sloping ground, also below street level: oriented rectangle, yaw as usual, height y0 at its back edge (-forward) to y1 at its front edge (+forward). Overrides pavement, quay walls and water inside it. Thread-safe, duplicates ignored, cleared by mapLoad
void mapSlope(v2 c,v2 half,float yaw,float y0,float y1);
// ---- hand-built places, same rules as 43_kotti ----
void rathausTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void rathausInit(); bool rathausOwns(int bld);                                   // 44_rathaus: Rotes Rathaus and ESMT Berlin
void inselTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void inselInit(); bool inselOwns(int bld); bool inselOwnsRoadside(v2 p); v2 inselStart(v2&lookAt); void inselDraw();   // 47_insel: Inselbruecke, grass slope, landing, Historischer Hafen, restaurant boat. inselDraw: moving things (boats bobbing, water glints), every pass
bool inselNoGround(v2 p);                                                                                                         // D leaves out generic ground, quay wall and railing here
void uferTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void uferInit(); bool uferOwns(int bld); bool uferOwnsRoadside(v2 p);             // 48_ufer: Maerkisches Museum, Brazilian embassy, seating steps, the building line of Maerkisches Ufer / Wallstrasse / Inselstrasse
