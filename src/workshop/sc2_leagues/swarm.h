#pragma once
#include <unordered_map>
#include "swarm_rules.h"
#include "swarm_visuals.h"
#include "evolution_loot.h"
namespace Swarm {
inline bool unit(void* u,int cls){return SC2League::Same(u,cls);}
inline void* find(unsigned id,int cls){
 if(!id)return nullptr;
 auto* u=Curses::Find(h.game,1,id);
 return unit(u,cls)&&Arena::Level(u)==Area?u:nullptr;
}
inline void* living(unsigned id,int cls){
 auto* u=find(id,cls);return u&&MonsterRuntime::Living(u)?u:nullptr;
}
inline bool protectedUltra(void* u){
 if(!unit(u,Ultra))return false;
 for(auto& a:h.army)if(a.permanent&&a.id==Barbarian::Id(u))return true;
 return false;
}
inline void syncLife(void* b){
 int mx=h.evo.maximum();
 if(h.opening())h.evo.life=mx;
 Domain::syncLife(b,mx,h.evo.life);
}
inline bool block(void* g,void* u,void* pkt){
 if(h.game!=g||(!protectedUltra(u)&&!(unit(u,Queen)&&(h.shield()||h.paused||!h.arena||h.boss!=Barbarian::Id(u)))))return false;
 if(h.opening()&&unit(u,Queen)&&h.boss==Barbarian::Id(u)&&!h.lethal)syncLife(u);
 if(pkt){AuraFeatures::ScaleResolvedDamage(pkt,0,1);Domain::clearFatal(pkt);}
 return true;
}
inline void limit(void* g,void* u,void* packet){
 if(!unit(u,Queen)||!packet||g!=h.game||block(g,u,packet))return;
 auto* bytes=static_cast<unsigned char*>(packet);
 int total=0;std::memcpy(&total,bytes+0x134,4);if(total<=0)return;
 Ramp::SetUnit(u,6,h.evo.life,0);
 int allowed=h.damage(total);
 if(h.lethal)bytes[4]|=2;else Domain::clearFatal(packet);
 if(allowed<total)AuraFeatures::ScaleResolvedDamage(packet,allowed,total);
 if(allowed>0&&h.evo.mutations()>=1&&h.n>=h.blood&&!h.shield()){
  Point q=pos(u);h.marks.push_back({Blood,q,{},5,h.n,h.n+250});
  h.blood=h.n+100;
 }
}
inline void incoming(void* g,void* a,void* d,void* packet){
 if(!packet||g!=h.game)return;
 if(unit(a,Queen)&&!Domain::strike&&(!h.arena||h.channel()||h.done||h.lethal)){
  AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);return;
 }
 if(unit(a,Queen)&&h.stacks>0&&h.n<h.rage&&!Domain::strike)
  AuraFeatures::ScaleResolvedDamage(packet,100+5*h.stacks,100);
 limit(g,d,packet);
}
struct Power{unsigned active=0,ready=0,regen=0,owner=0,pending=0,killed=0;};
inline std::unordered_map<unsigned,Power> powers;
inline std::unordered_map<unsigned,unsigned> broodUntil;
inline void reset(void* g,unsigned now){
 if(g!=h.game||now<h.last){
  present();powers.clear();broodUntil.clear();h=Hive{};h.game=g;h.seed=unsigned(GetTickCount())|1u;
 }
 h.last=now;
}
inline int cast(void* g,void* u,int level){
 if(!g||!Curses::Player(u)||!MonsterRuntime::Living(u))return 0;
 unsigned now=Ramp::Frame(g);reset(g,now);
 auto& power=powers[Barbarian::Id(u)];
 if(now<power.ready||!Curses::OriginalApply||!Ramp::OriginalList||!Ramp::SetExpiry||!Ramp::Schedule)return 0;
 void* list=Barbarian::Buff(g,u,Ascension,level,AscState,250);
 if(!list)return 0;
 for(int stat:{93,96,105})Curses::Write(g,list,stat,50);
 Curses::Write(g,list,36,25);
 if(SoulHarvest::Refresh)SoulHarvest::Refresh(u);
 power={now+250,now+750,now+25,Barbarian::Id(u)};return 1;
}
inline void after(void* g,void* a,void* d){
 if(!g||g!=h.game||!a||!d)return;

 if(!Curses::Player(a)||!Curses::Monster(d))return;
 auto it=powers.find(Barbarian::Id(a));if(it==powers.end())return;
 auto& power=it->second;
 if(power.active<=Ramp::Frame(g)||!Ramp::OriginalList(a,AscState))return;
 if(Ramp::GetUnit(d,6,0)>0||Barbarian::Id(d)==power.killed)return;
 power.killed=Barbarian::Id(d);
 if(roll(100)<20&&power.pending<10)++power.pending;
}
// Keep the private owner skill through the last pet's native 750-frame lifetime.
inline void powerTick(unsigned now,Power& power){
 if(!power.active)return;
 auto* u=Curses::Find(h.game,0,power.owner);
 if(!u||now>power.active||(now<power.active&&!Ramp::OriginalList(u,AscState))||!MonsterRuntime::Living(u)){power.active=0;power.pending=0;return;}
 if(now>=power.regen){
  int hp=Ramp::GetUnit(u,6,0),mx=Ramp::GetUnit(u,7,0);
  if(hp<mx)Ramp::SetUnit(u,6,int(std::min<int64_t>(mx,int64_t(hp)+int64_t(mx)*3/100)),0);
  power.regen+=25;
 }
 if(power.pending&&SC2Items::NativeSummon&&Druid::SetPrivateSkill){
  --power.pending;
  auto& until=broodUntil[power.owner];
  if(!until)Druid::SetPrivateSkill(u,PrivateLing,1,0,"Primal brood",0);
  until=now+760;
  SC2Items::NativeSummon(h.game,u,PrivateLing,1);
 }
}
inline void buffTick(unsigned now){
 for(auto& owner:powers)powerTick(now,owner.second);
 for(auto i=broodUntil.begin();i!=broodUntil.end();){
  auto* u=Curses::Find(h.game,0,i->first);
  if(u&&now<i->second&&MonsterRuntime::Living(u)){++i;continue;}
  if(u&&Druid::SetPrivateSkill)Druid::SetPrivateSkill(u,PrivateLing,0,0,"Primal brood expiry",0);
  i=broodUntil.erase(i);
 }
}
inline bool canFinishQueen(){
 // Match the lethal-hit gate in Hive::damage, including the first Apocalypse.
 return h.entered&&h.arena&&!h.paused&&!h.shield()&&h.phase==3&&h.apocUsed&&!h.apoc;
}
inline void death(void* g,unsigned id,int cls){
 if(g!=h.game||!h.entered)return;
 for(auto& a:h.army)if(a.id==id&&a.cls==cls)a.id=0;
 for(auto* sites:{&h.sites,&h.pods})for(auto& a:*sites)if(a.id==id&&a.cls==cls&&!a.dead){
  a.dead=true;
  if(a.cls==Tumor)h.evo.gain(-10);
  if(a.cls==Pod)h.evo.gain(-15);
 }
 if(cls==Queen&&id&&id==h.boss&&!h.lethal){
  if(!canFinishQueen()){h.boss=0;return;}
  h.evo.life=0;h.lethal=true;
 }
}
inline bool loot(void* g,void* u,void* killer,unsigned short tc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f){
 if(!u||g!=h.game)return false;
 if(unit(u,Queen)){
  if(h.boss&&h.boss==Barbarian::Id(u)&&!h.paid&&MonsterRuntime::OriginalDrop){
   // Native damage can bypass limit(). MonsterDeath runs after this drop.
   if(!h.lethal){
    if(!canFinishQueen()||MonsterRuntime::Living(u))return true;
    h.evo.life=0;h.lethal=true;
   }
   h.paid=true;MonsterRuntime::OriginalDrop(g,u,killer,tc,a,b,c,d,e,f);
   EvolutionLoot::Drop(EvolutionLoot::Kerrigan,g,u,killer,tc,a,b,c,d,e,f);
   if(Ramp::Log)Ramp::Log("Swarm native Hive reward invoked");
  }
  return true;
 }
 if(unit(u,Tumor)||unit(u,Pod))return true;
 if(unit(u,Nydus)&&Arena::Level(u)==Area){
  int i=0;
  for(auto& s:h.sites)if(s.cls==Nydus){
   if(s.id==Barbarian::Id(u)&&!s.paid&&MonsterRuntime::OriginalDrop){
    s.paid=true;
    int count=SC2League::RewardShare(SC2League::RewardTotal(120),7,i);
    while(count--)MonsterRuntime::OriginalDrop(g,u,killer,static_cast<unsigned short>(tc+SC2League::RewardTier(120)),a,b,c,d,e,f);
    break;
   }++i;
  }
  return true;
 }
 return false;
}
inline void* spawn(void* player,Point at,int cls,bool defender=false){
 if(!clear(at))return nullptr;
 auto* room=League::RoomAt(SoulHarvest::Room(player),at.x,at.y);
 if(!room||League::RoomArea(room)!=Area)return nullptr;
 auto* u=MonsterRuntime::Spawn(h.game,room,at.x,at.y,cls,1,-1,0);
 if(!u)return nullptr;
 if(Arena::Level(u)!=Area||inArena(pos(u))!=inArena(at)){Domain::f.remnants.push_back({Barbarian::Id(u),cls,h.last});return nullptr;}
 SC2League::Event ev{};ev.area=Area;ev.race=1;ev.level=120;
 const bool troop=cls>=Ultra&&cls<=1817;
 int weight=troop?SC2League::LifeWeights[cls-Ultra]:cls==Nydus?2500:cls==Tumor?650:4000;
 int damage=troop?SC2League::DamageWeights[cls-Ultra]:cls==Queen?230:0;
 const bool add=inArena(at)&&cls!=Queen;
 if(add&&cls==Ultra&&Arena::Game==h.game&&MonsterRuntime::Init&&MonsterRuntime::OriginalRoll){
  // Raid expands to every modifier, including Totemic.
  constexpr auto excluded=MonsterModifiers::Bit(MonsterModifiers::Totems)|MonsterModifiers::Bit(MonsterModifiers::Raid);
  if(!Arena::RankWaveMonster(u,2,excluded)&&Ramp::Log)Ramp::Log("Hive elite modifier roll incomplete");
 }
 if(add&&troop)damage=damage*3/2;
 SC2League::Balance(u,ev,weight,damage);
 if(add){
  for(int stat:{7,21,22,23,24,31,19}){
   auto v=Ramp::GetUnit(u,stat,0);
   if(v>0)Ramp::SetUnit(u,stat,int(std::min<int64_t>(0x7fffff00,2LL*v)),0);
  }
  Ramp::SetUnit(u,6,Ramp::GetUnit(u,7,0),0);
 }
 Ramp::SetUnit(u,12,120,0);
 if(!defender&&cls!=Queen)Ramp::SetUnit(u,13,0,0);
 if(!troop)Ramp::SetUnit(u,74,0,0);
 if(cls==Queen)syncLife(u);
 if(troop&&Assassin::SetTarget&&inside(pos(player),at,40))Assassin::SetTarget(u,player);
 return u;
}
inline void addTroop(void* p,Point q,int cls,bool permanent=false){
 if(inArena(q)&&cls==Ultra)permanent=true;
 if(auto* u=spawn(p,q,cls,!inArena(q))){
  h.army.push_back({Barbarian::Id(u),cls,permanent,inArena(q)});
 }
}
inline int brood(void* p,Point at,int count,bool lings=false,bool permanent=false,bool forced=false){
 auto types=SC2League::Composition(1,roll(4));
 int made=0,existing=h.count(inArena(at));
 // Draw without replacement within every nine positions of a Hive wave.
 if(inArena(at)&&!permanent&&!lings){
  types={1,2,3,4,5,6,7,8,9};
  for(unsigned n=unsigned(types.size());n>1;--n)std::swap(types[n-1],types[roll(n)]);
 }
 auto start=roll(unsigned(types.size()));
 for(int i=0;i<count&&i<64;++i){
  if(!permanent&&!forced&&existing+made>=220)break;
  int cls=permanent?Ultra:lings?Ling:SC2League::Units[types[(i+start)%types.size()]];
  // Reserve the arena Ultralisk for the timed invincible elite wave.
  if(!permanent&&inArena(at)&&cls==Ultra)cls=1810;
  for(int j=0;j<(forced?32:5);++j){
   Point q=offset(at,5+roll(7),tau*roll(360)/360.);
   if(inArena(q)!=inArena(at)||!clear(q))continue;
   auto n=h.army.size();addTroop(p,q,cls,permanent);
   if(h.army.size()>n){++made;break;}
  }
 }
 return made;
}
inline void dismiss(UnitRef a){
 if(living(a.id,a.cls))Domain::f.remnants.push_back({a.id,a.cls,h.last});
}
inline void troops(void* p){
 h.army.erase(std::remove_if(h.army.begin(),h.army.end(),[&](UnitRef& a){
  if(!a.id)return true;
  auto* u=find(a.id,a.cls);
  if(!u)return false;
  if(!MonsterRuntime::Living(u))return true;
  if(a.permanent&&Ramp::GetUnit(u,6,0)!=Ramp::GetUnit(u,7,0))Ramp::SetUnit(u,6,Ramp::GetUnit(u,7,0),0);
  auto at=pos(u);bool boost=h.creep(at);
  if(boost&&Ramp::OriginalList&&Curses::OriginalApply&&Ramp::Schedule&&Ramp::SetExpiry&&!Ramp::OriginalList(u,CreepState)){
   if(auto* list=Barbarian::Buff(h.game,u,Ascension,1,CreepState,15)){
    Curses::Write(h.game,list,67,BossEvent::faster(50));Curses::Write(h.game,list,68,BossEvent::faster(30));Curses::Write(h.game,list,105,BossEvent::faster(30));
   }
  }
  if(boost&&h.last%25==0){
   int hp=Ramp::GetUnit(u,6,0),mx=Ramp::GetUnit(u,7,0);
   if(hp<mx)Ramp::SetUnit(u,6,int(std::min<int64_t>(mx,int64_t(hp)+mx/50)),0);
  }
  if(inArena(at)==h.arena&&h.last%25==0&&Assassin::SetTarget&&inside(pos(p),at,46))Assassin::SetTarget(u,p);
  return false;
 }),h.army.end());
}
inline void populate(void* p,std::vector<Anchor>& sites){
 auto at=pos(p);int budget=28;
 for(auto& site:sites){
  if(site.dead||inArena(site.at)!=h.arena)continue;
  if(site.cls>=Ultra&&site.cls<=1817){
   if(!budget||!inside(at,site.at,70))continue;
   --budget;auto n=h.army.size();addTroop(p,site.at,site.cls);site.dead=h.army.size()!=n;continue;
  }
  unsigned tick=h.arena?h.n:h.last;
  auto* u=living(site.id,site.cls);
  if(!u){
   if(!budget||!inside(at,site.at,site.cls==Pod?150:70))continue;
   if(site.id){
    if(!site.missing)site.missing=h.last;
    if(h.last-site.missing<100)continue;
   }
   --budget;
   for(int i=0;i<5&&!u;++i)u=spawn(p,i?offset(site.at,3,i*tau/4):site.at,site.cls,!h.arena);
   if(!u)continue;
   site.id=Barbarian::Id(u);
   if(site.hp>0)Ramp::SetUnit(u,6,site.hp,0);
  }
  site.missing=0;site.hp=Ramp::GetUnit(u,6,0);
  if(site.cls==Tumor||tick<site.next||!inside(at,site.at,site.cls==Pod?150:42))continue;
  int count=site.cls==Pod?7:4;
  if(site.cls==Pod&&h.evo.mutations()>=2)count*=2;
  if(site.cls==Pod||site.waves<6){
   brood(p,site.at,count);++site.waves;site.next=site.cadence.next(tick,site.next,125);
  }
 }
}
inline void portal(void* p){
 auto at=pos(p);unsigned i=h.arena?1:0;Point loc=i?exitPad:gate;
 if(!inside(at,loc,72))return;
 if(League::Allocate&&(!h.portals[i]||!Curses::Find(h.game,2,h.portals[i]))){
  auto* room=League::RoomAt(SoulHarvest::Room(p),loc.x,loc.y);
  if(room&&League::RoomArea(room)==Area)
   if(auto* o=League::Allocate(2,592+i,loc.x,loc.y,h.game,room,1,2,0,nullptr))h.portals[i]=Barbarian::Id(o);
 }
 if(h.last<h.cooldown||!Amazon::Relocate||!inside(at,loc,4))return;
 auto dst=i?gate:exitPad;dst.x+=i?-9:9;
 auto* room=League::RoomAt(SoulHarvest::Room(p),dst.x,dst.y);
 if(!room||League::RoomArea(room)!=Area)return;
 Amazon::Relocate(h.game,p,nullptr,dst.x,dst.y,0,0);
 if(inArena(pos(p))!=h.arena){h.arena=!h.arena;h.cooldown=h.last+25;}
}
inline void debuff(void* p){
 if(!Ramp::OriginalList||!Curses::OriginalApply||!Ramp::Schedule||!Ramp::SetExpiry||Ramp::OriginalList(p,CreepState)||!h.creep(pos(p)))return;
 if(auto* list=Barbarian::Buff(h.game,p,Ascension,1,CreepState,15)){
  Curses::Write(h.game,list,67,-20);Curses::Write(h.game,list,45,-25);
  if(SoulHarvest::Refresh)SoulHarvest::Refresh(p);
 }
}
#include "swarm_combat.h"
}
