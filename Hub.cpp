#define NOMINMAX
#include <windows.h>
#include <string_view>
#include <cstdio>
#include <cmath>
#include "lua.hpp"
using P=unsigned char*;
static P base;
static lua_State* L;
static bool failed,attached,installed,initialized;
static P renderer;
static char folder[MAX_PATH],ini[MAX_PATH],script[MAX_PATH],logfile[MAX_PATH];
template<typename T>T& at(P p,int off){return *(T*)(p+off);}
template<typename T>T fn(int offset){return (T)(base+4096+offset);}
void report(const char* msg){
 if(auto f=fopen(logfile,"w")){fprintf(f,"%s\n",msg);fclose(f);}
}
int setting(lua_State*l){
 auto k=luaL_checkstring(l,1);
 if(lua_gettop(l)==2)return lua_pushinteger(l,GetPrivateProfileIntA("CoopSave",k,luaL_checkinteger(l,2),ini)),1;
 lua_pushboolean(l,WritePrivateProfileStringA("CoopSave",k,luaL_checkstring(l,3),ini));return 1;
}
static bool owned;
// In windowed mode SA:COOP skips polling while its cursor is active.
// Let DirectInput drain, then discard only look motion (not buttons or wheel).
static unsigned discardLook;
static void filterLook(P states){
 if(!discardLook)return;
 --discardLook;
 for(int offset : {0,0x14})memset(states+offset+0x0c,0,2*sizeof(float));
}
using MousePoll=void(__fastcall*)(void*,void*);
static MousePoll pollOriginal;
static void __fastcall pollMouse(void* pad,void* edx){
 pollOriginal(pad,edx);
 if(discardLook)filterLook((P)0xB73418);
}
void releaseMouse(P p){
 if(owned && !p[4]){
   fn<void(__thiscall*)(P,bool)>(1341184)(p,false);
   discardLook=2;
 }
 owned=false;
}
int pointer(lua_State*l){
 P p=fn<P(*)()>(1340256)();
 if(!lua_toboolean(l,1)||p[4]||(!owned&&p[5])){
    releaseMouse(p);return 0;
 }
 if(!owned){
   fn<void(__thiscall*)(P,bool)>(1341184)(p,true);
   discardLook=0;owned=true;
   lua_pushboolean(l,0);return 1;
 }
 if(!p[5]){owned=false;discardLook=2;return 0;}
 lua_pushnumber(l,at<float>(p,0x2c));lua_pushnumber(l,at<float>(p,0x30));
 lua_pushboolean(l,p[0x34]);lua_pushboolean(l,p[0x35]);return 4;
}
#include <algorithm>

