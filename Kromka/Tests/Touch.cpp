#include "Offscreen.hpp"
#include "../Game/Engine.hpp"
#include <cassert>
#include <iostream>
using namespace kr;
int main(){
 initGL(896,414);
 Engine g;g.start("Media/","");string checkpoint;g.host.save=[&](string s){checkpoint=s;};
 for(int width:{736,896}){
  g.load("");g.started=false;g.fit(width,414,width==736?0:44,width==736?0:44,width==736?0:20);
  auto frame=[&]{g.frame(.016f);assert(!glGetError());};
  auto tap=[&](float x,float y){g.finger(11,x,y,0);g.finger(11,x,y,2);frame();};
  auto tick=[&](int n){for(int i=0;i<n;i++)g.update(.05f);frame();};
  frame();tap(g.L+106,259);assert(g.screen==Country);tap(g.L+111,234);assert(g.screen==Nursery);
  tick(21);
  g.finger(22,291,172,0);g.finger(22,198,145,1);g.finger(22,198,145,2);
  assert(g.p.yaw<-.45);g.p.yaw=0;g.p.pitch=.86f;
  for(int s=0;s<5;s++){
   tick(36);tap(g.W/2,g.B-35);assert(g.p.step==s+1);
  }
  g.finger(5,g.W*.5f,g.B-36,0);tick(70);g.finger(5,g.W*.5f,g.B-36,2);
  assert(g.breath==1);tap(g.W*.5f,g.B-36);assert(g.screen==Intro);
  tap(g.L+116,317);assert(g.screen==Roam);
  g.finger(3,119,305,0);g.finger(3,159,282,1);
  g.finger(4,494,198,0);g.finger(4,515,195,1);
  tick(27);g.finger(3,159,282,2);g.finger(4,515,195,2);assert(g.dist()<g.range());assert(g.p.yaw>0);
  tap(g.R-48,g.B-61);assert(g.screen==Message);tap(g.L+105,324);assert(g.p.step==1);
  tap(g.R-20,34);assert(g.screen==Pause);
  tap(g.L+102,271);assert(g.screen==Title);
  tap(g.L+106,260);assert(g.p.step==1&&g.screen==Roam);
  tap(g.R-70,34);assert(g.screen==Book);
  tap(g.R-16,35);assert(g.screen==Roam);
  g.enter(City);g.p.cars=1;g.go(Roam);frame();
  tap(g.R-70,33);tap(g.L+6+2*123+15,30);assert(g.tab==2);
  tap(g.L+74,350);assert(g.motoring);
  g.finger(2,g.R-42,g.B-52,0);tick(26);g.finger(2,g.R-42,g.B-52,2);
  assert(g.p.carZ<10);tap(g.W/2,g.B-78);assert(!g.motoring);
  Progress record;assert(record.read(checkpoint)&&record.cars==1);
  g.p.x=.6f;g.p.z=9.4f;assert(g.nearbyFriend());g.chat();assert(g.p.chats==1);assert(!g.nearbyFriend());
  g.enter(Garden);g.go(Roam);V origin=g.toy;g.kick();tick(9);assert((g.toy-origin).xz()>1);
  g.enter(Voyage);g.go(Roam);frame();
  g.finger(3,120,302,0);g.finger(3,130,302,1);
  g.finger(4,g.R-42,g.B-49,0);tick(30);assert(g.progress>2&&g.wheel>.1f);
  g.clearInput();assert(!g.boost&&!g.joystick);
  std::cout<<width<<" touch controls + saves OK\n";
 }
 g.finishGL();
}
