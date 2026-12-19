// Version-pinned SA:COOP 0.3.5 script adapter. Only fixed local commands, no remote opcodes.
struct Command {
 alignas(16) BYTE data[512]{};
 Command(unsigned short op){fn<void(__thiscall*)(P,unsigned short)>(1321824)(data,op);}
 Command& i(int v){fn<P(__thiscall*)(P,int)>(1321936)(data,v);return *this;}
 Command& text(const char* key){fn<P(__thiscall*)(P,const char*)>(1322128)(data,key);return *this;}
 Command& f(float v){fn<P(__thiscall*)(P,float)>(1322032)(data,v);return *this;}
 Command& out(int& v){fn<P(__thiscall*)(P,int*)>(1322448)(data,&v);return *this;}
 void run(){fn<bool(__thiscall*)(P)>(1323088)(data);}
};
static std::string places;
static unsigned generation;

static std::wstring userRoot(){
 wchar_t path[MAX_PATH]{};
 if(!MultiByteToWideChar(CP_ACP,0,(char*)0xc92368,-1,path,MAX_PATH)||!*path)return {};
 std::wstring s=path;if(s.back()!=92)s+=wchar_t(92);return s;
}
static std::wstring slotPath(int n){auto s=userRoot();return s.empty()?s:s+L"GTASAsf"+std::to_wstring(n)+L".b";}
static ULONGLONG stamp(const std::wstring& path){
 WIN32_FILE_ATTRIBUTE_DATA d{};
 if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&d))return 0;
 return (ULONGLONG(d.ftLastWriteTime.dwHighDateTime)<<32)|d.ftLastWriteTime.dwLowDateTime;
}
static bool checksum(const std::wstring& path){
 auto f=_wfopen(path.c_str(),L"rb");if(!f)return false;
 std::vector<BYTE> b(202753);auto n=fread(b.data(),1,b.size(),f);fclose(f);
 if(n!=202752||memcmp(b.data(),"BLOCK",5))return false;
 DWORD sum=0,last;for(size_t j=0;j<n-4;j++)sum+=b[j];memcpy(&last,b.data()+n-4,4);
 return sum==last;
}
struct Place{ULONGLONG time;Point p;float heading;int area;};
static std::string section(int i){return "Slot"+std::to_string(i);}
static bool remember(int i,P ped,ULONGLONG time){
 if(!time||!ped)return false;
 P mat=at<P>(ped,20);Point p=mat?at<Point>(mat,48):at<Point>(ped,4);
 float heading=0;int h=fn<int(*)(P)>(1314160)(ped),raw=0;
 if(h<0)return false;
 Command(0x0172).i(h).out(raw).run();memcpy(&heading,&raw,4);
 char buf[180];snprintf(buf,sizeof buf,"%llu %.4f %.4f %.4f %.3f %d",time,p.x,p.y,p.z,heading,ped[0x2f]);
 return WritePrivateProfileStringA(section(i).c_str(),"Place",buf,places.c_str());
}
static bool lookup(int i,ULONGLONG time,Place& a){
 char buf[180]={};GetPrivateProfileStringA(section(i).c_str(),"Place","",buf,sizeof buf,places.c_str());
 return time&&sscanf(buf,"%llu %f %f %f %f %d",&a.time,&a.p.x,&a.p.y,&a.p.z,&a.heading,&a.area)==6&&a.time==time&&
 valid(Message{{'C','S','V','1'},1,a.p,a.area})&&std::isfinite(a.heading);
}
static P currentPed(){
 if(deadline||requested||arrival||*(int*)0xc8d4c0!=9||*(BYTE*)0xba67a4||!fn<bool(*)()>(1184)())return nullptr;
 P p=((P(*)(int))0x56e210)(0);return p&&at<float>(p,0x540)>0?p:nullptr;
}
static int blocked(P p){
 if(!p||fn<bool(*)()>(6912)()||fn<bool(*)()>(216800)())return 1;
 if(*(BYTE*)0xb5f851)return 2;
 if(fn<bool(*)()>(1232)())return 3;
 if(p[0x46d]&1)return 4;
 return 0;
}
template<class Send>
static void groupReturn(int code,const Place& a,Send send){
 if(code==0&&role()==1&&available)send(a.p,a.area);
}
int action(lua_State*l){
 int op=luaL_checkinteger(l,1),i=luaL_checkinteger(l,2);
 P ped=currentPed();int why=blocked(ped);
 if(i<1||i>9||!ped||role()==2||why==1||why==2)return lua_pushinteger(l,1),1;
 int code=0;
 if(op==3){
   Place a{};int h=fn<int(*)(P)>(1314160)(ped);
   if(role()==1&&!available)code=6;

   else if(h<0||double(stamp(slotPath(i)))!=luaL_checknumber(l,3)||!lookup(i,stamp(slotPath(i)),a))code=7;
   else if(ped[0x46d]&1){
    int veh=-1;P v=at<P>(ped,0x58c);
    if(a.area||ped[0x2f]||!v||at<P>(v,0x460)!=ped){
      Command(0x0362).i(h).f(a.p.x).f(a.p.y).f(a.p.z).run();
      Command(0x04bb).i(a.area).run();Command(0x0860).i(h).i(a.area).run();
    }
    else{Command(0x03c0).i(h).out(veh).run();if(veh<0)code=4;
     else{Command(0x03cb).f(a.p.x).f(a.p.y).f(a.p.z).run();Command(0x00ab).i(veh).f(a.p.x).f(a.p.y).f(a.p.z).run();}}
   }else{
    Command(0x04bb).i(a.area).run();Command(0x0860).i(h).i(a.area).run();
    Command(0x03cb).f(a.p.x).f(a.p.y).f(a.p.z).run();
    Command(0x00a1).i(h).f(a.p.x).f(a.p.y).f(a.p.z-1.f).run();Command(0x0173).i(h).f(a.heading).run();
   }
   groupReturn(code,a,share);
 }else code=1;
 lua_pushinteger(l,code);return 1;
}
int observe(lua_State*l){
 int n=luaL_checkinteger(l,1);if(n<1||n>9)return 0;
 auto t=stamp(slotPath(n));Place a{};
 if(t&&lua_toboolean(l,2)&&double(t)!=luaL_optnumber(l,3,0)&&!lookup(n,t,a)&&role()!=2){
   P p=currentPed();if(p&&!blocked(p))remember(n,p,t);
 }
 lua_pushnumber(l,double(t));lua_pushboolean(l,lookup(n,t,a));return 2;
}
int widget(lua_State*l){
 int op=luaL_checkinteger(l,1);auto text=luaL_optstring(l,2,"");
 switch(op){
 case 1:{
  auto d=ui::GetIO().DisplaySize;
  ui::SetNextWindowPos({d.x*.5f,d.y*.5f},ImGuiCond_Once,{.5f,.5f});
  ui::SetNextWindowSize({std::min(470.f,d.x-8),std::min(464.f,d.y-8)});
  auto& s=ui::GetStyle();s.WindowPadding={14,12};s.ItemSpacing={8,8};s.FramePadding={7,5};
  s.Colors[ImGuiCol_WindowBg]={.034f,.052f,.087f,.98f};s.Colors[ImGuiCol_Button]={.12f,.25f,.43f,1};
  s.Colors[ImGuiCol_TitleBgActive]={.08f,.18f,.32f,1};
  bool open=true;ui::Begin(text,&open,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
  lua_pushboolean(l,open);return 1;}
 case 2:ui::End();break;
 case 3:ui::TextWrapped("%s",text);break;
 case 4:ui::BeginDisabled(lua_toboolean(l,3));lua_pushboolean(l,ui::Button(text,{-1,33}));ui::EndDisabled();return 1;
 case 5:{bool v=lua_toboolean(l,3);ui::Checkbox(text,&v);lua_pushboolean(l,v);return 1;}
 case 6:{
  int index=luaL_checkinteger(l,3);lua_geti(l,4,index);ui::SetNextItemWidth(235);
  if(ui::BeginCombo(text,lua_tostring(l,-1))){
   for(int i=1;i<=int(lua_rawlen(l,4));i++){lua_geti(l,4,i);if(ui::Selectable(lua_tostring(l,-1),i==index))index=i;lua_pop(l,1);}
   ui::EndCombo();
  }
  lua_pushinteger(l,index);return 1;}
 case 7:ui::Separator();break;
 case 8:{
  if(!screen(l,false))break;
  auto d=ui::GetForegroundDrawList();auto sz=ui::CalcTextSize(text);
  d->AddRectFilled({12,42},{40+sz.x,69+sz.y},IM_COL32(12,32,55,240),5);
  d->AddText({26,55},IM_COL32(205,231,255,255),text);break;}
 case 9:ui::TextColored({.55f,.8f,1,1},"%s",text);break;
 }
 return 0;
}
int autoFrame(lua_State*l){lua_pushboolean(l,screen(l,true));return 1;}
static void bindPoint(lua_State*l){
 lua_register(l,"widget",widget);lua_register(l,"autoFrame",autoFrame);
 lua_register(l,"observe",observe);lua_register(l,"action",action);
}
static void stepPoint(){
 if(!L||failed)return;
 lua_getglobal(L,"pointStep");if(!lua_isfunction(L,-1)){lua_pop(L,1);return;}
 auto ped=currentPed();
 lua_pushnumber(L,*(DWORD*)0xb7cb84);lua_pushinteger(L,role());lua_pushinteger(L,generation);
 lua_pushinteger(L,blocked(ped));lua_pushboolean(L,ped&&fn<bool(*)()>(1232)());
 lua_pushnumber(L,double(GetTickCount64()));lua_pushstring(L,status.c_str());
 if(lua_pcall(L,7,0,0)){report(lua_tostring(L,-1));lua_pop(L,1);lua_pushnil(L);lua_setglobal(L,"pointStep");}
}


