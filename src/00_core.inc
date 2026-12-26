#include <map>
#include <unordered_map>
#include <functional>
#include <cstdint>
#include <cstdarg>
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
#define glMapBufferRange(...) nullptr
#define glUnmapBuffer(...) ((void)0)
#define LOGI(...) (printf(__VA_ARGS__),putchar('\n'))
#else
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#define LOGI(...) (fprintf(stderr,__VA_ARGS__),fputc('\n',stderr))
#endif

const float PI=3.14159265f;
struct v2{float x,y;}; struct v3{float x,y,z;}; struct v4{float x,y,z,w;}; struct m4{float m[16];};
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
inline m4 rotY(float a){float c=cosf(a),s=sinf(a);return{{c,0,s,0,0,1,0,0,-s,0,c,0,0,0,0,1}};}
inline m4 rotX(float a){float c=cosf(a),s=sinf(a);return{{1,0,0,0,0,c,s,0,0,-s,c,0,0,0,0,1}};}
inline m4 rotZ(float a){float c=cosf(a),s=sinf(a);return{{c,-s,0,0,s,c,0,0,0,0,1,0,0,0,0,1}};}
inline m4 trs(v3 p,float yaw,float pitch,float roll,v3 s){m4 r=mul(mul(rotY(yaw),rotX(pitch)),rotZ(roll));for(int i=0;i<3;i++){r.m[i]*=s.x;r.m[4+i]*=s.y;r.m[8+i]*=s.z;}r.m[12]=p.x;r.m[13]=p.y;r.m[14]=p.z;return r;}
struct Rng{uint32_t s; float f(){s=s*1664525u+1013904223u;uint32_t x=s;x^=x>>15;x*=0x2c1b3c6du;x^=x>>12;return (x>>8)*(1.f/16777216.f);} int i(int n){int k=(int)(f()*n);return k<n?k:n-1;} float r(float a,float b){return a+(b-a)*f();}};
inline uint32_t hash2(int a,int b){uint32_t h=(uint32_t)a*374761393u+(uint32_t)b*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
inline constexpr uint32_t rgba8(int r,int g,int b,int a){return (uint32_t)r|((uint32_t)g<<8)|((uint32_t)b<<16)|((uint32_t)a<<24);}
inline constexpr uint32_t rgb(int r,int g,int b){return rgba8(r,g,b,255);}
inline uint32_t shade(uint32_t c,float k){return rgba8((int)clampf((c&255)*k,0,255),(int)clampf(((c>>8)&255)*k,0,255),(int)clampf(((c>>16)&255)*k,0,255),c>>24);}

enum Mat:uint8_t{ M_ASPHALT,M_COBBLE,M_MOSAIC,M_SLABS,M_GRAVEL,M_GRASS,M_PLASTER,M_PLASTER_WORN,M_BRICK_RED,M_BRICK_YELLOW,M_SANDSTONE,
  M_STONE,M_ROOF_TILE,M_ROOF_BITUMEN,M_CONCRETE,M_METAL,M_COPPER,M_BARK,M_WOOD,
  M_SIGNS=19,
  M_ASPHALT_WORN=20,M_STUCCO_DIRTY,M_GRANITE,M_PANEL,M_STEEL_PAINT,M_FABRIC,M_PLANKS,M_LEAFLITTER,M_TILES,M_FACADE_A,M_FACADE_B,M_PRODUCTS=31,
  M_WINDOW=32,M_SHOPGLASS,M_CARPAINT,M_CARGLASS,M_CHROME,M_RUBBER,M_SKIN,M_CLOTH,M_LEAF,M_WATER,M_EMISSIVE,M_FLAT,M_BLADE,M_SAIL,M_HAIR,M_RELIEF,M_CARVED,M_BRONZE };
enum Relief:uint8_t{ RL_ACANTHUS,RL_COR_CAPITAL,RL_ION_CAPITAL,RL_EGG_DART,RL_DENTIL,RL_BEAD,RL_MEANDER,RL_LEAF_BAND,
  RL_GARLAND,RL_SWAG,RL_ROSETTE,RL_CARTOUCHE,RL_EAGLE,RL_CROWN,RL_TROPHY,RL_CHERUB,
  RL_VASE,RL_SCROLL,RL_SHELL,RL_MASK,RL_LION,RL_TRIGLYPH,RL_METOPE,RL_FIGURES,
  RL_FIGURES2,RL_HORSES,RL_COFFER,RL_PANEL,RL_RUSTIC,RL_FLUTE,RL_SCALES,RL_ROUNDEL,
  RL_BALUSTER,RL_IRON,RL_IRON_GATE,RL_LATTICE,RL_CREST,RL_FINIAL,RL_ANTEFIX,RL_PALMETTE,
  RL_DOOR,RL_DOOR2,RL_SASH,RL_ARCH_FAN,RL_CONSOLE,RL_WREATH,RL_SUN,RL_STAR, RL_COUNT=64 };
struct Vtx{ int16_t x,y,z; uint8_t mat,ao; int8_t nx,ny,nz,flags; uint16_t u,v; };
struct VtxC{ Vtx a; uint32_t rgba; };
static_assert(sizeof(VtxC)==20,"vtx");
struct Mesh{ std::vector<VtxC> v; std::vector<uint32_t> i; v3 org{0,0,0};
  uint32_t vert(v3 p,v3 n,uint8_t mat,uint32_t rgba,v2 uv,uint8_t ao=255,uint8_t flags=0){
    VtxC q; v3 l=p-org; auto s=[](float f){return (int16_t)lrintf(clampf(f*64,-32767,32767));};
    q.a.x=s(l.x);q.a.y=s(l.y);q.a.z=s(l.z);q.a.mat=mat;q.a.ao=ao;q.a.nx=(int8_t)lrintf(n.x*127);q.a.ny=(int8_t)lrintf(n.y*127);q.a.nz=(int8_t)lrintf(n.z*127);q.a.flags=(int8_t)flags;
    float k=(mat==M_SIGNS||mat==M_PRODUCTS||mat==M_LEAF||mat==M_RELIEF)?65535.f:256.f; q.a.u=(uint16_t)lrintf(clampf(uv.x*k,0,65535));q.a.v=(uint16_t)lrintf(clampf(uv.y*k,0,65535)); q.rgba=rgba; v.push_back(q); return (uint32_t)v.size()-1; }
  void tri(uint32_t a,uint32_t b,uint32_t c){i.push_back(a);i.push_back(b);i.push_back(c);}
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
inline void signUV(int cell,v2&uv0,v2&uv1){float x=(cell&7)/8.f,y=(cell>>3)/8.f,e=1/1024.f;uv0={x+e,y+.125f-e};uv1={x+.125f-e,y+e};}
inline const uint8_t gFont[103][5]={{0,0,0,0,0},{0,0,0x5f,0,0},{0,7,0,7,0},{0x14,0x7f,0x14,0x7f,0x14},{0x24,0x2a,0x7f,0x2a,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},{0,0x1c,0x22,0x41,0},{0,0x41,0x22,0x1c,0},{0x14,8,0x3e,8,0x14},{8,8,0x3e,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
{0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3e},
{0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},{0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0xc,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43},
{0,0x7f,0x41,0x41,0},{2,4,8,0x10,0x20},{0,0x41,0x41,0x7f,0},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},{0,1,2,4,0},{0x20,0x54,0x54,0x54,0x78},{0x7f,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7f},{0x38,0x54,0x54,0x54,0x18},{8,0x7e,9,1,2},{0xc,0x52,0x52,0x52,0x3e},{0x7f,8,4,4,0x78},{0,0x44,0x7d,0x40,0},{0x20,0x40,0x44,0x3d,0},{0x7f,0x10,0x28,0x44,0},{0,0x41,0x7f,0x40,0},{0x7c,4,0x18,4,0x78},{0x7c,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7c,0x14,0x14,0x14,8},{8,0x14,0x14,0x18,0x7c},{0x7c,8,4,4,8},{0x48,0x54,0x54,0x54,0x20},{4,0x3f,0x44,0x40,0x20},{0x3c,0x40,0x40,0x20,0x7c},{0x1c,0x20,0x40,0x20,0x1c},{0x3c,0x40,0x30,0x40,0x3c},{0x44,0x28,0x10,0x28,0x44},{0xc,0x50,0x50,0x50,0x3c},{0x44,0x64,0x54,0x4c,0x44},{0,8,0x36,0x41,0},{0,0,0x7f,0,0},{0,0x41,0x36,8,0},{8,4,8,0x10,8},
{0x79,0x14,0x12,0x14,0x79},{0x3d,0x42,0x42,0x42,0x3d},{0x3d,0x40,0x40,0x40,0x3d},{0x20,0x55,0x54,0x55,0x78},{0x38,0x45,0x44,0x45,0x38},{0x3c,0x41,0x40,0x21,0x7c},{0x7e,1,0x49,0x49,0x36},{0x38,0x54,0x56,0x55,0x18}};
inline int fontNext(const char*&s){ unsigned c=(uint8_t)*s++; if(!c){s--;return -1;} if(c<128)return c<32?0:(int)c-32; unsigned d=(uint8_t)*s; if(d)s++; if(c==0xC3)switch(d){case 0x84:return 95;case 0x96:return 96;case 0x9C:return 97;case 0xA4:return 98;case 0xB6:return 99;case 0xBC:return 100;case 0x9F:return 101;case 0xA9:return 102;case 0xA8:return 69;} while((*s&0xC0)==0x80)s++; return 14; }
inline int fontLen(const char*s){int n=0;while(fontNext(s)>=0)n++;return n;}
inline void textMesh(Mesh&m,v3 p,v3 n,float h,uint32_t col,const char*s,uint8_t mat=M_EMISSIVE,float maxW=0){ int L=fontLen(s); if(!L)return; v3 r=norm(cross(v3{0,1,0},n)),u{0,1,0}; float px=h/7,py=px; float w=(L*6-1)*px; if(maxW>0&&w>maxW)px*=maxW/w,w=maxW; v3 o=p-r*(w*.5f)-u*(h*.5f); int k=0;
  while(1){int g=fontNext(s);if(g<0)break;for(int c=0;c<5;c++){int b=gFont[g][c];for(int y=0;y<7;){if(!(b>>y&1)){y++;continue;}int e=y;while(e<7&&(b>>e&1))e++;v3 a=o+r*((k*6+c)*px)+u*((7-e)*py),d=u*((e-y)*py);m.quad(a,a+r*px,a+r*px+d,a+d,mat,col,{0,0},{0,0});y=e;}}k++;} }

extern int gW,gH; extern float gDp,gInsetL,gInsetR,gTime;
struct Touch{int id; float x,y,x0,y0; double t0; bool down,began,ended;}; extern Touch gTouch[10]; struct Wheel{float dy; v2 at;}; extern Wheel gWheel;
bool plAsset(const char*name,std::vector<uint8_t>&out);  bool plSave(const char*name,const void*,size_t);  bool plLoad(const char*name,std::vector<uint8_t>&out);
double plNow(); extern bool gBackPressed; extern bool gShotMode;
bool rdInit();
void rdFrame(void(*drawWorld)(),void(*drawUI)());
GpuMesh rdUpload(const Mesh&); void rdFree(GpuMesh);
void rdDraw(GpuMesh,v3 origin); void rdDrawAt(GpuMesh,const m4&,uint32_t tint=0xffffffff);
void rdInst(GpuMesh,const m4*,const uint32_t*tint,int n);
enum Pass{PS_MAIN,PS_SHADOW_STATIC,PS_SHADOW_DYN}; extern int gPass;
struct UiV{float x,y; float u,v; uint32_t rgba;}; void rdUI(const UiV*,int nVerts);
struct Camera{v3 eye,at; float fov;}; extern Camera gCam; bool rdVisible(v3 centre,float radius);
extern bool gTour; extern v3 gTourDir; extern float gTourM;
extern int gHdr;
extern v3 gSunDir; struct Stats{int draws,tris; float cpuMs,gpuMs,fps; size_t texBytes,meshBytes; int rh;}; extern Stats gStats; extern int gGfxMode;
struct Bld{ const v2*p; int n; float h,minh; uint8_t levels,use,roof,flags; uint32_t col; int32_t name; };
struct Road{ const v2*p; int n; float width; uint8_t kind,lanes,oneway,surface,bridge,tunnel; int32_t name; };
enum RoadKind{RD_MAIN,RD_STREET,RD_SERVICE,RD_CYCLE,RD_FOOT,RD_STEPS,RD_TRAM,RD_SUBWAY,RD_SBAHN}; enum BldUse{BU_ALTBAU,BU_MODERN,BU_PLATTENBAU,BU_OFFICE,BU_CIVIC,BU_CHURCH,BU_SHED,BU_LANDMARK};
struct Area{ const v2*p; int n; uint8_t kind; }; enum AreaKind{AR_WATER,AR_GRASS,AR_PLAZA,AR_PITCH,AR_PLAYGROUND};
struct Node{ v2 p; uint8_t kind; int32_t name; }; enum NodeKind{ND_TREE,ND_LAMP,ND_SIGNAL,ND_SPAETI,ND_SHOP,ND_CAFE,ND_STATION,ND_BENCH};
struct MapData{ std::vector<Bld> b; std::vector<Road> r; std::vector<Area> a; std::vector<Node> n; const char*str; v2 lo,hi; }; extern MapData gMap; extern int gMapId;
const int MAP_N=4; enum MapId{MAP_MITTE,MAP_KREUZBERG,MAP_TEMPELHOF,MAP_TIERGARTEN};
inline constexpr double gOrg[MAP_N][2]={{52.5290,13.4050},{52.4995,13.4205},{52.4750,13.4020},{52.5140,13.3555}};
inline v2 geo(int map,double lat,double lon){return{(float)((lon-gOrg[map][1])*111320*cos(gOrg[map][0]*3.14159265358979/180)),(float)(-(lat-gOrg[map][0])*110574)};}
enum AreaId{PL_ISLAND,PL_ALEX,PL_KOTTI,PL_SCHOENHAUSER,PL_INSEL,PL_TOUR,PL_TEMPELHOF,PL_SIEGESSAEULE,PL_BRANDENBURG,PL_COUNT};
inline constexpr int areaMap(int a){return a==PL_KOTTI?MAP_KREUZBERG:a==PL_TEMPELHOF?MAP_TEMPELHOF:a==PL_SIEGESSAEULE||a==PL_BRANDENBURG?MAP_TIERGARTEN:MAP_MITTE;}
void mapLoad(int id); bool mapNudged(int b); void mapNear(v2 p,float r,std::vector<int>&blds,std::vector<int>&roads,std::vector<int>&areas,std::vector<int>&nodes);
struct Hit{bool on; v3 p,n; float t; uint8_t mat;};
float mapGround(float x,float z,float y,v3*n=nullptr,uint8_t*mat=nullptr);
bool mapPush(v3&p,float r,float h);
Hit mapRay(v3 a,v3 dir,float len);
void mapSolid(v2 c,v2 half,float yaw,float y0,float y1,uint8_t kind); struct Rail{v3 a,b;}; void mapRail(v3 a,v3 b); bool mapRailNear(v3 p,float r,Rail&out);
bool mapWater(float x,float z);
void cityTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void streetTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void landmarkTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod);
void birdsInit(); void birdsStep(float dt); void birdsDraw(); void wbInit(); void wbStep(float dt); void wbDraw();
void jannoTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void jannoInit(); bool jannoOwns(int bld); bool jannoOwnsRoadside(v2 p); void jannoStep(float dt); void jannoDraw();
void landmarkInit();
bool landmarkOwns(int bld);
void streetInit(); void streetDraw();
enum Mode{MD_FOOT,MD_SKATE,MD_VEHICLE,MD_RIDE_U8}; struct Player{ v3 p,v; float yaw; Mode mode; int veh; float speed; }; extern Player gPl;
struct Input{ float hop,hopCharge; float gas,brake; v2 move; v2 look; bool act,actDown,actUp,use,board; v2 flick; }; extern Input gIn;
void playerInit(v3 p,float yaw); void playerStep(float dt); void playerDraw(); void personDraw(const m4&root,int look,float phase,float speed,int pose);
extern int gScore; extern char gTrick[64]; extern float gTrickT;
int vehNear(v3 p,float r); void vehEnter(int); void vehExit(); void vehInit(); void vehStep(float dt); void vehDraw(); v3 vehPos(int); float vehYaw(int); const char*vehName(int); float vehRpm(int);
float vehSpeed(int); int vehKind(int); float vehCamDist(int); int vehSpawn(int kind,v3 p,float yaw);
enum VehKind{VK_BICYCLE,VK_CARGO,VK_ESCOOTER,VK_VESPA,VK_MOTORBIKE,VK_TRABANT,VK_COMPACT,VK_SALOON,VK_TAXI,VK_SUV,VK_VAN,VK_TRUCK,VK_BUS,VK_TRAM,VK_BOAT,VK_COUNT};
void uiInput(); void uiDraw(); void auInit(); void auStep(); void auStop(); enum Snd{SN_PUSH,SN_OLLIE,SN_LAND,SN_GRIND,SN_BAIL,SN_DOOR,SN_BELL,SN_HORN,SN_COIN,SN_CHIME,SN_SPLASH,SN_SKID,SN_THUNDER,SN_SHUTTER,SN_FIREWORK,SN_TRAMBELL,SN_PIGEONS,SN_COUNT}; void auPlay(Snd,float vol=1);
int uiText(float x,float y,float px,uint32_t rgba,const char*utf8,int align=0);
enum GameState{GS_MENU,GS_PLAY,GS_PAUSE,GS_LOAD,GS_CREDITS,GS_SHOP,GS_WORLD,GS_ALBUM,GS_LOOK}; extern int gState;
void gameStart(int area);
void gameUse();
extern char gPrompt[48];
extern std::vector<uint8_t> gSpaetiSeen; extern int gSpaetiCount,gSpaetiFound; extern bool gSound; extern float gLoad;
void appInit(); void appFrame(float dt); void appPause(); void appResume(); bool appShot(const char*name);
inline void reliefUV(int c,v2&a,v2&b){float x=(c&7)*.125f,y=(c>>3)*.125f,e=1/1024.f;a={x+e,y+.125f-e};b={x+.125f-e,y+e};}
inline void relief(Mesh&m,v3 a,v3 b,v3 c,v3 d,int cell,uint32_t col,uint8_t ao=255){v2 u,w;reliefUV(cell,u,w);m.quad(a,b,c,d,M_RELIEF,col,u,w,ao);}
inline void reliefRow(Mesh&m,v3 a,v3 b,v3 c,v3 d,int cell,uint32_t col,int n,uint8_t ao=255){for(int i=0;i<n;i++){float s=(float)i/n,t=(float)(i+1)/n;relief(m,lerp(a,b,s),lerp(a,b,t),lerp(d,c,t),lerp(d,c,s),cell,col,ao);}}
void statuePut(int kind,v3 foot,float yaw,float size,uint32_t tint); void statueClear(); void statueDraw(); void statueWait();
void reliefBake(std::vector<uint32_t>&px,int n);
inline void leafUV(int c,v2&a,v2&b){float x=(c&1)*.5f,y=(c>>1)*.5f,e=.002f;a={x+e,y+.5f-e};b={x+.5f-e,y+e};}
inline void prodUV(int c,v2&a,v2&b){float x=(c&3)*.25f,y=(c>>2)*.25f,e=.001f;a={x+e,y+.25f-e};b={x+.25f-e,y+e};}
bool citySpaetiDoor(int idx,v3&p,float&yaw);
void kottiTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void kottiInit(); bool kottiOwns(int bld); bool kottiOwnsRoadside(v2 p);
struct Perks{ int cash; float mate,beer; int board,hoodie; uint32_t owned; }; extern Perks gPerk;
void shopEnter(int idx); void shopStep(float dt); void shopDraw(); void shopUi();
uint32_t playerHoodie(int i); uint32_t playerBoard(int i);
enum Wx{WX_LIVE,WX_CLEAR,WX_CLOUDY,WX_OVERCAST,WX_DRIZZLE,WX_RAIN,WX_STORM,WX_FOG,WX_SNOW,WX_COUNT};
struct World{ int year,month,day,wday; float hour;
  float doy;
  v3 sun,moon; float sunEl,moonEl,moonPhase;
  float night;
  float cloud,rain,snow,fog,wind,tempC; v2 windDir;
  float wet,snowCover;
  float leaf,autumn;
  float lightning;
  float lamps;
  float traffic,people,homes,offices,nightlife;
  float xmas;
  bool silvester;
  bool live; int wx; float timeScale; };
extern World gWorld;
void wdInit(); void wdStep(float dt); void wdSetLive(); void wdSet(float hour,int month,int day,int wx);
void wdText(char*out,int n);
void wdForecast(int hoursAhead,float&tempC,int&wx);
void skyInit(); void skyStep();
extern const char*skyGLSL;
void skyBind(GLuint prog,int texUnit);
struct Sky{ v3 keyDir; v3 keyCol; v3 amb[6]; float exposure; v3 haze; float hazeDensity; }; extern Sky gSky;
enum LightKind{LK_LAMP,LK_SHOP,LK_ALWAYS,LK_XMAS};
void rdLightStatic(v3 p,v3 rgb,float radius,uint8_t kind);
void rdLightClear(); void rdLight(v3 p,v3 rgb,float radius);
struct FxV{v3 p; float u,v; uint32_t rgba;}; void rdFx(const FxV*,int nVerts,bool additive);
void rdPhotoTake(int slot); void rdPhotoQuad(int slot,float x,float y,float w,float h,float angle,float alpha);
bool rdPhotoRead(int slot,std::vector<uint8_t>&); void rdPhotoLoad(int slot,const std::vector<uint8_t>&);
extern float gRdBlur,gRdFade,gRdShake; extern v3 gRdTint;
void fxInit(); void fxStep(float dt); void fxDraw();
enum FxKind{FX_SPRAY,FX_SMOKE,FX_SPARK,FX_LEAVES,FX_DUST,FX_SPLASH,FX_BREATH,FX_STEAM,FX_SPARKLER}; void fxEmit(FxKind,v3 p,v3 vel,float amount);
void fxSkid(int track,v3 p,float width,float strength);
void prenzlTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void prenzlInit(); bool prenzlOwns(int bld); bool prenzlOwnsRoadside(v2 p);
void oranienTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void oranienInit(); bool oranienOwns(int bld); bool oranienOwnsRoadside(v2 p);
bool placeOwns(int bld); bool placeRoadside(v2 p);
bool mdBody(int kind,int variant,int lod,Mesh&m,float meshScale);
bool mdWheel(int kind,int lod,Mesh&m,float meshScale); int mdWheelPos(int kind,v3 out[8],float&radius);
struct Feel{ float rpm,load,slip,surf,speed,steer,bump; int gear,kind; bool ground; }; extern Feel gFeel;
void trInit(); void trStep(float dt); void trDraw(); int trNear(v3 p,char*name,int n); void trEnter(int); bool trRiding(); void trExit();
void meInit(); void meStep(float dt); void meDraw(); void meUi(); void meArrive(); extern int gMemCount,gMemFound; void meCamera(bool on); extern bool gCamMode; void meShoot();
enum Amb{AM_TRAIN,AM_TRAM,AM_BUSKER_ACC,AM_BUSKER_CELLO,AM_CROWD,AM_BELLS,AM_FOUNTAIN,AM_CLUB,AM_MARKET,AM_FOX,AM_CAR,AM_BOAT,AM_COUNT};
void auAmb(int id,int voice,v3 p,float vol,float param=0); void auPlayAt(Snd,v3 p,float vol=1);
extern int gRadio; const char*auRadioName(int); const int RADIO_COUNT=5;
enum Haptic{HP_TICK,HP_SOFT,HP_POP,HP_HEAVY}; void plHaptic(Haptic);
extern v3 gPromptPos; extern char gPromptKind;
struct Fun{ uint8_t map=1,hap=1,moon=0,head=0,turbo=0,dance=0,gold=0,lapse=0,film=0,conf=0,fast=1,spare=0; }; extern Fun gFun; void funSave(); void funSet(int k);
void mapSlope(v2 c,v2 half,float yaw,float y0,float y1);
void rathausTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void rathausInit(); bool rathausOwns(int bld);
void inselTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void inselInit(); bool inselOwns(int bld); bool inselOwnsRoadside(v2 p); v2 inselStart(v2&lookAt); void inselDraw();
bool inselNoGround(v2 p);
void uferTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); void uferInit(); bool uferOwns(int bld); bool uferOwnsRoadside(v2 p);

