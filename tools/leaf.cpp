// ./leaf <bmp dir: NAME_color.bmp, NAME_opacity.bmp> out.bin preview.bmp : RGBA branch cards, 2x2 cells, from ambientCG LeafSets
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <cstdlib>
#include <algorithm>
typedef std::vector<uint8_t> By; struct Im{int w,h,bp;By p;const uint8_t*at(int x,int y)const{return&p[(std::min(std::max(y,0),h-1)*w+std::min(std::max(x,0),w-1))*3];}};
static Im rd(std::string f){FILE*F=fopen(f.c_str(),"rb");if(!F){printf("missing %s\n",f.c_str());exit(1);}fseek(F,0,2);By b(ftell(F));rewind(F);fread(b.data(),1,b.size(),F);fclose(F);int o=*(int*)&b[10],w=*(int*)&b[18],h=*(int*)&b[22],bp=*(short*)&b[28]/8;bool up=h>0;h=abs(h);int st=(w*bp+3)&~3;Im m{w,h,3,By(w*h*3)};
  int pal=*(int*)&b[14]+14;for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint8_t*s=&b[o+(up?h-1-y:y)*st+x*bp],*d=&m.p[(y*w+x)*3];if(bp==1){uint8_t*q=&b[pal+s[0]*4];d[0]=q[2];d[1]=q[1];d[2]=q[0];}else{d[0]=s[2];d[1]=s[1];d[2]=s[0];}}return m;}
