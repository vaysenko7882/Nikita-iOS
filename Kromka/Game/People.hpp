#pragma once
#include "Geo.hpp"
namespace kr {
inline void bird(Mesh& m,V p,float s){
 for(float j:{-1.f,1.f}){
  V a=p+V{j*.79f,.58f,-.21f}*s,b=p+V{.0f,.12f,-.6f}*s,c=p+V{0,.0f,.5f}*s;
  m.face(a,b,c,c,cross(b-a,c-a).unit(),0xf74422);
  m.face(a,c,p,p,cross(c-a,p-a).unit(),0xff6a32);
 }
 m.rod(p,p+V{0,.62f,.39f}*s,.106f*s,.045f*s,red,Paint,5);
 m.rod(p+V{0,.62f,.39f}*s,p+V{0,.47f,.68f}*s,.05f*s,.006f*s,red);
 m.rod(p,p+V{0,.44f,-.7f}*s,.09f*s,.002f*s,red,Paint,5);
}
// Local X runs ear to ear. Local Z points from the skull towards the gaze target.
inline void portrait(Mesh& m,int person,float t,float talk){
 bool man=person==1,nurse=person==2;
 int skin=man?0xe9a577:0xffbc8e,hair=man?0x462e28:0x643a2b;
 float open=1-.94f*expf(-powf((fmodf(t+person*1.7f,4.7f)-1.27f)/.083f,2));
 int tint=man?0x935447:0xce695b;
 m.oval({0,.007f,0},{.129,.157,.128},skin,Skin,30,22);
 m.oval({0,-.041f,.011},{.115,.118,.123},skin,Skin,26,16);
 for(float j:{-1.f,1.f}){
  m.oval({j*.126f,-.015,.001},{.022,.039,.017},skin,Skin,12,10);
  m.oval({j*.133f,-.012,.013},{.01,.021,.004},tint,Skin);
  if(!man)m.oval({j*.13f,-.044,.009},{.006,.006,.006},0xffd789,Glow);
  float x=.049f*j;
  V eye{x,.003f,.12f};
  m.oval(eye,{.029,.0155f*open,.009},0xffedd6,Skin,18,10);
  m.oval(eye+V{-.003f*j,.001f,.008f},{.0125,.0136f*open,.003},man?0x55503b:0x4c766d,Skin,14,9);
  m.oval(eye+V{-.003f*j,.001f,.011f},{.0078,.0096f*open,.002},0x211c22,Hair,12,8);
  if(open>.45f)m.oval(eye+V{-.003f*j-.0035f,.005f,.013f},{.0033,.0033,.0012},ivory,Glow);
  for(int i=0;i<8;i++){
   auto lash=[&](int n){float k=n/8.f;return V{j*(.022f+.057f*k),.003f+.014f*open*sinf(pi*k)+.002f*k,.128f-.009f*k};};
   m.rod(lash(i),lash(i+1),.0014f,.0014f,hair,Hair,5,false);
   auto brow=[&](int n){float k=n/8.f;return V{j*(.021f+.061f*k),.038f+.01f*sinf(pi*k)-.005f*k+.0015f*sinf(t*1.83f),.122f-.024f*k*k};};
   float r=man?.006f:.004f;
   m.rod(brow(i),brow(i+1),r*(1-.09f*i),r*(.91f-.09f*i),hair,Hair,6);
  }
  if(!man&&!nurse){
   m.oval({j*.119f,-.009f,-.048f},{.062,.193,.103},hair,Hair,16,12);
   m.oval({j*.14f,-.131f,-.068f},{.059,.126,.071},0x63372a,Hair,11,10);
   m.oval({j*.118f,.021f,.046f},{.024,.1,.036},hair,Hair,14,9);
  }
 }
 m.oval({0,-.018,.129},{.013,.044,.014},skin,Skin,14,12);
 m.oval({0,-.035f,.138},{.018,.014,.017},skin,Skin,15,10);
 if(!nurse){
  for(int i=0;i<14;i++){
   auto smile=[&](int k,float a){float u=(k-7)/7.f;return V{.043f*u,-.080f+.012f*u*u+a*(1-u*u),.128f-.009f*u*u};};
   m.rod(smile(i,0),smile(i+1,0),.0034,.0034,tint,Skin,7);
   m.rod(smile(i,-.006f-.008f*talk),smile(i+1,-.006f-.008f*talk),.0034,.0034,tint,Skin,7);
  }
  m.oval({0,-.082f-.003f*talk,.126f},{.035f,.005f+talk*.006f,.002f},0x682f2a,Skin,16,7);
  if(talk>.24f)m.oval({0,-.082f,.128f},{.027,.0026,.0012},ivory,Skin,12,6);
 }else{
  m.oval({0,-.074,.095},{.122,.084,.069},0x9dd9dc,Cloth,22,12);
  for(int i=0;i<4;i++)m.rod({-.073f,-.048f-i*.015f,.145},{.073f,-.048f-i*.015f,.145},.002,.002,0xbcebed);
 }
 if(nurse){
  m.oval({0,.091,-.021},{.164,.124,.155},0x59b1ae,Cloth,22,14);
  m.oval({0,.076,.064},{.131,.026,.067},0x84bfb6,Cloth,18,8);
 }else{
  m.oval({0,.058,-.04},{.144,.145,.154},hair,Hair,18,15);
  m.oval({-.039,.117,.05},{.109,.064,.083},hair,Hair,20,10);
  m.oval({.082,.086,.038},{.064,.079,.081},hair,Hair,18,11);
  for(int i=0;i<7;i++){
   m.oval({-.101f+i*.02f,.101f+i*.0065f,.066f+.009f*sinf(i*.57f)},{.038,.052,.059},i%3==0?(man?0x503329:0x72402d):hair,Hair,12,8);
  }
  if(man){
   for(int j:{-1,1})m.oval({j*.116f,.022f,.0f},{.024,.075,.051},hair,Hair);
   for(int i=0;i<48;i++){
    float u=2*rnd(i)-1;float y=-.119f-.018f*rnd(i+250)+.03f*u*u;
    float z=.011f+.123f*sqrtf(max(0.f,1-powf((y+.041f)/.118f,2)-.37f*u*u));
    m.oval({u*.069f,y,z},{.002,.003,.0015},0xb07859,Hair,5,3);
   }
  }
 }
}
inline void hand(Mesh& m,V p,float sign,float curl,float size,int skin){
 Basis old=m.b;m.place(p,0,size);
 m.oval({0,0,0},{.046,.026,.055},skin,Skin,13,9);
 for(int i=0;i<4;i++){
  float x=(i-1.5f)*.021f,l=.062f-.008f*abs(i-1.4f);
  V a{x,0,-.032},b{x*1.13f,.01f-.022f*curl,-.032f-l*.55f},c{x*1.17f,.011f-.057f*curl,-.032f-l+.028f*curl};
  m.rod(a,b,.012,.0105,skin,Skin,9);m.rod(b,c,.0105,.009,skin,Skin,9);
  m.oval(c,{.009,.009,.009},skin,Skin,9,6);
 }
 m.rod({-.032f*sign,0,.0},{-.061f*sign,.011f,-.044f},.018,.012,skin,Skin,10);
 m.oval({-.061f*sign,.011f,-.044f},{.012,.013,.012},skin,Skin);
 m.b=old;
}
inline V wardEye(){return {0,.926f,.06f};}
inline V faceAt(int i,float t){
 float j=i==0?-1.f:i==1?1.f:0.f;
 return {j*.272f+.009f*sinf(t*1.3f+i),1.476f+.016f*sinf(t*1.71f+i),-.369f+.015f*sinf(.68f*t+2*i)};
}
inline V mobileAt(float t){return {.055f*sinf(t*1.18f),1.567f,-.292f+.024f*cosf(.81f*t)};}
inline void ward(Terrain& b){
 auto& m=b.m;b.bounds(3.1,3.8);
 m.floor(0,0,6.3,7.6,0,ivory,Stone,1.4);
 m.box({0,3.312,0},{6.3,.06,7.6},ivory,Plaster,3.2);
 for(float j:{1.f,-1.f}){
  m.box({0,1.66f,j*3.8f},{6.25,3.32,.08},0xbad4ca,Plaster,2.1f);
  m.box({0,1.58f,j*3.74f},{6.2,.09,.08},ivory);
  m.box({0,.61f,j*3.745f},{6.2,1.22,.04},0x629c99);
  m.box({0,3.21f,j*3.73f},{6.24,.15,.13},ivory);
 }
 m.box({3.1f,1.65f,0},{.11,3.3,7.6},0x9bc4bc,Plaster,2.1);
 m.box({-3.1f,.39f,0},{.12,.78,7.6},ivory);
 for(float j:{-1.f,1.f})m.box({-3.1f,1.64f,j*2.85f},{.12,3.34,1.9},0xbad4ca,Plaster,3);
 for(int i=-2;i<=2;i++)m.box({-3.07f,1.61f,i*.947f},{.09,3.28,.071},ivory);
 m.box({-3.07f,2.51f,0},{.09,.075,4},ivory);
 m.box({-3.07f,3.08f,0},{.09,.42,4},ivory);
 for(int i=0;i<14;i++)for(int j:{-1,1})m.pole({-2.85f+.057f*sinf(i*2.f),.24f,j*(1.55f+i*.063f)},2.85f,.078f,0xdbece1,Cloth);
 for(int j:{-1,1}){
  m.pole({0,3.157f,j*1.46f},.11,.436,iron,Paint,28);
  m.oval({0,3.141f,j*1.46f},{.41,.054,.41},cream,Glow,30,9);
 }
 for(int i=0;i<5;i++){
  m.box({2.72f,1.012f,-2.f+i*.72f},{.65,2.015,.7},0xe3edda);m.box({2.36f,1.08f,-2.16f+i*.72f},{.06,.22,.035},iron);
 }
 m.box({0,.79,0},{.79,.154,1.68},ivory,Cloth,.62);
 for(float j:{-1.f,1.f}){
  for(int i=0;i<=12;i++)m.pole({j*.379f,.704f,-.78f+i*.13f},.44,.012,ivory);
  m.rod({j*.379f,1.144f,-.807},{j*.379f,1.144f,.807},.022,.022,ivory);
  m.box({0,.9f,j*.8f},{.79,.39,.044},0x9bc4bc);
 }
 m.oval({0,.848f,-.369f},{.307,.125,.318},0xffefcd,Cloth,20,11);
 m.pole({.377f,.78,-.747},1.27,.015,ivory);
 m.rod({.377f,2.05,-.747},{0,2.05,-.292},.013,.013,ivory);
 m.ring({0,1.946,-.292},.168,.009,cedar);
 m.pole({0,1.946,-.292},.108,.005,cedar);
 for(int i=0;i<5;i++){
  V p=V{0,1.946,-.292}+front(tau*i/5)*.167f;
  m.rod(p,p-up*.195f,.001,.001,ivory);
  m.oval(p-up*.207f,{.025,.025,.025},i%2?0xe9ae56:0x56b5b4);
 }
 m.box({-.22f,1.31f,-3.49f},{2.5,.9,.42},ivory);
 m.box({.93,2.23,-3.71},{.7,.73,.11},0x4a7c7b);
 m.box({.93,2.23,-3.636},{.51,.56,.05},ivory);
 m.oval({-1.84,2.35,-3.7},{.365,.365,.059},navy);
 m.oval({-1.84,2.35,-3.64},{.335,.335,.04},ivory);
 m.rod({-1.84,2.35,-3.591},{-1.94,2.48,-3.591},.02,.016,coal);
 m.rod({-1.84,2.35,-3.591},{-1.68,2.44,-3.591},.017,.009,coal);
}
inline void family(Mesh& m,float t,int step,float elapsed,float settle){
 V crane=mobileAt(t);bool nurse=step==4||step==5;
 m.rod(crane,{0,1.946,-.292},.0012,.0012,cream);
 m.place(crane,t*.73f+.85f);bird(m,{},.073);m.place();
 for(int i=nurse?2:0;i<=(nurse?2:1);i++){
  float side=i==0?-1:1;
  V face=faceAt(i,t),p=face+V{nurse?0.f:.102f*side,-.316f,-.209f};
  int coat=i==0?0x82bcbc:i==1?0xc27b48:0x409ba3;
  float talk=elapsed<3&&((i==0&&step==1)||(i==1&&(step==2||step==3))||nurse)?.5f+.5f*sinf(t*16):0;
  m.rod(p+V{0,-.38,-.16},p,.161,.21,coat,Cloth,14);
  m.rod(p,face,.077,.056,0xdf9268,Skin,12);
  m.oval(p,{.24,.159,.18},coat,Cloth,17,12);
  m.oval(p+V{0,.108,.041},{.13,.089,.147},ivory,Cloth,15,9);
  for(float j:{-1.f,1.f}){
   V shoulder=p+V{j*.188f,0,0},elbow=p+V{j*.231f,-.26f,.18},wrist={p.x+j*.147f,1.12f,-.32f};
   m.rod(shoulder,elbow,.082,.062,coat,Cloth,12);
   m.oval(shoulder,{.087,.102,.107},coat,Cloth);
   if(nurse&&j<0){
    float lift=step==4?.22f+.025f*sinf(t*2):.205f*(1-sat(elapsed*1.95f));
    wrist={-.206f,.994f+lift,-.373f};
    V a=wrist+V{.028,.033,.031},b=a+V{.103,-.136,0};
    m.rod(a,b,.014,.014,0x92dbef,Glass,14);
    m.rod(a,a+(a-b)*.33,.007,.007,ivory);
    m.rod(b,b+(b-a)*.15f,.009,.003,0x52aec6);
    for(int k=0;k<8;k++)m.rod(a+(b-a)*(.1f*k),a+(b-a)*(.1f*k+.019f),.015,.015,iron);
   }
   m.rod(elbow,wrist,.069,.042,coat,Cloth,11);
   m.oval(wrist,{.058,.056,.075},nurse?0xa2e0e4:0xeeab7b,Skin);
   if(nurse&&j<0)for(int n=0;n<4;n++)m.oval(wrist+V{.041f,-.043f+n*.021f,.043f},{.034f,.012f,.026f},0xa2e0e4,Skin);
  }
  V gaze=wardEye()-face;
  m.aim(face,gaze,1.04f);portrait(m,i,t,talk);m.place();
 }
 for(int j:{-1,1}){
  float shake=step==5?(1-settle)*.042f*sinf(18*t+j):0;
  V wrist={.157f*j,1.034f+.011f*sinf(2*t+j)+shake,-.178f+shake};
  m.rod({.215f*j,.852f,-.022f},wrist,.047,.024,0xf5ebca,Cloth,12);
  hand(m,wrist,j,.21f+.3f*sinf(t*2.4f)+.35f*settle,.67,0xf6b087);
 }
}
} // namespace kr
