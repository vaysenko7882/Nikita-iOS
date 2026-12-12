// Diagnostic capture. The playable iPhone target never compiles or calls this file.
// Produces 1088 x 504 RGBA frames on stdout. Feed to ffmpeg with a vertical flip.
#include "Offscreen.hpp"
#include "../Game/Engine.hpp"
#include <iostream>
using namespace kr;
constexpr int width=1088,height=504,rate=24;
int main(){
 initGL(width,height);
 Engine g;g.start("Media/","");g.fit(width,height,47,47,20);
 vector<unsigned char> data(width*height*4);
 auto frame=[&]{
  g.frame(1.f/rate);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
  if(int error=glGetError())throw std::runtime_error(to_string(error));
  std::fwrite(data.data(),1,data.size(),stdout);
 };
 auto shot=[&](float duration,auto input){
  int frames=int(duration*rate);
  for(int i=0;i<frames;i++){float u=float(i)/frames;input(u);frame();}
  std::cerr<<"shot done at "<<g.now<<"\n";
 };
 auto ease=[](float u){u=sat(u);return u*u*(3-2*u);};
 auto world=[&](int age,int step=0){
  g.clearInput();g.enter(age);g.p.step=step;g.fade=.16f;g.toastTime=0;g.go(Roam);
 };
 auto move=[&](float x,float y){
  float ox=g.L+69,oy=g.B-71;
  if(g.held.count(1)==0)g.finger(1,ox,oy,0);
  g.finger(1,ox+x*44,oy+y*44,1);
 };
 shot(1.75f,[&](float){});
 g.selectCountry(0);g.blink=.62;
 shot(4.5,[&](float u){
  float yaw=-1.24f*ease((u-.17f)/.3f)+1.62f*ease((u-.54f)/.37f);
  float pitch=.865f-.4f*sinf(pi*u)*sinf(pi*u);
  g.drag((yaw-g.p.yaw)/.0063f,(g.p.pitch-pitch)/.0063f);
 });
 g.nurse();g.nurse();g.nurse();g.nurse();g.blink=.32;
 shot(1.75,[&](float u){g.p.pitch=.88f-.24f*ease(u);});
 world(Crawl);
 shot(3.75,[&](float u){
  g.p.yaw=1.14f*ease(u*2.35f);g.p.pitch=-.11f-.45f*ease(u*1.35f);
  move(0,-ease((u-.18f)*6)*ease((.765f-u)*8)*.875f);
 });
 world(Garden);
 shot(2.5,[&](float u){
  g.p.yaw=-1.22f*ease(u*1.33f);g.p.pitch=-.04f;move(0,-ease(u*3)*.74f);
 });
 world(School,2);g.startTask(Ball,0);
 shot(2.5f,[&](float u){
  if(u>.16f&&abs(g.q.center()-g.q.cursor())<.105f)g.challengeAnswer(0);
 });
 world(City);g.p.cash=1470;g.p.job=Repair;g.p.x=-6.8f;g.p.z=8.7f;
 shot(2.5,[&](float u){g.p.yaw=-.32f+1.24f*ease(u);g.p.pitch=-.061f;move(0,-.82f);});
 g.clearInput();g.p.job=1;g.startTask(Balloon,0);
 shot(1.75,[&](float u){g.low=u>.61f;});
 for(int v:{0,1,2}){
  g.p.v=v;world(Voyage);g.p.gate=v==2?3:0;g.resetTrip();g.propel=v==2?39:19;
  shot(v==0?4.25f:2.5f,[&](float){
   float goal=g.progress+15,error=routeX(goal,v,0)-g.lateral;
   move(clamp(atanf(error/15.f)*1.12f,-.95f,.95f),clamp((g.altitude-pathY(g.progress+20,v))*.19f,-.88f,.88f));
   if(!g.held.count(2))g.finger(2,g.R-39,g.B-54,0);
  });
 }
 world(Wall);
 shot(2.5f,[&](float u){move(0,-.75f);g.p.yaw=-.48f+.56f*ease(u);g.p.pitch=-.09f+.73f*ease(u);});
 g.finishGL();
}
