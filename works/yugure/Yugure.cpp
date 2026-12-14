// 夕映えの湖  /  Afterglow
// 風景を構成するすべての色と形を数式で描きます。
// C++17・OpenMP で描画し、動画の圧縮に FFmpeg を使います。
// 次のコマンドを順に実行すると、静止画と24秒の動画を出力できます。
// Original procedural painting. No assets, textures, fonts or external libraries.
// g++ -std=c++17 -O3 -ffast-math -fopenmp Yugure.cpp -o yugure
// ./yugure 0.287 > still.ppm             (time from 0 to 1)
// ./yugure film | ffmpeg -y -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 24 -i - -vf scale=out_color_matrix=bt709 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart Yugure.mp4
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>
#include <cstdint>
#include <omp.h>
using namespace std;
constexpr int W=1920,H=1080,L=663,SW=W+190;
constexpr float pi=3.14159265f;
float sat(float x){return min(1.f,max(0.f,x));}
float sm(float a,float b,float x){float k=sat((x-a)/(b-a));return k*k*(3-2*k);}
template<class T> T mix(T a,T b,float f){return a+(b-a)*f;}
float sq(float x){return x*x;}
struct V{
 float x,y;
 V operator+(V b)const{return{x+b.x,y+b.y};}
 V operator-(V b)const{return{x-b.x,y-b.y};}
 V operator*(float f)const{return{x*f,y*f};}
 float len()const{return sqrtf(x*x+y*y);}
 V norm()const{return *this*(1/(len()+.00001f));}
 V perp()const{return{-y,x};}
};
struct C{
 float r,g,b;
 C operator+(C o)const{return {r+o.r,g+o.g,b+o.b};}
 C operator-(C o)const{return {r-o.r,g-o.g,b-o.b};}
 C operator*(float f)const{return {r*f,g*f,b*f};}
 C operator*(C o)const{return {r*o.r,g*o.g,b*o.b};}
};
C c(int h){return C{float(h>>16),float(h>>8&255),float(h&255)};}
C lit(float a){return {a,a*.92f,a*.82f};}
uint32_t seed=1234;
float R(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return (seed>>8)/16777216.f;}
float r(float a,float b){return mix(a,b,R());}
float g(){return R()+R()+R()-1.5f;}
float field[1024][1024];
inline float n(float x,float y){
 int i=floorf(x),j=floorf(y);
 float u=x-i,v=y-j;u*=u*(3-2*u);v*=v*(3-2*v);
 float *a=field[j&1023],*b=field[(j+1)&1023];
 return mix(mix(a[i&1023],a[(i+1)&1023],u),mix(b[i&1023],b[(i+1)&1023],u),v);
}
float fb(float x,float y,int count=6,float fall=.55f){
 float f=0,w=1;
 for(int i=0;i<count;i++){
  f+=n(x,y)*w;w*=fall;
  float t=x*1.83f+y*.91f+17;y=y*1.83f-x*.91f+52;x=t;
 }return f;
}
struct Img{
 int w,h;vector<C>d;Img *mask=nullptr;
 Img(int w=W,int h=H):w(w),h(h),d(w*h){}
 C& at(int x,int y){return d[y*w+x];}
 C read(float x,float y)const{
  x=clamp(x,0.f,w-1.001f);y=clamp(y,0.f,h-1.001f);
  int i=int(x),j=int(y);x-=i;y-=j;auto p=&d[j*w+i];
  return mix(mix(p[0],p[1],x),mix(p[w],p[w+1],x),y);
 }
 void put(int x,int y,C col,float opacity){
  if(unsigned(x)<unsigned(w)&&unsigned(y)<unsigned(h)){auto &p=at(x,y);p=mix(p,col,sat(opacity));if(mask){float &m=mask->at(x,y).r;m+=sat(opacity)*(1-m);}}
 }
 // Tapered strokes, including the dry edges of the bristles.
 void mark(V a,V b,float u,float v,C col,float opacity=1,float rough=0){
  V dir=(b-a).norm();float len=(b-a).len();float z=max(u,v)+1;
  if(len<.01f){dir={1,0};len=.01f;}
  int xa=max(0,int(min(a.x,b.x)-z)),xb=min(w,int(max(a.x,b.x)+z+1));
  int ya=max(0,int(min(a.y,b.y)-z)),yb=min(h,int(max(a.y,b.y)+z+1));
  for(int y=ya;y<yb;y++)for(int x=xa;x<xb;x++){
   float t=clamp((x-a.x)*dir.x+(y-a.y)*dir.y,0.f,len);
   float rad=mix(u,v,t/len);
   float dist=V{x-a.x-t*dir.x,y-a.y-t*dir.y}.len();
   float alpha=rad+.5f-dist;
   if(rough&&alpha>-rough)alpha+=rough*n(x*.49f,y*.49f);
   if(alpha>0)put(x,y,col,opacity*min(1.f,alpha));
  }
 }
 void dot(float x,float y,float rad,C co,float op=1){mark({x,y},{x+.01f,y},rad,rad,co,op);}
 void glow(float x,float y,float rad,C co,float op){
  for(int j=max(0,int(y-rad));j<min(h,int(y+rad+1));j++)
  for(int i=max(0,int(x-rad));i<min(w,int(x+rad+1));i++){
   float f=sat(1-(sq(i-x)+sq(j-y))/sq(rad));put(i,j,co,f*f*op);
  }
 }
};
Img clouds(SW,L),dimClouds(SW,L),land(W,L),nightLand(W,L),front,alpha,texture;
float mass[SW*L],crest[W],ground[W];
float sx=1110,sy=461;
C grad(float y,initializer_list<pair<float,int>> stops){
 auto prev=*stops.begin();
 for(auto s:stops){if(s.first>y)return mix(c(prev.second),c(s.second),sat((y-prev.first)/(s.first-prev.first)));prev=s;}
 return c(prev.second);
}
// Wind-stretched layers of vapour, lit along their lower edges.
float cloudShape(float x,float y){
 float bx=x-1170;
 float v=y+.000086f*bx*bx+.037f*bx;
 float X=x/255,Y=v/103;
 float billow=fb(X*2.0f+27,Y*1.8f,6);
 float lump=fb(X+.18f*billow,Y+.39f*billow,7,.59);
 float thin=fb(X*1.24f+76,Y*3.6f+.28f*billow,6,.57f);
 float bands=.49f*cosf(v*.033f-2.7f+.65f*n(X,4));
 float cut=sm(280,20,y)*.25f+.57f*sm(265,490,v);
 float window=sm(570,100,abs(bx))*sm(185,326,y)*.96f;
 return lump*.71f+thin*.42f+bands+.19f*billow-.11f-cut-window;
}
// 雲の濃さと、夕暮れの前後の色を計算しておく。
void atmosphere(){
 #pragma omp parallel for
 for(int j=0;j<L;j++)for(int i=0;i<SW;i++){
  float x=i-170,y=j;
  float k=cloudShape(x,y);
  mass[j*SW+i]=k;
 }
 #pragma omp parallel for
 for(int j=0;j<L;j++)for(int i=0;i<SW;i++){
  float x=i-170,y=j;int id=j*SW+i;
  float k=mass[id],a=sm(-.18f,.16f,k),dx=x-sx;
  float tone=fb(x*.005f,y*.018f,5);
  float strip=fb(x*.009f,y*.114f+dx*.002f,5);
  float h=y+tone*12+strip*3;
  float ray=fb(atan2f(dx,590-y)*11,81,4);
  float beam=sm(40,290,y)*sm(540,390,y)*sm(1000,70,abs(dx));
  float mist=sm(-.4f,1.3f,strip+.43f*tone)*sm(290,510,y)*.55f;
  float shade=sm(1.48f,-.15f,k);
  float rim=0;
  for(int d:{4,12,31,64}){
   int X=clamp(int(i-d*dx/720),0,SW-1),Y=min(L-1,j+d);
   rim+=sm(.17f,-.36f,mass[Y*SW+X])*.245f;
  }
  float bright=sat(rim*.86f+.38f*shade+.1f*tone);
  float gold=sm(0.61f,1.15f,bright)*sm(680,100,abs(dx));
  for(int dusk=0;dusk<2;dusk++){
   C air=dusk?grad(h,{{-60,0x141d46},{170,0x39416e},{330,0x97628d},{440,0xdf7583},{535,0xff945b},{620,0xffc575}}):
    grad(h,{{-60,0x17436b},{118,0x4c81a1},{230,0x9da7c3},{333,0xf6ac9d},{411,0xffb26a},{540,0xffdb79},{630,0xffe4a2}});
   air=air+lit(tone*5+strip*1.7f+beam*ray*9);
   C base=dusk?grad(h,{{0,0x231f44},{210,0x442e59},{365,0x793957},{510,0xd9514e}}):
    grad(h,{{0,0x3b4169},{170,0x754f77},{308,0xb85d77},{440,0xf76f53},{545,0xff985c}});
   C fire=dusk?grad(h,{{0,0x664772},{220,0xbd5477},{390,0xff6056},{540,0xffb442}}):
    grad(h,{{0,0xdb7e94},{166,0xff8b77},{320,0xffae62},{500,0xffdc72}});
   C color=mix(base,fire,bright*bright)+lit(strip*3+tone*6);
   color=mix(color,dusk?c(0xff9a4c):c(0xffe687),gold*.78f);
   C sky=mix(air,color,a);
   sky=mix(sky,fire+lit(9),mist*.72f);
   sky=sky+lit(3*strip+1.8f*fb(x*.05f,y*.21f,3));
   (dusk?dimClouds:clouds).at(i,j)=sky;
  }
 }
}
float line(float x,const vector<V>&points){
 V p=points[0];for(V q:points){if(x<=q.x&&q.x>p.x)return mix(p.y,q.y,sat((x-p.x)/(q.x-p.x)));p=q;}return p.y;
}
void ridge(int level,vector<V> points,int dark,int light,int haze,float rock,float tree){
 vector<float> top(W),border(W);
 for(int x=0;x<W;x++){
  float y=line(x,points)+rock*(fb(x/68.f,level*23+4,7,.59)+.15f*n(x*.32f,78));
  border[x]=top[x]=y;
 }
 if(tree>0){
  for(float x=0;x<W;x+=r(.65f,2.3f)){
   float h=tree*r(.22f,1.34f)*(.8f+.43f*n(x*.031f,13))*(.54f+.46f*sm(200,700,abs(x-sx)));
   float w=h*r(.09f,.21f);
   for(int i=max(0,int(x-w));i<=min(W-1,int(x+w));i++)
    border[i]=min(border[i],top[int(x)]-h*(1-abs(i-x)/w*r(.68f,1.38f)));
  }
 }
 #pragma omp parallel for
 for(int x=0;x<W;x++){
  float fall=clamp((x-sx)*.0018f,-1.f,1.f);
  for(int y=max(0,int(border[x]));y<L;y++){
   float d=y-top[x];
   float q=x+fall*d*.58f+8*fb(x*.033f,y*.036f,4);
   int u=clamp(int(q),12,W-13);
   float slope=(top[u+10]-top[u-10])*.042f;
   float brush=fb(q*.081f,y*.032f,5);
   float face=n(q*.027f,y*.007f)+brush*.38f;
   float sunward=sm(.05f,1.2f,(-slope*fall+face*.6f));
   float fog=sm(0,212,d)*.43f+.46f*sm(512,700,y);
   C tint=c(dark);
   float alp=0;
   if(level<3){
    alp=(sunward*.78f+.19f*sm(-.9f,.6f,face))*sm(176,1,d);
    tint=mix(tint,c(light),alp);
    tint=tint+lit(brush*3.3f);
   }else{
    float pines=fb(x*.18f,y*.05f,4);
    float belt=fb(x*.019f,(y-x*.28f)*.039f,5);
    float val=(belt*.39f+brush*.23f+pines*.41f);
    tint=mix(tint,c(light),sat(val+.05f)*.49f);
    tint=tint+lit(pines*2.9f);
    fog*=.82f;
   }
   float veils=sm(552,664,y)*(.45f+.35f*fb(x*.005f,y*.083f,4));
   tint=mix(tint,c(haze),sat(fog+veils*(level<5?.28f:.075f)));
   if(level>=5)tint=mix(tint,c(dark)*.83f,sm(646,663,y)*.58f);
   float scattering=expf(-sq((x-sx)/(590.f-level*54)))*(.80f-level*.108f);
   tint=mix(tint,c(0xffb165),scattering);
   C eve=tint*C{.68,.53,.71}+C{8,4,14};
   eve=mix(eve,c(0xe64a4e),scattering*.48f);
   land.at(x,y)=tint;nightLand.at(x,y)=eve;
  }
  crest[x]=min(crest[x],border[x]);
 }
}
// 遠景から順に稜線を重ね、大気の色と樹影で距離を表現する。
void landscape(){
 fill(crest,crest+W,L);
 ridge(0,{{0,355},{418,441},{516,378},{563,431},{646,402},{723,458},{790,490},{844,487},{920,542},{988,527},{1105,575},{1176,557},{1240,508},{1274,516},{1354,445},{1399,477},{1480,413},{1700,423},{1920,300}},0x9b6280,0xffb078,0xffb181,10,0);
 ridge(1,{{0,436},{413,455},{503,471},{613,444},{690,498},{741,481},{830,547},{926,552},{1040,610},{1190,594},{1315,526},{1390,488},{1459,419},{1488,428},{1563,350},{1599,398},{1624,382},{1680,459},{1730,428},{1806,380},{1920,414}},0x78547b,0xf3957a,0xffac8e,10,0);
 ridge(2,{{0,390},{220,495},{454,523},{519,506},{630,528},{826,604},{939,580},{1036,605},{1140,626},{1227,596},{1310,586},{1396,547},{1522,484},{1599,496},{1738,422},{1795,453},{1920,371}},0x5b486d,0xbb748a,0xf19a8a,7,0);
 ridge(3,{{0,443},{323,451},{480,502},{599,568},{689,568},{798,606},{947,618},{1035,651},{1167,639},{1282,633},{1381,598},{1570,559},{1700,508},{1796,530},{1920,455}},0x444569,0x955778,0xdd8792,5,5);
 ridge(4,{{0,450},{370,507},{517,563},{582,573},{681,601},{758,633},{865,646},{906,660},{942,692},{1203,700},{1273,657},{1388,615},{1447,617},{1571,591},{1646,603},{1753,552},{1920,477}},0x2d3654,0x795172,0xab6e80,4,11);
 ridge(5,{{0,471},{150,517},{301,518},{488,597},{548,597},{626,629},{681,642},{730,666},{832,733},{1364,755},{1470,671},{1551,646},{1624,620},{1714,630},{1848,549},{1920,534}},0x1c2d47,0x674359,0x81516b,4,23);
 ridge(6,{{0,536},{210,556},{319,621},{370,622},{476,660},{562,717},{1624,757},{1712,685},{1790,657},{1863,611},{1920,595}},0x122236,0x493449,0x503951,3.6,38);
}
// 紙の繊維と、長さ・向きの異なる筆跡を重ねる。
void canvas(){
 for(auto &a:field)for(auto &v:a)v=r(-1,1);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float curl=n(x*.01f,y*.022f);
  float u=x*.141f,v=y*.33f+x*.035f*curl;
  float paper=.94f*field[y&1023][x&1023]+.66f*n(x*.42f,y*.5f);
  float f=fb(x*.031f,y*.074f,4);
  texture.at(x,y)={1.65f*n(u,v)+1.25f*f+paper*.46f, .81f*n(u+11,v)+.49f*f+.34f*paper, paper*3+f*1.5f};
 }
 for(int i=0;i<282000;i++){
  float x=r(0,W),y=r(0,H);
  float angle=g()*.18f+(x-1100)*-.00022f+n(x*.014f,y*.02f)*.26f;
  if(y>L)angle*=.17f;
  float sz=r(.35f,1.4f),d=r(1,12)*sz;
  V a{x,y},b{x+d,y+angle*d};
  C offset={g()*2.8f,g()*1.94f,g()*8};
  texture.mark(a,b,sz*r(.4,2.2),sz*r(.3,1.8),offset,r(.16,.64),.8);
  if(R()<.28)texture.mark(a+V{0,1.5},b+V{0,1.5},.5,.24,{0,0,r(-12,16)},.43);
 }
}
void sky(Img &im,float t,float ds,float sunX,float sunY){
 float drift=14+142*t;int it=int(drift);float f=drift-it;
 for(int y=0;y<L;y++)for(int x=0;x<W;x++){
  float dx=x-sunX,dy=y-sunY;
  int i=y*SW+x+170-it;
  C a=mix(clouds.d[i],clouds.d[i-1],f),b=mix(dimClouds.d[i],dimClouds.d[i-1],f);
  C sky=mix(a,b,ds);float k=mix(mass[i],mass[i-1],f);
  float cover=sm(-.14f,.32f,k);
  float rr=dx*dx+dy*dy,dist=sqrtf(rr);
  float wide=1/(1+rr/72000.f),hot=1/(1+rr/6800);
  float sunset=sm(531,617,sunY);
  float edge=sm(49.6f,47.4f,dist)*(1-cover*.94f);
  sky=mix(sky,mix(c(0xffab43),c(0xff692f),ds),wide*(.73f+.08f*ds)*(1-.43f*cover));
  sky=sky+C{105,89,34}*(hot*(1-.4f*cover)*(1-.67f*sunset));
  sky=mix(sky,C{255,255,219}-C{0,5,49}*ds,edge);
  if(y>=crest[x]){
   C mountain=mix(land.at(x,y),nightLand.at(x,y),ds);
   sky=mountain;
  }
  float bleed=(1/(1+rr/21500.f))*(1-sunset*.77f);
  sky=sky+C{65,30,6}*bleed;
  if(y>=crest[x])sky=sky+C{55,32,8}*(hot*(1-sunset));
  im.at(x,y)=sky;
 }
}
// 遠近に合わせて波の間隔を変え、水面の傾きで反射の位置をずらす。
void lake(Img &im,float t,float ds,float sunX,float sunY){
 float sec=t*24;
 float visible=1-sm(549,611,sunY);
 for(int y=L;y<H;y++){
  float z=(y-L)/float(H-L),p=.075f+z;
  float h=logf(p)*88.f;
  float y0=2*L-y-2;
  float band=n(42,h*3.4f+sec*1.01f);
  for(int x=0;x<W;x++){
   float X=x/(8+z*31);
   float swell=n(X*.31f+.34f*sec,h*.29f+sec*.96f);
   float chop=n(X+sec*.59f,h+sec*1.33f+.59f*swell);
   float fine=n(X*2.49f-sec*.77f,h*2.43f+sec*1.85f+chop*.52f);
   float slope=.57f*swell+chop*.73f+fine*.51f+band*.26f;
   float x0=x+(slope*17+fine*11)*p;
   float yy=y0-slope*(9+z*113)-fine*12*p;
   C reflection=im.read(x0,min(float(L-2),yy));
   float dx=x-sunX;
   float blue=sm(150,820,abs(dx));
   C deep=mix(c(0x9c6380),c(0x32486c),blue);
   deep=mix(deep,c(0x282947),ds*.71f);
   C col=mix(reflection*C{.91f,.89f,.97f},deep,.11f+z*.43f);
   col=col+lit((slope*17+fine*7)*(.46f+z*.69f));
   float u=dx/(115+z*202);
   float path=1/(1+u*u*1.9f);
   col=mix(col,mix(c(0xff9b42),c(0xff5339),ds),path*(.45f+.12f*chop));
   float w=(46+z*95);
   float line=abs(dx+chop*p*49+swell*p*39+band*20)/w;
   float sparkle=sm(.49f,.74f,chop*.51f+fine*.53f+swell*.24f+.36f*band+.36f-.54f*line);
   float soft=sm(1.3f,.0f,line)*(.48f+.29f*slope);
   col=col+C{95,97,42}*((sparkle+soft)*(.15f+.85f*visible));
   col=mix(col,C{255,255,210},sparkle*visible*.9f);
   col=col+C{40,27,18}*(sm(.76f,1.4f,slope)*(.5f+.55f*path));
   float gleam=sm(.59f,.96f,n(x*.012f+sec*.4f,h*1.66f+sec*1.04f)+.24f*fine);
   col=col+C{50,49,34}*(gleam*path*(.38f+visible*.62f));
   im.at(x,y)=col;
  }
 }
}
// A pine shaped by the prevailing wind.
C bark=c(0x201928);
void limb(V a,V b,float w,float e,float curve=.055f,int dep=0){
 V nor=(b-a).norm().perp();
 if((b-a).len()>max(9.f,w*1.28f)&&dep<8){
  V m=mix(a,b,.49f)+nor*(r(-curve,curve)*(b-a).len());
  float h=mix(w,e,r(.35,.64));
  limb(a,m,w,h,.093f,dep+1);limb(m,b,h,e,.093f,dep+1);return;
 }
 C shade=mix(bark,c(0x533039),sm(90,580,b.x)*.32f);
 front.mark(a,b,w,e,shade,1,min(w*.22f,1.4f));
 if(w<1.3f)return;
 if(nor.x+nor.y*.4f<0)nor=nor*-1;
 front.mark(a+nor*(w*.76f),b+nor*(e*.76f),.22f*w,.22f*e,c(0x713a31),.7,1);
 if(R()<.7)front.mark(a+nor*(w*.93f),b+nor*(e*.93f),max(.5f,.046f*w),e*.064f,c(0xff9442),r(.36,.82),.8);
 for(int i=0;i<w*.82f;i++){
  float f=r(-.87f,.82f);
  V u=a+nor*(w*f),v=b+nor*(e*(f+g()*.32f));
  front.mark(mix(u,v,r(-.19,.55)),v,r(.32,1.7),.23,f>.28?c(0xb15432):c(R()>.43?0x080f1c:0x63414a),r(.16,.62),.55);
 }
}
void twig(vector<V> path,float w,float e){
 for(int i=1;i<(int)path.size();i++){
  float dw=(e-w)/(path.size()-1);
  limb(path[i-1],path[i],w+dw*(i-1),w+dw*i,.077f);
 }
}
void fan(V pos,float scale){
 float s=scale;
 C core=c(0x17202b);
 for(int i=0;i<32;i++){
  float a=r(-3.38f,.34f);
  float len=r(.41,1.2)*s;
  V z=pos+V{len*cosf(a),len*.64f*sinf(a)};
  float value=sat((z.x-pos.x)*.38f/s-(z.y-pos.y)*.85f/s+g()*.47f);
  C leaf=mix(core,c(0x574036),value*.48f)+lit(g()*6);
  front.mark(pos,z,s*.20f,s*.13f,leaf,.96f,1.4f);
  for(int k=0;k<8;k++){
   float angle=a+g()*1.69f;
   V end=z+V{cosf(angle),sinf(angle)*.83f}*(r(3,10)+s*.2f);
   C col=leaf+lit(g()*8);
   if(value>.58&&R()<.22f)col=mix(leaf,c(0xff8130),r(.14,.73));
   front.mark(z,end,r(.63f,1.58f),.23f,col,r(.61f,.97f),.68f);
  }
 }
}
void spray(V a,V b,float w,float size,int order){
 V v=b-a;
 V m=a+V{v.x*.64f,v.y*.31f+abs(v.x)*r(-.11,.17)};
 limb(a,m,w,.68f*w,.108);limb(m,b,.7f*w,.6f*w,.135);
 if(order==0){
  fan(b,size);return;
 }
 int k=order==1?5:4;
 for(int i=0;i<k;i++){
  float fraction=(i+R()*.77f)/k;
  V o=mix(m,b,fraction);
  if(i==0)o=mix(a,m,.75f);
  float spread=(i%2==0?-1:1);
  float length=size*r(1.2,2.2)*order;
  V end=o+V{length*spread*(.48f+abs(g())*.62f)+v.x*.28f,-length*r(.18,.99)+v.y*.034f};
  if(i==k-1)end.x=o.x+copysignf(length,v.x);
  spray(o,end,w*.49f,size*r(.81f,1.07f),order-1);
 }
}
void pine(){
 twig({{97,908},{106,818},{138,714},{143,625},{218,493},{223,431},{196,349},{257,279},{276,215},{326,179},{350,114}},41,5);
 twig({{103,844},{74,871},{-35,894}},32,4);
 twig({{118,861},{177,903},{236,895},{291,938}},23,3);
 twig({{214,474},{116,406},{88,327},{26,254},{-55,244}},19,4);
 twig({{141,660},{63,591},{-11,563}},16,3);
 twig({{161,586},{213,561},{292,581},{348,553},{438,539},{494,496}},14,1.7);
 twig({{211,490},{276,483},{351,397},{398,393},{451,372}},11,2);
 twig({{199,362},{294,312},{358,310},{434,268},{542,262}},15,3);
 twig({{250,289},{189,214},{103,183},{55,183}},13,3);
 twig({{279,212},{359,204},{455,149}},9,2);
 twig({{146,619},{195,667},{254,671},{289,652}},6,1);
 twig({{211,664},{247,701},{271,709}},2,.4);
 twig({{323,552},{373,558},{412,580},{457,575}},3.2,.45);
 twig({{389,566},{438,563},{455,544}},1.8,.35);
 twig({{294,315},{357,338},{403,323}},3,.5);
 for(auto v:vector<vector<float>>{
  {26,257,-14,167,13,16},{79,313,105,265,8,17},{44,269,-21,240,9,20},
  {181,214,127,145,8,19},{155,191,66,107,7,18},{255,238,228,180,7,13},
  {343,139,380,108,7,19},{332,155,266,104,9,15},{374,192,465,153,8,15},
  {443,159,513,158,5,12},{346,306,397,261,7,14},
  {437,268,514,241,6,16},{525,265,601,242,4,13},{496,262,553,286,4,10},
  {362,396,439,374,5,13},{326,426,326,404,5,11},{437,376,513,382,4,12},
  {113,402,51,357,9,17},{96,380,-5,410,8,19},{85,367,127,355,6,13},
  {20,585,44,525,7,14},{63,590,-1,551,7,14},
  {260,573,309,529,5,11},{377,551,418,505,5,14},{458,524,518,508,4,11},
  {493,498,569,478,3,9},{-30,693,35,678,6,13}
 }){
  spray({v[0],v[1]},{v[2],v[3]},v[4],v[5],2);
 }
}
void shore(){
 vector<V> edge={{0,827},{88,838},{159,866},{250,886},{345,929},{388,938},{418,977},{552,989},{661,1047},{780,1113},{1420,1140},{1559,1064},{1640,1034},{1718,991},{1790,1006},{1870,932},{1920,905}};
 for(int x=0;x<W;x++){
  float lineY=line(x,edge)+fb(x*.018f,71)*11;
  ground[x]=lineY;
  for(int y=max(0,int(lineY));y<H;y++){
   float d=y-lineY;
   float soil=fb(x*.022f,y*.051f,5);
   float heat=sm(110,0,d+soil*34);
   front.put(x,y,mix(c(0x101526),c(0x723a33),heat*.55f)+lit(soil*6),1);
  }
 }
 for(int i=0;i<5800;i++){
  int x=int(r(0,W));float h=ground[x]+r(-6,115);
  if(h>H+10)continue;
  V o{float(x),h};float u=r(3,24);
  C col=mix(c(0x101424),c(0xbd5732),R()*.5f*sm(73,0,h-ground[x]));
  front.mark(o,o+V{g()*14,-u},r(.9,3.4),.4,col,.76,1);
 }
}
void foreground(){
 front.mask=&alpha;shore();pine();
 // Light on exposed ridges of the bark.
 for(int y=360;y<863;y++)for(int x=15;x<320;x++){
  float a=alpha.at(x,y).r;
  if(a<.85f)continue;
  float f=fb((x+.32f*y+11*n(x*.043f,y*.031f))*.17f,y*.041f,4);
  float edge=sm(1,.06f,alpha.at(x+4,y-1).r);
  front.at(x,y)=front.at(x,y)+C{13,6,2}*f+C{114,53,17}*(edge*sat(.49f+f*.7f));
 }
}
// Stems are quadratic arcs. The gust travels along each bank.
struct Stem{V root,axis;float bend,weight,seed;C pigment;int form;};
vector<Stem> reeds;
void meadow(){
 for(int i=0;i<2920;i++){
  float x=R()>.52f?r(-44,781):r(1410,1965);
  float m=ground[clamp(int(x),0,W-1)];
  float z=r(1,175);
  float clump=.72f+.36f*n(.022f*x,4)+.16f*n(.069f*x,17);
  if(x>1400)clump*=1.24f;
  float h=r(23,122)*clump;
  float a=g()*h*.82f+12;
  int form=0;
  float l=R();
  if(l<.073f){form=1;h=min(239.f,h*r(1.58,2.38));a*=.79f;}
  else if(l<.183f){form=2;h*=r(1.08,1.52);a*=.64f;}
  if(m+z-h>H+9)continue;
  C pigment=mix(c(0x101422),c(0x85412a),R()*sm(128,0,z)*.83f)+lit(g()*9);
  float weight=form==0?r(.64,2.7):r(.76,1.61);
  reeds.push_back({{x,m+z},{a,-h},r(-25,29),weight,r(0,1),pigment,form});
 }
 sort(reeds.begin(),reeds.end(),[](const Stem&a,const Stem&b){return a.root.y<b.root.y;});
}
void grass(Img &im,float sec,float ds){
 C cool=mix(C{1,1,1},C{.50,.49,.70},ds);
 for(auto &s:reeds){
  float x=s.root.x,h=-s.axis.y;
  float wind=(.054f*sinf(1.86f*sec-.014f*x+1.13f*s.seed)+.027f*sinf(3.28f*sec-.038f*x+s.seed*2)+.018f*sinf(sec*4.2f+.06f*x))*h;
  V mid=s.root+V{s.axis.x*.32f+s.bend*.31f+wind*.23f,-h*.59f};
  V end=s.root+s.axis+V{wind,wind*(.14f+s.axis.x*.002f)};
  V last=s.root;
  C col=s.pigment*cool;
  float alpha=s.weight;
  for(int j=1;j<=8;j++){
   float u=j/8.f;
   V next=mix(mix(s.root,mid,u),mix(mid,end,u),u);
   float radius=s.weight*(1-(s.form?.64f:.94f)*u);
   im.mark(last,next,alpha,radius,col,.98f);
   if(s.seed>.76f&&j>4)im.mark(last+V{.58f,-.5},next+V{.58f,-.5},.48f,.26f,c(0xfda44f)*cool,.71);
   alpha=radius;last=next;
  }
  if(s.form==1){
   V dir=(end-mid).norm();
   float len=h*.2f+6;
   C straw=mix(c(0x9d5137),c(0xffc166),s.seed)*cool;
   im.mark(end,end+dir*len,.94,.19,straw);
   for(int j=0;j<20;j++){
    float u=j*.05f;
    float e=field[j][int(s.seed*850)];
    V a=end+dir*(u*len),b=a+dir*(len*.28f*(1+e*.3f))+dir.perp()*(e*(1-u*.65f)*8);
    im.mark(a,b,1.33f,.18f,mix(col,straw,.58f+e*.39f),.93f,.38);
   }
  }else if(s.form==2){
   C petal=(s.seed>.55?c(0xffc168):s.seed>.25?c(0xff6e33):c(0xffdf9d))*cool;
   float size=2.78f+3.17f*s.seed;
   for(int j=0;j<7;j++){
    float theta=j*.8976f+s.seed*17;
    V o=V{cosf(theta),sinf(theta)*.61f-.36f}*size;
    im.mark(end,end+o,.97f,1.38f,petal+lit(sinf(theta)*20),.9f);
   }
   im.dot(end.x,end.y,1.6f,c(0x7b3921)*cool);
  }
 }
}
// Bird silhouettes crossing the valley, with intermittent flaps and banking.
void birds(Img &im,float sec,float ds){
 int i=0;
 for(V offset:vector<V>{{0,0},{56,-28},{86,13},{151,5},{192,-17},{268,-58},{291,-39}}){
  i++;
  float phase=i*1.93f;
  float x=1685-sec*86+offset.x+8*sinf(sec*.68f+phase);
  float y=286+offset.y+57*sinf(.225f*sec)+9*sinf(.91f*sec+phase)+10*cosf(.54f*sec);
  if(x<-35||x>W+35)continue;
  float scale=(.68f+.25f*sin(phase*.76f)+.14f*sin(.24f*sec))*(i>=6?.53f:1.f);
  float burst=sm(-.12f,.54f,sinf(2.12f*sec+phase*.93f));
  float cycle=sec*(14.36f+i*.16f)+phase;
  float stroke=mix(-.25f+.09f*sinf(sec+phase),sinf(cycle)*.88f,burst);
  float wrist=mix(.11f,cosf(cycle)*.52f,burst);
  float bank=.44f*sinf(sec*1.4f+phase)+.26f;
  V body{x,y};
  C ink=mix(c(0x211e32),c(0x823d2b),sm(412,69,abs(x-1120))*.57f);
  im.mark(body+V{-7*scale,0},body+V{6*scale,-.2f},1.29f*scale,.49f*scale,ink);
  im.mark(body+V{-4*scale,0},body+V{1*scale,0},1.91f*scale,1.64f*scale,ink);
  for(float side:{-1.f,1.f}){
   float s=scale*(1+side*.16f);
   float lift=stroke+side*bank;
   V elbow=body+V{side*8.f-2.7f,lift*8.f-3.5f}*s;
   V tip=body+V{side*(17-abs(stroke)*4.1f)+2,lift*16-wrist*12}*s;
   V joint=mix(elbow,tip,.44f)+V{0,-1.47f*s};
   im.mark(body,elbow,1.39f*s,1.72f*s,ink);
   im.mark(elbow,joint,1.78f*s,1.18f*s,ink);
   im.mark(joint,tip,1.24f*s,.18f,ink);
  }
 }
}
// 鳥、前景、風になびく草、蛍の順に描く。
void animate(Img &im,float t,float ds){
 float sec=t*24;
 birds(im,sec,ds);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float a=alpha.at(x,y).r;
  if(a==0)continue;
  C col=front.at(x,y)*mix(C{1,1,1},C{.51,.58,.81},ds);
  im.at(x,y)=col+im.at(x,y)*(1-a);
 }
 grass(im,sec,ds);
 for(int i=0;i<78;i++){
  float h=field[31][i]*.5f+.5f,phase=field[39][i]*6;
  float x=(i%2?1620:242)+field[37][i]*379+sec*6+26*sinf(.6f*sec+phase);
  float y=994+field[33][i]*145-4*sec+16*cosf(.71f*sec+phase);
  float alpha=sm(.12f,1.f,cosf(sec*(.9f+h)+phase*3))*(.38f+ds*.54f);
  im.glow(x,y,5+h*8,c(0xff9628),.25f*alpha);
  im.dot(x,y,.67f+h*1.15f,c(0xffde76),alpha);
 }
}
struct Pixel{unsigned char r,g,b;};
struct Frame{
 Img im;vector<Pixel> rgb=vector<Pixel>(W*H);
 void render(float t){
  float ds=sm(.065f,1.08f,t);
  float sunX=sx+40*t,sunY=sy+174*t;
  sky(im,t,ds,sunX,sunY);
  lake(im,t,ds,sunX,sunY);
  animate(im,t,ds);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   C warp=texture.at(x,y);
   float q=y<L?.88f:.45f;
   if(y<410)q*=1-.79f*sm(400,359,y)*sm(97,160,y)*sm(568,722,x);
   if(y>=L)q*=1-.55f*sm(1490,1800,x);
   if(abs(y-sunY)<60&&abs(x-sunX)<60)q=.31f;
   C color=im.read(x+warp.r*q,y+warp.g*q);
   float vignette=1-.094f*sq(sq((x-980)/1060.f)+sq((y-500)/850.f));
   float luma=color.r*.28f+color.g*.58f+color.b*.14f;
   color=mix(C{luma,luma,luma},color,1.125f);
   color=color*vignette+lit(warp.b);
   color.b+=sm(132,25,luma)*2.6f;
   color.g+=sm(142,30,luma)*sm(85,180,color.b)*5;
   auto chan=[](float f){return (unsigned char)clamp(f+.5f,0.f,255.f);};
   rgb[y*W+x]={chan(color.r),chan(color.g),chan(color.b)};
  }
 }
 void emit(){fwrite(rgb.data(),sizeof(Pixel),W*H,stdout);}
};
int main(int argc,char **argv){
 canvas();atmosphere();landscape();foreground();meadow();
 if(argc>1&&string(argv[1])=="film"){
  #pragma omp parallel num_threads(6)
  {
   Frame frame;
   #pragma omp for ordered schedule(dynamic,1)
   for(int i=0;i<576;i++){
    frame.render(i/575.f);
    #pragma omp ordered
    {frame.emit();if(i%48==0)fprintf(stderr,"%d s\n",i/24);}
   }
  }
 }else{
  Frame frame;frame.render(argc>1?atof(argv[1]):.18f);
  printf("P6\n%d %d\n255\n",W,H);frame.emit();
 }
}
