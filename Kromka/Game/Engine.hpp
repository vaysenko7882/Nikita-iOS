#pragma once
#include "Life.hpp"
#include "Canvas.hpp"
namespace kr {
enum Control{Button,Stick,View,Gas,Brake,LeftWing,RightWing,Slide};
struct Touch{Rect rect;Fn press;Control control=Button;int generation=0;float x=0,y=0;};
struct Engine:Life,Canvas{
 Renderer renderer;
 Mesh actors;
 std::map<long,Touch> held;vector<Touch> hits;
 float jx=0,jy=0,ox=0,oy=0;
 bool joystick=false,ready=false;
 int widthPx=0,heightPx=0;
 void start(string base,string data){setup(base);renderer.start(base);load(data);ready=true;}
 void finishGL(){if(ready){renderer.release();release();ready=false;}}
 void fit(int w,int h,float l=0,float r=0,float bottom=0){
  widthPx=w;heightPx=h;H=414;W=H*float(w)/max(1,h);L=max(20.f,l+11);R=W-max(20.f,r+11);B=H-max(13.f,bottom+5);
 }
 void hit(Rect area,Fn fn={},Control k=Button){hits.push_back({area,fn,k,change,0,0});}
 void finger(long id,float x,float y,int phase){
  // Inputs are in the same logical coordinates as the HUD. Phase 0/1/2/3 = began/moved/ended/cancelled.
  if(phase==0){
   Touch a{};bool ok=false;
   for(auto i=hits.rbegin();i!=hits.rend();i++)if(i->rect.has(x,y)&&i->generation==change){a=*i;ok=true;break;}
   if(!ok){
    if(screen==Roam)a.control=x<W*.38f&&y>H*.29f?Stick:View;
    else if(screen==Nursery)a.control=View;else return;
    a.generation=change;
   }
   for(auto& e:held)if(e.second.generation==change&&a.control!=Button&&a.control==e.second.control)return;
   a.x=x;a.y=y;held[id]=a;
   if(a.control==Stick){joystick=true;ox=x;oy=y;jx=jy=0;}
   if(a.control==Gas)boost=true;
   if(a.control==Brake)brake=true;
   if(a.control==LeftWing)low=true;
   if(a.control==RightWing)high=true;
   if(a.control==Slide)q.dial=sat((x-a.rect.x)/a.rect.w);
   return;
  }
  auto it=held.find(id);if(it==held.end())return;
  auto a=it->second;
  if(phase>1||a.generation!=change)held.erase(it);
  if(a.generation!=change)return;
  if(phase==1){
   float dx=x-a.x,dy=y-a.y;it->second.x=x;it->second.y=y;
   if(screen==Nursery&&a.control==Button&&a.rect.w>90&&a.rect.y<270&&hypotf(dx,dy)>1.5f){
    a.control=View;it->second.control=View;
   }
   if(a.control==View)drag(dx,dy);
   if(a.control==Stick){
    float d=max(44.f,hypotf(x-ox,y-oy));joyX=(x-ox)/d;joyY=(y-oy)/d;jx=joyX*39;jy=joyY*39;
   }
   if(a.control==Slide)q.dial=sat((x-a.rect.x)/a.rect.w);
   return;
  }
  switch(a.control){
  case Button:if(phase==2&&a.press&&a.rect.has(x,y)){audio("ui");a.press();}break;
  case Stick:joystick=false;joyX=joyY=0;break;
  case Gas:boost=false;break;
  case Brake:brake=false;break;
  case LeftWing:low=false;break;
  case RightWing:high=false;break;
  default:break;
  }
 }
 void clearInput(){held.clear();stop();joystick=false;}
 void btt(Rect a,string s,Fn fn,int tone=0){
  int col=tone==1?gold:tone==2?0x304551:tone==3?0x723b32:0x233640;
  panel(a.x,a.y,a.w,a.h,col,tone==1?1:.94f,9);
  text(s,a.x+a.w*.5f,a.y+a.h*.5f,14.4f,tone==1?deep:pale,1,.5f,a.w-18);hit(a,fn);
 }
 void tag(string s,float x,float y,float maxw=480,int col=gold){text(s,x,y,10.5f,col,1,0,maxw,1.52f);}
 void close(float x,float y,Fn f){
  disc(x,y,18,0x243945,.94);line(x-5,y-5,x+5,y+5,1.7,pale);line(x+5,y-5,x-5,y+5,1.7,pale);
  hit({x-24,y-24,48,48},f);
 }
 void mark(float x,float y,float r,int c){
  for(int j:{1,-1})for(int i:{1,-1})line(x+r*j,y,x,y+r*i,1.8f,c);
  disc(x,y,2.4,c);
 }
 void topButtons(bool diary=true){
  float x=R-20,y=34;
  disc(x,y,19,ink,.8);for(int i:{-1,1})rect(x+i*3-1.6f,y-7,3.2f,14,pale);
  hit({x-22,y-22,44,44},[this]{pause();});
  if(!diary)return;
  x-=50;disc(x,y,19,ink,.84);
  for(int j=0;j<3;j++)line(x-6,y-5+j*5,x+6,y-5+j*5,1.65,pale);
  rect(x-9,y-7,1.5,14,gold);hit({x-23,y-22,46,44},[this]{book();});
 }
 void title(){
  quad(0,0,W*.78f,H,0x06121a,.92,0,0,0,1,1,0,1);
  quad(0,H-92,W,92,deep,0,0,0,1,1,.54);
  float x=L+21;
  mark(x+9,53,8,gold);tag("СЕКТОР   /   17",x+30,53);
  text("КРОМКА",x-3,125,78,pale,2,0,W*.46f,3.1);
  text("Что ты помнишь о первом дне?",x,189,15,0xdbe4df);
  btt({x,237,204,47},started?"Продолжить":"Начать жизнь",[this]{if(started)resume();else go(Country);},1);
  if(started)btt({x,295,204,41},"Новая жизнь",[this]{go(Confirm);});
  if(started)text(string(chapter().title)+"  /  "+string(chapter().age),x+218,260,12.5f,pale,1,0,W*.29f);
  else btt({x,295,204,41},"Как играть",[this]{back=Title;go(Help);});
  text("Интерактивная история   /   Научная фантастика",x,B-10,10.6f,mist,0,0,W*.58f,.26f);
  if(p.ends)text("Финалы   "+to_string(count(p.ends))+" / 3",R-8,B-10,12,gold,1,1);
 }
 void location(){
  quad(0,0,W,H,deep,.96f,0,0,0,1,1,.4,1);
  float x=L+24,w=min(432.f,W*.58f);
  tag("ПРОЛОГ   /   МЕСТО РОЖДЕНИЯ",x,52);
  text("Где начнётся ваша жизнь?",x,96,32,pale,2,0,w);
  paragraph("В обоих городах есть порт и полярная станция. Место рождения меняет облик города, валюту и маршрут к стене.",x,142,w,14,mist);
  btt({x,219,w,47},"Россия  ·  Белая Гавань",[this]{selectCountry(0);},1);
  btt({x,278,w,47},"США  ·  Норт-Бей",[this]{selectCountry(1);});
  text("Все события, препараты и устройство мира вымышлены.",x,B-16,11.3,mist,0,0,R-x);
  close(R-14,32,[this]{go(Title);});
 }
 void nursery(){
  quad(0,H-142,W,142,deep,.0f,0,0,0,1,1,.93f);
  const char* lines[]={"Проведите пальцем, чтобы оглядеться","Мама   •   «Привет, моё солнышко»","Папа   •   «Смотри, кого я принёс»","«Маленький журавлик. Запомни его, ладно?»","«Сейчас будет укол. Мама держит тебя за руку».","Мамин голос постепенно становится ближе."};
  const char* actions[]={"Посмотреть на маму","Посмотреть на папу","Запомнить журавлика","Открыть глаза","Сжать мамин палец","Удерживать, чтобы успокоиться"};
  int s=clamp(p.step,0,5);float x=W*.5f;
  bool seen=true;
  if(s<3){
   V f=cam.project(focus(),W,H);
   float tx=clamp(f.x,L+18,R-18),ty=clamp(f.y,78.f,B-122);
   seen=f.z>.05f&&f.x>L&&f.x<R&&f.y>47&&f.y<B-90;
   if(seen){
    float r=s==2?22.f:52.f;
    ring(tx,ty,r+2*sinf(now*3),pale,.72,1.1,.24,now*.5f);ring(tx,ty,r+2*sinf(now*3),pale,.72,1.1,.24,now*.5f+pi);
    if(timer>.5f)hit({tx-r,ty-r,r*2,r*2},[this]{nurse();});
   }
  }
  panel(L,16,197,35,deep,.68);tag("РОДДОМ   /   ПЕРВЫЙ ДЕНЬ",L+11,33,174);topButtons(false);
  text(lines[s],x,B-78,15.2,pale,1,.5,R-L-12);
  if(s==5&&breath<1){
   Rect a{x-152,B-55,304,46};panel(a.x,a.y,a.w,a.h,0x28414c,.94);
   if(breath>0)panel(a.x,a.y,a.w*breath,a.h,0x408576,.9);
   text(actions[s],x,B-32,14,pale,1,.5);hit(a,{},Gas);
  }else if(timer>(s==4?1.5f:.5f)){
   btt({x-121,B-55,242,46},s==5?"Домой":seen?actions[s]:"Вернуть взгляд",[this,seen]{
    if(!seen){p.yaw=0;p.pitch=.865f;return;}
    if(p.step<5||breath>=1)nurse();
   },1);
  }
  float closeAmt=max(blink,s==5&&breath<1?.1f+.07f*sinf(now*8):0.f);
  if(closeAmt>0){float y=H*.5f*closeAmt;rect(0,0,W,y,deep);rect(0,H-y,W,y,deep);}
 }
 void storyPanel(){
  bool intro=screen==Intro,deb=screen==Debrief,final=screen==Ending;
  float x=L+18,w=min(425.f,W*.575f);
  quad(0,0,W*.93f,H,deep,.99,0,0,0,1,1,.06,1);
  panel(x-16,37,w+33,333,deep,.74f,14);
  string a,t,s,b;
  if(intro){
   a="ГЛАВА  "+two(p.age)+"    /    "+chapter().age;
   t=chapter().title;s=chapter().intro;b="Войти в главу";
   if(p.age==Voyage)s=p.v==2?"Газ справа. Ручка слева меняет курс и высоту. Держите створ по центру. Взлёт с поддержкой автопилота.":"Удерживайте газ справа. Слева плавно поворачивайте. Пройдите 12 створов между красными вехами. Отпустите руль, чтобы выровнять курс.";
  }else if(deb){
   a=string("ГЛАВА  ")+two(p.age)+"    /    ПРОЙДЕНА";
   t=chapter().title;s="Прожито дней: "+to_string(p.day)+". Следующая глава — «"+chapters.at(p.age+1).title+"». Пока можно ещё погулять"+(unclaimed()?" и поискать спрятанного журавлика.":". Все тайники этой главы найдены.");b="Дальше";
  }else if(final){
   a="ФИНАЛ  "+two(p.ending+1)+"    /    ИЗ ТРЁХ";t=endings[p.ending];s=finalText[p.ending];b="В главное меню";
  }else{a=string(chapter().age)+"   /   "+p.time();t=caption;s=body;b="Продолжить";}
  tag(a,x,67,w);text(t,x,111,33,pale,2,0,w);paragraph(s,x,157,w,15.1f,0xe5eae6,1.41f);
  btt({x,301,w*(deb||final?.52f:.61f),47},b,[this,intro,deb,final]{
   host.say("",0);
   if(intro){go(Roam);fade=.52f;if(p.age==Crawl)notify("Тяните слева, чтобы ползти. Справа — осмотр.",5);}
   else if(deb)enter(p.age+1);else if(final)go(Title);else go(after);
  },1);
  if(deb||final)btt({x+w*.55f,301,w*.45f,47},deb?"Остаться":"Другой финал",[this,deb]{
   if(deb){go(Roam);return;}p.ending=-1;p.step=(int)chapter().scenes.size()-1;scene();go(Roam);save();
  });
 }
 void hud(){
  float x=W*.5f,y=H*.5f;bool trip=p.age==Voyage;
  quad(0,0,W,97,deep,.36f,0,0,0,1,1,0);
  topButtons(!trip);Target t=target();float distance=dist(),w=min(302.f,W*.389f);
  panel(L,13,w,62,deep,.79f,10);
  if(trip)tag(string(vehicle[p.v])+"   /   "+to_string(int(propel*3.6f))+" КМ/Ч",L+12,30,w-25);
  else tag(string(chapter().age)+"   /   ДЕНЬ "+to_string(p.day)+"   /   "+p.time(),L+12,30,w-25);
  text(done()?"Глава пройдена":t.what,L+12,55,16.3f,pale,1,0,w-22);
  if(!trip)hit({L,13,w,62},[this]{book(0);});
  if(!trip&&p.age>=Garden){
   float rx=R-103;string cash=p.age>=College?p.money(p.cash):"";
   panel(rx-148,16,148,34,deep,.75);text(cash,rx-11,33,13,pale,1,1,86);
   disc(rx-131,33,4,p.energy<16?orange:mint);text(to_string(p.energy),rx-121,33,12.6f,pale,1);
  }
  if(trip){
   panel(R-256,16,205,36,deep,.77);text("Топливо",R-246,34,11.8,mist,1);
   rect(R-182,31,116,6,0x48585c);rect(R-182,31,116*reserve,6,reserve>.28f?mint:orange);
   if(p.v==2){panel(R-199,58,150,32,deep,.73);text("Высота   "+to_string(int(altitude))+" м",R-124,74,13.4,pale,1,.5);}
   distance=max(0.f,finish(p.v)*(p.gate+1)/12-progress);
  }
  if(!done()){
   V target=t.pos+up*(trip?0:p.age<=Steps?.346f:1.04f);
   float angle=wrap(atan2f(target.x-cam.eye.x,-target.z+cam.eye.z)-cam.yaw);
   V s=cam.project(target,W,H);
   float tx=s.z<.08f?(angle<0?L+24:R-24):clamp(s.x,L+24,R-24);
   float ty=s.z<.08f?H*.488f:clamp(s.y,106.f,B-137);
   if(trip||distance>range()){
    glow(tx,ty,30,deep,.71);
    if(tx<=L+25||tx>=R-25){float sign=tx<x?-1:1;tri(tx+sign*10,ty,tx-sign*6,ty-9,tx-sign*6,ty+9,gold);}
    else mark(tx,ty,10+1.4f*sinf(now*3),gold);
    panel(tx-24,ty+15,48,21,deep,.81,6);text(to_string(int(ceilf(distance)))+" м",tx,ty+25,11.2f,pale,1,.5f,43);
   }
  }
  if(!trip){disc(x,y,2.55f,deep,.46f);disc(x,y,1.64f,pale,.83f);}
  if(motoring){
   btt({x-83,B-98,166,43},"Выйти   /   "+to_string(int(abs(propel)*3.6f))+" км/ч",[this]{park();},1);
  }else if(nearCar()){
   btt({x-81,B-(nearBird()?143:93),162,43},"Сесть за руль",[this]{board();},1);
  }
  if(nearbyFriend()){
   float sy=B-(nearCar()||nearBird()||(toys()&&(toy-pos()).xz()<2.f)?146:93);
   btt({x-94,sy,188,42},p.age==School?"Спросить учителя":"Поговорить с Никой",[this]{chat();});
  }
  int clue=nearbyLead();
  if(clue>=0)btt({x-124,B-93,248,43},string(leads[clue].name)+"  /  "+p.money(cost(clue)),[this,clue]{assign(clue);},1);
  if(unclaimed()&&!trip){
   V s=cam.project(keepsake()+up*.22f,W,H);
   if(s.z>.08f&&s.z<6&&s.x>L&&s.x<R&&s.y>80&&s.y<B-72){glow(s.x,s.y,15,orange,.54);mark(s.x,s.y,6,pale);}
  }
  if(!joystick||held.empty()){ox=L+69;oy=B-71;jx=jy=0;}
  disc(ox,oy,54,deep,.35);ring(ox,oy,53,pale,.54,1.26);ring(ox,oy,35,pale,.18,1);
  disc(ox+jx,oy+jy,21,pale,.74);disc(ox+jx,oy+jy,18,ink,.24);
  if(trip||motoring){
   Rect a{R-80,B-111,80,106},b{R-159,B-85,69,80};
   panel(a.x,a.y,a.w,a.h,boost?gold:ink,boost?.92:.72);panel(b.x,b.y,b.w,b.h,brake?orange:ink,.79);
   text("ГАЗ",R-40,B-59,17,boost?deep:pale,1,.5);text("ТОРМОЗ",R-125,B-44,11.6,pale,1,.5);
   hit(a,{},Gas);hit(b,{},Brake);text(!motoring&&p.v==2?"Курс и высота":"Руль",L+69,B-6,11.5f,pale,1,.5f);
  }else{
   bool can=distance<=range()||done();float a=R-48,b=B-61;
   if(can){glow(a,b,78,gold,.3);disc(a,b,39,gold);ring(a,b,43,pale,.74,1.3);mark(a,b,11,ink);}
   else{disc(a,b,37,ink,.56);ring(a,b,38,pale,.59,1.1);mark(a,b,10,pale);}
   hit({a-46,b-45,92,94},[this]{action();});
   panel(a-48,b+45,96,21,deep,.63,7);text(done()?"Дальше":can?"Действие":"Цель",a,b+55,11.8,pale,1,.5);
   if(p.age>=Garden){
    disc(a-84,b+13,24,deep,.61f);line(a-84,b+21,a-84,b+5,1.9,pale);line(a-91,b+12,a-84,b+5,1.9,pale);line(a-77,b+12,a-84,b+5,1.9,pale);
    hit({a-112,b-16,56,57},[this]{leap();});
   }
   if(toys()&&(toy-pos()).xz()<(p.age<=Steps?1.26f:2.f)){
    float sy=nearBird()?B-139:B-90;
    btt({x-76,sy,152,42},"Толкнуть мяч",[this]{kick();});
   }
   if(nearBird())btt({x-112,B-90,224,40},"Подобрать журавлика",[this]{takeBird();},1);
  }
  string h=trip?(p.v==2?"Следуйте за створом   •   Ручка вверх для набора высоты":"Пройдите между красными вехами"):done()?"Нажмите «Дальше», когда будете готовы":t.how;
  float bw=min(W*.47f,measure(h,13,1)+30);
  panel(x-bw/2,B-41,bw,35,deep,.72,8);text(h,x,B-24,13,pale,1,.5,bw-18);
 }
 void paper(){
  wash(deep,.9);float x=L+6,r=R-6,w=r-x;
  string names[]={"Маршрут","Улики","Жизнь","Память"};
  for(int i=0;i<4;i++){
   float dx=min(123.f,(w-54)/4),u=x+i*dx;
   text(names[i],u,37,15.2f,tab==i?gold:mist,1);hit({u,10,dx,53},[this,i]{tab=i;});
   if(tab==i)rect(u,59,measure(names[i],15.2f,1),2,gold);
  }
  close(r-10,35,[this]{go(back);});rect(x,61,w,1,mist,.25);
  if(tab==0&&!open()){
   tag(string("ГЛАВА   ")+two(p.age)+"    /    "+chapter().age,x,88);
   text(chapter().title,x,129,32,pale,2,0,w*.5f);auto t=target();
   paragraph(done()?"Глава пройдена. Осмотритесь перед тем, как двигаться дальше.":t.how,x,174,w*.45f,16);
   text("События    "+to_string(p.step)+" / "+to_string(chapter().scenes.size()),x,243,13,mist,1);
   float n=float(chapter().scenes.size());float dx=w*.43f/max(1.f,n);
   for(int i=0;i<n;i++)rect(x+dx*i,263,dx-3,4,i<p.step?gold:0x324855);
   btt({x,311,w*.43f,47},done()?"Следующая глава":"Вернуться",[this]{go(done()?Debrief:Roam);},1);
   float left=x+w*.515f,dw=w*.48f;dx=min(dw,246.f);
   panel(left,87,dw,270,0x243b44,.85);
   float cx=left+dw/2,cy=216;
   for(int j=-4;j<=4;j++){rect(left+4,cy+j*26,dw-8,.66,mist,.18);rect(cx+j*dx*.1f,96,.66,241,mist,.18);}
   float factor=dx*.425f/max(ground.xmax,ground.zmax);
   for(auto b:ground.blocks){
    float x0=clamp(cx+factor*(b.x-b.w),left,left+dw),x1=clamp(cx+factor*(b.x+b.w),left,left+dw);
    float y0=clamp(cy+factor*(b.z-b.h),92.f,326.f),y1=clamp(cy+factor*(b.z+b.h),92.f,326.f);
    rect(x0,y0,x1-x0,y1-y0,0x576a70);
   }
   if(!done())mark(cx+t.pos.x*factor,cy+t.pos.z*factor,9,gold);
   if(unclaimed())mark(cx+keepsake().x*factor,cy+keepsake().z*factor,6,orange);
   float px=cx+p.x*factor,py=cy+p.z*factor;disc(px,py,4,mint);line(px,py,px+10*sinf(p.yaw),py-10*cosf(p.yaw),2,mint);
   text("Вы",left+12,341,11,mint,1);text("Цель",left+55,341,11,gold,1);text("Журавлик",left+109,341,11,orange,1);
  }else if(tab==0||tab==1){
   bool research=tab==1;
   tag(research?"ДОСЬЕ   /   "+to_string(p.papers())+" ИЗ 8":"ЗАНЯТИЯ   /   "+p.money(p.cash),x,85,w*.55f);
   text(research?(open()?"Для маршрута нужны любые 4 улики":"Доступно после ночной смены"):"Коснитесь строки, чтобы выбрать цель",r,85,11.8,mist,0,1,w*.52f);
   float dx=(w-14)*.5f;
   for(int i=0;i<8;i++){
    int id=research?i:i+8;
    bool got=research&&(p.clues&(1<<i)),sel=open()&&p.job==id;
    float xx=x+(i%2)*(dx+14),yy=105+(i/2)*68;
    panel(xx,yy,dx,60,sel?0x39515c:0x1d343f,.97);mark(xx+20,yy+29,6,got?mint:sel?gold:mist);
    string title=research?leads[i].name:work[i];
    text(title,xx+38,yy+18,14.2,got?mint:pale,1,0,dx-50);
    string line1;
    if(research)line1=got?"Открыть запись":!open()?"Закрыто":p.money(cost(i))+"  /  "+leads[i].hint;
    else if(i<3||i==7)line1=i==7&&!(p.cars&1)?"Нужен пикап":string(i==0?"Три точки":i==1?"Детали":i==2?"Топливо":"Доставка")+"   /   от "+p.money(i==0?360:i==1?240:i==2?185:520);
    else line1=jobInfo[i];
    text(line1,xx+38,yy+41,11.5f,sel?gold:mist,0,0,dx-50);
    hit({xx,yy,dx,60},[this,id,got]{
     if(got){note(leads[id].name,leads[id].record,Book);return;}
     if(open())assign(id);else notify("Требуется доступ к складу.");
    });
   }
  }else if(tab==2){
   float dx=w*.48f;
   tag(p.us?"США   /   НОРТ-БЕЙ":"РОССИЯ   /   БЕЛАЯ ГАВАНЬ",x,90);
   text(string(chapter().age)+"   /   День "+to_string(p.day),x,127,23.5,pale,2);
   text("Время   "+p.time()+"     Силы   "+to_string(p.energy)+" / 100",x,171,14,pale,1);
   rect(x,189,dx-25,5,0x354956);rect(x,189,(dx-25)*p.energy/100.f,5,mint);
   text("Навык  "+to_string(p.skill)+"      Доверие  "+to_string(p.bond),x,219,13.3,mist);
   if(p.age>=College){
    text("Баланс   "+p.money(p.cash),x,247,15,gold,1);
    text("Кафедра   /   "+string(specialties[p.major]),x,276,12.7,mist);
    text("Еда  "+to_string(p.food)+"     Топливо  "+to_string(p.fuel)+"     Детали  "+to_string(p.parts),x,309,12.7,pale,1,0,dx-8);
   }
   float rx=r-dx;
   if(open()&&(p.cars&1))btt({x,330,dx-16,43},motoring?"Выйти из пикапа":"К своему пикапу",[this]{if(motoring)park();else board();},1);
   if(p.age<=City){
    btt({rx,93,dx,48},"Спать до утра",[this]{rest();},1);
    btt({rx,150,dx,48},p.age>=College?"Практика   +"+p.money(50):"Потренироваться",[this]{practice();});
    btt({rx,207,dx,48},open()?"Поесть из рюкзака":"Перекусить",[this]{
     if(open()&&p.food==0){notify("Запасы закончились");return;}
     if(open())p.food--;spend(1,0);p.energy=min(100,p.energy+38);audio("ok");save();notify("Силы восстановлены");
    });
    paragraph(p.age>=College?"Отдых доступен здесь. Ищите Нику на аллее у дома. После трёх встреч опыты дешевеют.":"Время идёт, когда вы занимаетесь делами. После 21 часа можно осмотреться и лечь спать.",rx,287,dx,13.4,mist);
   }else paragraph("Экспедиция идёт. Координаты уже у вас. Дойдите до двери во льду.",rx,129,dx);
  }else{
   tag("НАЙДЕНО   /   "+to_string(count(p.birds))+" ИЗ 9",x,90);
   text("Три птицы откроют ещё один финал",r,90,12,mist,0,1,w*.6f);
   float dx=(w-20)/3;
   for(int i=0;i<9;i++){
    float xx=x+(i%3)*(dx+10),yy=113+(i/3)*85;
    bool got=p.birds&(1<<i);
    panel(xx,yy,dx,75,0x233d47);tag("0"+to_string(i+1),xx+14,yy+19,40,got?gold:mist);
    text(got?keepsakes[i]:chapters[i<7?i+1:i+2].title,xx+14,yy+48,13.5,got?pale:mist,1,0,dx-23);
    hit({xx,yy,dx,75},[this,i,got]{
     if(got)note(keepsakes[i],foundText[i],Book);
     else if(i==birdIndex())notify("Ищите красную птицу. В городе она за гаражом.");
     else notify("В этой главе вы ещё не нашли птицу.");
    });
   }
  }
 }
 void storeUI(){
  wash(deep,.92f);float x=L+7,w=R-L-14;
  bool car=screen==Trade;
  tag(car?"ПОЛЯРНЫЙ МАРШРУТ":"СНАБЖЕНИЕ",x,33);text(p.money(p.cash),R-57,34,16,pale,1,1);
  close(R-14,32,[this]{go(Roam);});text(car?"Способ добраться до стены":"Соберите рюкзак",x,81,27,pale,2);
  float dx=(w-22)/3;
  for(int i=0;i<3;i++){
   float left=x+i*(dx+11);bool owned=p.cars&(1<<i);
   const char* stock[]={"Провизия","Топливо","Детали"};
   string labels[]={"По зимнику","Через пролив","Над хребтом"};
   int amount[]={p.food,p.fuel,p.parts},prices[]={58,74,112};
   panel(left,116,dx,151,car&&picked==i?0x3c545c:0x243842);
   if(car)hit({left,116,dx,151},[this,i]{picked=i;});
   text(car?vehicle[i]:stock[i],left+13,142,18,car&&picked==i?gold:pale,1,0,dx-26);
   text(car?labels[i]:"В наличии   "+to_string(amount[i]),left+13,171,12.6,mist,0,0,dx-18);
   string cap=car?(owned?(picked==i?"Выбрано":"Выбрать"):p.money(price[i])):"+1   /   "+p.money(prices[i]);
   btt({left+12,205,dx-24,46},cap,[this,i,car,owned]{if(car){picked=i;if(!owned)purchase();}else buy(i);},car&&picked==i?1:0);
  }
  if(car){
   string loaded="Еда   "+to_string(p.food)+"/3        Топливо   "+to_string(p.fuel)+"/"+to_string(needFuel(picked))+"        Детали   "+to_string(p.parts)+"/"+to_string(needParts());
   text(loaded,x,300,14.4,pale,1,0,w*.68f);
   string m=missing(picked);text(m.empty()?"Готово к выходу":m,x,342,13.2,m.empty()?mint:gold,1,0,w*.58f);
   btt({x+w*.64f,320,w*.36f,48},"Отправиться",[this]{depart();},1);
  }else{
   paragraph("На любой маршрут возьмите три порции еды. Расход топлива зависит от транспорта и специальности. Лишнюю еду можно съесть в дневнике.",x,302,w*.6f,13.5,mist);
   btt({x+w*.66f,315,w*.34f,46},"К транспорту",[this]{assign(Dealer);},1);
  }
 }
 void pauseUI(){
  wash(deep,.91);float x=L+17,w=R-L-34,d=w*.48f;
  tag("КРОМКА    /    ПАУЗА",x,43);text(chapter().title,x,90,28,pale,2,0,d);
  btt({x,132,d,48},"Продолжить",[this]{go(p.age==Born?Nursery:Roam);},1);
  btt({x,191,d,48},"Управление",[this]{back=Pause;go(Help);});
  btt({x,250,d,48},"Сохранить и выйти",[this]{save();go(Title);});
  if(p.age==Voyage)btt({x,309,d,48},"Вернуться в порт",[this]{returnToPort();},3);
  else if(p.age!=Born)btt({x,309,d,48},"Вернуться к началу локации",[this]{
   motoring=false;p.x=0;p.z=inside()?1.57f:p.age==Garden?4:p.age>=Wall?5:10;p.yaw=0;p.pitch=-.1f;go(Roam);save();
  });
  const char* levels[]={"медленно","обычно","быстро"};string opts[]={"Звуки","Речь","Вибрация","Спокойная камера","Обзор"};
  for(int i=0;i<5;i++){
   int v[]={p.sounds,p.voices,p.vibration,p.comfort,p.sensitivity};
   btt({x+w-d,60+i*59.f,d,48},opts[i]+"    /    "+(i==4?levels[v[i]]:v[i]?"вкл":"выкл"),[this,i]{
    int* var[]={&p.sounds,&p.voices,&p.vibration,&p.comfort,&p.sensitivity};
    *var[i]=(*var[i]+1)%(i==4?3:2);if(!p.voices)host.say("",0);save();
   });
  }
 }
 void help(){
  wash(deep,.88f);float x=L+17,w=R-L-34;
  tag("ПАМЯТКА",x,36);text("Как играть",x,81,32,pale,2);
  float y=129;
  for(string s:{"Ведите пальцем слева, чтобы идти. Чем дальше тянете, тем быстрее бежите. Проведите справа, чтобы оглядеться.",
   "Идите к ромбу. Рядом с целью нажмите золотой круг. Стрелка вверх отвечает за прыжок. Красные журавлики хранят семейные воспоминания.",
   "Три линии открывают дневник. В нём есть карта, задания, время и отдых. Действия сохраняются автоматически.",
   "На транспорте зажмите газ справа. Слева меняйте направление. В самолёте ведите ручку вверх для набора высоты."}){
   y=paragraph(s,x,y,w,14,pale,1.35)+10;
  }
  btt({x,332,184,45},"Назад",[this]{go(back);},1);
 }
 void challenge(){
  float x=L+21,w=R-L-42,c=W*.5f;
  bool balloon=q.kind==Balloon;
  if(balloon){
   quad(0,0,W,147,deep,.8f,0,0,0,1,1,0);
   for(float j:{-.44f,.44f})line(c+j*w*.42f,107,c+j*w*.42f,307,1,mint,.8f);
   if(q.win)text("КОНТАКТ С БАРЬЕРОМ",c,257,23,pale,2,.5);
   panel(x-9,127,162,130,deep,.66f);
   text(to_string(int(q.height))+" м",x,165,31,pale,2);
   text("Ветер   "+to_string(int(q.wind()*100)),x,204,13,mist,1);
   text("КАМЕРА   /   "+string(q.win?"НЕТ СВЯЗИ":"В ЭФИРЕ"),x,235,11,q.win?orange:mint,1);
   for(int j:{-1,1}){
    float px=j<0?x:x+w-135;
    panel(px,315,135,60,ink,.86);text(j<0?"Влево":"Вправо",px+67,345,16,pale,1,.5);
    hit({px,312,135,66},{},j<0?LeftWing:RightWing);
   }
  }else if(q.kind==Ball&&toys()){
   quad(0,0,W,136,deep,.9,0,0,0,1,1,0);quad(0,H-148,W,148,deep,0,0,0,1,1,.6);
  }else wash(deep,.9f);
  string title=from==1?"Свободная практика":target().what;
  tag(title,x,37,w*.7f);close(R-13,35,[this]{go(Roam);});
  if(q.kind!=Choice&&q.kind!=Balloon)text(to_string(min(q.round,q.goal))+" / "+to_string(q.goal),R-57,37,14,pale,1,1);
  string how;
  switch(q.kind){
  case Rhythm:how=p.age==Steps?"Поймайте равновесие в светлой зоне":"Нажимайте, когда метка в светлой зоне";break;
  case Ball:how="Поймайте точный момент для броска";break;
  case Repeat:how=q.preview>0?"Запомните последовательность":"Повторите в том же порядке";break;
  case Study:how="Укажите верный ответ";break;
  case Decode:how="Нажимайте числа по возрастанию";break;
  case Tune:how="Двигайте ползунок до совпадения волн";break;
  case Balloon:how="Удерживайте зонд между линиями";break;
  case Choice:how=p.age==Garden?"Что ответить Нике?":p.age==College?"Выберите специальность":"Кому достанется завтра?";break;
  default:break;
  }
  text(how,c,87,24.5,pale,2,.5,w);
  if(q.kind==Choice){
   const char* garden[]={"Поделиться любимыми кубиками","Предложить свой тайник"};
   const char* majors[]={"Механика   /   меньше деталей для поездки","Связь   /   опыты дешевле на 20%","Навигация   /   меньше расход топлива"};
   const char* choices[]={"Открыть общий эфир","Распахнуть все шлюзы","Вырастить сад между секторами"};
   float ww=min(460.f,w);
   for(int i=0;i<(p.age==Garden?2:3);i++){
    string label=p.age==Garden?garden[i]:p.age==College?majors[i]:choices[i];
    if(p.age==Beyond&&i==2&&count(p.birds)<3)label="Закрыто   /   найдите трёх журавликов";
    btt({c-ww/2,135+i*75.f,ww,58},label,[this,i]{choose(i);},i==0?1:0);
   }return;
  }
  if(q.kind==Study){
   text(to_string(q.a())+(q.round==1?"  ×  ":"  +  ")+to_string(q.b())+"  =  ?",c,185,51,pale,2,.5);
   float dx=min(w/3,136.f);
   for(int i=0;i<3;i++)btt({c+(i-1.5f)*dx+6,258,dx-12,65},to_string(q.answer()+(i-q.correct())*(q.round+1)),[this,i]{challengeAnswer(i);});
  }
  if(q.kind==Repeat||q.kind==Decode){
   bool mem=q.kind==Repeat;
   int n=mem?4:q.goal,colors[]={0xf5895b,0x86cce1,0x91ce91,0xf5c05c};
   float dx=min(w/n,119.f);
   for(int i=0;i<n;i++){
    int val=mem?i:(i*2+q.seed)%5;
    float xx=c+dx*(i-n*.5f);
    bool show=mem&&q.preview>0&&q.preview<=q.goal*.77f&&q.seq[min(q.goal-1,int((q.goal*.77f-q.preview)/.77f))]==i&&fmodf(q.goal*.77f-q.preview,.77f)<.55f;
    if(mem&&q.preview<=0&&q.flash>.03f&&q.score==1&&q.round)show=q.seq[q.round-1]==i;
    int col=mem?colors[i]:val<q.round?mint:mist;
    if(show)glow(xx+dx*.5f,205,85,col,.32);
    panel(xx+5,151,dx-10,108,col,show?.98f:mem?.23f:val<q.round?.11f:.26f,13);
    text(to_string(val+1),xx+dx*.5f,205,32,show?ink:col,2,.5);
    hit({xx+5,151,dx-10,108},[this,val]{challengeAnswer(val);});
   }
   if(mem) btt({c-90,304,180,44},"Показать ещё раз",[this]{if(!q.win){q.preview=q.goal*.77f+.5f;q.round=0;q.input=-1;}});
  }
  if(q.kind==Tune){
   float width=min(w*.79f,485.f),s=c-width/2;
   panel(s-15,129,width+30,106,0x132e37);
   auto sine=[&](float a,int col,float alpha){
    float last=182;
    for(int i=1;i<=180;i++){
     float t=i/180.f,y=182+31*sinf(t*tau*(2+a*6));
     line(s+width*(i-1)/180,last,s+width*t,y,2,col,alpha);last=y;
    }
   };
   sine(q.need(),mist,.78f);sine(q.dial,gold,.98f);
   rect(s,264,width,5,0x52636c);disc(s+q.dial*width,266,13,gold);hit({s,239,width,55},{},Slide);
   btt({c-98,306,196,50},"Зафиксировать",[this]{challengeAnswer(0);},1);
  }
  if(q.kind==Ball||q.kind==Rhythm){
   float ww=min(w*.85f,477.f),s=c-ww/2,y=(q.kind==Ball&&toys()?284:231);
   float t=.105f+min(.19f,q.fail*.027f);
   panel(s,y-10,ww,20,0x344953,1);
   panel(s+max(0.f,q.center()-t)*ww,y-10,(min(1.f,q.center()+t)-max(0.f,q.center()-t))*ww,20,mint,1);
   float px=s+q.cursor()*ww;panel(px-4,y-22,8,44,ivory,1,4);
   if(q.kind==Ball&&!toys()){
    float u=q.ballT>0?1-q.ballT/.79f:0;
    float bx=mix(s+12,s+ww-24,u),by=181-240*u*(1-u);
    disc(bx,by,13,orange);line(bx-12,by,bx+12,by,1.4,ink);line(bx,by-12,bx,by+12,1.4,ink);
    line(s+ww-45,185,s+ww,185,3,pale);line(s+ww,146,s+ww,185,3,pale);
   }else if(q.kind==Rhythm)for(int i=0;i<q.goal;i++)disc(c+(i-1)*36,166,7,i<q.round?mint:0x536871);
   btt({c-128,311,256,54},q.kind==Ball?"Бросить":p.age==Steps?"Шаг":"Сейчас",[this]{challengeAnswer(0);},1);
  }
  if(q.flash>0&&q.score<0)text("Ещё раз",c,382,14,orange,1,.5);
  if(q.win&&!balloon)text("Готово",c,383,13,mint,1,.5);
 }
 void drawWorld(){
  bool menu=screen==Title||screen==Confirm||screen==Country||(screen==Help&&back==Title);
  int stage=menu?-1:p.age;
  if(worldID!=stage){build(ground,stage,p.us,p.v);worldID=stage;}
  if(!ground.m.data.empty()){renderer.fixed.set(ground.m,false);ground.m.data.clear();}
  Camera view=cam;actors.reset();
  bool launching=screen==Mini&&q.kind==Balloon;
  if(menu){
   view={};view.eye={-.44f+.57f*sinf(now*.12f),1.51f,7.15f};view.pitch=.171f;
   probe(actors,{4.96f+.2f*sinf(now*.59f),6.2f+.18f*cosf(now*.86f),-3.68f},1.04f);
   human(actors,{1.27f,0,-1.47f},pi,1.76,0,0xe47237,true,1);
  }else if(p.age==Born){
   view={};view.eye=wardEye();view.yaw=p.yaw;view.pitch=p.pitch;
   if(!p.comfort){view.eye.y+=sinf(now*2)*.006f;view.roll=.011f*sinf(now*1.72f);}
   cam=view;family(actors,now,p.step,timer,breath);
  }else if(launching){
   view={};view.eye={1,6+q.height*.19f,-7};view.pitch=.64f;
   V pt=view.eye+view.forward()*7.8f+V{q.drift*6.7f,.28f,0};
   if(!q.win)probe(actors,pt,.88f);
   else for(int i=0;i<28;i++){
    float s=2-q.delay;
    actors.oval(pt+front(tau*i/28,rnd(i)-.5f)*s*2+up*(s*.8f-1.4f*s*s),{.07,.041,.09},red,Paint,6,3);
   }
  }else{
   if(screen!=Roam){
    if(p.age==Voyage&&screen==Intro)drive(0);
    if(p.age==Voyage)view=cam;else{view.eye=pos()+up*(hgt+jump);view.pitch=p.pitch;view.yaw=p.yaw;}
   }
   if(toys()){
    if(screen==Mini&&q.kind==Ball){
     // Take the throw from a fixed first-person stance with a ballistic arc.
     V dst=p.age==School?V{3.4f,1.93f,-4.37f}:p.age==Garden?V{4.6f,.4f,6.42f}:V{-3.03f,.42f,-1.25f};
     view={};view.eye=p.age==School?V{3.4f,1.38f,-1.1f}:p.age==Garden?V{4.6f,1.03f,2.4f}:V{0,.58f,1.13f};
     view.lookAt(dst+up*.16f);
     V start=view.eye+view.forward()*.95f+view.right()*.32f-up*.13f;
     float u=q.ballT>0?sat(1-q.ballT/.79f):0;
     V posBall=start*(1-u)+dst*u+up*(.5f*9.81f*.79f*.79f*u*(1-u));
     ball(actors,posBall,.143f);
    }else{
     actors.place(toy,spin);ball(actors,{},toyRadius);actors.place();
     if((p.age==Crawl||(p.age==Steps&&p.step==0))&&screen==Roam){
      for(int j:{-1,1}){
       float shift=sinf(walk*.59f)*j*sat(speed);
       V palm=pos()+front(p.yaw)*(.29f+shift*.1f)+view.right()*(j*.132f)+up*(.051f+max(.0f,shift)*.09f);
       actors.rod(palm,pos()+view.right()*(j*.18f)+up*.151f,.031,.048,0xe9aa5d,Cloth);
       actors.oval(palm,{.04,.032,.05},0xffbc8e,Skin);
       for(int n=-2;n<=2;n++){
        V finger=palm+view.right()*(.014f*n);
        actors.rod(finger,finger+front(p.yaw)*(.079f-.009f*abs(n)),.011,.008,0xffbc8e,Skin,6);
       }
      }
     }
    }
   }
   if(unclaimed())bird(actors,keepsake()+up*(.018f*sinf(now*2)),.32f);
   if(p.age==Voyage)cockpit(actors,view.eye,course*.56f,p.v,wheel*1.35f);
   if(p.age==Garden){
    human(actors,{-5.88,0,1.9},.36f,1.13,now,0xe29d3e,false);
    human(actors,{1.9,0,-5.75},.3,1.68f,now,0x456759,false);
   }
   if(p.age==School)human(actors,{-1.78,0,-3.69},-.28f,1.75,now,0x56493a,false,1);
   if(p.age>=College&&p.age<=City){
    for(int i=0;i<7;i++){
     float d=fmodf(now*.94f+8*i,52),z=abs(d-26)-13;
     human(actors,{i%2?9.94f:-9.91f,0,z},d<26?pi:0,1.56f+.28f*rnd(i),now*6+i,i%3?navy:0xc8813e,true);
    }
    human(actors,meetPoint(),-.21f,1.65f,now,0xb85c40,false);
    human(actors,{-15.94f,0,-4.42f},-.32f,1.78,now,0xe37b37,false,1);
    if(motoring)cockpit(actors,view.eye,p.carYaw,0,wheel*1.35f);
    else if(p.cars&1)truck(actors,parked(),p.carYaw,ivory);
    if(open()&&p.job==1&&!(p.clues&2)){probe(actors,{1,1.83,-7},.52f);actors.pole({1,0,-7},1.04,.012,ivory);}
   }
  }
  renderer.moving.set(actors,true);
  bool late=p.minutes>=1080;
  bool indoor=!menu&&inside();
  float night=menu?.34f:launching?sat(q.height/20000.f):p.age==Wall?.77f:late?.82f:p.minutes>=870?.33f:0;
  renderer.paint(view,widthPx,heightPx,now,night,indoor,!menu&&p.age==Voyage,stage==Born);
  if(menu||polar()){
   for(int i=0;i<98;i++){
    float x=fmodf(W*rnd(i)+now*(18+22*rnd(i+700)),W),y=fmodf(H*rnd(i+4)+now*(13+36*rnd(i+48)),H);
    disc(x,y,.4f+rnd(i*12)*1.22f,pale,.61f);
   }
  }
  if(indoor)for(int i=0;i<54;i++)glow(fmodf(W*rnd(i)+now*6,W),fmodf(H*rnd(i+687)+now*4,H),1.2f+rnd(i+4)*1.4f,cream,.46);
  quad(0,0,W,H,0x041320,.51,5);
 }
 void draw(){
  if(!ready||heightPx<1)return;
  hits.clear();glViewport(0,0,widthPx,heightPx);
  glClearColor(.03,.07,.085,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);drawWorld();
  switch(screen){
   case Title:title();break;
   case Confirm:
    wash(deep,.83);
    text("Начать жизнь заново?",W*.5,125,32,pale,2,.5);
    text("После выбора страны текущее прохождение будет заменено.",W*.5,181,14.2,mist,0,.5,R-L);
    btt({W*.5f-202,243,192,50},"Назад",[this]{go(Title);});btt({W*.5f+10,243,192,50},"Начать заново",[this]{go(Country);},1);break;
   case Country:location();break;
   case Nursery:nursery();break;
   case Roam:hud();break;
   case Intro:case Message:case Debrief:case Ending:storyPanel();break;
   case Mini:challenge();break;
   case Pause:pauseUI();break;
   case Book:paper();break;
   case Shop:case Trade:storeUI();break;
   case Help:help();break;
  }
  if(toastTime>0&&screen!=Title){
   float w=min(R-L-22,measure(toast,13,1)+35);float y=screen==Roam?94:51;
   panel((W-w)*.5f,y-18,w,35,deep,.96f);text(toast,W*.5,y,13,gold,1,.5,w-16);
  }
  if(flash>0)wash(cream,flash);if(fade>0)wash(deep,fade);
  flush();
 }
 void frame(float dt){
  int state=change;update(dt);
  if(state!=change||held.empty())joystick=false;
  bool veh=screen==Roam&&(p.age==Voyage||motoring);
  string bg=!p.sounds||screen==Pause?"":screen==Title||screen==Country||screen==Ending?"score":p.age==Born?"pulse":veh?"engine":(polar()||(screen==Mini&&q.kind==Balloon))?"wind":inside()?"home":"town";
  host.loop(bg,veh?sat(abs(propel)/(motoring?13:47)):.0f);
  draw();
 }
};
} // namespace kr
