#pragma once
#include "death_recap_engine.h"
#include <mutex>
namespace DeathRecap {
struct Player {unsigned id=~0u;History history{};bool dead=false;unsigned hints=0;std::uint64_t hintUntil=0;Totals frozen{};int sampledHp=-1;std::uint64_t sampledRecorded=0;};
inline std::array<Player,16> Players{};
struct View {unsigned id=~0u;bool dead=false;std::uint64_t hintUntil=0;Totals damage{};};
inline std::array<View,16> Views{};inline std::mutex Mutex;
inline void* Game=nullptr;inline unsigned Last=0;
inline const D2RL::OverlayService* Overlay=nullptr;
inline D2RL::Overlay::CallbackHandle Handle=0;
inline void Reset(void* game){unsigned now=Ramp::Frame(game);if(Game!=game||now<Last){Game=game;Players={};std::lock_guard<std::mutex> l(Mutex);Views={};}Last=now;}
inline bool Dying(void*);
inline Player* Find(void* unit){if(!Curses::Player(unit))return nullptr;unsigned id=Barbarian::Id(unit);for(auto& p:Players)if(p.id==id)return &p;if(Dying(unit))return nullptr;for(auto& p:Players)if(p.id==~0u){p.id=id;return &p;}return nullptr;}
inline bool Dying(void* u){if(!u)return false;unsigned mode=static_cast<unsigned*>(u)[3];return mode==0||mode==17||Ramp::GetUnit(u,6,0)<=0;}
inline void Publish(Player& p){std::lock_guard<std::mutex> l(Mutex);Views[&p-Players.data()]={p.id,p.dead,p.hintUntil,p.dead?p.frozen:p.history.total(Last)};}
inline void Freeze(Player& p){if(!p.dead){p.frozen=p.history.total(Last);p.dead=true;p.hintUntil=0;Publish(p);if(Ramp::Log){char line[160];std::snprintf(line,sizeof(line),"Death recap frozen: player=%u frame=%u recorded256=%llu",p.id,Last,static_cast<unsigned long long>(p.history.recorded));Ramp::Log(line);}}}
inline DamageWatch::Observation Begin(void* game,void* unit,void* packet,bool periodic){
 DamageWatch::Observation o;if(!game||!Curses::Player(unit))return o;
 Reset(game);auto p=Find(unit);if(!p)return o;
 o.hp=std::max(0,Ramp::GetUnit(unit,6,0));if(!o.hp)return o;
 if(p->dead){if(Dying(unit))return o;p->history={};p->dead=false;p->frozen={};p->sampledHp=o.hp;p->sampledRecorded=0;Publish(*p);}
 if(p->sampledHp<0){p->sampledHp=o.hp;p->sampledRecorded=p->history.recorded;}
 o.valid=true;o.recorded=p->history.recorded;
 if(periodic){
  if(Ramp::OriginalList&&Ramp::Get)for(auto pair:{std::pair<int,int>{2,5},{9,5},{19,5},{115,6},{62,7}})
   if(void* list=Ramp::OriginalList(unit,pair.first))o.weights[pair.second]+=std::max<std::int64_t>(0,-std::int64_t(Ramp::Get(Ramp::Version(game),list,74,0)));
 }else if(packet&&packet==Domain::activeBurn){o.weights[6]=1;
 }else if(packet){
  constexpr unsigned offsets[]={0x18,0x20,0x2c,0x24,0x30};
  for(unsigned i=0;i<5;++i){int n=0;std::memcpy(&n,static_cast<unsigned char*>(packet)+offsets[i],4);o.weights[i]=std::max(0,n);}
 }
 return o;
}
inline void End(void* game,void* unit,const DamageWatch::Observation& o){
 if(!o.valid||Game!=game)return;auto p=Find(unit);if(!p)return;
 int hp=std::max(0,Ramp::GetUnit(unit,6,0));
 // Inner damage callbacks have already recorded their loss: never count it twice.
 auto nested=p->history.recorded-o.recorded;
 std::int64_t loss=std::int64_t(o.hp)-hp-std::int64_t(nested);
 p->history.add(Ramp::Frame(game),loss,o.weights);
 Last=Ramp::Frame(game);Publish(*p);
 if(Dying(unit)){Last=Ramp::Frame(game);if(p->dead){p->frozen=p->history.total(Last);Publish(*p);}else Freeze(*p);}
}
inline bool HasSigil(void* u){
 if(!LeagueStorage::Inventory||!LeagueStorage::First||!LeagueStorage::Next||!LeagueStorage::Code)return true;
 auto inv=LeagueStorage::Inventory(u);if(!inv)return false;unsigned n=0;
 for(void* item=LeagueStorage::First(inv);item&&n++<4096;item=LeagueStorage::Next(item))if(LeagueStorage::Code(item)==D2RL::Items::MakeItemCode("Wsig"))return true;
 return false;
}
inline void Sample(Player& p,void* u){
 int hp=std::max(0,Ramp::GetUnit(u,6,0));
 if(!p.dead&&p.sampledHp>=0){auto observed=p.history.recorded-p.sampledRecorded;p.history.add(Last,std::int64_t(p.sampledHp)-hp-std::int64_t(observed),{});}
 p.sampledHp=hp;p.sampledRecorded=p.history.recorded;
}
inline void Frame(void* game){if(!game)return;Reset(game);
 AuraFeatures::Units(game,0,[&](void* u){if(!Curses::Player(u))return;auto p=Find(u);if(!p)return;
  Sample(*p,u);if(Dying(u)){Freeze(*p);return;}
  if(p->dead){p->history={};p->dead=false;p->frozen={};p->sampledHp=std::max(0,Ramp::GetUnit(u,6,0));p->sampledRecorded=0;}
  int level=Ramp::GetUnit(u,12,0);bool eligible=HintEligible(level,HasSigil(u));
  if(eligible&&!(p->hints&(1u<<level))){p->hints|=1u<<level;p->hintUntil=GetTickCount64()+10000;}
  if(!eligible)p->hintUntil=0;Publish(*p);
 });
}
inline void __cdecl Draw(const D2RL::PluginContext* c,const D2RL::Overlay::Frame* f,void*)noexcept{
 try{
  if(!f||!Overlay||!LeagueStorage::LocalPlayer)return;void* local=LeagueStorage::LocalPlayer();if(!Curses::Player(local))return;
  View v;{std::lock_guard<std::mutex> l(Mutex);for(const auto& x:Views)if(x.id==Barbarian::Id(local)){v=x;break;}}
  static bool showing=false;bool show=Dying(local)&&v.id!=~0u;
  if(show&&!showing&&c)c->LogInfo("Death recap drawing on client death screen");showing=show;
  namespace O=D2RL::Overlay;float scale=std::min(f->screenWidth/1600.f,f->screenHeight/900.f);
  auto text=[&](float x,float y,const char* message,float size,O::Color color){O::TextRequest r{.structSize=O::TextRequestSize,.canvas=f->canvas,.position={x,y},.color=color,.textSize=size*scale,.text=message,.textLength=unsigned(std::strlen(message))};Overlay->drawText(c,&r);};
  auto rect=[&](float x,float y,float w,float h){O::FilledRectangleRequest r{.structSize=O::FilledRectangleRequestSize,.canvas=f->canvas,.rect={x,y,x+w,y+h},.color={.025f,.02f,.035f,.93f},.rounding=6*scale};Overlay->drawFilledRectangle(c,&r);};
  if(Dying(local)&&v.id!=~0u){
   // Only accompany the local player's native death screen, never inventory/town UI.
   // The client can enter its death screen before the server publishes the final snapshot.
   float x=f->screenWidth*.67f,y=f->screenHeight*.24f,w=450*scale;
   rect(x,y,w,360*scale);text(x+18*scale,y+18*scale,"Damage taken - last 5 seconds",22,{.92f,.79f,.43f,1});
   const char* names[]={"Physical","Fire","Cold","Lightning","Magic","Poison","Burn","Bleed / Open Wounds","Other"};
   std::int64_t sum=0;char line[120];
   for(unsigned i=0;i<Types;++i){sum+=v.damage[i];std::snprintf(line,sizeof(line),"%s: %.1f",names[i],v.damage[i]/256.0);text(x+18*scale,y+(58+27*i)*scale,line,19,{.9f,.9f,.94f,1});}
   std::snprintf(line,sizeof(line),"Total: %.1f",sum/256.0);text(x+18*scale,y+315*scale,line,21,{.92f,.79f,.43f,1});
  }else if(v.hintUntil>GetTickCount64()){
   float x=(f->screenWidth-530*scale)/2,y=80*scale;rect(x,y,530*scale,50*scale);text(x+20*scale,y+13*scale,"press f9 to open your skilltree",24,{.92f,.79f,.43f,1});
  }
 }catch(...){}
}
inline Ramp::RegenFn OriginalPlayerRegen=nullptr;
inline void __fastcall PlayerRegen(void* game,void* unit,int a,int b){
 auto watch=Begin(game,unit,nullptr,true);
 OriginalPlayerRegen(game,unit,a,b); // Native code owns the sole successor event.
 End(game,unit,watch);
}
inline bool Install(const D2RL::PluginContext* c){
 if(c->QueryService(&Overlay)!=D2RL::ServiceQueryResult::Success)return false;
 D2RL::Overlay::CallbackRegistration draw{.structSize=D2RL::Overlay::CallbackRegistrationSize,.phase=D2RL::Overlay::Phase::AfterGameUi,.callback=Draw};
 if(Overlay->registerFrameCallback(c,&draw,&Handle)!=D2RL::Overlay::Result::Success)return false;
 // Build 93847 player StatRegen (distinct from monster StatRegen at 0x448c00).
 // Prologue verified against the unpacked player-code disassembly.
 const unsigned char expected[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x48,0x83,0xec,0x40,0x41,0x8b,0xc1};
 D2RL::InlineHookRegistration hook{};hook.registrationSize=sizeof(hook);hook.rva=0x42e600;
 hook.expected=expected;hook.expectedSize=sizeof(expected);hook.target=reinterpret_cast<void*>(PlayerRegen);hook.original=reinterpret_cast<void**>(&OriginalPlayerRegen);
 if(!c->api->installInlineHook(c,&hook)){c->LogError("Death recap: player regeneration signature/hook failed");return false;}
 DamageWatch::Begin=Begin;DamageWatch::End=End;c->LogInfo("Death recap enabled: 125-frame damage window, direct HP loss and periodic damage; level 1-5 Sigil hint.");return true;
}
}