static uint32_t sd=99;static float rf(){sd=sd*1664525u+1013904223u;uint32_t x=sd;x^=x>>15;x*=0x2c1b3c6du;x^=x>>12;return(x>>8)/16777216.f;}static float rr(float a,float b){return a+(b-a)*rf();}
struct Bx{int x0,y0,x1,y1;};
static const int N=1024,H=512;static std::vector<float> O(N*N*4,0.f);
int main(int c,char**a){std::string d=a[1];const char*set[4]={"LeafSet023","LeafSet010","LeafSet007","LeafSet022"};float sz[4]={66,88,62,56};int cnt[4]={250,170,230,300};float tint[4][3]={{.82f,.88f,.85f},{.88f,.92f,1.f},{.95f,.86f,.9f},{.66f,.76f,.7f}};
  for(int q=0;q<4;q++){Im C=rd(d+"/"+set[q]+"_color.bmp"),A=rd(d+"/"+set[q]+"_opacity.bmp");std::vector<int> lb(256*256,0);std::vector<Bx>B;int sx=A.w/256,sy=A.h/256;
    for(int i=0;i<65536;i++){if(lb[i]||A.at(i%256*sx+sx/2,i/256*sy+sy/2)[0]<128)continue;std::vector<int>s{i};lb[i]=1;Bx b{999,999,0,0};int n=0;while(s.size()){int k=s.back();s.pop_back();n++;int x=k%256,y=k/256;b.x0=std::min(b.x0,x);b.x1=std::max(b.x1,x);b.y0=std::min(b.y0,y);b.y1=std::max(b.y1,y);for(int e=0;e<4;e++){int X=x+(e==0)-(e==1),Y=y+(e==2)-(e==3);if(X<0||Y<0||X>255||Y>255)continue;int j=Y*256+X;if(lb[j]||A.at(X*sx+sx/2,Y*sy+sy/2)[0]<128)continue;lb[j]=1;s.push_back(j);}}
      if(n>300)B.push_back({(b.x0-1)*sx,(b.y0-1)*sy,(b.x1+2)*sx,(b.y1+2)*sy});}
    printf("%s %d leaves\n",set[q],(int)B.size());if(B.empty())return 1;int ox=(q&1)*H,oy=(q>>1)*H;
    auto put=[&](int x,int y,float r,float g,float b,float al){if(x<3||y<3||x>=H-3||y>=H-3||al<=0)return;float*o=&O[((oy+y)*N+ox+x)*4];o[0]+=(r-o[0])*al;o[1]+=(g-o[1])*al;o[2]+=(b-o[2])*al;o[3]=std::max(o[3],al);};
    struct Tw{float x,y,an;};std::vector<Tw>T;
    auto twig=[&](float x,float y,float an,float L,float w0,float cv){for(float s=0;s<L;s+=1){float w=w0*(1-s/L*.75f);an+=cv/L+rr(-.02f,.02f);x+=sinf(an);y-=cosf(an);for(int i=-(int)w-1;i<=w+1;i++)for(int j=-(int)w-1;j<=w+1;j++){float l=sqrtf(i*i+j*j);if(l<=w){float s2=.7f-.35f*i/std::max(w,1.f);put(x+i,y+j,92*s2,74*s2,54*s2,1);}}if(((int)s%7)==0&&s>L*.08f)T.push_back({x,y,an});}};
    twig(H/2,H-6,rr(-.1f,.1f),H*.72f,4,rr(-.4f,.4f));std::vector<Tw>M=T;for(int i=0;i<17;i++){Tw t=M[(int)((i+.5f)/17*M.size())];float side=i&1?1:-1;twig(t.x,t.y,t.an+side*rr(.6f,1.15f),rr(150,235)*(1.08f-.6f*i/17),2.6f,-side*rr(-.1f,.7f));}
    for(int i=0;i<cnt[q];i++){Tw t=T[(int)(rf()*T.size())];Bx b=B[(int)(rf()*B.size())];float dp=(float)i/cnt[q],s=sz[q]*rr(.7f,1.15f),an=t.an+rr(-1.35f,1.35f),fx=rr(.62f,1),sh=(.52f+.55f*dp)*rr(.82f,1.12f),ye=rr(0,.16f);bool hz=(b.x1-b.x0)>(b.y1-b.y0);float bw=b.x1-b.x0,bh=b.y1-b.y0,lng=std::max(bw,bh),wd=std::min(bw,bh),wh=s*wd/lng*fx,cs=cosf(an),sn=sinf(an);
      for(int ps=0;ps<2;ps++)for(int y=-(int)s-8;y<=s+8;y++)for(int x=-(int)s-8;x<=s+8;x++){float X=x*cs+y*sn,Y=-x*sn*-1.f*-1.f+y*cs;/* rotate into the leaf */ Y=-x*sn+y*cs;float v=-Y/s,u=X/wh+.5f;if(u<0||u>=1||v<0||v>=1)continue;float px=hz?b.x0+v*bw:b.x0+u*bw,py=hz?b.y0+u*bh:b.y1-v*bh;float al=A.at(px,py)[0]/255.f;if(al<.25f)continue;al=std::min(1.f,(al-.25f)*2);
        int tx=(int)t.x+x,ty=(int)t.y+y;if(!ps){tx+=5;ty+=7;if(tx<3||ty<3||tx>=H-3||ty>=H-3)continue;float*o=&O[((oy+ty)*N+ox+tx)*4];if(o[3]>.5f)for(int k=0;k<3;k++)o[k]*=1-.38f*al;continue;}
        const uint8_t*p=C.at(px,py);float l=sh*(.86f+.28f*(u-.5f)*(cs>0?-1:1)+.12f*v);put(tx,ty,p[0]*l*(tint[q][0]+ye),p[1]*l*tint[q][1],p[2]*l*tint[q][2],al);}}
    double m[3]={},w=0;for(int y=0;y<H;y++)for(int x=0;x<H;x++){float*o=&O[((oy+y)*N+ox+x)*4];if(o[3]>.5f){for(int k=0;k<3;k++)m[k]+=o[k];w++;}}for(int y=0;y<H;y++)for(int x=0;x<H;x++){float*o=&O[((oy+y)*N+ox+x)*4];if(o[3]<.02f)for(int k=0;k<3;k++)o[k]=m[k]/w*.8f;}printf(" cover %.2f mean %.0f %.0f %.0f\n",w/(H*H),m[0]/w,m[1]/w,m[2]/w);}
  if(c>3){By b(54+N*N*3);b[0]='B';b[1]='M';*(int*)&b[10]=54;*(int*)&b[14]=40;*(int*)&b[18]=N;*(int*)&b[22]=-N;*(short*)&b[26]=1;*(short*)&b[28]=24;for(int i=0;i<N*N;i++)for(int k=0;k<3;k++)b[54+i*3+2-k]=O[i*4+3]>.5f?std::min(255.f,O[i*4+k]):(k==2?235:200);FILE*F=fopen(a[3],"wb");fwrite(b.data(),1,b.size(),F);fclose(F);}
  FILE*F=fopen(a[2],"wb");uint32_t h[4]={0x4641454C,N,N,11};fwrite(h,4,4,F);double cov=0;for(int i=0;i<N*N;i++)cov+=O[i*4+3]>.5f;cov/=N*N;std::vector<float>I=O;for(int n=N,m=0;m<11;m++,n/=2){float lo=.3f,hi=8;for(int k=0;k<18;k++){float s=(lo+hi)/2;double cc=0;for(int i=0;i<n*n;i++)cc+=I[i*4+3]*s>.5f;(cc/(n*n)<cov?lo:hi)=s;}float s=m?hi:1;if(n<4)s=1;By b(n*n*4);for(int i=0;i<n*n;i++){for(int k=0;k<3;k++)b[i*4+k]=std::min(255.f,std::max(0.f,I[i*4+k]));b[i*4+3]=std::min(255.f,I[i*4+3]*s*255);}fwrite(b.data(),1,b.size(),F);
    int g=n/2;if(!g)break;std::vector<float>J(g*g*4);for(int y=0;y<g;y++)for(int x=0;x<g;x++){float w=0,*o=&J[(y*g+x)*4];for(int e=0;e<4;e++){float*p=&I[((y*2+(e>>1))*n+x*2+(e&1))*4],l=p[3]+.01f;for(int k=0;k<3;k++)o[k]+=p[k]*l;o[3]+=p[3]*.25f;w+=l;}for(int k=0;k<3;k++)o[k]/=w;}I=J;}fclose(F);}