bool validKey(int vk){
 return vk==VK_MULTIPLY||vk==VK_ADD||vk==VK_SUBTRACT||vk==VK_DIVIDE||vk==VK_DECIMAL||(vk>=VK_F1&&vk<=VK_F24)||(vk>='A'&&vk<='Z')||(vk>='0'&&vk<='9')||
        (vk>=VK_NUMPAD0&&vk<=VK_NUMPAD9)||vk==VK_INSERT||vk==VK_DELETE||vk==VK_HOME||
        vk==VK_END||vk==VK_PRIOR||vk==VK_NEXT||vk==VK_OEM_3||vk==VK_PAUSE||vk==VK_SCROLL;
}
int key(lua_State*l){
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 int vk=luaL_checkinteger(l,1);
 if(!validKey(vk)){lua_pushboolean(l,0);return 1;}
 P p=fn<P(*)()>(1340256)();
 auto down=[](int k){return (GetAsyncKeyState(k)&0x8000)!=0;};
 bool recover=down(VK_CONTROL)&&down(VK_SHIFT);
 int check=vk;
 bool hit=down(check);
 for(int *k=at<int*>(p,0x14);k!=at<int*>(p,0x18);++k)
    if(*k==check){hit=true;break;}
 static bool keysHeld[256]{};bool& held=keysHeld[vk];

 bool pressed=hit&&!held;
 held=hit;
 lua_pushboolean(l,pressed&&pid==GetCurrentProcessId()&&!p[4]&&!down(VK_MENU));return 1;
}
#include <MinHook.h>
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include "deps/dx.cpp"
static bool pending,started;
namespace ui=ImGui;
#ifdef CHAOS_TEST
static IDirect3DDevice9* testDevice;
#endif
bool screen(lua_State*l,bool menu=false){ if(started)return true;
#ifdef CHAOS_TEST
 auto dev=testDevice;
#else
 auto dev=*(IDirect3DDevice9**)0xC97C28;
#endif
 if(!dev)return 0;
 if(!ui::GetCurrentContext()){
   ui::CreateContext();
   auto& io=ui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
   static ImVector<ImWchar> ranges;
   if(ranges.empty()){
     ImFontGlyphRangesBuilder chars;
     chars.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
     chars.AddChar(0x2019);chars.AddText("‘ʼ–—•…−«»“”");
     chars.BuildRanges(&ranges);
   }
   io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeuib.ttf",16,nullptr,ranges.Data);
   ui::StyleColorsDark();
   auto& s=ui::GetStyle();s.WindowRounding=6;s.FramePadding={4,2};s.ItemSpacing={6,4};
   s.Colors[ImGuiCol_WindowBg]={.055f,.055f,.065f,.94f};
   s.Colors[ImGuiCol_TitleBg]=s.Colors[ImGuiCol_TitleBgActive]={.15f,.29f,.47f,1};
   ImGui_ImplDX9_Init(dev);
 }
 auto& io=ui::GetIO();
 D3DVIEWPORT9 vp{}; if(FAILED(dev->GetViewport(&vp)))return 0;
 io.DisplaySize={(float)vp.Width,(float)vp.Height};
 io.MouseDrawCursor=menu; if(menu){
 io.AddMousePosEvent(lua_tonumber(l,1),lua_tonumber(l,2));
 io.AddMouseButtonEvent(0,lua_toboolean(l,3)||lua_toboolean(l,4));
 } else {io.AddMouseButtonEvent(0,false);io.AddMousePosEvent(-100,-100);} ImGui_ImplDX9_NewFrame();ui::NewFrame();
 started=pending=true;return true;
}
static std::string keyName(int k){
 if(k==VK_MULTIPLY)return "Num *";
 if(k==VK_ADD)return "Num +";if(k==VK_SUBTRACT)return "Num -";if(k==VK_DIVIDE)return "Num /";if(k==VK_DECIMAL)return "Num .";
 if(k>=VK_F1&&k<=VK_F24)return "F"+std::to_string(k-VK_F1+1);
 if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9)return "Num "+std::to_string(k-VK_NUMPAD0);
 switch(k){
 case VK_HOME:return "Home";case VK_END:return "End";case VK_INSERT:return "Insert";
 case VK_DELETE:return "Delete";case VK_NEXT:return "Page Down";case VK_PRIOR:return "Page Up";
 case VK_PAUSE:return "Pause";case VK_SCROLL:return "Scroll Lock";case VK_OEM_3:return "~";
 default:return std::string(1,(char)k);
 }
}
void renderPanel(){
 if(!pending)return;
 pending=false;
 ImGui_ImplDX9_RenderDrawData(ui::GetDrawData());
 auto bd=ImGui_ImplDX9_GetBackendData();
 if(bd->pVB){bd->pVB->Release();bd->pVB=nullptr;}
 if(bd->pIB){bd->pIB->Release();bd->pIB=nullptr;}
}







static P session;
static int role(){return !session||at<int>(session,0x170)!=2?0:session[0x1a8]==session[0x1a9]?1:2;}
static constexpr BYTE channel=248;
static bool available;
static int requested,requestRole,source=-1;
static DWORD deadline,arrival,lastEvent;
static std::string status;
struct Point {float x,y,z;};
struct Message {char tag[4];DWORD event;Point pos;int area;};
static Message target;
static bool groupLoad(const Message& m){return !memcmp(m.tag,"LDS1",4);}
static bool waitingWorld,loadingWorld;
static DWORD passengerUntil;

