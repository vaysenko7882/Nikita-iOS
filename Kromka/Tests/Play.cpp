// Headless regression suite. No skipped game rules or alternate physics.
#include "../Game/Life.hpp"
#include <iostream>
#include <cassert>
#include <queue>
using namespace kr;
struct Run:Life{
 int actions=0,frames=0;
 void frame(){update(1.f/60);assert(++frames<300000);}
 void solve(){
  int n=0;
  while(screen==Mini){
   frame();assert(++n<6000);
   if(q.win||q.flash>0||q.preview>0)continue;
   switch(q.kind){
    case Tune:q.dial=q.need();challengeAnswer(0);break;
    case Repeat:challengeAnswer(q.seq[q.round]);break;
    case Study:challengeAnswer(q.correct());break;
    case Decode:challengeAnswer(q.round);break;
    case Choice:choose(p.age==College?p.us:0);break;
    case Balloon:low=q.drift>.04f;high=q.drift<-.04f;break;
    default:if(abs(q.center()-q.cursor())<.099)challengeAnswer(0);break;
   }
  }
  actions++;
 }
 void clearModal(){
  if(screen==Mini)solve();
  if(screen==Message)go(after);
  if(screen==Intro)go(Roam);
 }
 // Breadth-first search with real colliders, followed by virtual stick input.
 void walkTo(V goal,float range){
  const int N=481;
  const float step=.115f;
  auto id=[&](V v){return (int(round(v.x/step))+240)*N+int(round(v.z/step))+240;};
  auto cell=[&](int i){return V{float(i/N-240)*step,0,float(i%N-240)*step};};
  vector<int> prev(N*N,-1);
  int start=id(pos()),t=-1;prev[start]=start;
  std::queue<int> queue;queue.push(start);
  while(!queue.empty()){
   int cur=queue.front();queue.pop();
   if((cell(cur)-goal).xz()<range*.78){t=cur;break;}
   for(int k:{cur+1,cur-1,cur+N,cur-N}){
    if(k<0||k>=N*N||prev[k]>=0)continue;
    V v=cell(k);
    if((ground.collide(v,p.age<=Steps?.17f:.255f)-v).xz()>.0001f)continue;
    prev[k]=cur;queue.push(k);
   }
  }
  if(t==-1){std::cerr<<"Unreachable "<<p.age<<"/"<<p.step<<" job "<<p.job<<" goal "<<goal.x<<","<<goal.z<<"\n";abort();}
  vector<V> path;
  for(int j=t;j!=start;j=prev[j])path.push_back(cell(j));
  p.yaw=0;
  for(auto it=path.rbegin();it!=path.rend();it++){
   V d=*it-pos();
   for(int tries=0;tries<90&&d.xz()>.176f;tries++){
    d=*it-pos();joyX=d.unit().x*.8f;joyY=d.unit().z*.8f;frame();
   }
  }
  stop();
  if((pos()-goal).xz()>range){std::cerr<<"Walk failed "<<p.age<<"/"<<p.step<<"\n";abort();}
 }
 void aim(){walkTo(target().pos,range());}
 void play(){
  if(p.energy<16||p.minutes>1259)rest();
  aim();action();clearModal();
 }
 void verify(int nation,int v){
  selectCountry(nation);
  for(int i=0;i<6;i++)nurse();
  assert(p.age==Crawl);
  while(p.age<City){
   clearModal();
   if(unclaimed()){walkTo(keepsake(),1.39f);takeBird();clearModal();}
   int stage=p.age;
   while(!done())play();
   assert(screen==Debrief);
   Progress test;assert(test.read(p.encode()));assert(test.encode()==p.encode());
   enter(stage+1);
  }
  clearModal();walkTo(keepsake(),1.39f);takeBird();clearModal();
  while(p.cash<price[v]+3000){
   assign(Cargo);for(int j=0;j<3;j++)play();
  }
  for(int job:{Repair,Survey}){assign(job);play();}
  int looked=0;
  for(int k:{0,2,6,5,1,7,3,4}){
   assign(k);play();looked++;
   assert(p.papers()==looked);
   if(looked==4)assert(!(p.clues&2));
   if(looked==4&&v==0)break;
  }
  assign(Dealer);play();picked=v;purchase();
  assert(p.cars&(1<<v));
  assign(Supplies);play();
  for(int i=0;i<3;i++)buy(0);
  for(int i=0;i<needFuel(v);i++)buy(1);
  for(int i=0;i<2;i++)buy(2);
  assert(missing(v).empty());assign(Depart);play();picked=v;depart();assert(p.age==Voyage);
  clearModal();
  bool restored=false;
  int tripFrames=0;
  while(p.age==Voyage){
   float goal=progress+15;float error=(routeX(goal,v,nation)-lateral);
   joyX=clamp(atanf(error/15.f)*1.12f,-.95f,.95f);
   joyY=clamp((altitude-pathY(progress+20,v))*.19f,-.88f,.88f);
   boost=true;frame();tripFrames++;assert(tripFrames<17000);
   if(p.gate==4&&!restored){string s=p.encode();load(s);resume();restored=true;}
  }
  assert(p.age==Wall&&restored);clearModal();
  for(int i=Wall;i<=Beyond;i++){
   if(i==Beyond){enter(Beyond);clearModal();}
   walkTo(keepsake(),1.39f);takeBird();clearModal();
   while(!done())play();
  }
  assert(p.birds==511&&p.ending==0&&screen==Ending);
  for(int e=1;e<3;e++){p.step=2;p.ending=-1;go(Roam);aim();action();choose(e);}
  assert(p.ends==7);
  std::cout<<(nation?"US":"RU")<<" / "<<vehicle[v]<<": "<<actions<<" puzzles, "<<tripFrames<<" travel frames, 9 keepsakes, "<<p.papers()<<" clues, 3 endings\n";
 }
};
int main(){
 Progress p;assert(!p.read("bad data"));
 for(int country:{0,1})for(int v:{0,1,2}){Run run;run.verify(country,v);}
}
