struct Ack{char tag[4];DWORD event;};
static Message sent{};
static DWORD retryAt,checkAt,settleAt;
static int sends,attempts,confirmations;
static bool confirmed[256];
static Point location(P ped){
 P mat=at<P>(ped,20);return mat?at<Point>(mat,48):at<Point>(ped,4);
}
static bool arrived(Point actual,int area,const Message& m){
 const float dx=actual.x-m.pos.x,dy=actual.y-m.pos.y;
 return area==m.area&&dx*dx+dy*dy<=16.f&&fabsf(actual.z-m.pos.z)<3.f;
}
template<class T> static void broadcast(const T& data){
 BYTE pkt[1+sizeof(T)]={channel};memcpy(pkt+1,&data,sizeof data);
 fn<void(__thiscall*)(P,BYTE,const char*,unsigned)>(1284480)(session+0x128,0,(char*)pkt,sizeof pkt);
}
void receive(BYTE from,P reader){
 if(!attached||!available)return;
 auto begin=at<P>(reader,0),end=at<P>(reader,4);
 if(!begin||end<=begin)return;
 if(role()==1){
  if(size_t(end-begin)!=sizeof(Ack)||!sent.event||confirmed[from]||from==session[0x1a8])return;
  Ack ack;memcpy(&ack,begin,sizeof ack);
  if(memcmp(ack.tag,"CSA1",4)||ack.event!=sent.event)return;
  confirmed[from]=true;++confirmations;
  status="Прибуття підтвердили: "+std::to_string(confirmations);
  report(("Verified arrivals: "+std::to_string(confirmations)).c_str());return;
 }
 if(role()!=2||from!=session[0x1a9]||size_t(end-begin)!=sizeof(Message))return;
 Message m;memcpy(&m,begin,sizeof m);
 if(!valid(m)||(source==from&&lastEvent==m.event))return;
 if(arrival&&groupLoad(target)&&!groupLoad(m))return;
 waitingWorld=groupLoad(m);loadingWorld=false;passengerUntil=GetTickCount()+1800;
 target=m;source=from;lastEvent=m.event;arrival=GetTickCount()+120000;
 attempts=0;checkAt=0;
 status=isMap(m)?"Отримано мітку хоста":"Отримано місце сейву. Очікуємо готовності";
 report("Spawn received, waiting for player");
}
static void shareGroup(Point p,int area,bool waypoint,bool load=false){
 Message m={{'C','S','V','1'},GetTickCount()|1u,p,area};
 if(load)memcpy(m.tag,"LDS1",4);
 else if(waypoint)memcpy(m.tag,"MAP1",4);
 if(!valid(m)||!available||role()!=1){status="Некоректні координати сейву";report("Invalid spawn or channel");return;}
 sent=m;confirmations=0;memset(confirmed,0,sizeof confirmed);
 sends=load?45:12;retryAt=GetTickCount()+1000;
 broadcast(sent);
 status="Очікую підтвердження від напарників";report("Spawn sent, awaiting confirmation");
}
static void share(Point p,int area){shareGroup(p,area,false);}
static void resend(int r){
 if(r!=1){sent={};sends=0;return;}
 if(!available||!sends||alive(retryAt))return;
 broadcast(sent);--sends;retryAt=GetTickCount()+2000;
 if(!sends&&!confirmations){status="Поки немає підтверджень. Перевірте CoopSave у гостей";report("No arrival confirmed yet");}
}