static bool isMap(const Message& m){return !memcmp(m.tag,"MAP1",4)&&m.area==0&&m.pos.z>=0&&m.pos.z<=951&&fabsf(m.pos.x)<=3000&&fabsf(m.pos.y)<=3000;}
static bool alive(DWORD until){return until&&LONG(until-GetTickCount())>0;}
static bool valid(const Message& m){
 return (!memcmp(m.tag,"CSV1",4)||isMap(m)||groupLoad(m))&&m.event&&m.area>=0&&m.area<=18&&
 fabsf(m.pos.x)<5000&&fabsf(m.pos.y)<5000&&m.pos.z>=-200&&m.pos.z<3000;
}
using Handler=void(*)(BYTE,P);
#include "network.inc"
struct Slot{int id;std::wstring path;std::string title;ULONGLONG time;};
static std::vector<Slot> slots;
static int selected=-1;
static void scan(const char* dir){
 slots.clear();selected=-1;
 if(!dir||!*dir)return;
 wchar_t root[MAX_PATH]={};if(!MultiByteToWideChar(CP_ACP,0,dir,-1,root,MAX_PATH))return;
 std::wstring prefix=root;if(prefix.back()!=L'\\')prefix+=L'\\';
 for(int i=1;i<=9;i++){
   auto path=prefix+L"GTASAsf"+std::to_wstring(i)+L".b";
   WIN32_FILE_ATTRIBUTE_DATA info{};
   if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info)||info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
   FILETIME local{};SYSTEMTIME t{};FileTimeToLocalFileTime(&info.ftLastWriteTime,&local);FileTimeToSystemTime(&local,&t);
   char label[112];snprintf(label,sizeof label,"Слот %d     %02d.%02d.%04d    %02d:%02d",i,t.wDay,t.wMonth,t.wYear,t.wHour,t.wMinute);
   slots.push_back({i,path,label,(ULONGLONG(info.ftLastWriteTime.dwHighDateTime)<<32)|info.ftLastWriteTime.dwLowDateTime});
 }
 std::sort(slots.begin(),slots.end(),[](auto&a,auto&b){return a.time>b.time;});
 if(!slots.empty())selected=0;
}
#pragma pack(push,1)
struct Sizes{DWORD main,mission;WORD n,exclusive;DWORD locals;};
#pragma pack(pop)
bool compatible(const std::wstring& path,const Sizes& sizes){
 auto f=_wfopen(path.c_str(),L"rb");if(!f)return false;
 std::vector<BYTE> b(202753);auto n=fread(b.data(),1,b.size(),f);fclose(f);
 if(n!=202752||memcmp(b.data(),"BLOCK",5)||!sizes.main)return false;
 auto signature=(const BYTE*)&sizes;
 return std::search(b.begin(),b.end(),signature,signature+sizeof sizes)!=b.end();
}
bool loadSlot(const Slot& slot){
 Sizes sizes{*(DWORD*)0xa444c4,*(DWORD*)0xa444c0,*(WORD*)0xa444bc,*(WORD*)0xa444b8,*(DWORD*)0xa444b4};
 if(!compatible(slot.path,sizes)){status="Сейв несумісний із main.scm або пошкоджений";return false;}
 // SA:COOP 0.3.5 x86 libc++ long wstring view. LoadSaveFile takes a const reference.
 struct PathView{unsigned capacity,size;const wchar_t* ptr;};
 PathView view{(unsigned(slot.path.size()+2)|1u),unsigned(slot.path.size()),slot.path.c_str()};
 if(!fn<bool(*)(const PathView&)>(5328)(view)){status="SA:COOP відхилив сейв";return false;}
 status="Завантаження…";report("Loading selected save");return true;
}
static void (*originalUpdate)(),(*originalStart)();
static bool (__thiscall *originalBegin)(P);
static bool spawned;
static int loadedSlot;
static ULONGLONG loadedTime;
#include "savepoint.inc"
#include "move.inc"
#include "marker.inc"
using WorldReceiver=void(__cdecl*)(const void*,bool);
static WorldReceiver receiveWorld;
static bool expectingWorld(){
 return attached&&available&&role()==2&&source==session[0x1a9]&&alive(arrival)&&waitingWorld&&groupLoad(target);
}
static void __cdecl worldArrived(const void* bytes,bool flag){
 if(expectingWorld()){
  waitingWorld=false;loadingWorld=true;
  // SA:COOP 0.3.5 SaveProfileNow and OnGameShutdown. Switch to LoadingWorld
  // before normal validation so the snapshot is not queued for a future mission.
  fn<void(*)()>(550368)();
  fn<void(*)()>(217488)();
  status="Завантажуємо світ хоста";
 }
 receiveWorld(bytes,flag);
}
void gameStart(){originalStart();++generation;
 if(loadingWorld){loadingWorld=false;checkAt=GetTickCount()+900;}if(alive(deadline)){spawned=true;settleAt=GetTickCount()+900;}}
