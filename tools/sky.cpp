// Poly Haven .hdr -> assets/sky.bin (RGB9_E5 upper hemisphere, u 0 = north clockwise, v 0 = zenith). ./sky in.hdr out.bin preview.bmp   Sun is rotated to the south-west.
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include <cstring>
#include <algorithm>
#include <cstdlib>
struct C{float r,g,b;};
static uint32_t e5(C c){float v[3]={c.r,c.g,c.b};for(float&x:v)x=std::min(std::max(x,0.f),65408.f);float m=std::max({v[0],v[1],v[2]});int e=std::max(-16,m>0?(int)floorf(log2f(m)):-16)+16;float d=exp2f(e-24);if((int)floorf(m/d+.5f)==512){d*=2;e++;}uint32_t q[3];for(int i=0;i<3;i++)q[i]=(uint32_t)floorf(v[i]/d+.5f);return q[0]|q[1]<<9|q[2]<<18|(uint32_t)e<<27;}
int main(int c,char**a){FILE*f=fopen(a[1],"rb");if(!f)return 1;char l[256];int w=0,h=0;while(fgets(l,256,f))if(sscanf(l,"-Y %d +X %d",&h,&w)==2)break;std::vector<C>I(w*h);std::vector<uint8_t>s(w*4);
  for(int y=0;y<h;y++){uint8_t k[4];fread(k,1,4,f);if(k[0]!=2||k[1]!=2)return 2;for(int q=0;q<4;q++)for(int x=0;x<w;){int n=fgetc(f);if(n<0)return 3;if(n>128){n-=128;int v=fgetc(f);while(n--&&x<w)s[q*w+x++]=v;}else while(n--&&x<w)s[q*w+x++]=fgetc(f);}
    for(int x=0;x<w;x++){float e=s[3*w+x]?ldexpf(1,(int)s[3*w+x]-136):0;I[y*w+x]={s[x]*e,s[w+x]*e,s[2*w+x]*e};}}fclose(f);
  auto L=[](C q){return q.r*.3f+q.g*.6f+q.b*.1f;};float mx=0;for(int y=0;y<h/2;y++)for(int x=0;x<w;x++)mx=std::max(mx,L(I[y*w+x]));
  double sx=0,sz=0,sy=0,W=0;for(int y=0;y<h/2;y++)for(int x=0;x<w;x++){float q=L(I[y*w+x]);if(q>mx*.5f){double t=(x+.5)/w*2*M_PI,p=(y+.5)/h*M_PI;sx+=q*sin(t)*sin(p);sz-=q*cos(t)*sin(p);sy+=q*cos(p);W+=q;}}
  double az=atan2(sx,-sz),el=atan2(sy,hypot(sx,sz));int sh=(int)lrint((az/(2*M_PI)-.625)*w);const int OW=2048,OH=512;std::vector<C>o(OW*OH);
  double av=0,aw=0;C am{0,0,0};for(int y=0;y<OH;y++)for(int x=0;x<OW;x++){C q=I[(y*(h/2)/OH)*w+(((x*w/OW+sh)%w+w)%w)];o[y*OW+x]=q;double s=sin((y+.5)/OH*M_PI/2),l=std::min(L(q),mx*.02f);av+=l*s;aw+=s;}
  float k=.5f/(av/aw);aw=0;for(int y=0;y<OH;y++)for(int x=0;x<OW;x++){C&q=o[y*OW+x];q.r*=k;q.g*=k;q.b*=k;float m=std::max({q.r,q.g,q.b});if(m>60){q.r*=60/m;q.g*=60/m;q.b*=60/m;}float s=sin((y+.5)/OH*M_PI/2),z=m>4?4/m:1;am.r+=q.r*z*s;am.g+=q.g*z*s;am.b+=q.b*z*s;aw+=s;}
  am.r/=aw;am.g/=aw;am.b/=aw;double A=.625*2*M_PI;float hd[6]={(float)(sin(A)*cos(el)),(float)sin(el),(float)(-cos(A)*cos(el)),am.r,am.g,am.b};
  printf("%s: sun elevation %.1f deg, peak %.0f, ambient %.2f %.2f %.2f\n",a[1],el*180/M_PI,mx*k,am.r,am.g,am.b);
  if(c>3){FILE*p=fopen(a[3],"wb");int pw=1024,ph=256;std::vector<uint8_t>b(54+pw*ph*3);b[0]='B';b[1]='M';*(int*)&b[2]=b.size();*(int*)&b[10]=54;*(int*)&b[14]=40;*(int*)&b[18]=pw;*(int*)&b[22]=-ph;*(short*)&b[26]=1;*(short*)&b[28]=24;for(int y=0;y<ph;y++)for(int x=0;x<pw;x++){C q=o[y*2*OW+x*2];float v[3]={q.b,q.g,q.r};for(int i=0;i<3;i++)b[54+(y*pw+x)*3+i]=(uint8_t)(255*powf(1-expf(-v[i]*1.2f),1/2.2f));}fwrite(b.data(),1,b.size(),p);fclose(p);}
  f=fopen(a[2],"wb");uint32_t H[4]={0x594B5353,OW,OH,12};fwrite(H,4,4,f);fwrite(hd,4,6,f);int W2=OW,H2=OH;for(int m=0;m<12;m++){std::vector<uint32_t>e(o.size());for(size_t i=0;i<o.size();i++)e[i]=e5(o[i]);fwrite(e.data(),4,e.size(),f);int nw=std::max(1,W2/2),nh=std::max(1,H2/2);std::vector<C>n(nw*nh);for(int y=0;y<nh;y++)for(int x=0;x<nw;x++){C t{0,0,0};for(int j=0;j<4;j++){C q=o[std::min(H2-1,y*2+(j>>1))*W2+std::min(W2-1,x*2+(j&1))];t.r+=q.r/4;t.g+=q.g/4;t.b+=q.b/4;}n[y*nw+x]=t;}o=n;W2=nw;H2=nh;}
  fclose(f);}
