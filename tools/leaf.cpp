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
struct Tone{float r,g,b;};
static const Tone gTone[4][5]={{{92,112,66},{104,122,74},{80,102,64},{114,126,78},{98,108,62}},{{94,112,70},{108,122,78},{82,102,68},{120,126,82},{88,104,60}},{{186,138,56},{172,112,50},{198,156,74},{150,92,48},{140,132,66}},{{78,96,60},{90,106,66},{68,88,58},{100,108,68},{84,98,56}}};
int main(int c,char**a){std::string d=a[1];const char*set[4]={"LeafSet023","LeafSet010","LeafSet007","LeafSet022"};float sz[4]={50,68,50,46};int cnt[4]={520,300,490,570};
  Im C[4],A[4];std::vector<Bx>B[4];
  for(int q=0;q<4;q++){C[q]=rd(d+"/"+set[q]+"_color.bmp");A[q]=rd(d+"/"+set[q]+"_opacity.bmp");std::vector<int> lb(256*256,0);int sx=A[q].w/256,sy=A[q].h/256;
    for(int i=0;i<65536;i++){if(lb[i]||A[q].at(i%256*sx+sx/2,i/256*sy+sy/2)[0]<128)continue;std::vector<int>s{i};lb[i]=1;Bx b{999,999,0,0};int n=0;while(s.size()){int k=s.back();s.pop_back();n++;int x=k%256,y=k/256;b.x0=std::min(b.x0,x);b.x1=std::max(b.x1,x);b.y0=std::min(b.y0,y);b.y1=std::max(b.y1,y);for(int e=0;e<4;e++){int X=x+(e==0)-(e==1),Y=y+(e==2)-(e==3);if(X<0||Y<0||X>255||Y>255)continue;int j=Y*256+X;if(lb[j]||A[q].at(X*sx+sx/2,Y*sy+sy/2)[0]<128)continue;lb[j]=1;s.push_back(j);}}
      if(n>300)B[q].push_back({(b.x0-1)*sx,(b.y0-1)*sy,(b.x1+2)*sx,(b.y1+2)*sy});}
    printf("%s %d leaves\n",set[q],(int)B[q].size());if(B[q].empty())return 1;}
  for(int q=0;q<4;q++){int ox=(q&1)*H,oy=(q>>1)*H;
    auto put=[&](int x,int y,float r,float g,float b,float al){if(x<3||y<3||x>=H-3||y>=H-3||al<=0)return;float*o=&O[((oy+y)*N+ox+x)*4];o[0]+=(r-o[0])*al;o[1]+=(g-o[1])*al;o[2]+=(b-o[2])*al;o[3]=std::max(o[3],al);};
    auto twig=[&](float x,float y,float an,float L,float w0,float cv){for(float s=0;s<L;s+=1){float w=w0*(1-s/L*.75f);an+=cv/L+rr(-.02f,.02f);x+=sinf(an);y-=cosf(an);for(int i=-(int)w-1;i<=w+1;i++)for(int j=-(int)w-1;j<=w+1;j++)if(sqrtf(i*i+j*j)<=w){float s2=.7f-.35f*i/std::max(w,1.f);put(x+i,y+j,104*s2,90*s2,70*s2,1);}}};
    float ph[4];for(float&p:ph)p=rr(0,6.28f);auto rim=[&](float t){return 230.f+16*sinf(t*3+ph[0])+12*sinf(t*5+ph[1])+8*sinf(t*8+ph[2]);};
    for(int i=0;i<15;i++){float t=i*2.39996f+rr(-.2f,.2f);twig(H/2,H/2,t,rim(t)*rr(.62f,.84f),2.6f,rr(-.5f,.5f));}
    for(int i=0;i<cnt[q];i++){float dp=(float)i/cnt[q],t=rr(0,6.2832f),R=rim(t)-sz[q]*.55f,rad=dp<.4f?R*powf(rf(),.42f):R*sqrtf(rf())*(1.02f-.30f*(dp-.4f)),X0=H/2+sinf(t)*rad,Y0=H/2-cosf(t)*rad;int src=q==2?(i%3==0?0:i%3==1?2:1):q;const Bx b=B[src][(int)(rf()*B[src].size())];
      float s=sz[q]*rr(.72f,1.12f),an=t+rr(-1.1f,1.1f)+(sinf(t)>0?.45f:-.45f),fx=rr(.66f,1),lift=.5f-.5f*(Y0-H/2)/R,sh=(.46f+.74f*powf(dp,.8f))*(.86f+.26f*lift)*rr(.80f,1.18f);Tone to=gTone[q][(int)(rf()*5)];bool hz=(b.x1-b.x0)>(b.y1-b.y0);float bw=b.x1-b.x0,bh=b.y1-b.y0,lng=std::max(bw,bh),wd=std::min(bw,bh),wh=s*wd/lng*fx,cs=cosf(an),sn=sinf(an);
      double ml=0;int mn=0;for(int y=b.y0;y<b.y1;y+=4)for(int x=b.x0;x<b.x1;x+=4)if(A[src].at(x,y)[0]>200){const uint8_t*p=C[src].at(x,y);ml+=p[0]*.3+p[1]*.6+p[2]*.1;mn++;}ml/=std::max(mn,1);
      for(int ps=0;ps<2;ps++)for(int y=-(int)s-8;y<=s+8;y++)for(int x=-(int)s-8;x<=s+8;x++){float X=x*cs+y*sn,Y=-x*sn+y*cs;float v=.5f-Y/s,u=X/wh+.5f;if(u<0||u>=1||v<0||v>=1)continue;float px=hz?b.x0+v*bw:b.x0+u*bw,py=hz?b.y0+u*bh:b.y1-v*bh;float al=A[src].at(px,py)[0]/255.f;if(al<.25f)continue;al=std::min(1.f,(al-.25f)*2);
        int tx=(int)X0+x,ty=(int)Y0+y;if(!ps){tx+=3;ty+=6;if(tx<3||ty<3||tx>=H-3||ty>=H-3)continue;float*o=&O[((oy+ty)*N+ox+tx)*4];if(o[3]>.5f)for(int k=0;k<3;k++)o[k]*=1-.30f*al;continue;}
        const uint8_t*p=C[src].at(px,py);float g=std::min(1.7f,(float)((p[0]*.3+p[1]*.6+p[2]*.1)/ml)),l=sh*(.72f+.28f*g)*(.90f+.22f*(u-.5f)*(cs>0?-1:1)+.14f*v);put(tx,ty,to.r*l,to.g*l,to.b*l,al);}}
    double m[3]={},w=0;for(int y=0;y<H;y++)for(int x=0;x<H;x++){float*o=&O[((oy+y)*N+ox+x)*4];if(o[3]>.5f){for(int k=0;k<3;k++)m[k]+=o[k];w++;}}for(int y=0;y<H;y++)for(int x=0;x<H;x++){float*o=&O[((oy+y)*N+ox+x)*4];if(o[3]<.02f)for(int k=0;k<3;k++)o[k]=m[k]/w*.8f;}printf(" cover %.2f mean %.0f %.0f %.0f\n",w/(H*H),m[0]/w,m[1]/w,m[2]/w);}
  if(c>3){By b(54+N*N*3);b[0]='B';b[1]='M';*(int*)&b[10]=54;*(int*)&b[14]=40;*(int*)&b[18]=N;*(int*)&b[22]=-N;*(short*)&b[26]=1;*(short*)&b[28]=24;for(int i=0;i<N*N;i++)for(int k=0;k<3;k++)b[54+i*3+2-k]=O[i*4+3]>.5f?std::min(255.f,O[i*4+k]):(k==2?235:200);FILE*F=fopen(a[3],"wb");fwrite(b.data(),1,b.size(),F);fclose(F);}
  FILE*F=fopen(a[2],"wb");uint32_t h[4]={0x4641454C,N,N,11};fwrite(h,4,4,F);double cov=0;for(int i=0;i<N*N;i++)cov+=O[i*4+3]>.42f;cov/=N*N;std::vector<float>I=O;for(int n=N,m=0;m<11;m++,n/=2){float lo=.3f,hi=8;for(int k=0;k<18;k++){float s=(lo+hi)/2;double cc=0;for(int i=0;i<n*n;i++)cc+=I[i*4+3]*s>.42f;(cc/(n*n)<cov?lo:hi)=s;}float s=m?hi:1;if(n<4)s=1;By b(n*n*4);for(int i=0;i<n*n;i++){for(int k=0;k<3;k++)b[i*4+k]=std::min(255.f,std::max(0.f,I[i*4+k]));b[i*4+3]=std::min(255.f,I[i*4+3]*s*255);}fwrite(b.data(),1,b.size(),F);
    int g=n/2;if(!g)break;std::vector<float>J(g*g*4);for(int y=0;y<g;y++)for(int x=0;x<g;x++){float w=0,*o=&J[(y*g+x)*4];for(int e=0;e<4;e++){float*p=&I[((y*2+(e>>1))*n+x*2+(e&1))*4],l=p[3]+.01f;for(int k=0;k<3;k++)o[k]+=p[k]*l;o[3]+=p[3]*.25f;w+=l;}for(int k=0;k<3;k++)o[k]/=w;}I=J;}fclose(F);}
