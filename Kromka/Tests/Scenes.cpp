#include "Offscreen.hpp"
#include "../Game/Engine.hpp"
#include <iostream>
using namespace kr;
int main(int argc,char** argv){
 int w=argc>1?std::atoi(argv[1]):1624,h=750;
 initGL(w,h);
 Engine g;g.start("Media/","");g.fit(w,h,w>1450?48:0,w>1450?48:0,w>1450?20:0);
 auto show=[&](string name){
  g.timer=3;g.fade=g.flash=g.blink=g.toastTime=0;
  if(g.screen==Roam)g.physics(.01);
  g.frame(.016f);
  snap(name,w,h);
 };
 show("menu");g.go(Country);show("start");g.selectCountry(1);show("parents");g.p.step=4;show("nurse");
 for(int a:{1,2,3,4,5,6,7,8,9,10}){
  g.enter(a);if(a==1||a==10)show("intro"+to_string(a));
  g.go(Roam);
  show("scene"+to_string(a));
  if(a==3||a==7){
   g.book();show("book"+to_string(a));g.tab=1;show("research"+to_string(a));g.tab=2;show("life"+to_string(a));
  }
  if(a==7){
   g.p.cash=1300;g.go(Trade);show("trade");g.go(Shop);show("shop");g.go(Pause);show("pause");
   g.go(Help);show("help");
   for(int i=1;i<=8;i++){
    int ix[]={0,5,2,0,7,7,6,1,2};g.p.job=ix[i];g.startTask(Task(i),0);show("task"+to_string(i));
   }
  }
  if(a==8){
   for(int i:{1,2}){g.p.v=i;g.enter(a);g.p.gate=2;g.resetTrip();g.go(Roam);show("vehicle"+to_string(i));}
  }
 }
 g.p.ending=0;g.go(Ending);show("ending");g.finishGL();
 std::cout<<"GLES3 frames rendered\n";
}