void vegInit(); void vegDraw();
void lindenInit(); void lindenTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); bool lindenOwns(int bld); bool lindenOwnsRoadside(v2 p); void lindenDraw();
void playInit(); bool playPrompt(); void playUse(); void playStep(float dt); void playDraw(); bool playBusy();
void thfInit(); void thfTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); bool thfOwns(int bld); bool thfOwnsRoadside(v2 p); bool thfGarden(v2 p); void thfStep(float dt); void thfDraw();
void tgwInit(); void tgwTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); bool tgwOwns(int bld); bool tgwOwnsRoadside(v2 p); void tgwStep(float dt); void tgwDraw();
void tgeInit(); void tgeTile(Mesh&,v2 lo,v2 hi,v3 origin,int lod); bool tgeOwns(int bld); bool tgeOwnsRoadside(v2 p); void tgeStep(float dt); void tgeDraw();
enum Sport{SP_NONE,SP_KITESURF,SP_KITE,SP_PARAGLIDE,SP_WINDSKATE,SP_LANDSAIL,SP_ROLLER,SP_RUN,SP_FRISBEE,SP_COUNT};
struct SportInfo{const char*name,*how;}; const SportInfo&spInfo(int sport);
void spInit(); int spNear(v3 p,v3&at); void spEnter(int sport); void spExit(); int spActive(); void spStep(float dt); void spDraw(); void spUi(); v3 windAt(v3 p);
enum LookSlotId{LS_BODY,LS_SKIN,LS_HAIR,LS_HAIRCOL,LS_FACE,LS_TOP,LS_TOPCOL,LS_LEGS,LS_LEGSCOL,LS_SHOES,LS_SHOESCOL,LS_HAT,LS_HATCOL,LS_EYEWEAR,LS_BAG,LS_BAGCOL,LS_COUNT};
struct Look{uint8_t v[LS_COUNT];}; extern Look gLook; struct LookSlot{const char*name; int count; bool colour;}; const LookSlot&lookSlot(int slot); const char*lookOption(int slot,int v); uint32_t lookColour(int slot,int v);
Look lookRandom(uint32_t seed); void lookSave(); void lookLoad(); void lookCam(float dt,float orbit,float zoom); v3 lookSpot();
