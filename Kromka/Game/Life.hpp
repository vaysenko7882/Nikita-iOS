#pragma once
#include "Places.hpp"
#include "Story.hpp"
namespace kr {
enum Screen{Title,Country,Confirm,Intro,Nursery,Roam,Message,Mini,Book,Pause,Shop,Trade,Debrief,Ending,Help};
enum Jobs{Cargo=8,Repair,Survey,Supplies,Dealer,Depart,Rest,Freight};
inline const char* work[]={"Смена на складе","Ремонт генератора","Съёмка побережья","Снаряжение","Транспорт","Выход на маршрут","Дом и отдых","Курьер на пикапе"};
inline const char* jobInfo[]={"Три точки","Мастерская","Маяк","Еда, топливо, детали","Гараж и покупка","Выберите способ","Новый день","Нужен свой пикап"};
inline const char* keepsakes[]={"Синий круг","Оборот открытки","Отпечаток ладони","План старой школы","Зачётная книжка","Семейное фото","Билет в один конец","Обломок звезды","Ключ от сада"};
inline const char* foundText[]={
 "На крыле бумажной птицы отпечатан знак из роддома. Рядом дата, когда папа впервые услышал голос из-под пола.",
 "На обороте — план ледяной стены. Папа долго прижимал карандаш к одной и той же точке. Бумага здесь почти прозрачна.",
 "На крыле отпечаток Никиной ладони. Наш уговор остаётся в силе даже через двадцать лет.",
 "Учитель нарисовал на полях лестницу ниже фундамента. Внизу — буква «С».",
 "Среди отметок за практику чужим почерком выведено «связь установлена».",
 "На фото у мамы в руке две бирки. Моя и ещё одна, из соседнего сектора.",
 "Билет на паром. Обратная сторона покрыта тихими признаниями отца. Он знал, что не вернётся.",
 "Крошка со звёздной панели мерцает, когда подносишь её к радиоприёмнику.",
 "Мы с Никой сможем поселить людей между секторами. Воздух снаружи чистый."};
struct Progress{
 int age=0,step=0,us=0,day=1,minutes=510,cash=0,energy=100,skill=0,bond=0,major=0;
 int clues=0,birds=0,cars=0,v=0,food=0,fuel=0,parts=0,job=8,leg=0,shifts=0,gate=0,ending=-1;
 int chats=0,friendDay=-1;
 int sounds=1,voices=1,vibration=1,sensitivity=1,ends=0,comfort=0;
 float x=0,z=0,yaw=0,pitch=.865f,carX=7,carZ=12,carYaw=0;
 template<class F> void fields(F fn){
  fn(age);fn(step);fn(us);fn(day);fn(minutes);fn(cash);fn(energy);fn(skill);fn(bond);fn(major);fn(clues);fn(birds);fn(cars);fn(v);
  fn(food);fn(fuel);fn(parts);fn(job);fn(leg);fn(shifts);fn(gate);fn(ending);fn(sounds);fn(voices);fn(vibration);fn(sensitivity);fn(ends);fn(comfort);
  fn(x);fn(z);fn(yaw);fn(pitch);fn(carX);fn(carZ);fn(carYaw);fn(chats);fn(friendDay);
 }
 string encode(){std::ostringstream s;s.precision(8);s<<"KRM4";fields([&](auto& n){s<<" "<<n;});return s.str();}
 bool read(string data){
  Progress p;string magic;std::istringstream s(data);s>>magic;p.fields([&](auto& n){s>>n;});
  if(!s||magic!="KRM4"||p.age<0||p.age>Beyond||p.step<0||p.v<0||p.v>2||p.us<0||p.us>1||p.leg<0||p.leg>2||p.gate<0||p.gate>12||p.job<0||p.job>15||p.major<0||p.major>2||p.ending>2||p.ending< -1||p.sensitivity<0||p.sensitivity>2||p.clues<0||p.clues>255||p.birds<0||p.birds>511||p.cars<0||p.cars>7||!std::isfinite(p.x+p.z+p.yaw+p.pitch+p.carX+p.carZ+p.carYaw))return false;
  if((p.age==Born&&p.step>5)||(p.age>0&&p.step>(int)chapters[p.age].scenes.size()))return false;
  *this=p;return true;
 }
 int papers()const{return count(clues);}
 string money(int n)const{return us?"$"+to_string(n):to_string(n*80)+" ₽";}
 string time()const{return two(minutes/60)+":"+two(minutes%60);}
};
struct Target{V pos;string what,how;Task action;};
struct Challenge {
 Task kind=Look;int round=0,goal=3,input=0,seed=1,score=0,fail=0;
 float clock=0,delay=0,dial=.18f,height=0,drift=0,velocity=0,flash=0,preview=0,ballT=0;
 bool win=false;
 int seq[6]{};
 float center()const{return .18f+rnd(seed+round*31)*.64f;}
 float cursor()const{return .5f+.452f*sinf(clock*(2.18f+.16f*round));}
 float need()const{return .17f+rnd(seed+round*507)*.68f;}
 int a()const{return 3+int(rnd(seed+round*240)*14);}
 int b()const{return 2+int(rnd(seed+round*107)*8);}
 int answer()const{return round==1?a()*b():a()+b();}
 int correct()const{return int(rnd(seed*51+round)*2.999f);}
 float wind()const{return .26f*sinf(clock*1.1f)+.19f*sinf(clock*.45f+1.4f);}
};
struct Life {
 Services host;
 Progress p;
 Terrain ground;
 Camera cam;
 Challenge q;
 Screen screen=Title,after=Roam,back=Roam;
 bool started=false;
 int tab=0,from=0,picked=0,change=0,worldID=-999;
 float now=0,timer=0,blink=0,toastTime=0,flash=0,savedAt=0,fade=0,breath=0;
 float joyX=0,joyY=0,speed=0,walk=0,steps=0,hgt=.36f,vy=0,jump=0;
 float progress=0,lateral=0,engine=0,course=0,altitude=0,propel=0,reserve=1,wheel=0,bank=0;
 bool boost=false,brake=false,high=false,low=false;
 V vel;
 bool motoring=false;
 V parked()const{return {p.carX,0,p.carZ};}
 bool nearCar()const{return open()&&(p.cars&1)&&(parked()-pos()).xz()<3.35f;}
 void board(){
  if(!open()||!(p.cars&1))return;
  motoring=true;propel=wheel=0;vel={};
  p.x=p.carX;p.z=p.carZ;p.yaw=p.carYaw;p.pitch=-.11f;go(Roam);
  notify("Тормоз до остановки, затем задний ход");
 }
 void park(){
  motoring=false;propel=wheel=0;stop();
  for(float a:{pi*.5f,-pi*.5f,pi,0.f}){
   V dst=parked()+front(p.carYaw+a)*(abs(a)==pi*.5f?1.67f:2.79f);
   if((ground.collide(dst,.28f)-dst).xz()<.05f){p.x=dst.x;p.z=dst.z;break;}
  }
  go(Roam);save();
 }
 void cityDrive(float dt){
  float throttle=boost?1.f:brake?-.5f:0.f;
  propel=mix(propel,throttle*11,sat(dt*(brake&&propel>0?4.7f:1.55f)));
  wheel=mix(wheel,joyX,sat(dt*5));
  p.carYaw=wrap(p.carYaw+dt*wheel*clamp(propel*.38f,-1.7f,1.7f));
  V f=front(p.carYaw);
  vel+=(f*propel-vel)*sat(dt*7);
  V cur=parked()+vel*dt,original=cur;
  for(float k:{1.08f,-1.08f,0.f}){
   V d=f*k;cur=ground.collide(cur+d,1.02f)-d;
  }
  if((cur-original).xz()>.012f){
   if(abs(propel)>3){tap(.52f);audio("soft");}
   propel*=.36f;vel=vel*.31f;
  }
  p.x=p.carX=cur.x;p.z=p.carZ=cur.z;
  p.yaw=p.carYaw;
  cam.eye=cur+up*1.49f;cam.yaw=p.carYaw;cam.pitch=p.pitch;
  cam.roll=p.comfort?0:-wheel*propel*.004f;cam.tanFov=.56f;
 }
 // Free play with the ball uses the same fixed time step and blockers as walking.
 V toy,toyVel;float spin=0,toyRadius=.167f;
 bool toys()const{return p.age>=Crawl&&p.age<=School;}
 void resetToy(){
  toyVel={};spin=0;
  toy=p.age==Garden?V{4.6f,.2f,4}:p.age==School?V{3.4f,.2f,-4.15f}:p.age==Steps?V{.47f,.2f,1.63f}:V{.18f,.2f,-1.77f};
 }
 void kick(){
  if(!toys())return;
  float v=p.age<=Steps?2.45f:6.25f;
  toyVel=front(p.yaw)*v+up*(v*.57f);tap(.4f);audio("soft");
 }
 void toyPhysics(float dt){
  toyVel.y-=9.81f*dt;toy+=toyVel*dt;
  float base=toyRadius+.025f;
  if(toy.y<base){
   toy.y=base;
   if(toyVel.y<-.67f){toyVel.y*=-.63f;audio("soft");}else toyVel.y=0;
   toyVel=toyVel*expf(-dt*1.5f);
  }
  V target=ground.collide(toy,toyRadius);
  if(abs(target.x-toy.x)>.0001f)toyVel.x*=-.74f;
  if(abs(target.z-toy.z)>.0001f)toyVel.z*=-.74f;
  toy=target;spin+=toyVel.xz()*dt/toyRadius;
 }
 string caption,body,toast;
 void audio(string s){if(p.sounds)host.sound(s);}
 void speak(string s,int n=0){if(p.voices)host.say(s,n);}
 void tap(float x=.42f){if(p.vibration)host.buzz(x);}
 void notify(string t,float time=2.8f){toast=t;toastTime=time;}
 void save(){host.save(p.encode());started=true;savedAt=now;}
 void load(string s){started=p.read(s);screen=Title;}
 bool inside()const{return p.age<=Steps||p.age==School;}
 bool polar()const{return p.age==Wall||p.age==Voyage;}
 bool open()const{return p.age==City;}
 const Chapter& chapter()const{return chapters[p.age];}
 bool done()const{return !chapter().scenes.empty()&&p.step>=(int)chapter().scenes.size();}
 const Event& event()const{return chapter().scenes.at(p.step);}
 float height()const{
  switch(p.age){case Crawl:return .355f;case Steps:return p.step==0?.4f:.78f;case Garden:return 1.01f;case School:return 1.372f;default:return 1.65f;}
 }
 V pos()const{return {p.x,0,p.z};}
 void stop(){joyX=joyY=0;boost=brake=high=low=false;vel={};speed=0;}
 void go(Screen to){stop();screen=to;timer=0;change++;}
 void note(string title,string text,Screen then=Roam,int speaker=0){
  caption=title;body=text;after=then;go(Message);speak(body,speaker);
 }
 void selectCountry(int us){
  motoring=false;
  int e=p.ends,a=p.sounds,v=p.voices,h=p.vibration,s=p.sensitivity,c=p.comfort;
  p=Progress{};p.ends=e;p.sounds=a;p.voices=v;p.vibration=h;p.sensitivity=s;p.comfort=c;p.us=us;
  blink=1;breath=0;toastTime=0;go(Nursery);save();speak("Я здесь. Открой глазки.",1);
 }
 V focus()const{return p.step<=1?faceAt(p.step,now):p.step<=3?mobileAt(now):faceAt(2,now);}
 void nurse(){
  tap();p.yaw=0;p.pitch=.865f;
  switch(p.step++){
  case 0:speak("Привет, моё солнышко. Я мама.",1);break;
  case 1:speak("А я твой папа. Смотри, кого я тебе принёс.",2);break;
  case 2:speak("Маленький журавлик. Запомни его, ладно?",2);break;
  case 3:blink=1;speak("Сейчас будет укол. Мама держит тебя за руку.",3);break;
  case 4:audio("cry");tap(1);blink=.76f;flash=.7f;breath=0;break;
  default:enter(Crawl);return;
  }
  timer=0;save();
 }
 void resetTrip(){
  progress=p.gate*finish(p.v)/12;course=0;engine=0;altitude=pathY(progress,p.v);
  lateral=routeX(progress,p.v,p.us);propel=bank=wheel=0;reserve=1-progress/finish(p.v)*.7f;
  p.yaw=p.pitch=0;
 }
 void scene(){
  motoring=false;propel=wheel=0;
  build(ground,p.age,p.us,p.v);worldID=p.age;
  hgt=height();vel={};jump=vy=steps=walk=0;cam=Camera{};
  if(p.age==Voyage)resetTrip();else if(toys())resetToy();
 }
 void enter(int a){
  p.age=a;p.step=0;p.day=1;p.friendDay=-1;p.minutes=510;p.energy=100;
  p.yaw=0;p.pitch=-.11f;p.x=0;p.z=0;
  if(a==Crawl||a==Steps){p.x=-.56f;p.z=1.98f;p.pitch=a==Crawl?-.2f:-.06f;}
  if(a==Garden)p.z=5.1;
  if(a==School)p.z=3.46;
  if(a>=College&&a<=City){p.z=10.6f;p.x=-1.24f;p.yaw=-.48f;}
  if(a==Wall)p.z=9;
  if(a==Beyond)p.z=6.4f;
  if(a==City){p.job=Cargo;p.leg=0;p.food=max(p.food,1);}
  if(a==Voyage)p.gate=0;
  scene();go(Intro);fade=1;save();audio("chapter");
 }
 void resume(){
  toastTime=0;
  if(p.ending>=0){go(Ending);return;}
  if(p.age==Born){breath=0;go(Nursery);return;}
  scene();go(done()?Debrief:Roam);
 }
 int birdIndex()const{
  if(p.age==Born||p.age==Voyage)return -1;
  return p.age<8?p.age-1:p.age-2;
 }
 V keepsake()const{
  static const V pt[]={{2.22,.13,1.8},{-2.67,.132,1.62},{6.7,.15,-5.7},{-2.1,.19,4.23},{-2.45,.17,-9.6},{-10.6,.18,-16.8},{12.9,.18,16.2},{7.4,.15,-7.2},{-7.9,.15,-6.8}};
  return pt[max(0,birdIndex())];
 }
 bool unclaimed()const{return birdIndex()>=0&&!(p.birds&(1<<birdIndex()));}
 bool nearBird()const{return unclaimed()&&(pos()-keepsake()).xz()<1.39f;}
 void takeBird(){
  if(!nearBird())return;
  int i=birdIndex();p.birds|=1<<i;p.bond++;audio("bird");tap();save();note(keepsakes[i],foundText[i]);
 }
 // Optional off-route discoveries. Nika helps the player with research after three visits.
 V meetPoint()const{
  if(p.age==Garden)return {-5.88f,0,1.9f};
  if(p.age==School)return {-1.78f,0,-3.69f};
  return {.67f,0,9.3f};
 }
 bool nearbyFriend()const{
  return p.age>=Garden&&p.age<=City&&!motoring&&p.day!=p.friendDay&&(pos()-meetPoint()).xz()<2.22f;
 }
 void chat(){
  if(!nearbyFriend())return;
  if(p.energy<10||p.minutes>1259){book(2);notify("Отдохните и приходите завтра.");return;}
  p.friendDay=p.day;p.bond++;p.chats++;spend(1,8);
  string msg;
  if(p.age==Garden)msg=p.chats==1?"Ника рисует на запястье кружок. «Теперь у нас одинаковые часы. Когда ты спишь, я буду дежурить».":"Ника спрятала красную птицу за качелями. Нам туда нельзя, но вечером воспитательница уйдёт поливать цветы.";
  else if(p.age==School)msg="Учитель отдаёт вам журнал исчезнувшей полярной станции. В нём фамилия отца и восемь строк с одинаковым временем. На обороте вы замечаете точки радиосигнала.";
  else if(p.age==College)msg="Мы с Никой переписывали конспекты до вечера. В таблице высот оказалось семь подпрыгивающих значений. Все семь приходятся на день моего рождения.";
  else if(p.age==Shift)msg="Ника вытащила из урны план отгрузок. Все посылки идут на север. Обратно машины привозят только воду и куски льда.";
  else{
   const char* notes[]={"Я принесла запас еды. Это из наших теплиц. Синей капли там нет.","Из старого приёмника вышел отличный блок питания. Забирай, пригодится у стены.","Поймала попутный рейс на склад. Нам досталась канистра.","Я прочитала ещё одну записку отца. Приходи в другой раз, покажу. Сегодня я хочу просто посидеть рядом."};
   msg=notes[p.day%4];
   if(p.day%4==0)p.food++;if(p.day%4==1)p.parts++;if(p.day%4==2)p.fuel++;
  }
  if(p.chats==3)msg+=" Ника договорилась о скидке на опыты.";
  note(p.age==School?"После уроков":"Ника",msg,Roam,p.age==School?2:1);save();
 }
 int nearbyLead()const{
  if(!open()||motoring||nearBird()||nearCar()||nearbyFriend()||dist()<=range())return -1;
  for(int i=0;i<8;i++)if(!(p.clues&(1<<i))&&i!=p.job&&(pos()-V{leads[i].x,0,leads[i].z}).xz()<1.82f)return i;
  return -1;
 }
 int cost(int i)const{return leads[i].price*((p.major==1?80:100)-(p.chats>=3?10:0))/100;}
 int needFuel(int v)const{return fuelNeed[v]-(p.major==2?1:0);}
 int needParts()const{return p.major==0?1:2;}
 int wage()const{
  int bonus=min(100,p.skill*3)+min(88,p.shifts*8);
  return (p.job==Cargo?360:p.job==Repair?240+(p.major==0?75:0):p.job==Freight?520:185)+bonus;
 }
 Target target()const{
  if(p.age==Voyage){
   float d=finish(p.v)*(p.gate+1)/12;
   return {{routeX(d,p.v,p.us),2.3f+pathY(d,p.v),-d},"Створ "+to_string(p.gate+1)+" из 12","Пройдите между красными вехами",Look};
  }
  if(open()){
   if(p.job<8){
    auto l=leads[p.job];return {{l.x,0,l.z},l.name,l.hint,l.game};
   }
   if(p.job==Cargo){
    if(p.leg==0)return {sites[Depot],"Новая смена","Отметьтесь на проходной",Look};
    if(p.leg==1)return {sites[Stock],"Сборка заказа","Проверьте маркировку груза",Repeat};
    return {sites[Harbor],"Погрузка","Отвезите заказ на пирс",Rhythm};
   }
   if(p.job==Freight)return {sites[p.leg==0?Garage:Archive],p.leg==0?"Экспресс-заказ":"Заказ в архив",p.leg==0?"Заберите груз в гараже":"Доставьте запчасти в архив",p.leg==0?Look:Decode};
   int site=p.job==Repair?Garage:p.job==Survey?Gate:p.job==Supplies?Lab:p.job==Dealer?Garage:p.job==Depart?Landing:Bed;
   return {sites[site],work[p.job-8],siteName[site],p.job==Repair?Rhythm:p.job==Survey?Tune:Look};
  }
  if(done()||p.age==0)return {{},"","",Look};
  auto e=event();return {{e.x,0,e.z},e.title,e.instruction,e.game};
 }
 float dist()const{return (target().pos-pos()).xz();}
 float range()const{return p.age<=Steps?.93f:p.age<=School?1.38f:2.1f;}
 void rest(){
  motoring=false;
  p.day++;p.energy=100;p.minutes=480+int(rnd(p.day)*50);
  if(p.age==Steps||p.age==Crawl){p.x=-.6f;p.z=1.5f;}
  else if(p.age>=College&&p.age<=City){p.x=-1.4f;p.z=12.1f;p.yaw=-.26f;}
  p.pitch=-.13f;go(Roam);fade=1;save();audio("bird");notify("День "+to_string(p.day)+"   •   Силы восстановлены");
 }
 void spend(int hours,int e){p.minutes=min(1439,p.minutes+hours*60);p.energy=max(0,p.energy-e);}
 void book(int t=0){back=Roam;tab=t;go(Book);}
 void assign(int i){
  if(i==Freight&&!(p.cars&1)){notify("Сначала купите пикап");return;}
  if(i!=p.job)p.leg=0;
  p.job=i;go(Roam);save();notify(target().what+"   •   Цель выбрана");
 }
 void startTask(Task t,int fromID){
  from=fromID;q=Challenge{};q.kind=t;q.seed=19+p.age*310+p.step*47+p.job*773+p.shifts*23+p.day*7;
  q.goal=t==Repeat?(p.age<=Steps?3:4+(p.age>=Shift)):t==Decode?5:t==Ball&&p.age<=Steps?1:t==Tune?2:3;
  for(int i=0;i<6;i++)q.seq[i]=int(rnd(q.seed+182*i)*3.999f);
  if(t==Repeat)q.preview=q.goal*.77f+.5f;
  if(t==Look){complete();return;}
  go(Mini);audio("open");
 }
 void action(){
  if(screen!=Roam||p.age==Voyage)return;
  if(done()){go(Debrief);return;}
  if(nearBird()&&dist()>range()){takeBird();return;}
  if(dist()>range()){notify("Ближе к метке   •   "+to_string(int(ceilf(dist())))+" м");return;}
  if(open()){
   if(p.job==Rest){rest();return;}
   if(p.job==Dealer||p.job==Supplies||p.job==Depart){picked=p.v;go(p.job==Supplies?Shop:Trade);return;}
  }
  if(p.age>=Garden&&p.age<=City&&(p.energy<16||p.minutes>1259)){
   notify("Пора спать. Выберите отдых в дневнике.",4);book(2);return;
  }
  if(open()&&p.job<8&&p.cash<cost(p.job)){notify("Нужно "+p.money(cost(p.job))+". Выберите работу в дневнике.");return;}
  startTask(target().action,0);
 }
 void complete(){
  tap(.74f);audio("ok");
  if(from==1){
   spend(1,10);p.skill++;if(p.age>=College)p.cash+=50;
   note("Практика","Навык вырос. "+string(p.age>=College?"За хорошую работу вам начислили "+p.money(50)+".":"Завтра будет легче справиться с заданием."));save();return;
  }
  if(!open()){
   auto e=event();p.step++;
   if(e.game!=Look)p.skill++;
   if(p.age>=Garden&&p.age<=Shift)spend(e.game==Look?2:3,e.game==Look?13:21);
   if(p.age==College&&(p.step==3||p.step==4))p.cash+=120;
   if(p.age==Shift&&p.step==3){p.cash+=340;p.shifts++;}
   if(e.game==Ball)resetToy();
   if(p.age==Beyond&&e.game==Choice){
    p.ends|=1<<p.ending;go(Ending);audio("chapter");save();speak(finalText[p.ending],2);return;
   }
   save();note(e.voice,e.story,done()?Debrief:Roam,e.speaker);return;
  }
  if(p.job<8){
   int i=p.job;p.cash-=cost(i);p.clues|=1<<i;spend(3,19);p.skill++;
   string findings=leads[i].record;
   if(p.papers()==4)findings+=" Четыре линии сходятся у кромки. Путь открыт.";
   note(leads[i].name,findings);p.job=p.papers()>=4?Depart:Cargo;p.leg=0;
  }else if((p.job==Cargo&&p.leg<2)||(p.job==Freight&&p.leg<1)){
   p.leg++;go(Roam);notify(target().how);spend(1,4);
  }else{
   int pay=wage();p.cash+=pay;p.leg=0;p.shifts++;p.skill++;spend(p.job==Cargo?3:4,24);
   if(p.job==Repair)p.parts++;if(p.job==Survey)p.fuel++;
   note("Расчёт за работу","Получено "+p.money(pay)+". "+(p.job==Repair?string("Механик отдал вам комплект деталей. "):p.job==Survey?string("В награду вы получили топливо. "):string())+"Следующий заказ уже доступен. В дневнике можно сменить занятие.");
  }
  save();
 }
 void choose(int i){
  if(p.age==Garden)p.bond+=i==0?2:1;
  if(p.age==College)p.major=i;
  if(p.age==Beyond){if(i==2&&count(p.birds)<3){notify("Для третьего финала нужно три журавлика");return;}p.ending=i;}
  complete();
 }
 void buy(int i){
  int priceOne=i==0?58:i==1?74:112;
  if(p.cash<priceOne){notify("Не хватает денег");return;}
  p.cash-=priceOne;if(i==0)p.food++;else if(i==1)p.fuel++;else p.parts++;audio("ok");save();
 }
 void purchase(){
  if(p.cars&(1<<picked)){notify("Уже в гараже");return;}
  if(p.cash<price[picked]){notify("Не хватает "+p.money(price[picked]-p.cash));return;}
  p.cash-=price[picked];p.cars|=1<<picked;p.v=picked;
  audio("ok");save();notify(picked==0?"Пикап куплен. Вызовите его в дневнике на вкладке «Жизнь».":"В гараже   •   "+string(vehicle[picked]));
 }
 string missing(int i)const{
  if(p.papers()<4)return "Найдите ещё улик: "+to_string(4-p.papers());
  if(!(p.cars&(1<<i)))return "Сначала купите транспорт";
  if(p.food<3||p.fuel<needFuel(i)||p.parts<needParts())return "Купите недостающие припасы";
  return "";
 }
 void depart(){
  auto msg=missing(picked);if(!msg.empty()){notify(msg);return;}
  p.v=picked;p.food-=3;p.fuel-=needFuel(p.v);p.parts-=needParts();enter(Voyage);
 }
 void returnToPort(){
  p.food+=3;p.fuel+=needFuel(p.v);p.parts+=needParts();p.age=City;p.x=-1.7;p.z=6;p.yaw=0;p.pitch=-.12;p.job=Depart;p.leg=0;p.gate=0;
  scene();go(Roam);save();notify("Вы в порту. Снаряжение возвращено.");
 }
 void challengeAnswer(int idx){
  if(screen!=Mini||q.win||q.preview>0||q.flash>.05f||q.kind==Balloon)return;
  if(q.kind==Choice){choose(idx);return;}
  bool hit=true;
  switch(q.kind){
  case Rhythm:case Ball:hit=abs(q.center()-q.cursor())<.105f+min(.19f,q.fail*.027f);break;
  case Repeat:hit=idx==q.seq[q.round];break;
  case Decode:hit=idx==q.round;break;
  case Study:hit=idx==q.correct();break;
  case Tune:hit=abs(q.dial-q.need())<.05f+min(.1f,q.fail*.012f);break;
  default:break;
  }
  if(hit){
   q.round++;q.flash=.23;q.score=1;
   if(q.kind==Ball){q.ballT=.79f;q.flash=.82f;}
   if(q.kind==Tune)q.dial=.08f;
   tap(.28);audio(q.kind==Repeat?"tone"+to_string(idx):"tick");
   if(q.round==q.goal){q.win=true;q.delay=q.kind==Ball?.92f:.42f;}
  }else{
   audio("miss");q.fail++;q.flash=.37;q.score=-1;tap(.63f);
   if(q.kind==Repeat){q.preview=q.goal*.77f+.5f;q.round=0;q.input=-1;}
  }
 }
 void practice(){
  if(p.energy<16||p.minutes>1259){notify("Сначала отдохните");return;}
  startTask(Task(1+(p.day+p.skill)%6),1);
 }
 void miniStep(float dt){
  q.flash=max(0.f,q.flash-dt);q.ballT=max(0.f,q.ballT-dt);
  if(q.win){q.delay-=dt;if(q.delay<=0)complete();return;}
  q.clock+=dt;
  if(q.preview>0){
   q.preview=max(0.f,q.preview-dt);
   int i=int(q.goal-q.preview/.77f);
   if(q.preview<=q.goal*.77f&&i>=0&&i<q.goal&&i!=q.input-1){audio("tone"+to_string(q.seq[i]));q.input=i+1;}
  }
  if(q.kind==Balloon){
   float force=(high?1.f:0)-(low?1.f:0);
   q.velocity+=dt*((q.wind()+force*.97f)-q.velocity*1.3f);q.drift+=q.velocity*dt;
   if(abs(q.drift)>.92){q.drift=copysignf(.9f,q.drift);q.velocity*=-.42f;q.flash=.3f;tap();}
   q.height+=dt*(abs(q.drift)<.44f?768.f:141.f);
   if(q.height>=18204){q.height=18204;q.win=true;q.delay=2;audio("pop");tap(.99f);flash=.52f;}
  }
 }
 void drive(float dt){
  int v=p.v;float d=finish(v);
  float load=abs(joyX),maxV=v==0?31.f:v==1?26.f:47.f;
  engine=mix(engine,boost?1.f:.0f,sat(dt*2.7f));
  float accel=(v==2?10.f:v==1?5.8f:8.6f)*engine;
  float offset=lateral-routeX(progress,v,p.us);
  bool rough=v<2&&abs(offset)>(v==1?11:6);
  float drag=(.032f*propel+.007f*propel*propel)*(v==2?.59f:1)+.46f+load*1.3f+(rough?.43f*propel:0);
  propel=clamp(propel+dt*(accel-drag-(brake?16:0)),0.f,maxV);
  wheel=mix(wheel,joyX,sat(dt*(v==1?2.45f:4.7f)));
  float aim=atanf((routeX(progress+16,v,p.us)-lateral)/16.f);
  course=mix(course,clamp(wheel*.84f+aim*(load<.16f?.46f:.17f),-.96f,.96f),sat(dt*(v==1?1.31f:2.55f)));
  bank=mix(bank,-wheel*(v==2?.32f:.066f),sat(dt*3.2f));
  float next=d*(p.gate+1)/12;
  float runway=pathY(min(progress+10,next),v);
  if(v==2){
   float rate=propel>11?16:7;
   altitude=clamp(altitude+dt*clamp((runway-altitude)*.37f-joyY*rate,-16.f,16.f),0.f,64.f);
  }
  progress+=dt*propel*cosf(course);
  lateral+=dt*(propel*sinf(course)+(v==1?.37f*sinf(now*.91f):v==2?.64f*cosf(now):0));
  offset=lateral-routeX(progress,v,p.us);
  float edge=v==2?52:v==1?16:10;
  if(abs(offset)>edge){
   lateral=routeX(progress,v,p.us)+copysignf(edge,offset);propel*=.82f;course*=-.28f;
   if(toastTime<=0){tap();audio("miss");notify("Слишком далеко от курса",1.3f);}
  }
  reserve-=dt*(propel/d)*(.81f+.25f*abs(wheel)+(rough?.28f:0));
  if(progress>=next){
   if(abs(lateral-routeX(next,v,p.us))>(v==2?19:v==1?11:7)||(v==2&&abs(altitude-pathY(next,v))>13)){
    progress=max(0.f,next-51);propel*=.32f;course=0;lateral=routeX(progress,v,p.us);
    altitude=pathY(progress,v);tap();notify("Пропущен створ. Повторите подход.",2.2);return;
   }
   p.gate++;audio("tick");tap(.22);reserve=min(1.f,reserve+.015f);
   if(p.gate>=12){enter(Wall);return;}save();
  }
  if(reserve<=0){resetTrip();notify("Аварийный запас на последнем створе");}
  float sway=sinf(now*2)*.036f;
  cam.eye={lateral,altitude+(v==1?1.92f+sway*3:1.55f)+sway*(rough?2:.4f)*propel/maxV,-progress};
  cam.yaw=course*.56f+p.yaw;cam.pitch=-.079f+p.pitch+(v==1?sway:v==2?-joyY*.135f:0);
  cam.roll=p.comfort?0:bank;cam.tanFov=.56f+.036f*propel/maxV;
 }
 void physics(float dt){
  if(p.age==Voyage){drive(dt);return;}
  if(open()&&motoring){cityDrive(dt);return;}
  if(toys())toyPhysics(dt);
  float input=min(1.f,hypotf(joyX,joyY));
  float vmax=p.age==Crawl?.94f:p.age==Steps?(p.step==0?1.f:p.step<3?1.43f:2.74f):p.age==Garden?3.62f:p.age==School?3.96f:4.84f;

  float amt=vmax*input*(.48f+input*.52f);
  V cur=pos(),want=V{joyX,0,joyY}.unit().turn(p.yaw)*amt;
  vel+=(want-vel)*sat(dt*9);
  float r=p.age<=Steps?.16f:.245f;
  V next=ground.collide(cur+vel*dt,r);
  if(open()&&(p.cars&1)){
   V v=(next-parked()).turn(-p.carYaw);
   if(abs(v.x)<1.17f&&abs(v.z)<2.36f){
    if(1.17f-abs(v.x)<2.36f-abs(v.z))v.x=copysignf(1.17f,v.x);else v.z=copysignf(2.36f,v.z);
    next=ground.collide(parked()+v.turn(p.carYaw),r);
   }
  }
  float mag=(next-cur).xz();
  p.x=next.x;p.z=next.z;speed=mag/max(dt,.0001f);
  steps+=mag;walk+=mag*(p.age<=Steps?10.4f:6.3f);
  if(steps>(p.age<=Steps?.345f:.85f)){steps=0;audio(p.age<=Steps?"soft":polar()?"snow":"step");}
  if(jump>0||vy>0){
   vy-=dt*9.81f;jump+=vy*dt;if(jump<=0){jump=vy=0;tap(.22f);audio("soft");}
  }
  hgt=mix(hgt,height(),sat(dt*3.9f));
  float t=p.comfort?0:sat(speed)*.028f;
  cam.eye=pos()+up*(hgt+jump+t*sinf(walk*2)+.0045f*sinf(now*1.7f));cam.yaw=p.yaw;cam.pitch=p.pitch;
  cam.roll=t*sinf(walk)*(p.age<=Steps?1.7f:.28f);cam.tanFov=.545f+.033f*speed/vmax;
 }
 void update(float dt){
  dt=clamp(dt,0.f,.1f);now+=dt;timer+=dt;toastTime=max(0.f,toastTime-dt);
  blink=max(0.f,blink-dt*1.07f);flash=max(0.f,flash-dt*1.4f);fade=max(0.f,fade-dt*1.74f);
  if(screen==Nursery&&p.step==5&&boost)breath=min(1.f,breath+dt*.31f);
  if(screen==Mini)miniStep(dt);
  if(screen==Roam){
   float left=dt;
   while(left>0&&screen==Roam){float step=min(left,1.f/60.f);physics(step);left-=step;}
   if(now>savedAt+12)save();
  }
 }
 void drag(float dx,float dy){
  float s=(p.sensitivity==0?.0037f:p.sensitivity==1?.0063f:.009f);
  if(screen==Roam||screen==Nursery){
   p.yaw=wrap(p.yaw+s*dx);p.pitch=clamp(p.pitch-dy*s,-1.34f,1.42f);
   if(p.age==Born)p.pitch=clamp(p.pitch,.03f,1.46f);
   if(motoring){p.carYaw=p.yaw;p.pitch=clamp(p.pitch,-.39f,.48f);}
   if(p.age==Voyage){p.yaw=clamp(p.yaw,-1.1f,1.1f);p.pitch=clamp(p.pitch,-.39f,.48f);}
  }
 }
 void leap(){if(screen==Roam&&jump==0&&p.age>=Garden&&p.age!=Voyage){vy=p.age==Garden?2.33f:3.26f;}}
 void pause(){if(screen==Roam||screen==Nursery){back=screen;save();go(Pause);host.say("",0);}}
};
} // namespace kr
