#pragma once
#include "ailment_cast.h"
#include "ailment_rules.h"
#include "ailment_spells.h"
#include "../ailment_stats.h"
namespace Ailments {
inline int bonus(void* u,int index){
 return AilmentStats::value(index,Ramp::GetUnit(u,AilmentStats::stat,AilmentStats::layers[index/2]));
}
struct Flight {unsigned id=~0u;int cls=0;Tag tag{};};
inline std::array<Flight,16384> flights{};
inline thread_local std::array<Tag,16> tickSource{};
inline thread_local unsigned tickDepth=0;
// Only this exact synthetic packet lacks the engine's normal HP subtraction.
// Native hits nested inside its callbacks have their own damage application.
struct SecondaryHit {void* packet;Reaction reaction;};
inline thread_local SecondaryHit* secondary=nullptr;
inline unsigned session=~0u,last=0;
inline void* game=nullptr;
inline bool ready(void* g);
inline Tag shot(void* m) noexcept {
 if(!m||*static_cast<unsigned*>(m)!=3)return {};
 auto id=Barbarian::Id(m);
 const auto& f=flights[id%flights.size()];
 return f.id==id&&f.cls==static_cast<int*>(m)[1]?f.tag:Tag{};
}
inline bool indirect() noexcept {
 return secondary||PoeMythicals::ExtraSpawn||PoeMythicals::ReturnSpawn||AuraBuffs::ItemCall||Evolved::sending||LeagueEffects::Depth;
}
inline Tag current(void* attacker=nullptr) noexcept {
 if(indirect())return {};
 if(custom.skill&&Curses::ProcDepth==1)return custom;
 if(Curses::ProcDepth||PoeMythicals::CastDepth>1||(PoeMythicals::CastDepth&&!manual.skill))return {};
 // The loader may supply the missile itself outside a tick callback.
 // A different missile in flight must never lend its tag to this one.
 if(attacker&&*static_cast<unsigned*>(attacker)==3)return shot(attacker);
 if(Amazon::CurrentHitMissile)return shot(Amazon::CurrentHitMissile);
 if(tickDepth)return tickDepth<=tickSource.size()?tickSource[tickDepth-1]:Tag{};
 return manual;
}
inline void begin(void* g,void* u,int id,int level) noexcept {
 manual={};
 if(!g||level<=0||!Curses::Player(u)||!spell(id)||secondary||Curses::ProcDepth||PoeMythicals::ExtraSpawn||PoeMythicals::ReturnSpawn||
    Amazon::CurrentHitMissile||tickDepth||AuraBuffs::ItemCall||Evolved::sending||LeagueEffects::Depth||!ready(g))return;
 int used=Barbarian::UsedSkill(u);
 if(used==id||(!used&&static_cast<unsigned*>(u)[3]==Evolved::castMode(id)))manual={Barbarian::Id(u),id};
}
inline void created(void* g,void* raw,void* m) noexcept {
 auto p=static_cast<Pulse::Params*>(raw);
 if(!m||!p||!g||!ready(g))return;
 const unsigned id=Barbarian::Id(m);
 auto& f=flights[id%flights.size()];
 auto parent=current();
 f={id,p->missile,{}};
 if(!p->owner||custom.skill||missileSkill(p->missile)<0)return;
 if(!parent.skill&&!tickDepth&&!Amazon::CurrentHitMissile&&!PoeMythicals::CastDepth&&!Curses::ProcDepth&&!indirect()){
  // Delayed splits (Orb bolts, Blizzard shards and Chain Lightning)
  // can be created after the callback for the parent has returned.
  parent=shot(p->owner);
  if(!parent.skill&&Curses::Player(p->owner)&&p->origin&&p->origin!=p->owner)parent=shot(p->origin);
  if(!parent.skill&&Curses::Player(p->owner)&&(!p->origin||p->origin==p->owner)&&p->level>0){
   int id=p->skill>0?p->skill:missileSkill(p->missile);
   if(directRoot(id,p->missile)){
    int used=Barbarian::UsedSkill(p->owner);
    if(used==id||(p->skill==id&&!used&&static_cast<unsigned*>(p->owner)[3]==Evolved::castMode(id)))parent={Barbarian::Id(p->owner),id};
   }
  }
 }
 if(!parent.skill||(p->skill>0&&p->skill!=parent.skill))return;
 // Do not guess from the selected skill at impact. A parent hit or ground
 // tick may spawn children after the player has switched to another action.
 if(Curses::Player(p->owner)){
  if(Barbarian::Id(p->owner)!=parent.owner)return;
 }else{
  auto owner=shot(p->owner);
  if(owner.owner!=parent.owner||owner.skill!=parent.skill)return;
 }
 // A native hit can create unrelated missiles, including weapon procs with
 // no skill ID. Neither timing nor a copied skill ID is proof of origin.
 // Shared lingering fire (240) has no unique mapping and is excluded too.
 if(missileSkill(p->missile)!=parent.skill)return;
 switch(p->missile){
  case 455:case 861:case 874: // boulder trail, Comet and Doomfall patches
  case 695:case 716:         // Flame Wave fire makers
   return;
 }
 f.tag=parent;
}
inline void beforeTick(void* g,void* m) noexcept {
 if(!g||!ready(g))return;
 if(tickDepth<tickSource.size())tickSource[tickDepth]=shot(m);
 ++tickDepth;
}
inline void finishTick() noexcept {if(tickDepth)--tickDepth;}

// Some pure poison clouds only install a poison list. Observe the native
// query and require a new or changed negative rate/expiry before rolling.
struct Probe {
 unsigned id,cls,frame;Tag tag;int rate;unsigned end;int packetFirst;
};
inline std::array<Probe,512> probes{};
inline unsigned probeCount=0;
inline int rate(void* list){return list?amount(-std::int64_t(Curses::Read(game,list,74))):0;}
inline void recordPoison(void* unit,void* list,Tag tag,int packetRate=0) noexcept {
 if(!tag.skill||!game||!WorkshopPlayer::Current(session)||!Curses::Monster(unit))return;
 auto s=spell(tag.skill);
 if(!s||s->kind!=Poison)return;
 unsigned id=Barbarian::Id(unit),now=Ramp::Frame(game);
 for(unsigned i=probeCount;i;--i){
  auto& p=probes[i-1];
  if(p.frame!=now)break;
  // Keep the first snapshot. A subsequent packet must not turn a rejected
  // application into a successful roll against an unchanged poison list.
  if(p.id==id&&p.cls==static_cast<unsigned*>(unit)[1]&&p.tag.owner==tag.owner&&p.tag.skill==tag.skill)return;
 }
 if(probeCount<probes.size())probes[probeCount++]={id,static_cast<unsigned*>(unit)[1],now,tag,rate(list),Ramp::ExpireFrame(list),packetRate};
}
inline void observePoison(void* unit,void* list) noexcept {recordPoison(unit,list,current());}
}
