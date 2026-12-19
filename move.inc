template<class Cmd> static void moveLocal(int h,Point p,int area){
 Cmd(0x04bb).i(area).run();
 Cmd(0x0860).i(h).i(area).run();
 Cmd(0x03cb).f(p.x).f(p.y).f(p.z).run();
 Cmd(0x00a1).i(h).f(p.x).f(p.y).f(p.z-1.f).run();
}
static bool driverOf(P ped,P car){return car&&at<P>(car,0x460)==ped;}
static Point parkingSpot(Point p,int id,int attempt){
 float angle=(id+attempt)*2.399963f;
 p.x+=7.f*cosf(angle);p.y+=7.f*sinf(angle);return p;
}
template<class Cmd> static void parkCar(P car,int handle,Point p){
 Cmd(0x00ab).i(handle).f(p.x).f(p.y).f(p.z).run();
 at<Point>(car,0x44)={};at<Point>(car,0x50)={};
}
static void transfer(P ped){
 bool map=isMap(target);
 if(role()!=2||source!=session[0x1a9]||!arrival||alive(checkAt))return;
 bool seated=ped[0x46d]&1;
 P car=seated?at<P>(ped,0x58c):nullptr;
 Point here=location(car?car:ped);
 bool nearbyCar=map&&car&&!ped[0x2f]&&hypotf(here.x-target.pos.x,here.y-target.pos.y)<12&&fabsf(here.z-target.pos.z)<7;
 if(nearbyCar||(attempts&&!car&&arrived(here,ped[0x2f],target))){
  arrival=0;status=map?"Біля мітки хоста":"На місці збереження";report("Guest spawn verified");
  broadcast(Ack{{'C','S','A','1'},target.event});return;
 }
 if(attempts>=3){arrival=0;status="Перенесення не підтверджено";report("Guest position mismatch after 3 attempts");return;}
 
 if(fn<bool(*)()>(216800)()){
  status="Очікуємо завершення завантаження";return;
 }
 if(map&&seated&&!driverOf(ped,car)&&alive(passengerUntil)){status="Перенесення разом із водієм";return;}
 int h=fn<int(*)(P)>(1314160)(ped);
 if(h<0)return;
 Point p=target.pos,from=location(ped);
 if(seated&&(!map||!driverOf(ped,car)||ped[0x2f])){
  Command(0x0362).i(h).f(p.x).f(p.y).f(p.z).run();
  ++attempts;checkAt=GetTickCount()+300;return;
 }
 if(map&&car){
  int veh=-1;Command(0x03c0).i(h).out(veh).run();if(veh<0)return;
  for(int j=0;j<4;j++){
   Point spot=parkingSpot(p,session[0x1a8],j);
   Command(0x04e4).f(spot.x).f(spot.y).run();
   Command(0x03cb).f(spot.x).f(spot.y).f(p.z).run();
   bool found=false;
   float ground=((float(*)(float,float,float,bool*,P))0x5696c0)(spot.x,spot.y,p.z+5,&found,nullptr);
   if(!found||!(ground>=0&&fabsf(ground+1-p.z)<5))continue;
   spot.z=ground+1;
   parkCar<Command>(car,veh,spot);
   ++attempts;checkAt=GetTickCount()+600;status="Перевіряємо прибуття авто";return;
  }
  Command(0x03cb).f(from.x).f(from.y).f(from.z).run();
  ++attempts;checkAt=GetTickCount()+700;status="Немає поверхні для авто";return;
 }
 float angle=session[0x1a8]*2.399963f;
 if(!attempts){p.x+=cosf(angle)*1.05f;p.y+=sinf(angle)*1.05f;}
 moveLocal<Command>(h,p,target.area);
 fn<void(*)(int,const Point&)>(1321552)(target.area,p);
 if(target.area)fn<void(*)(int,const Point&,const Point&)>(128304)(target.area,p,from);
 ++attempts;checkAt=GetTickCount()+400;
 status="Перевіряємо місце появи";report("Guest local transfer issued");
}