void update(){
 originalUpdate();
 if(!attached||!session||failed)return;
 int r=role();
 auto& hook=at<Handler>(session,0x1d8+channel*4);
 if(!hook)hook=receive;
 available=hook==receive;
 if(r!=2||source!=session[0x1a9]){waitingWorld=loadingWorld=false;arrival=0;source=-1;lastEvent=0;}
 if(deadline&&(!alive(deadline)||r!=requestRole)){deadline=0;spawned=false;status="Завершено очікування завантаження";}
 if(arrival&&!alive(arrival)){waitingWorld=loadingWorld=false;arrival=0;status="Час очікування минув";}
 resend(r);
 mapUpdate(r);
 stepPoint();
 if(!requested&&!arrival&&!spawned)return;
 bool ready=fn<bool(*)()>(1184)()&&!*(BYTE*)0xba67a4&&!*(BYTE*)0xb5f851;
 P ped=ready?((P(*)(int))0x56e210)(0):nullptr;
 if(requested){
   int idx=requested-1;requested=0;
   if(!ped||r==2||r!=requestRole||idx<0||idx>=int(slots.size())||(r==1&&!available)){status="Зараз завантаження недоступне";return;}
   spawned=false;
   if(loadSlot(slots[idx])){loadedSlot=slots[idx].id;loadedTime=slots[idx].time;deadline=GetTickCount()+120000;sends=0;sent={};}
   return;
 }
 if(!ped||at<float>(ped,0x540)<=0)return;
 if(spawned&&alive(settleAt))return;
 if(spawned){
   P mat=at<P>(ped,20);Point p=mat?at<Point>(mat,48):at<Point>(ped,4);
   if(loadedSlot>=1&&loadedSlot<=9&&stamp(slotPath(loadedSlot))==loadedTime)remember(loadedSlot,ped,loadedTime);
   loadedSlot=0;spawned=false;deadline=0;status="Сейв завантажено";
   if(r==1){shareGroup(p,ped[0x2f],false,true);fn<void(*)()>(216928)();}
 }
 if(arrival&&r==2&&!waitingWorld&&!loadingWorld)transfer(ped);
}
int hubBegin(lua_State*l){
 if(!screen(l,true))return 0;
 int page=luaL_checkinteger(l,5);bool visible=true;
 auto d=ui::GetIO().DisplaySize;
 ui::SetNextWindowSize({std::min(682.f,d.x-8),std::min(526.f,d.y-8)});
 ui::SetNextWindowPos({d.x*.5f,d.y*.5f},ImGuiCond_Once,{.5f,.5f});
 auto& s=ui::GetStyle();s.WindowPadding={12,10};s.ItemSpacing={7,6};s.FramePadding={6,4};s.FrameRounding=3;
 s.Colors[ImGuiCol_WindowBg]={.035f,.055f,.09f,.98f};
 s.Colors[ImGuiCol_Button]={.12f,.25f,.43f,1};
 s.Colors[ImGuiCol_TitleBgActive]={.09f,.19f,.33f,1};
 std::string title="CoopHub    /    "+keyName(luaL_optinteger(l,6,VK_INSERT))+"###Hub";
 ui::Begin(title.c_str(),&visible,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
 ui::BeginChild("nav",{148,0},true);
 ui::TextColored({.55f,.8f,1,1},"SA:COOP  0.3.5");ui::Separator();
 const char* labels[]={"CoopChaos","CoopSave","До сейву","Налаштування","Телепорт"};
 for(int i=1;i<=5;i++){
   if(page==i)ui::PushStyleColor(ImGuiCol_Button,IM_COL32(42,117,199,255));
   bool click=ui::Button(labels[i-1],{-1,38});
   if(page==i)ui::PopStyleColor();
   if(click)page=i;
 }
 ui::SetCursorPosY(std::max(ui::GetCursorPosY(),ui::GetWindowHeight()-78));
 ui::TextDisabled("%s",role()==1?"Хост":role()==2?"Гість":"Локальна гра");
 if(ui::Button("Закрити",{-1,30}))visible=false;
 ui::EndChild();ui::SameLine();ui::PushID(page);ui::BeginChild("page",{0,0},true);
 int picked=0;
 if(page==4){
  float width=(ui::GetContentRegionAvail().x-5*ui::GetStyle().ItemSpacing.x)/6;
  for(int i=0;i<12;i++){
   if(i%6)ui::SameLine();
   int vk=VK_F1+i;
   bool selected=vk==luaL_optinteger(l,6,VK_INSERT);
   if(selected)ui::PushStyleColor(ImGuiCol_Button,IM_COL32(42,117,199,255));
   if(ui::Button(keyName(vk).c_str(),{width,28}))picked=vk;
   if(selected)ui::PopStyleColor();
  }
 }
 lua_pushboolean(l,visible);lua_pushinteger(l,page);lua_pushinteger(l,picked);return 3;
}
int hubEnd(lua_State*){ui::EndChild();ui::PopID();ui::End();return 0;}
int chaosPanel(lua_State*l){
 if(!screen(l,true))return 0;
 auto& io=ui::GetIO();
 int role=lua_tointeger(l,5),dur=lua_tointeger(l,6),interval=lua_tointeger(l,7);
 bool enabled=lua_toboolean(l,8),hud=lua_toboolean(l,9),guest=role==2;
 int cmd=0,toggle=0;
 bool open=true;int hot=luaL_checkinteger(l,12); ui::TextColored({.48f,.77f,1,1},"%s",lua_tostring(l,10));
 ui::SameLine(330);ui::Checkbox("Панель",&hud);
 ui::Separator();
 ui::AlignTextToFramePadding();ui::TextUnformatted("Клавіша Chaos");
 ui::SameLine(130);ui::SetNextItemWidth(145);
 if(ui::BeginCombo("##menuKey",keyName(hot).c_str(),ImGuiComboFlags_HeightLarge)){
   auto option=[&](int v){
     if(!validKey(v))return;
     bool sel=hot==v;
     if(ui::Selectable(keyName(v).c_str(),sel))hot=v;
     if(sel)ui::SetItemDefaultFocus();
   };
   for(int v=VK_F1;v<=VK_F12;++v)option(v);
   for(int v=1;v<256;++v)if(v<VK_F1||v>VK_F12)option(v);
   ui::EndCombo();
 }
 ui::SameLine();if(ui::Button("Скинути до F10"))hot=VK_F10;
 ui::Separator();
 ui::BeginDisabled(role<0);
 if(guest){ui::AlignTextToFramePadding();ui::TextUnformatted(enabled?"Хаос увімкнено":"Хаос вимкнено");}
 else ui::Checkbox("Увімкнути хаос",&enabled);
 ui::BeginDisabled(guest);
 ui::SameLine(208);
 if(ui::Button("Наступний"))cmd=-1;
 ui::SameLine();if(ui::Button("Очистити"))cmd=-2;
 bool personal=lua_toboolean(l,13);
 ui::Checkbox("Personal Chaos",&personal);ui::SameLine();ui::TextDisabled("Кожному свій ефект");
 auto slider=[](const char* title,int& v,int low,int high,int reset){
   ui::PushID(title);ui::SetNextItemWidth(244);ui::SliderInt(title,&v,low,high,low==0&&v==0?"ZChaos":"%d с",ImGuiSliderFlags_NoInput);
   if(base&&ui::IsItemHovered()){int d=at<int>(fn<P(*)()>(1340256)(),0x38);if(d)v=std::clamp(v+(d>0?1:-1),low,high);}
   ui::SameLine(350);if(ui::SmallButton("Скинути"))v=reset;ui::PopID();
 };
 slider("Тривалість",dur,0,120,0);slider("Інтервал",interval,5,300,30);
 ui::EndDisabled();ui::EndDisabled();
 ui::Separator();
 static int cat=0;
 if(ui::BeginTabBar("##cats")){
 const char* tabs[]={"Усі","Гравець","Авто","Світ","Екран","Керування","Режим"};
 for(int i=0;i<7;++i)if(ui::BeginTabItem(tabs[i])){cat=i;ui::EndTabItem();}
 ui::EndTabBar();}
 ui::TextDisabled(guest?"Список ефектів на цьому ПК":"Галочка додає до ротації. Назва запускає ефект.");
 ui::BeginChild("##list",{0,-27},true);
 ui::BeginDisabled(guest||role<0);
 int count=lua_rawlen(l,11);
 for(int i=1;i<=count;++i){
   lua_rawgeti(l,11,i);lua_rawgeti(l,-1,1);int group=lua_tointeger(l,-1);lua_pop(l,1);
   if(!cat||group==cat){
     ui::PushID(i);
     lua_rawgeti(l,-1,3);bool checked=lua_toboolean(l,-1);lua_pop(l,1);
     if(!guest){if(ui::Checkbox("##enable",&checked))toggle=i;ui::SameLine();}
     lua_rawgeti(l,-1,2);if(ui::Button(lua_tostring(l,-1)))cmd=i;lua_pop(l,1);
     lua_rawgeti(l,-1,4);if(lua_toboolean(l,-1)){ui::SameLine();ui::TextDisabled("разово");}else if(dur==0){lua_rawgeti(l,-2,6);ui::SameLine();ui::TextDisabled("%g с",lua_tonumber(l,-1));lua_pop(l,1);}
     lua_pop(l,1);ui::PopID();
   }
   lua_pop(l,1);
 }
 ui::EndDisabled();ui::EndChild();
 if(ui::Button("Закрити"))open=false;
 ui::SameLine();ui::TextDisabled("%d ефектів   /   SA:COOP 0.3.5",count);

 lua_pushboolean(l,open);lua_pushinteger(l,dur);lua_pushinteger(l,interval);
 lua_pushboolean(l,enabled);lua_pushboolean(l,hud);lua_pushinteger(l,cmd);lua_pushinteger(l,toggle);
 lua_pushboolean(l,ui::IsAnyItemActive());lua_pushinteger(l,hot);lua_pushboolean(l,personal);return 10;
}

int panel(lua_State*l){
 if(!screen(l,true))return 0;
 auto& io=ui::GetIO();int r=role(),hot=luaL_checkinteger(l,5);
 if(lua_toboolean(l,6)){
#ifndef CHAOS_TEST
 scan((const char*)0xc92368);
#endif
 }
 bool open=true;
    if(!available&&r)ui::TextWrapped("Канал 248 зайнятий іншим модом.");
    else if(r==2){
     ui::TextWrapped("Сейв вибирає хост. Після завантаження ти з’явишся поруч із ним.");
    }else{
     ui::SetNextItemWidth(-1);
     if(ui::BeginCombo("##slot",selected<0?"Сейвів не знайдено":slots[selected].title.c_str())){
      for(int i=0;i<int(slots.size());i++)if(ui::Selectable(slots[i].title.c_str(),selected==i))selected=i;
      ui::EndCombo();
     }
     ui::BeginDisabled(selected<0||deadline||requested);
     if(ui::Button("Завантажити останній сейв",{-1,36})){
#ifndef CHAOS_TEST
      scan((const char*)0xc92368);
#endif
      if(!slots.empty()){selected=0;ui::OpenPopup("Завантаження");}
     }
     if(ui::Button("Завантажити вибраний сейв",{-1,36}))ui::OpenPopup("Завантаження");
     ui::EndDisabled();
     if(ui::BeginPopupModal("Завантаження",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
      ui::TextUnformatted(selected>=0?slots[selected].title.c_str():"");
      ui::TextUnformatted("Усі гравці завантажать світ хоста. Незбережений прогрес буде втрачено.");
      if(ui::Button("Завантажити",{150,30})){requestRole=r;requested=selected+1;open=false;ui::CloseCurrentPopup();}
      ui::SameLine();if(ui::Button("Скасувати",{140,30}))ui::CloseCurrentPopup();
      ui::EndPopup();
     }
     ui::TextDisabled("Першим у списку йде найновіший сейв.");
    }
    ui::TextWrapped("%s",status.c_str());
    ui::Separator();
    if(ui::BeginCombo("Клавіша CoopSave",keyName(hot).c_str())){
     for(int k=VK_F1;k<=VK_F12;k++)if(ui::Selectable(keyName(k).c_str(),k==hot))hot=k;
     ui::EndCombo();
    }
    ui::TextWrapped("Для спільного повернення встановіть CoopHub на ПК кожного гравця.");lua_pushboolean(l,open);lua_pushinteger(l,hot);return 2;
}
bool __fastcall beginFrame(P self,void*){
 if(!originalBegin(self))return false;
 if(failed)return true;
 if(!attached||!L)return true; if(!initialized){initialized=true;
  session=fn<P(*)()>(1286080)();auto& h=at<Handler>(session,0x1d8+channel*4);
  if(!h){h=receive;available=true;}
  report(available?"Ready, channel 248":"Channel 248 busy");
 }
 lua_getglobal(L,"tick");
 if(lua_pcall(L,0,0,0)){report(lua_tostring(L,-1));failed=true;releaseMouse(fn<P(*)()>(1340256)());}
 if(started){ui::Render();renderPanel();started=false;}
 return true;
}
DWORD WINAPI install(void*){
 GetModuleFileNameA(nullptr,folder,MAX_PATH);strrchr(folder,92)[1]=0;
 snprintf(ini,MAX_PATH,"%sCoopSave\\settings.ini",folder);
 snprintf(script,MAX_PATH,"%sCoopSave\\save.lua",folder);
 snprintf(logfile,MAX_PATH,"%sCoopSave\\status.log",folder);
 base=(P)GetModuleHandleA("coop.asi");
 if(!base){report("coop.asi missing");return 0;}
 auto pe=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
 if(pe->FileHeader.TimeDateStamp!=0x6B12B9A7||pe->OptionalHeader.SizeOfImage!=4538368||
 memcmp(base+0x14b310,"\xa1\x28\x7c\xc9\x00",5)){report("Unsupported SA:COOP");return 0;}
 if(MH_Initialize()!=MH_OK||
 MH_CreateHook(base+0x35fe0,(void*)worldArrived,(void**)&receiveWorld)!=MH_OK||
 MH_CreateHook(base+0x33350,(void*)update,(void**)&originalUpdate)!=MH_OK||
 MH_CreateHook(base+0x360a0,(void*)gameStart,(void**)&originalStart)!=MH_OK||
 MH_CreateHook(base+0x14b310,(void*)beginFrame,(void**)&originalBegin)!=MH_OK||
 MH_EnableHook(MH_ALL_HOOKS)!=MH_OK){report("Hook failed");return 0;} installed=true;
 // Chain the existing SA:COOP mouse poll, keeping its capture and button handling.
 P entry=(P)0x53F3C0;
 if(*entry==0xE9){
   P dest=entry+5+at<int>(entry,1);
   if(dest>=base && dest<base+pe->OptionalHeader.SizeOfImage)entry=dest;
 }
 if(MH_CreateHook(entry,(void*)pollMouse,(void**)&pollOriginal)!=MH_OK ||
    MH_EnableHook(entry)!=MH_OK)report("Mouse filter unavailable");
 return 0;
}
#define MODULE coopSave
static unsigned serial;
static int detach(lua_State* l){
 auto id=(unsigned*)lua_touserdata(l,1);
 if(!id||*id!=serial||!L)return 0;
 attached=false;
 if(session&&(P)GetModuleHandleA("coop.asi")==base){
   if(owned)releaseMouse(fn<P(*)()>(1340256)());
   requested=0; // The pending F6 transfer belongs to the session, not the Lua VM.
 }
 L=nullptr;
 return 0;
}
static int activate(lua_State*l){
 attached=true;report(alive(deadline)?"F6 transfer resumed after Lua reload":"CoopSave active");return 0;
}
extern "C" __declspec(dllexport) int luaopen_coopSave(lua_State*l){
 if(L)return luaL_error(l,"Already running");
 HMODULE pinned=nullptr;
 if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCSTR)activate,&pinned))return luaL_error(l,"Could not pin bridge");
 if(!installed)install(nullptr);
 if(!installed)return luaL_error(l,"Bridge requires SA:COOP 0.3.5");
 failed=false;
 L=lua_newthread(l);luaL_ref(l,-10000);
 auto token=(unsigned*)lua_newuserdata(l,sizeof(unsigned));*token=++serial;
 lua_createtable(l,0,1);lua_pushcclosure(l,detach,0);lua_setfield(l,-2,"__gc");lua_setmetatable(l,-2);luaL_ref(l,-10000);
 lua_register(L,"mapControl",mapControl);lua_register(L,"hubBegin",hubBegin);lua_register(L,"hubEnd",hubEnd);lua_register(L,"chaosPanel",chaosPanel);lua_register(L,"key",key);lua_register(L,"pointer",pointer);lua_register(L,"panel",panel);lua_register(L,"setting",setting);
  places=std::string(folder)+"scripts\\AutoSaveMenu.places.ini";
  bindPoint(L);

 lua_pushcclosure(l,activate,0);return 1;
}

