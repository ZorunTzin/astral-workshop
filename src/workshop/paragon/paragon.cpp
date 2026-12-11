#define NOMINMAX
#include <windows.h>
#pragma comment(lib,"user32.lib")
#include <D2RLPlugin/api.h>
#include <atomic>
#include <mutex>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <cstdio>
#include <cstring>
#include "engine.h"
#include "storage.h"
#include "layout.h"
#include "build_guard.h"
#include "local_player.h"
#include "combat/src/curses_native.h"
using namespace D2RL;
namespace {
const PluginContext* C=nullptr;
const StatService* StatsApi=nullptr;const ThreadService* ThreadsApi=nullptr;
const WidgetService* WidgetsApi=nullptr;const PanelService* PanelsApi=nullptr;
const OverlayService* OverlayApi=nullptr;
const InventoryService* InventoryApi=nullptr;const ItemService* ItemApi=nullptr;
Panels::RegistrationHandle Panel=0;
using UnitFn=void*(__fastcall*)(void*);
using FindFn=void*(__fastcall*)(void*,int,unsigned);
using OwnerFn=void*(__fastcall*)(void*,void*);
UnitFn GetGame=nullptr,GetPlayerData=nullptr,GetMinionOwner=nullptr;
OwnerFn GetOwner=nullptr;FindFn Find=nullptr;
std::atomic<bool> Active{false},Pending{false};
std::atomic<bool> Solo{false},InTown{false};
std::atomic<int> Command{0};
std::atomic<unsigned> ResolveStage{0};
std::mutex StateMutex;
std::mutex SessionMutex,SaveMutex;
Paragon::State State;
std::filesystem::path SavePath;
std::string Character,Status="Waiting for character.";
bool Loaded=false,Dirty=false,Failed=false;
unsigned CharacterLevel=0;
uint64_t Revision=0;
std::unordered_set<unsigned> Rewarded;
std::unordered_map<unsigned,unsigned> Pets;
std::vector<Lifecycle::MonsterDeathEvent> DeathQueue;
void DeathPlayer(void*,void*,void*);
ULONGLONG NextTick=0,NextSave=0;
constexpr unsigned StatIds[]={0,2,3,1,93,105,21,23,25,36,74,256,257,465,466,496,497,329,330,331,332,7,9,39,41,43,45,37,96,80,79,27,12};
int ReadStat(void* unit,unsigned stat){int32_t value=0;return unit&&StatsApi->readUnitStat(C,unit,stat,0,Stats::ValueKind::Effective,&value)==Stats::Result::Success?value:0;}
unsigned Id(void* p){unsigned value=~0u;if(p)std::memcpy(&value,static_cast<char*>(p)+8,4);return value;}
unsigned Type(void* p){unsigned value=~0u;if(p)std::memcpy(&value,p,4);return value;}
// Borrowed native pointers are resolved and consumed only inside a synchronous
// game-thread callback. No pointer is retained across frames or sessions.
struct ResolveRequest {void(*callback)(void*,void*,void*);void* data;bool done=false;};
void __cdecl NativeContext(const PluginContext*,void* item,void* raw)noexcept{
 auto& r=*static_cast<ResolveRequest*>(raw);ResolveStage=3;auto game=GetGame(item);if(!game)return;
 ResolveStage=4;auto player=Find(game,0,WorkshopPlayer::Id.load());if(!player||Type(player)!=0)return;
 ResolveStage=0;
 r.done=true;r.callback(player,game,r.data);
}
Inventory::IterationAction __cdecl ResolveItem(const PluginContext*,const Items::ItemInfo* item,void* raw)noexcept{
 try{if(item)static_cast<std::vector<ItemHandle>*>(raw)->push_back(item->handle);}catch(...){}
 return Inventory::IterationAction::Continue;
}
bool Resolve(void(*callback)(void*,void*,void*),void* data){
 ResolveStage=1;PlayerHandle player=0;if(InventoryApi->getLocalPlayer(C,&player)!=Inventory::Result::Success)return false;
 Inventory::ItemFilter filter{Inventory::ItemFilterSize,0,Items::AllItemContainers,0};
 std::vector<ItemHandle> items;
 ResolveStage=2;if(InventoryApi->forEachInventoryItem(C,player,&filter,ResolveItem,&items)!=Inventory::Result::Success)return false;
 ResolveRequest r{callback,data};for(auto item:items){ResolveStage=5;ItemApi->editNativeItem(C,item,NativeContext,&r);if(r.done)break;}return r.done;
}
// Native functions, file IO and stat refresh never run inside the stat rule.
void __cdecl Rule(const PluginContext*,Stats::StatRuleEvent* event,void*)noexcept{
 if(!event||event->layer||!Active.load()||!Solo.load())return;
 try{
  Paragon::State s;{std::lock_guard<std::mutex> l(StateMutex);if(!Loaded||CharacterLevel<Paragon::StartLevel)return;s=State;
   if(event->owner.type==Lifecycle::UnitType::Monster){auto it=Pets.find(event->owner.id);if(it==Pets.end()||it->second!=event->owner.classId)return;
    if(event->statId==39||event->statId==41||event->statId==43||event->statId==45)event->value=int32_t(std::clamp<int64_t>(int64_t(event->value)+Paragon::Bonus(s,24),INT32_MIN,INT32_MAX));return;}
  }
  if(event->owner.type!=Lifecycle::UnitType::Player||event->owner.id!=WorkshopPlayer::Id.load())return;
  int index=-1;
  switch(event->statId){case 0:index=0;break;case 2:index=1;break;case 3:index=2;break;case 1:index=3;break;case 27:index=8;break;case 93:index=9;break;case 105:index=10;break;case 21:case 23:index=11;break;case 25:index=12;break;case 329:case 330:case 331:case 332:index=13;break;case 257:index=15;break;case 256:index=17;break;case 497:index=20;break;case 496:index=21;break;case 466:index=22;break;case 465:index=23;break;case 39:case 41:case 43:case 45:index=25;break;case 37:index=26;break;case 36:index=27;break;case 96:index=29;break;case 80:index=30;break;case 79:index=31;break;default:break;}
  int64_t value=event->value;
  if(index>=0)value+=Paragon::Bonus(s,unsigned(index));
  if(event->statId==7||event->statId==9){unsigned i=event->statId==7?4:5;value+=int64_t(std::max(0,event->nativeValue))*Paragon::Bonus(s,i)/100+int64_t(Paragon::Bonus(s,i+2))*256;}
  // hpregen is 1/256 HP per native 25 Hz frame; round total to nearest unit.
  if(event->statId==74)value+=(int64_t(Paragon::Bonus(s,28))*256+12)/25;
  event->value=int32_t(std::clamp<int64_t>(value,INT32_MIN,INT32_MAX));
 }catch(...){}
}
void RefreshPets(void* game,void* player){
 std::unordered_map<unsigned,unsigned> found;std::vector<void*> units;
 for(unsigned b=0;b<128;++b){void* u=nullptr;std::memcpy(&u,static_cast<char*>(game)+0x2630+8*b,8);
  for(unsigned n=0;u&&n<4096;++n){unsigned cls=0;std::memcpy(&cls,static_cast<char*>(u)+4,4);
   // hireling.txt classes are explicitly excluded; summoned pets only.
   if(Type(u)==1&&cls!=271&&cls!=338&&cls!=359&&cls!=560&&cls!=561&&GetMinionOwner(u)==player){found.emplace(Id(u),cls);units.push_back(u);}
   std::memcpy(&u,static_cast<char*>(u)+0x158,8);
  }
 }
 {std::lock_guard<std::mutex> l(StateMutex);Pets.swap(found);}
 for(auto u:units)for(unsigned stat:{39u,41u,43u,45u})StatsApi->refreshUnitStat(C,u,stat);
}

void Refresh(void* p){for(auto stat:StatIds)if(stat!=12)StatsApi->refreshUnitStat(C,p,stat);}
bool Name(void* p,std::string& out){auto data=GetPlayerData(p);if(!data)return false;char name[17]{};std::memcpy(name,data,16);size_t n=strnlen_s(name,17);if(n==0||n>15)return false;for(size_t i=0;i<n;++i)if(!((name[i]>='a'&&name[i]<='z')||(name[i]>='A'&&name[i]<='Z')||name[i]=='-'||name[i]=='_'||(name[i]>='0'&&name[i]<='9')))return false;out.assign(name,n);return true;}
bool Flush(){
 std::lock_guard<std::mutex> io(SaveMutex);
 Paragon::State copy;std::filesystem::path path;uint64_t rev;
 {std::lock_guard<std::mutex> l(StateMutex);if(!Loaded||!Dirty||Failed)return !Failed;copy=State;path=SavePath;rev=Revision;}
 bool ok=false;try{ok=Paragon::Write(path,copy);}catch(...){}
 {std::lock_guard<std::mutex> l(StateMutex);if(!ok){Failed=true;Status="Save failed. Paragon paused; see log.";}else if(rev==Revision)Dirty=false;}
 if(!ok)C->LogError("Paragon sidecar save failed; earning/spending paused. Existing save retained.");return ok;
}
void TickPlayer(void* p,void* game,void*){
 try{
  std::unique_lock<std::mutex> session(SessionMutex);
  if(!Active.load())return;
  // Solo test only: prevent applying one local sidecar in a multiplayer game.
  unsigned playerCount=0;for(unsigned b=0;b<128;++b){void* u=nullptr;std::memcpy(&u,static_cast<char*>(game)+0x2230+8*b,8);for(unsigned n=0;u&&n<128;++n){if(u==p||(Type(u)==0&&GetPlayerData(u)&&ReadStat(u,7)>0))++playerCount;std::memcpy(&u,static_cast<char*>(u)+0x158,8);}}
  Solo=playerCount==1;
  if(!Solo.load()){std::lock_guard<std::mutex> l(StateMutex);Status="Solo required: "+std::to_string(playerCount)+" active characters detected.";return;}
  auto level=unsigned(std::max(0,ReadStat(p,12)));bool first=false;
  if(!level){std::lock_guard<std::mutex> l(StateMutex);Status="Character found; waiting for level data.";return;}
  {std::lock_guard<std::mutex> l(StateMutex);CharacterLevel=level;first=!Loaded&&!Failed;}
  if(first){
   std::string name;if(!Name(p,name)){std::lock_guard<std::mutex> l(StateMutex);Status="Character found; waiting for character name.";return;}
   unsigned cls=0;std::memcpy(&cls,static_cast<char*>(p)+4,4);
   auto path=std::filesystem::path(C->modSupportDirectory?C->modSupportDirectory:C->modDirectory)/L"paragon"/(name+"-"+std::to_string(cls)+".wpar");
   Paragon::State state;bool migrated=false;bool good=Paragon::Read(path,state,&migrated);
   {std::lock_guard<std::mutex> l(StateMutex);if(good){State=state;SavePath=path;Character=name;Loaded=true;Dirty=migrated;++Revision;Status=migrated?"Paragon save updated. Earned levels retained.":"Ready. Changes save automatically.";}else{Failed=true;Status="Paragon save is unreadable. Original retained; see log.";}}
   if(!good)C->LogError("Paragon sidecar rejected; no reset or overwrite performed.");
   else{C->LogInfo("Character Paragon sidecar loaded. Normal experience and level remain untouched.");Refresh(p);}
  }
  int command=Command.exchange(0);bool changed=false;
  if(command){
   // Town state comes from the lifecycle service.
   std::lock_guard<std::mutex> l(StateMutex);
   if(Loaded&&!Failed&&level>=Paragon::StartLevel){
    if(command==1000){if(InTown.load()){Paragon::Reset(State);changed=true;}}
    else {unsigned packed=unsigned(std::abs(command));unsigned index=(packed%64)-1;changed=Paragon::AllocateClick(State,index,command>0,packed/64);}
    if(changed){Dirty=true;++Revision;Status="Allocation updated.";}
   }
  }
  if(changed)Refresh(p);
  RefreshPets(game,p);
  std::vector<Lifecycle::MonsterDeathEvent> deaths;
  {std::lock_guard<std::mutex> l(StateMutex);deaths.swap(DeathQueue);}
  session.unlock();
  for(auto& death:deaths)DeathPlayer(p,game,&death);
 }catch(...){C->LogError("Paragon game tick failed; no character save modifications made.");}
}
void __cdecl Tick(const PluginContext*,void*)noexcept{
 try{if(Active.load()&&!Resolve(TickPlayer,nullptr)){std::lock_guard<std::mutex> l(StateMutex);Status="Waiting for server connection (stage "+std::to_string(ResolveStage.load())+").";}
  static std::string last;std::string status;{std::lock_guard<std::mutex> l(StateMutex);status=Status;}
  if(status!=last){C->LogInfo(status.c_str());last=status;}
 }catch(...){C->LogWarn("Paragon server context unavailable.");}Pending=false;
}
void DeathPlayer(void* p,void* game,void* raw){
 try{
  std::lock_guard<std::mutex> session(SessionMutex);
  auto e=static_cast<const Lifecycle::MonsterDeathEvent*>(raw);
  if(!e||!Active.load()||!Solo.load()||e->monster.type!=Lifecycle::UnitType::Monster)return;
  auto dead=Find(game,1,e->monster.id);if(!dead)return;
  unsigned cls=0;std::memcpy(&cls,static_cast<char*>(dead)+4,4);if(cls!=e->monster.classId)return;
  if(e->killer.type!=Lifecycle::UnitType::Player&&e->killer.type!=Lifecycle::UnitType::Monster&&e->killer.type!=Lifecycle::UnitType::Missile)return;
  void* killer=Find(game,int(e->killer.type),e->killer.id);
  for(unsigned n=0;killer&&Type(killer)!=0&&n<8;++n){auto next=Type(killer)==1?GetMinionOwner(killer):nullptr;if(!next)next=GetOwner(game,killer);if(next==killer)break;killer=next;}
  if(killer!=p)return;
  auto xp=ReadStat(dead,13);if(xp<=0)return; // Zero-reward summons/split stages stay zero.
  auto playerLevel=unsigned(std::max(0,ReadStat(p,12)));
  std::lock_guard<std::mutex> l(StateMutex);
  if(!Loaded||Failed||Rewarded.count(e->monster.id))return;
  if(Paragon::Gain(State,playerLevel,uint64_t(xp))){Rewarded.insert(e->monster.id);Dirty=true;++Revision;}
 }catch(...){C->LogWarn("Paragon ignored an unavailable monster reward.");}
}
void __cdecl Death(const PluginContext*,const Lifecycle::MonsterDeathEvent* e,void*)noexcept{
 // Native item access belongs to a queued game-thread callback, not a lifecycle observer.
 try{if(e&&e->structSize>=Lifecycle::MonsterDeathEventRequiredSize&&Active.load()){std::lock_guard<std::mutex> l(StateMutex);if(DeathQueue.size()<4096)DeathQueue.push_back(*e);}}catch(...){}
}
void Set(Widgets::WidgetHandle root,const std::string& name,const std::string& value){Widgets::WidgetHandle child=0;if(WidgetsApi->findWidget(C,root,name.c_str(),&child)==Widgets::Result::Success){WidgetsApi->setText(C,child,value.c_str());WidgetsApi->releaseHandle(C,child);}}
void Enable(Widgets::WidgetHandle root,const std::string& name,bool value){Widgets::WidgetHandle child=0;if(WidgetsApi->findWidget(C,root,name.c_str(),&child)==Widgets::Result::Success){WidgetsApi->setWidgetEnabled(C,child,value);WidgetsApi->releaseHandle(C,child);}}
void Display(){
 Widgets::WidgetHandle root=0;if(WidgetsApi->findPanel(C,"workshop-paragon/Paragon",&root)!=Widgets::Result::Success)return;
 Paragon::State s;unsigned cl;bool ready,loaded;std::string status,name;{std::lock_guard<std::mutex> l(StateMutex);s=State;cl=CharacterLevel;loaded=Loaded;ready=Loaded&&!Failed&&Solo.load()&&cl>=Paragon::StartLevel;status=Status;name=Character;}
 auto level=Paragon::Level(s.xp);auto current=s.xp-Paragon::Threshold(level),need=level<Paragon::MaxLevel?Paragon::Threshold(level+1)-Paragon::Threshold(level):0;
 Set(root,"Progress",name+"  |  Character "+std::to_string(cl)+"  |  Paragon "+std::to_string(level)+"  |  XP "+std::to_string(current)+" / "+std::to_string(need));
 for(unsigned c=0;c<Paragon::CategoryCount;++c)Set(root,"Category"+std::to_string(c),std::string(Paragon::Categories[c])+"  -  "+std::to_string(Paragon::Available(s,c))+" available");
 for(unsigned i=0;i<Paragon::Count;++i){std::string n=std::to_string(i),value="+"+std::to_string(Paragon::Bonus(s,i));
  if(i==28)value+=" /s";else if(i>=4&&i!=6&&i!=7&&i!=11)value+='%';
  Set(root,"Points"+n,std::to_string(s.points[i])+(i<4?"":" / 50"));Set(root,"Value"+n,value);Enable(root,"Plus"+n,ready&&Paragon::Available(s,Paragon::Category(i))>0&&(i<4||s.points[i]<50));Enable(root,"Minus"+n,ready&&s.points[i]>0);
 }
 Enable(root,"Reset",ready&&InTown.load());
 Set(root,"Status",loaded&&cl<Paragon::StartLevel?"Unlocks at level 70. Normal leveling is unchanged.":status);
 WidgetsApi->releaseHandle(C,root);
}
void __cdecl Frame(const PluginContext*,const Overlay::Frame*,void*)noexcept{
 try{
  auto now=GetTickCount64();if(!Active.load()||now<NextTick)return;NextTick=now+200;
  if(!Pending.exchange(true)&&ThreadsApi->runOnGameThread(C,Tick,nullptr)!=Threads::Result::Success)Pending=false;
  if(now>=NextSave){NextSave=now+5000;Flush();}
  Panels::PanelInfo info{.structSize=Panels::PanelInfoSize};if(PanelsApi->getPanelInfo(C,Panel,&info)==Panels::Result::Success&&info.presentationState==Panels::PresentationState::Open)Display();
  // Client display refresh uses the identical rules, never base-stat writes.
  static uint64_t displayed=~0ull;uint64_t revision;{std::lock_guard<std::mutex> l(StateMutex);revision=Revision;}
  if(revision!=displayed){if(auto p=WorkshopPlayer::Local()){Refresh(p);displayed=revision;}}
 }catch(...){C->LogWarn("Paragon UI update failed.");}
}
void __cdecl Session(const PluginContext*,const Lifecycle::GameplayEvent* e,void*)noexcept{
 try{
 std::lock_guard<std::mutex> session(SessionMutex);
 if(!e)return;using K=Lifecycle::GameplayEventKind;
 if(e->kind==K::TownChanged){InTown=e->currentValue==1;return;}
 if(e->kind==K::LocalPlayerReady){Active=true;return;}
 Active=false;Flush();PanelsApi->closePanel(C,Panel);Command=0;Pending=false;InTown=false;Solo=false;
 std::lock_guard<std::mutex> l(StateMutex);State={};Loaded=false;Failed=false;Dirty=false;Character.clear();SavePath.clear();CharacterLevel=0;++Revision;Status="Waiting for server character.";Rewarded.clear();DeathQueue.clear();Pets.clear();
 }catch(...){Active=false;C->LogError("Paragon session transition failed; module paused.");}
}
Input::ActionResult __cdecl Open(const PluginContext*,const Input::ActionEvent* e,void*)noexcept{if(e&&e->kind==Input::ActionEventKind::Pressed&&Active.load()){PanelsApi->togglePanel(C,Panel);return Input::ActionResult::Handled;}return Input::ActionResult::Ignored;}
SharedEvents::UiMessageAction __cdecl Message(const PluginContext*,const SharedEvents::UiMessageEvent* e,void*)noexcept{
 if(!e||!e->text)return SharedEvents::UiMessageAction::Continue;int command=0;
 if(!std::strcmp(e->text,"ParagonReset")){if(InTown.load())command=1000;}
 else for(int i=0;i<32;++i){auto n=std::to_string(i);if(e->text=="ParagonPlus"+n)command=i+1;if(e->text=="ParagonMinus"+n)command=-i-1;}
 if(std::strncmp(e->text,"Paragon",7))return SharedEvents::UiMessageAction::Continue;
 if(command&&Active.load()){if(command!=1000){auto mode=Paragon::ClickMode((GetKeyState(VK_CONTROL)&0x8000)!=0,(GetKeyState(VK_SHIFT)&0x8000)!=0);command+=(command>0?1:-1)*int(64*mode);}int empty=0;Command.compare_exchange_strong(empty,command);NextSave=0;}
 return SharedEvents::UiMessageAction::Consume;
}
template<class T>bool Service(const T** p){return C->QueryService(p)==ServiceQueryResult::Success&&(*p)->serviceVersion==T::AbiVersion&&(*p)->serviceSize>=sizeof(T);}
}
static constexpr PluginInfo Info{PluginInfoSize,D2RL_PLUGIN_ABI_VERSION,"workshop-paragon","Workshop Paragon","0.2.3","Workshop","Independent per-character Paragon. Solo test starts at level 70.",PluginFlags::Client|PluginFlags::NativeHooks|PluginFlags::ModScopedOnly};
D2RL_PLUGIN_EXPORT const PluginInfo* D2RLoaderGetPluginInfo()noexcept{return &Info;}
D2RL_PLUGIN_EXPORT bool D2RLoaderLoadPlugin(const PluginContext* context)noexcept{
 C=context;if(!C||!C->GetApi())return false;
 if(!MatchesFile(GetModuleHandleW(L"D2RCore.dll"),"ee2ad5b74b4c2bd2bb76b7dbcf3a6c24e7bb5bad005987995655ccd8e4517d2a")||!MatchesFile(reinterpret_cast<HMODULE>(C->exeBase),"ebca4731f2a9e0115b50efe397b0c4028c40d1f0da9f4d75905c0350ce2d12a5")){C->LogError("Paragon requires the audited Loader/Core 1.4.0 build.");return false;}
 try{
  if(!Service(&StatsApi)||!Service(&ThreadsApi)||!Service(&WidgetsApi)||!Service(&PanelsApi)||!Service(&OverlayApi)||!Service(&InventoryApi)||!Service(&ItemApi))return false;
  const LifecycleService* life=nullptr;const ResourceService* resource=nullptr;const SharedEventService* shared=nullptr;const InputService* input=nullptr;
  if(!Service(&life)||!Service(&resource)||!Service(&shared)||!Service(&input)||!WorkshopPlayer::Install(C))return false;
  auto guard=[&](uint64_t r,const auto& bytes){return C->api->checkExpectedBytes(C,r,bytes,sizeof(bytes));};
  constexpr unsigned char playerData[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9};
  constexpr unsigned char find[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
  if(!guard(CurseNative::GameRva,CurseNative::GameBytes)||!guard(0x34b240,playerData)||!guard(0x48fe80,find)||!guard(CurseNative::OwnerRva,CurseNative::OwnerBytes)||!guard(CurseNative::MinionOwnerRva,CurseNative::MinionOwnerBytes)||!guard(CurseNative::MinionOwnerTailRva,CurseNative::MinionOwnerTailBytes))return false;
  GetGame=reinterpret_cast<UnitFn>(C->exeBase+CurseNative::GameRva);GetPlayerData=reinterpret_cast<UnitFn>(C->exeBase+0x34b240);Find=reinterpret_cast<FindFn>(C->exeBase+0x48fe80);GetOwner=reinterpret_cast<OwnerFn>(C->exeBase+CurseNative::OwnerRva);GetMinionOwner=reinterpret_cast<UnitFn>(C->exeBase+CurseNative::MinionOwnerRva);
  for(auto id:StatIds){Stats::StatRule rule{.structSize=Stats::StatRuleSize,.statId=id,.unitMask=Stats::RulePlayers|Stats::RuleMonsters,.callback=Rule};Stats::RuleHandle h=0;if(StatsApi->registerStatRule(C,&rule,&h)!=Stats::Result::Success)return false;}
  Resources::ResourceRegistration res{.structSize=Resources::ResourceRegistrationSize,.path="data/global/ui/layouts/workshop-paragon/Paragonhd.json",.bytes=ParagonLayout,.byteCount=sizeof(ParagonLayout)-1};Resources::RegistrationHandle rh=0;if(resource->registerResource(C,&res,&rh)!=Resources::Result::Success)return false;
  Panels::PanelRegistration reg{.structSize=Panels::PanelRegistrationSize,.flags=Panels::PanelFlags::CloseOnEscape,.localId="Paragon"};if(PanelsApi->registerPanel(C,&reg,&Panel)!=Panels::Result::Success)return false;
  for(auto kind:{Lifecycle::GameplayEventKind::GameJoined,Lifecycle::GameplayEventKind::GameLeft,Lifecycle::GameplayEventKind::LocalPlayerReady,Lifecycle::GameplayEventKind::TownChanged}){Lifecycle::GameplayEventListener l{.structSize=Lifecycle::GameplayEventListenerSize,.kind=kind,.callback=Session};Lifecycle::ListenerHandle h=0;if(life->registerGameplayEventListener(C,&l,&h)!=Lifecycle::Result::Success)return false;}
  Lifecycle::MonsterDeathListener death{.structSize=Lifecycle::MonsterDeathListenerSize,.callback=Death};Lifecycle::ListenerHandle dh=0;if(life->registerMonsterDeathListener(C,&death,&dh)!=Lifecycle::Result::Success)return false;
  SharedEvents::UiMessageListener messages{.structSize=SharedEvents::UiMessageListenerSize,.callback=Message};SharedEvents::ListenerHandle mh=0;if(shared->registerUiMessageListener(C,&messages,&mh)!=SharedEvents::Result::Success)return false;
  Input::ActionRegistration action{.structSize=Input::ActionRegistrationSize,.logicalId="open-paragon",.displayName="Workshop Paragon",.category="Workshop",.defaultPrimary={Input::Key::F12,Input::Modifier::Control},.callback=Open};Input::ActionHandle ah=0;if(input->registerAction(C,&action,&ah)!=Input::Result::Success)return false;
  Overlay::CallbackRegistration frame{.structSize=Overlay::CallbackRegistrationSize,.callback=Frame};Overlay::CallbackHandle fh=0;if(OverlayApi->registerFrameCallback(C,&frame,&fh)!=Overlay::Result::Success)return false;
  C->LogInfo("Paragon 0.2.3 ready: solo test, level 70, independent monster XP, Ctrl+F12. Deferred native access and filtered storage units.");return true;
 }catch(...){C->LogError("Paragon initialization failed.");return false;}
}
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin()noexcept{Active=false;try{Flush();}catch(...){};}


// Optional combat bridge: primitive identifiers/bonuses only, no borrowed pointers.
extern "C" __declspec(dllexport) int __cdecl WorkshopParagonBonusV1(unsigned playerId,unsigned index)noexcept{
 if(index>=Paragon::Count||!Active.load()||!Solo.load()||playerId!=WorkshopPlayer::Id.load())return 0;
 try{std::lock_guard<std::mutex> l(StateMutex);return Loaded&&CharacterLevel>=Paragon::StartLevel?Paragon::Bonus(State,index):0;}catch(...){return 0;}
}
