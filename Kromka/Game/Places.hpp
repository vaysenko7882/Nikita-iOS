#pragma once
#include "People.hpp"
namespace kr {
inline void radio(Mesh& m,V p,float f=1){
 m.box(p,V{.57,.32,.2}*f,0xc3a17a,Boards,.55);
 m.box(p+V{0,0,.104}*f,V{.54,.29,.02}*f,coal);
 m.box(p+V{-.05,.083,.12}*f,V{.36,.06,.02}*f,0xffbb60,Glow);
 for(int j=0;j<13;j++)m.box(p+V{-.208f+j*.026f,.08,.134}*f,V{.003,.022,.005}*f,coal);
 for(int j=0;j<8;j++)m.box(p+V{-.05f,-.1f+j*.018f,.12}*f,V{.4,.007,.01}*f,0x94897c);
 for(int j:{1,-1})m.rod(p+V{.205f,.07f*j,.11f}*f,p+V{.205f,.07f*j,.15f}*f,.041f*f,.04f*f,0xb8b7ab);
 m.rod(p+V{.22,.14,0}*f,p+V{-.14,.78,0}*f,.008f,.004f,ivory);
}
inline void desk(Terrain& b,float x,float z,float w,float h=.78f,float d=.76f){
 auto& m=b.m;
 m.box({x,h-.04f,z},{w,.08f,d},ivory,Wood,1.8);
 for(int i:{-1,1})for(int j:{-1,1})m.box({x+i*(w*.5f-.08f),h*.5f,z+j*(d*.5f-.08f)},{.07f,h,.07f},0x795641);
 b.stop(x,z,w,d);
}
inline void boxes(Mesh& m,V p,float w=.75f){
 m.box(p+V{0,w*.5f,0},{w,w,w},0xeaba80,Boards,w);
 for(float a:{-.36f,.36f}){
  m.box(p+V{a*w,w*.51f,0},{.057f*w,w*1.04f,w*1.02f},iron);
  m.box(p+V{0,(a+.5f)*w,0},{w*1.025f,w*.06f,w*1.025f},0x8c633f);
 }
 m.box(p+V{0,w*.55f,w*.51f},{w*.32f,w*.2f,.02f},ivory);
}
inline void shelves(Terrain& b,float x,float z,float w,int rows){
 Mesh& m=b.m;float h=.37f*rows;
 for(float i:{-1.f,1.f})m.box({x+i*w*.5f,h*.5f,z},{.06f,h,.34f},0x805642);
 m.box({x,h*.5f,z-.16f},{w,h,.035f},0x4c382d);
 for(int r=0;r<=rows;r++){
  m.box({x,r*.37f,z},{w+.07f,.04f,.36f},0xaf8259);
  if(r==rows)break;
  int cs[]={navy,ivory,red,0x527b66,0xbb8237,0x763e36};
  for(int j=1;j<int(w*11)-1;j++){
   if(rnd(j*43+r)<.13f)continue;
   float t=.15f+.15f*rnd(r*111+j);V p{x-w*.5f+j*.09f,.37f*r+.02f+t*.5f,z+.015f};
   m.box(p,{.082f,t,.21f},cs[int(rnd(r*47+j)*5.99f)]);
   m.box(p+V{0,t*.28f,.108f},{.052f,.015f,.005f},cedar);
  }
 }
 b.stop(x,z,w+.06f,.34f);
}
inline void ball(Mesh& m,V p,float r){
 m.oval(p,{r,r,r},0xe57532,Paint,18,12);m.ring(p,r,r*.021f,cream);
 for(int i=0;i<24;i++){
  float a=tau*i/24,b=a+tau/24;
  m.rod(p+V{cosf(a),sinf(a),0}*r,p+V{cosf(b),sinf(b),0}*r,r*.018f,r*.018f,cream,Paint,5,false);
 }
}
inline void pine(Mesh& m,float x,float z,float h,float y=0){
 m.rod({x,y,z},{x,y+h*.89f,z},h*.039f,h*.009f,0xb4a091,Bark,7);
 for(int i=0;i<7;i++){
  float t=i*.098f,w=h*(.216f-i*.026f),b=y+h*(.182f+t);
  for(int j=0;j<12;j++){
   auto pt=[&](int k){int n=k%12;float r=1-.26f*(k%2)-.18f*rnd(n*51+i);return V{x,b+h*(k%2)*.034f,z}+front(tau*(n+.38f*i)/12)*(w*r);};
   V a=pt(j),c=pt(j+1),top={x,b+h*(.36f-.024f*i),z};
   V normal=cross(c-a,top-a).unit();if(normal.y<0)normal=normal*-1;
   m.face(a,c,top,top,normal,j%3?0x2d594a:0x416653,Cloth,1.8);
   m.face(a,c,{x,b,z},{x,b,z},up*-1,0x294638);
  }
 }
}
inline void room(Terrain& b,bool school){
 auto& m=b.m;float w=school?5.4f:3.85f,d=school?5.f:3.48f,h=school?3.9f:3.02f;
 b.bounds(w,d);
 m.floor(0,0,2*w,2*d,0,0xf5ebdf,Wood,2.4);
 for(float j:{-1.f,1.f}){
  m.box({0,h/2,j*(d+.06f)},{w*2,.12f+h,.12f},school?0xc6decc:0xfff6df,school?Plaster:Paper,school?3:1.55f);
  m.box({0,.077f,j*(d-.02f)},{w*2,.15f,.05f},0x674838);
  m.box({j*(w-.02f),.077f,0},{.05f,.15f,d*2},0x674838);
  m.box({0,h-.09f,j*(d-.04f)},{2*w,.13f,.12f},ivory);
 }
 m.box({w+.05f,h*.5f,0},{.1f,h,2*d},ivory,Plaster,3);
 m.box({-w-.05f,.35f,0},{.1f,.7f,2*d},ivory,Plaster,3);
 m.box({-w-.05f,h-.2f,0},{.1f,.4f,2*d},ivory);
 for(float j:{-1.f,1.f})m.box({-w-.05f,h/2,j*(d-.45f)},{.1f,h,.9f},ivory,Plaster,2);
 for(int i=-2;i<=2;i++)m.box({-w,h/2,i*(d-.88f)/2},{.1f,h,.08f},ivory);
 m.box({-w,h*.64f,0},{.12f,.064f,2*d},ivory);m.box({-w,.7f,0},{.42f,.06f,2*d},ivory);
 for(float j:{-1.f,1.f})for(int i=0;i<10;i++)m.pole({-w+.17f+sinf(i*2.7f)*.046f,.16f,j*(d-.64f-i*.064f)},h-.21f,.057f,school?0xadd0bf:0xe6b885,Cloth,8);
 m.box({0,h+.032f,0},{2*w,.064f,d*2},0xfff8ea,Plaster,3);
 for(int i=-1;i<=1;i++){
  V p{i*w*.55f,h-.47f,0};
  m.pole(p,.46f,.014f,coal);m.rod(p-up*.1f,p+up*.17f,.29f,.08f,0xeeae64);m.oval(p-up*.11f,{.24f,.06f,.24f},0xffe6ae,Glow);
 }
 for(int j=0;j<12;j++)pine(m,-w-4-rnd(j)*7,j*2.4f-12,3.8f+3*rnd(j+99),-1.f);
 m.floor(-w-12,0,24,52,-.7f,ivory,Grass,3);
 if(school){
  m.box({0,1.7,-d+.045f},{4,1.58,.075},cedar);
  m.box({0,1.7,-d+.092f},{3.92,1.5,.04},0x204940);
  for(int i=0;i<24;i++)m.box({-1.6f+rnd(i)*3,1.21f+int(rnd(i+120)*6)*.19f,-d+.12f},{.05f+.19f*rnd(103+i),.012,.01},0xaac3b4);
  for(int i=-1;i<2;i++)for(int j=0;j<3;j++){
   float x=i*2.35f,z=j*1.94f-1.5f;
   desk(b,x,z,1.55);
   m.box({x,.49f,z+.61f},{.56,.06,.42},0xcb9949);m.box({x,.7f,z+.84f},{.54,.42,.055},0xbd793f);
   for(float k:{-.2f,.2f})m.pole({x+k,0,z+.62f},.47f,.035f,iron);
   b.stop(x,z+.69f,.5,.38);
   m.box({x-.31f,.81f,z},{.34,.056,.25},j==0?red:navy);
   m.box({x+.32f,.79f,z},{.32,.014,.26},ivory);
  }
  shelves(b,-3.93,-4.67,2.3,6);desk(b,-3.78,3.42,1.88);
  radio(m,{-3.7,.98,3.39});desk(b,4.59,1.56,1.25);
  m.box({4.52,.8,1.55},{.42,.03,.24},cream);

  m.pole({3.4,0,-4.78},2.68,.04,coal);m.box({3.4,2.39,-4.75},{1.4,.8,.08},ivory);
  m.box({3.4,2.22,-4.7},{.56,.36,.04},red);
  m.box({3.4,2.22,-4.66},{.49,.29,.04},ivory);
  m.ring({3.4,2.07,-4.37},.27,.022,red,18);
  return;
 }
 m.floor(.05f,.36f,4.6f,3.6f,.013f,ivory,Carpet,2.52);
 m.box({0,.31,-2.93},{2.92,.58,.96},0x638d87,Cloth,.55);
 m.box({0,.78,-3.29},{2.92,.67,.26},0x5d8377,Cloth,.56);
 for(int j=-1;j<=1;j++){
  m.box({j*.86f,.63,-2.91},{.84,.17,.73},0x88aa92,Cloth,.46);
  if(j)m.box({j*1.35f,.59,-2.9},{.24,.43,.98},0x75988c,Cloth,.5);
  m.box({j*.94f,1.99f,-3.44f},{.74,.94,.06},0x825640);m.box({j*.94f,1.99f,-3.398f},{.65,.85,.02},ivory);
  m.box({j*.94f,1.99f,-3.38f},{.51,.71,.022},j==0?0x507684:0xd9b481);
  m.oval({j*.94f,2.04f,-3.353f},{.16,.16,.012},j==0?0xf9cd7e:0xcb5a36);
 }
 b.stop(0,-2.95,2.98,1);
 desk(b,2.74f,-2.55f,1.6f);radio(m,{2.65,.967,-2.55});bird(m,{3.2,.801,-2.34},.24f);
 shelves(b,3.01,-3.26,1.48,5);
 m.box({-3.1,.31,-1.3},{1,.57,.97},0xa86432,Cloth,.42);
 m.box({-3.1,.72,-1.64},{1,.68,.26},0xd2874b,Cloth,.5);
 for(float j:{-1.f,1.f})m.box({-3.1f+.45f*j,.64,-1.31},{.15,.36,.95},0xdc9853,Cloth,.5);
 b.stop(-3.1,-1.35,1,1);
 m.box({-2.28,.44,2.92},{2.05,.25,1},0xf6e7d0,Cloth,.53);
 for(float j:{-1.f,1.f}){
  float z=2.92f+j*.5f;
  for(float y:{.25f,.94f})m.box({-2.28f,y,z},{2.08,.085,.065},cedar);
  for(int i=0;i<=14;i++)m.pole({-3.28f+i/7.f,.22f,z},.72,.022,ivory,Paint,7);
  m.box({-2.28f+j, .51f,2.92f},{.08,1.02,1.06},ivory);
 }
 b.stop(-2.28,2.92,2.12,1.06);
 m.box({2.56,1.13,3.45},{1.35,2.26,.08},0xc5ac84,Boards,1.2);
 m.box({2.56,1.13,3.39},{1.13,2.12,.07},0xf0d4ac,Boards,1.2);
 m.oval({2.15,1,3.29},{.07,.07,.07},cedar);
 int colors[]={red,0xecb335,navy,0x8bbe73};
 for(int i=0;i<9;i++)m.box({-2.18f+(i%3)*.204f,.115f+(i/3)*.206f,.28f},{.2,.202,.2},colors[(i+i/3)%4]);
 for(int i=0;i<6;i++)m.pole({1,.033f+i*.049f,1.25},.048f,.142f-.015f*i,colors[i%4],Paint,20);
 
}
inline void house(Terrain& b,float x,float z,float w,float d,int floors,int c,int k=Brick,bool collide=true){
 auto& m=b.m;float h=floors*3+.4f;
 if(collide)b.stop(x,z,w,d);
 m.box({x,h/2,z},{w,h,d},c,k,2.4f);
 m.box({x,h,z},{w+.31f,.29f,d+.31f},0x555861,Tin,1.3);
 m.box({x,.32f,z},{w+.08f,.64f,d+.08f},0x99978c,Stone,1.5);
 int n=max(1,int(w/2.5f));
 for(int j:{-1,1}){
  float t=z+j*d/2;
  for(int f=0;f<floors;f++)for(int i=0;i<n;i++){
   float px=x+w*((i+.5f)/n-.5f),y=f*3.f+1.79f;
   if(f==0&&i==n/2){
    m.box({px,1.19f,t+j*.048f},{1.63f,2.38f,.135f},iron);m.box({px,1.52f,t+j*.121f},{1.4f,1.34f,.03f},navy,Glass);
    m.box({px,2.6f,t+j*.48f},{2.5f,.14f,1.16f},0x9d5037,Tin);
    m.box({px,2.48f,t+j*.48f},{.9f,.08f,.32f},cream,Glow);continue;
   }
   m.box({px,y,t+j*.036f},{1.55,1.67,.1},ivory);
   m.box({px,y,t+j*.092f},{1.42,1.51,.02},rnd(int(px*21)+i*14+f*72)>.8f?0xe4b168:0x26485a,Glass);
   m.box({px,y,t+j*.118f},{.065,1.59,.05},ivory);m.box({px,y+.29f,t+j*.118f},{1.49,.05,.05},ivory);
   m.box({px,y-.85f,t+j*.115f},{1.71,.085,.29},iron);
  }
  for(int i=0;i<int(d/2.25f);i++)for(int f=0;f<floors;f++){
   V p{x+j*(w/2+.033f),1.85f+3*f,z-d*.5f+1.23f+i*2.25f};
   m.box(p,{.094,1.7,1.45},ivory);m.box(p+V{j*.06f,0,0},{.04,1.53,1.29},0x28435a,Glass);
  }
 }
}
inline void fence(Mesh& m,float x,float z,int n,float s){
 for(int i=0;i<=n;i++)m.box({x+i*s,.68f,z},{.13,1.36,.13},0xb3926c,Boards);
 for(float h:{.4f,1.07f}) m.box({x+s*n*.5f,h,z},{s*n,.106,.08},ivory,Boards);
}
inline void garden(Terrain& b){
 auto& m=b.m;b.bounds(8,7.3);
 m.floor(0,0,100,100,0,0xfff7ce,Grass,3.8);m.floor(0,0,3.4f,15,.013f,ivory,Stone,1.3f);
 house(b,0,-10.51f,16,6.2f,2,0xf5c18b,Plaster);
 fence(m,-8,7.46f,12,1.34f);
 for(int j:{-1,1}){
  m.place({j*8.15f,0,-7.41f},pi/2);fence(m,0,0,11,1.38);m.place();
  for(int i=0;i<8;i++)pine(m,j*(8.85f+rnd(i)*3),i*2.9f-8,5+4*rnd(i*9+j));
 }
 for(int i=0;i<11;i++)pine(m,i*2.8f-14,10+rnd(i)*3,5+rnd(i+92)*6);
 m.floor(-4.9f,2.56f,3.3,2.8,.028f,0xffc478,Snow,2);
 for(int j:{1,-1}){
  m.box({-4.9f+j*1.65f,.14f,2.56f},{.16,.27,2.88},red);
  m.box({-4.9f,.14f,2.56f+j*1.4f},{3.47,.27,.15},navy);
  float x=5+j*1.12f;
  m.rod({x,0,-5},{x,2.75,-4},.067,.067,red);m.rod({x,0,-3},{x,2.75,-4},.067,.067,red);
  m.pole({5+j*.29f,.562f,-4},2.2,.018,iron);m.pole({4.6f+j*1.08f,0,6.5},1.6,.045,ivory);
 }
 m.box({4.6,1.58,6.5},{2.2,.09,.09},ivory);
 m.box({5,2.77,-4},{2.37,.11,.11},navy);m.box({5,.53,-4},{.72,.1,.4},cedar);
 desk(b,-4,-.79,1.89,.52,.9);
 for(int i=0;i<6;i++)m.box({-4.64f+i*.24f,.64f,-.79f},{.22,.24,.22},i%3==0?red:i%2?navy:0xffdc44);
 pine(m,-6.5,-4.8,7);b.stop(-6.5,-4.8,.52,.52);
}
inline void tower(Mesh& m,V p,float h){
 for(int i=0;i<3;i++){
  V a=front(i*tau/3),c=front((i+1)*tau/3);
  m.rod(p+a,p+a*.4f+up*h,.086,.055,red,Paint,6);
  for(int j=0;j<10;j++){
   V d=p+up*(h*j/10);
   m.rod(d+a*(1-.06f*j),d+c*(1-.06f*j),.045,.045,ivory,Paint,5,false);
   m.rod(d+a*(1-.06f*j),d+c*(.94f-.06f*j)+up*(h*.1f),.038,.038,j%2?ivory:red,Paint,5,false);
  }
 }
 m.pole(p+up*h,1.7,.06,iron);m.oval(p+up*(h+1.7f),{.15,.22,.15},0xff3519,Glow);
}
inline void truck(Mesh& m,V p,float a,int col){
 m.place(p,a);m.box({0,.74,0},{1.88,.75,4.42},col);m.box({0,.46,0},{1.96,.21,4.65},iron);
 m.box({0,1.39,-.32},{1.75,.7,1.68},0x28434d,Glass);m.box({0,1.78,-.32},{1.88,.12,1.88},col);
 for(int j:{1,-1}){
  for(int i:{1,-1}){
   m.box({i*.86f,1.43f,-.32f+j*.82f},{.105,.69,.1},col);
   m.rod({i*.8f,.42f,j*1.49f},{i*1.09f,.42f,j*1.49f},.412,.412,coal,Paint,16);
   m.rod({i*1.07f,.42f,j*1.49f},{i*1.11f,.42f,j*1.49f},.24,.24,iron,Paint,12);
   m.box({i*.64f,.9f,j*2.22f},{.43,.2,.04},j>0?red:cream,Glow);
   m.box({i*.828f,1.915f,j*.69f-.32f},{.047,.18,.07},iron);
  }
  m.box({j*.88f,1.19f,1.39f},{.12,.25,1.62},col);
  m.box({0,1.98f,j*.69f-.32f},{1.84,.041,.086},iron);
  m.box({j*1.044f,1.26f,-.95},{.21,.15,.105},coal);
  m.box({j*.92f,.712f,0},{.056,.087,4.42},0xcf6546);
 }
 m.box({0,1.12,1.39},{1.63,.045,1.53},coal);m.box({0,.86,-2.24},{.74,.34,.06},coal);
 boxes(m,{0,1.15,1.33},.63);m.place();
}
inline void city(Terrain& b,bool us){
 b.bounds(23,19.5f);
 Mesh& m=b.m;m.floor(-27,0,100,92,-.024f,ivory,Grass,4);
 m.floor(0,0,46,39,0,0xf6edd8,Stone,2.8f);
 for(int j:{-1,1}){
  m.floor(j*7,0,5.5,39,.012f,ivory,Tarmac,3.7);
  for(int i=-6;i<=6;i++)m.floor(j*7,i*3,.093f,1.47,.019f,us?0xffdb77:ivory);
 }
 m.floor(0,0,46,5.5,.023f,ivory,Tarmac,3.7);
 for(int i=-7;i<=7;i++)m.floor(i*3,0,1.47,.1,.028f,us?0xffdb77:ivory);
 for(int j:{1,-1})for(int i=0;i<9;i++)m.floor(j*3.23f,i*.56f-2.24f,.99,.28,.031f,ivory);
 house(b,-17,-8,10,5.3f,1,0xc9794f,Tin);
 house(b,-17,9,10,8,2,us?0xffffef:0xf0f0d7,us?Boards:Plaster);
 house(b,16,11,11,7,1,0x82a8bb,Tin);
 house(b,16,-7.64f,8,4,1,0xffe6c1,Plaster);
 m.oval({15,3.29,-7.45},{2.19,2.14,2.19},0xbcd0d3,Tin,24,10);
 m.rod({15,4.49,-7.45},{14,6,-6.38},.46,.34,coal);
 house(b,0,-19.8f,8,6,2,0xffefe1,Brick);
 house(b,0,17.35f,8,6,us?2:4,us?0x9bc0c2:0xe9ddc9,us?Boards:Plaster);
 tower(m,{-14.7,0,-14.5},15);b.stop(-14.7,-14.5,1.8,1.8);
 for(int j:{-1,1}){
  for(int i=-3;i<=3;i++){
   if(j==1&&i<1)continue;
   house(b,31*j,i*10.f,10,9,us?2:3+i%2,0xcfb695,i%2?Brick:Plaster,false);
  }
  for(int i=0;i<6;i++){
   float z=-17.1f+i*6.92f;float x=j*10.4f;
   if(abs(z)<3)continue;
   m.pole({x,0,z},4.75,.072,iron);m.rod({x,4.66f,z},{x-j*1.25f,4.66f,z},.046,.046,iron);
   m.box({x-j*1.25f,4.58f,z},{.79,.15,.37},cream,Glow);
  }
 }
 for(int i=0;i<22;i++){
  float x=(i%2?1.f:-1.f)*(11.6f+rnd(i)*12),z=(i<12?-1:1)*(19.8f+rnd(i+100)*2);
  if(x>0&&z<0)continue;pine(m,x,z,4+rnd(i+8)*5);
 }
 for(int j:{1,-1})for(int i=0;i<3;i++){
  float x=3.35f*j,z=4.5f+i*3.8f;
  m.floor(x,z,1.7f,3.72f,.044f,ivory,Grass,2);
  // Raise the first branches above head level on narrow pavements.
  float ht=3.1f+rnd(i+j)*1.48f;
  m.pole({x,0,z},2.7f,.174f,ivory,Bark);
  pine(m,x,z,ht,1.68f);b.stop(x,z,.49f,.49f);
 }
 for(int i=0;i<8;i++){
  V p{-21.98f+(i%4)*1.23f,0,-14.5f-(i/4)*1.2f};
  boxes(m,p,1.15);if(i%3==0)boxes(m,p+up*1.15f,1.15f);
 }
 b.stop(-20.1f,-15.1f,5.2,2.43);
 for(int i=0;i<5;i++){
  V p{float(11+i*2.6),0,-17.5};m.box(p+up*1.3f,{2.55,2.6,3.2},i%2?0xa84532:navy,Tin,1.4);
  m.box(p+up*2.49f,{2.64,.13,3.25},ivory);
 }
 b.stop(16.2f,-17.5f,13,3.3);
 truck(m,{19,0,4.4},pi/2,ivory);b.stop(19,4.4,4.6,2.06);
 truck(m,{-12.1f,0,15.86f},.1f,0x985444);b.stop(-12.1f,15.86f,2.12f,4.71f);
 m.floor(110,0,174,197,-.19,0x97bccc,Water,10);
 for(int i=0;i<6;i++)m.pole({22.93f,-.35f,-19.f+i*4},1.43,.111,cedar,Bark);
 tower(m,{22,0,-2.4},7);b.stop(22,-2.4,1.9,1.9);
 for(int i=0;i<7;i++)m.box({2,.046f,-6.6f+i*.19f},{2.44f,.024f,.11f},ivory);
 m.box({0,.67,4},{1.58,1.34,.83},0x2b6573,Tin);m.box({0,1.3,4},{1.74,.15,.92},0xff722d);b.stop(0,4,1.72,.92);
 for(int i=0;i<3;i++)m.box({25.f+i*18,0,-13.f-2*i},{2.5,.72,6},i==0?red:ivory);
 m.box({25,.7,-13},{1.91,.86,2.7},ivory);m.box({25,1.39,-13},{1.7,.52,1.87},navy,Glass);
 m.box({25,1.69,-13},{1.87,.124,2.1},ivory);
}
inline float routeX(float d,int v,int us){
 float s=us?-1.f:1.f;
 return s*(v==0?13.f*sinf(d*.014f)+6*sinf(.025f*d):v==1?23.f*sinf(.013f*d)-7*sinf(.025f*d):33.f*sinf(.01f*d));
}
inline float pathY(float d,int v){return v==2?min(1.f,d/135.f)*(30+11*sinf(d*.017f)):0;}
inline float finish(int v){return v==0?1560.f:v==1?1440.f:2460.f;}
inline void cliff(Mesh& m,float z,float s){
 for(int i=-18;i<=18;i++){
  float h=(12+13*rnd(i*471))*s;
  m.place({i*4.8f*s,-.6f,z-rnd(i+7)*2*s},rnd(i+4)*.3f-.15f);
  m.box({0,h*.5f,0},{6*s,h,5*s},i%2?0xb7dfee:0xd9f4fd,Ice,5*s);
  for(int j=0;j<3;j++){
   float b=(.28f+.47f*rnd(i*57+j))*h;
   m.rod({(j-1)*1.32f*s,0,2.1f*s},{(j-1)*1.54f*s,b,2.5f*s},1.6f*s,.48f*s,0xcbebf8,Ice,7);
  }
  m.place();
 }
}
inline void route(Terrain& b,int v,int us){
 auto& m=b.m;float len=finish(v);
 m.floor(0,-len/2,1400,len+1200,-.06f,v==1?0x8ac0d2:0xecf3ff,v==1?Water:Snow,v==1?14:7);
 for(int i=-6;i<len/10+21;i++){
  float d=i*10.f,x=routeX(d,v,us),nx=routeX(d+10,v,us);
  if(v!=1&&(v==0||d<220)){
   float w=v==2?15:6;
   m.face({x-w,0,-d},{x+w,0,-d},{nx+w,0,-d-10},{nx-w,0,-d-10},up,v==2?0xc1ced9:0xc2d0d5,v==2?Tarmac:Snow,5);
   for(float k:{-1.f,1.f})
    m.face({x+k*1.1f-.21f,.01f,-d},{x+k*1.1f+.21f,.01f,-d},{nx+k*1.1f+.21f,.01f,-d-10},{nx+k*1.1f-.21f,.01f,-d-10},up,0xa0b5bf,Snow,2);
  }
  for(int j:{-1,1}){
   float h=3+15*rnd(i*21+j),xx=x+j*(v==2?65:23)-j*5*rnd(i+j);
   if(i%2==0){
    m.rod({xx,-.8f,-d},{xx+j*3,h,-d},9,3,ivory,v==0?Stone:Ice,7);
    m.rod({xx+j*3,h-.51f,-d},{xx+j*4,h+1.5f,-d},3.9,.78,ivory,Snow,7);
   }
   if(v==0&&i%4==0)pine(m,x+j*11,-d,5+rnd(i)*4);
   if(i%3==0&&v<2){
    V p{x+j*(v==1?11.f:6.f),0,-d};
    m.pole(p,1.42,.087f,red,Paint,6);m.pole(p+up*1.1f,.18,.091,cream,Glow,6);
    if(v==1)m.rod(p,p+up*.71,.51,.33,red);
   }
  }
 }
 for(int i=1;i<=12;i++){
  float d=len*i/12;
  V p={routeX(d,v,us),pathY(d,v),-d};
  for(int j:{1,-1}){
   V a=p+V{float(j)*(v==2?19.f:v==1?11.f:7.f),0,0};
   m.pole(a-up*a.y,a.y+4,.22,iron);m.pole(a+up*2.7,1.64,.25,0xff8823,Glow);
   m.box(a+up*3,{1.27,1.72,.1},red);
  }
 }
 cliff(m,-len-75,4.7);
}
inline void polarBase(Terrain& b,bool far){
 b.bounds(14,17);auto& m=b.m;
 m.floor(0,0,160,100,0,0xf5f6ff,far?Stone:Snow,far?2.9:4);
 if(!far){
  cliff(m,-19.7,1);
  m.box({0,2.17,-15.86},{4.85,4.46,2.2},iron,Rust,2);
  m.box({0,1.86,-14.71},{2.99,3.8,.24},0xd8d6ca,Tin,1.3);
  m.box({0,1.86,-14.57},{.093,3.8,.06},cream,Glow);
  m.box({0,4.08,-14.66},{1.31,.14,.12},0xff9918,Glow);
  b.stop(0,-15.86,5,2.58);
  m.rod({-7,0,3.3},{-7,2.34,3.3},2.4,.62,0xed833b,Cloth,9);
  b.stop(-7,3.3,2.8,2.9);
  tower(m,{6.22,0,-2},11);boxes(m,{-4,0,-7.76},1);radio(m,{5.11,1,-1.47},1.6);
  boxes(m,{5.11,0,-1.47},.78);
  for(int i=0;i<32;i++)m.oval({(i%2?1.f:-1.f)*(11+rnd(i)*5),0,rnd(i+95)*33-16},{2,2+rnd(i+22)*4,3},ivory,Ice,7,4);
 }else{
  for(int i=-5;i<=5;i++){
   V p{i*7.f,0,-16-5*rnd(i)};m.oval(p,{3.4,2.8,3.4},navy,Glass,24,12);
   m.pole(p,.44,3.49,cedar,Glow,20);
   for(int j=0;j<3;j++)m.box({float(i)*7.f,7.f,-18.f-j*10.f},{.3,14,.3},coal);
   m.box({i*7.f,13,-16},{.4,.34,50},iron);
  }
  for(int i=-1;i<=1;i++){
   float z=i==0?-8:i<0?.85f:-4;
   m.box({float(i*4),.62f,z},{2.4,1.24,1},iron,Tin);
   m.box({float(i*4),1.49f,z},{1.71,.66,.45},coal);
   m.box({float(i*4),1.49f,z+.26f},{1.56,.54,.07},0x83dbc7,Glow);
   b.stop(i*4,z,2.4,1);
  }
 }
}
inline void human(Mesh& m,V loc,float a,float h,float phase,int coat,bool moving,int person=0){
 m.place(loc,a,h/1.76f);float step=moving?sinf(phase)*.24f:0;
 int skin=0xd49d77;
 for(float j:{-1.f,1.f}){
  float t=step*j;
  V foot={j*.105f,.1f+max(0.f,t)*.34f,t},knee={j*.11f,.49f,.05f+t*.5f};
  m.rod({j*.092f,.92f,0},knee,.103,.086,0x354351);m.rod(knee,foot,.087,.065,0x31404c);
  m.oval(foot+V{0,-.017f,.061f},{.087,.078,.147},0x362b26);
  V elbow={j*.256f,1.14f,-t*.47f},hand={j*.224f,.864f,.045f-t};
  m.rod({j*.166f,1.393f,0},elbow,.089,.073,coat);m.rod(elbow,hand,.075,.056,coat);
  m.oval(hand,{.059,.09,.062},skin,Skin);
 }
 m.oval({0,.91,0},{.21,.154,.139},0x354351);
 m.rod({0,.85,0},{0,1.34,0},.2,.237,coat);m.oval({0,1.363,0},{.246,.13,.196},coat);
 m.rod({0,1.41,0},{0,1.59,0},.092,.082,skin,Skin);
 if(!moving){m.b.origin=m.b.at({0,1.619,0});portrait(m,person,phase,0);}
 else{
  m.oval({0,1.614,0},{.133,.164,.143},skin,Skin);m.oval({0,1.69,-.035},{.144,.122,.151},0x472e29);
  for(float j:{-1.f,1.f})m.oval({j*.049f,1.626f,.134},{.013,.009,.006},coal);
 }
 m.place();
}
inline void cockpit(Mesh& m,V pos,float heading,int v,float steer){
 m.place(pos,heading);
 int frame=v==2?0x52646b:v==1?ivory:0x453e36;
 m.box({0,-.55,-.77},{2.15,.42,.55},coal);m.box({0,-.357,-.82},{2.14,.083,.46},iron);
 if(v==0)m.box({0,-.53,-1.61},{1.92,.17,1.26},ivory);
 if(v==1){
  m.face({-.89,-.59,-.84},{.89,-.59,-.84},{.04,-.73,-3.3},{-.04,-.73,-3.3},up,0xbdc7c6,Boards,1.7);
  for(float j:{-1.f,1.f}){
   m.rod({j*.86f,-.41f,-.84f},{j*.04f,-.57f,-3.3f},.018,.018,ivory);
   m.rod({j*.446f,-.68f,-2.07f},{j*.446f,-.48f,-2.07f},.016,.016,iron);
  }
 }
 for(float j:{-1.f,1.f}){
  m.rod({j*1.04f,-.44,-.91},{j*.87f,.62,-.52},.053,.052,frame);
  if(v==2)m.box({j*3.1f,-.65f,.06f},{5.4,.13,1.7},ivory);
  m.box({j*.32f,-.36f,-.64},{.14,.06,.085},iron);
 }
 float cy=-.365f,r=.183f;
 for(int i=0;i<32;i++){
  auto sp=[&](float a){return V{r*cosf(a),cy+r*sinf(a),-.496f-.049f*sinf(a)};};
  m.rod(sp(tau*i/32),sp(tau*(i+1)/32),.018,.018,v==1?0x815439:coal,Paint,7,false);
  if(i<3)m.rod({0,cy,-.49},sp(tau*i/3+steer),.023,.013,iron);
 }
 m.oval({0,cy,-.482},{.058,.061,.043},coal);
 for(int j:{-1,1}){
  float t=.1f+steer*.65f;
  V palm{j*r*cosf(t),cy+r*j*sinf(t)+.055f,-.488f};
  m.rod({j*.33f,-.52f,-.24f},palm,.072,.036,0x964926,Cloth,10);
  m.oval(palm,{.042,.059,.046},0x302a29,Cloth);
 }
 m.box({0,-.313f,-.676f},{.418f,.099f,.1f},0x222932);
 for(float s:{-1.f,1.f}){
  m.rod({s*.082f,-.31f,-.636f},{s*.082f,-.31f,-.611f},.053,.052,0x5a7078);
  m.rod({s*.082f,-.31f,-.616f},{s*.082f,-.31f,-.61f},.047,.047,0x162632,Paint,24);
  for(int i=0;i<13;i++){
   float a=pi*i/12;
   V pt={s*.082f,-.31f,-.608f},dir={cosf(a),sinf(a),0};
   m.rod(pt+dir*.033f,pt+dir*.04f,.001,.001,ivory,Glow,4,false);
  }
  m.rod({s*.082f,-.31f,-.607f},{s*.082f+.02f*steer,-.28f,-.607f},.0018,.0012,red,Glow);
 }
 m.place();
}
inline void probe(Mesh& m,V p,float size){
 m.place(p,0,size);m.oval({0,0,0},{.84,1.01,.84},0xff562e,21,32,24);
 m.ring({0,-.637f,0},.655f,.015f,ivory,32);
 m.ring({0,-.59f,0},.684f,.0095f,ivory,32);
 for(int j=0;j<5;j++)m.rod(front(tau*j/5)*.51f-up*.76f,front(tau*j/5)*.1f-up*1.58f,.012,.007,iron);
 m.box({0,-1.74,0},{.36,.34,.31},cream);m.rod({0,-1.74,.12},{0,-1.74,.23},.127,.106,coal);m.place();
}
inline void build(Terrain& b,int stage,int us,int v){
 b.m.reset();b.blocks.clear();
 switch(stage){
 case -1:{
  auto& m=b.m;m.floor(0,0,200,200,0,0xd3e5ff,Snow,5);cliff(m,-29,1.2);
  truck(m,{3.12f,0,-.86f},.67f,ivory);
  for(float k:{-1.f,1.f}){m.place({3.12f,0,-.86f},.67f);m.floor(.94f*k,5.3,.28,10,.014,0x8194a4,Snow,.8);m.place();}
  for(int i=0;i<18;i++)m.oval({rnd(i)*32-15,.05f,-7.f-rnd(i+32)*10},{3,1+3*rnd(i+5),3},ivory,Ice,10,6);
  break;
 }
 case Born:ward(b);break;
 case Crawl:case Steps:case School:room(b,stage==School);break;
 case Garden:garden(b);break;
 case College:case Shift:case City:city(b,us);break;
 case Voyage:route(b,v,us);break;
 case Wall:case Beyond:polarBase(b,stage==Beyond);break;
 }
}
} // namespace kr
