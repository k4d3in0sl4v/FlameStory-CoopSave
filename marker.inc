struct Pin{unsigned handle;float x,y;};
static Pin readPin(){
 unsigned h=*(unsigned*)0xba6774;
 unsigned index=h&65535;
 if(!h||index>=175)return {};
 P trace=(P)(0xba86f0+index*40);
 if(!(trace[0x25]&2)||at<WORD>(trace,0x14)!=(h>>16))return {};
 Point p=at<Point>(trace,8);
 if(!(fabsf(p.x)<=3000&&fabsf(p.y)<=3000))return {};
 return {h,p.x,p.y};
}
struct MarkerState {
 Pin last{};bool armed=false,pending=false;
 int ownerRole=-1;unsigned epoch=0;
 void observe(bool enabled,int roleId,unsigned gen,Pin pin){
  bool can=enabled&&(roleId==0||roleId==1);
  if(!can||!armed||ownerRole!=roleId||gen!=epoch)pending=false;
  else if(!pin.handle)pending=false;
  else if(pin.handle!=last.handle||pin.x!=last.x||pin.y!=last.y)pending=true;
  armed=can;ownerRole=roleId;epoch=gen;last=pin;
 }
};
static MarkerState marker;
static bool mapOn;
static std::string mapNote;
static int mapControl(lua_State*l){
 bool enabled=lua_toboolean(l,1);
 if(enabled!=mapOn){mapOn=enabled;marker={};mapNote.clear();}
 lua_pushinteger(l,role());lua_pushstring(l,mapNote.c_str());lua_pushstring(l,status.c_str());
 return 3;
}
static void mapUpdate(int r){
 if(!mapOn||r==2){marker={};return;}
 marker.observe(true,r,generation,readPin());
 if(!marker.pending||*(BYTE*)0xba67a4)return;
 if(deadline||requested||spawned||arrival||waitingWorld||loadingWorld){mapNote="Очікуємо завершення завантаження";return;}
 if(r==1&&!available){mapNote="Канал 248 зайнятий";return;}
 P ped=currentPed();
 if(!ped||*(BYTE*)0xb5f851||fn<bool(*)()>(216800)()){
   mapNote="Очікуємо появи персонажа";return;
 }
 int h=fn<int(*)(P)>(1314160)(ped),veh=-1;
 if(h<0)return;
 bool seated=ped[0x46d]&1;
 P car=seated?at<P>(ped,0x58c):nullptr;
 if(!driverOf(ped,car)||ped[0x2f])car=nullptr;
 if(car){
   Command(0x03c0).i(h).out(veh).run();if(veh<0)return;
 }
 marker.pending=false;
 Point dest{marker.last.x,marker.last.y,0},from=location(ped);
 Command(0x04e4).f(dest.x).f(dest.y).run();
 Command(0x03cb).f(dest.x).f(dest.y).f(50.f).run();
 bool found=false;
 float z=((float(*)(float,float,float,bool*,P))0x5696c0)(dest.x,dest.y,1000.f,&found,nullptr);
 if(!found||!std::isfinite(z)||z<0||z>950){
   Command(0x03cb).f(from.x).f(from.y).f(from.z).run();
   mapNote="Не знайдено поверхню. Постав мітку на суші.";return;
 }
 dest.z=z+1.0f;
 if(car){
   Command(0x00ab).i(veh).f(dest.x).f(dest.y).f(z+1.f).run();
   at<Point>(car,0x44)={};at<Point>(car,0x50)={};
 }else{
   if(seated)Command(0x0362).i(h).f(dest.x).f(dest.y).f(dest.z).run();
   moveLocal<Command>(h,dest,0);
   fn<void(*)(int,const Point&)>(1321552)(0,dest);
 }
 mapNote="Перенесено до мітки";
 if(r==1)shareGroup(dest,0,true);
}
