#pragma once
#include "council_rules.h"
#include "evolution_loot.h"
namespace Council {
inline int indexOf(void* u){
 if(!u||!Curses::Monster(u))return -1;
 int i=static_cast<int*>(u)[1]-Knight;
 return unsigned(i)<3&&state.bosses[i].id==Barbarian::Id(u)?i:-1;
}
inline void* find(unsigned id,int cls){
 auto* u=id?Curses::Find(state.game,1,id):nullptr;
 return SC2League::Same(u,cls)&&Arena::Level(u)==Area?u:nullptr;
}
inline void* living(unsigned id,int cls){
 auto* u=find(id,cls);return u&&MonsterRuntime::Living(u)?u:nullptr;
}
inline void* lord(int i){auto& m=state.bosses[i];return m.alive()?living(m.id,Knight+i):nullptr;}
}
#include "council_visuals.h"
namespace Council {
inline bool noRegen(void* g,void* u){return g==state.game&&indexOf(u)>=0;}
inline bool inactiveLord(int i){
 return !state.active||!state.ready||!state.bosses[i].alive()||(i==1&&state.dig);
}
inline bool protectedLord(int i){
 // The opening shield blocks incoming damage only. Native attacks keep their cadence.
 return inactiveLord(i)||Ramp::Frame(state.game)<state.openingUntil;
}
inline bool block(void* g,void* u,void* packet){
 if(!g||state.game!=g)return false;
 int i=indexOf(u);
 if(i<0||!protectedLord(i))return false;
 if(packet){AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);}
 return true;
}
inline void incoming(void* g,void* a,void* v,void* packet){
 if(g!=state.game||!packet)return;
 int src=indexOf(a),i=indexOf(v);
 if(src>=0&&!Domain::strike){
  if(inactiveLord(src)){
   AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);return;
  }
  // Kel's private Vampire ice bolt comes from the native AI. The other
  // frost hits use Domain::strike and already carry their new flat damage.
  int cold=0;
  if(src==2)std::memcpy(&cold,static_cast<unsigned char*>(packet)+0x2c,4);
  if(cold>0)AuraFeatures::ScaleResolvedDamage(packet,5,4);
  if(state.bonus())AuraFeatures::ScaleResolvedDamage(packet,100+state.bonus(),100);
 }
 if(i<0||block(g,v,packet))return;
 auto& m=state.bosses[i];
 auto bytes=static_cast<unsigned char*>(packet);
 int total=0;std::memcpy(&total,bytes+0x134,4);
 if(total<=0)return;
 int allowed=std::min(state.taken(i,total),m.hp);
 Ramp::SetUnit(v,6,m.hp,0);
 m.hp-=allowed;
 if(!m.hp){m.lethal=true;m.killFrame=state.last;bytes[4]|=2;}
 else Domain::clearFatal(packet);
 AuraFeatures::ScaleResolvedDamage(packet,allowed,total);
}
inline void after(void* g,void* a,void* v,void* packet){
 if(g!=state.game||!packet||!state.active||!a||!v)return;
 int damage=0;std::memcpy(&damage,static_cast<unsigned char*>(packet)+0x134,4);
 if(damage<=0)return;
 if(SC2League::Same(a,Guard)&&MonsterRuntime::Living(a)&&Arena::Level(a)==Area){
  WC3::Heal(a,Ramp::GetUnit(a,7,0)/20);
 }
 if(indexOf(v)>=0&&indexOf(v)!=2&&state.bosses[2].alive()&&MonsterRuntime::Opponent(a)){
  unsigned char flags=static_cast<unsigned char*>(packet)[4];
  if((flags&1)&&!(flags&32))WC3::Slow(v,a);
 }
}
inline void death(void* g,unsigned id,int cls){
 if(g!=state.game||!state.entered)return;
 if(cls>=Knight&&cls<=Lich){
  auto& m=state.bosses[cls-Knight];
  if(id&&m.id==id){
   if(!m.lethal&&protectedLord(cls-Knight)){m.id=0;return;}
   m.dead=m.lethal=true;m.hp=0;
  }
 }else if(cls>=Necropolis&&cls<=Slaughter){
  for(auto& site:state.sites)if(site.id==id&&site.cls==cls)site.spent=true;
 }else if(cls==Guard){
  for(auto& guard:state.adds)if(guard.id==id)guard.sacrificed=true;
 }
}
// Three successive private class TCs, then a charm-only TC. Relative indexing
// avoids confusion between text row numbers and the packed runtime index.
inline bool loot(void* g,void* u,void* killer,unsigned short tc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f){
 if(!u||g!=state.game||!Curses::Monster(u))return false;
 int cls=static_cast<int*>(u)[1];
 if(cls==Guard||(cls>=Necropolis&&cls<=Slaughter))return true;
 if(cls<Knight||cls>Lich)return false;
 int i=indexOf(u);
 if(i<0||!MonsterRuntime::OriginalDrop)return true;
 auto& m=state.bosses[i];
 if(m.paid||!m.id)return true;
 // A native death can drop before the death notification and without
 // passing through incoming(). A live or protected member never qualifies.
 if(!m.lethal){
  if(!state.entered||protectedLord(i)||MonsterRuntime::Living(u))return true;
  m.hp=0;m.lethal=true;m.killFrame=state.last;
 }
 m.paid=true;
 bool last=!state.awarded&&std::all_of(state.bosses.begin(),state.bosses.end(),[](auto& q){return q.paid;});
 if(last)state.awarded=true;
 MonsterRuntime::OriginalDrop(g,u,killer,tc,a,b,c,d,e,f);
 // The extra charm is a ground reward like the Essence. Only the base
 // roll may fill the native caller's output item array and counter.
 if(last)MonsterRuntime::OriginalDrop(g,u,killer,static_cast<unsigned short>(tc+3-i),a,b,c,0,0,f);
 EvolutionLoot::Drop(EvolutionLoot::Knight+i,g,u,killer,tc,a,b,c,d,e,f,last);
 if(Ramp::Log){
  char msg[100];std::snprintf(msg,sizeof msg,"Council: class=%d TC=%u final=%d",cls,unsigned(tc),int(last));Ramp::Log(msg);
 }
 return true;
}
inline void tail(Effect kind,Point from,Point to,float r,unsigned duration){
 if(state.tails.size()<90)state.tails.push_back({kind,from,to,r,state.n,state.n+duration});
}
inline void* spawn(void* player,Point at,int cls,bool experience){
 if(!clear(at))return nullptr;
 auto* room=League::RoomAt(SoulHarvest::Room(player),at.x,at.y);
 if(!room||League::RoomArea(room)!=Area)return nullptr;
 auto* u=MonsterRuntime::Spawn(state.game,room,at.x,at.y,cls,1,-1,0);
 if(!u)return nullptr;
 if(Arena::Level(u)!=Area||arena(pos(u))!=arena(at)){
  Domain::f.remnants.push_back({Barbarian::Id(u),cls,state.last});return nullptr;
 }
 bool boss=cls>=Knight&&cls<=Lich,building=cls>=Necropolis&&cls<=Slaughter;
 int weight=building?2900:cls==WC3::Abomination?650:cls==WC3::Ghoul?90:135;
 SC2League::Event ev{};ev.area=Area;ev.level=120;
 SC2League::Balance(u,ev,weight,building?0:boss?220:cls==WC3::Abomination?175:95);
 int diff=std::clamp(int(static_cast<unsigned char*>(state.game)[0x104]),0,2);
 int xp=int(std::min<int64_t>(0x7fffffff,int64_t(League::LevelCurve[diff][120][2])*(boss?84:building?32:2)));
 Ramp::SetUnit(u,12,120,0);Ramp::SetUnit(u,13,experience?(boss?xp:xp/2):0,0);
 Ramp::SetUnit(u,74,0,0);
 if(boss||cls==Guard){
  int value=boss?maxHP[cls-Knight]:BossEvent::life(180000*256);
  Ramp::SetUnit(u,7,value,0);Ramp::SetUnit(u,6,boss?state.bosses[cls-Knight].hp:value,0);
  // Each new native unit gets its rates once, including a replacement
  // after room streaming. Returning to the arena reuses existing units.
  if(boss)BossEvent::haste(u);
  else Ramp::SetUnit(u,68,BossEvent::faster(75),0);
 }
 if(!building&&Assassin::SetTarget&&inside(pos(player),at,40))Assassin::SetTarget(u,player);
 return u;
}
inline void shoot(void* unit,void* player){
 auto q=pos(unit);
 state.shots.push_back({Barbarian::Id(unit),static_cast<int*>(unit)[1],q,q,pos(player),state.n});
}
inline void populate(void* player){
 Point at=pos(player);int budget=28;
 for(auto& site:state.sites){
  if(site.spent||!inside(at,site.at,62))continue;
  auto* u=living(site.id,site.cls);
  if(!u){
   if(site.id||!budget)continue;
   --budget;
   for(int i=0;i<5&&!u;i++)u=spawn(player,i?safe(polar(site.at,3,turn*i/4),false):site.at,site.cls,true);
   if(!u)continue;
   if(site.cls<Necropolis){site.spent=true;continue;}
   site.id=Barbarian::Id(u);site.next=site.cadence.next(state.n,0,site.cls==Tower?45:site.cls==Slaughter?375:250);
  }
  if(state.n<site.next||!inside(at,site.at,44))continue;
  if(site.cls==Tower){shoot(u,player);site.next=site.cadence.next(state.n,site.next,60);continue;}
  bool factory=site.cls==Slaughter;
  site.next=site.cadence.next(state.n,site.next,factory?375:250);
  // Back-pressure after three surviving waves, with room for new spawns after kills.
  auto& units=site.reinforcements;
  units.erase(std::remove_if(units.begin(),units.end(),[](auto& t){return !living(t.first,t.second);}),units.end());
  unsigned wave=factory?1:4;
  if(units.size()>=3*wave)continue;
  tail(Reinforcement,site.at,{},7,22);
  for(unsigned j=0;j<wave&&units.size()<3*wave;++j){
   int cls=factory?WC3::Abomination:j==3?WC3::CryptFiend:WC3::Ghoul;
   for(int k=0;k<4;++k){
    auto pt=safe(polar(site.at,7+float(k),roll(360)*turn/360),false);
    if(auto* mob=spawn(player,pt,cls,false)){units.emplace_back(Barbarian::Id(mob),cls);break;}
   }
  }
 }
}
inline void move(void* u,Point dest){
 auto* room=League::RoomAt(SoulHarvest::Room(u),dest.x,dest.y);
 if(room&&League::RoomArea(room)==Area&&clear(dest))SC2Ground::Relocate(u,dest.x,dest.y);
}
// As with the Swarm gate, only cross to a loaded room on the other side.
inline void playerHop(void* p,Point dest){
 if(!Amazon::Relocate||!clear(dest))return;
 auto* room=League::RoomAt(SoulHarvest::Room(p),dest.x,dest.y);
 if(room&&League::RoomArea(room)==Area)Amazon::Relocate(state.game,p,nullptr,dest.x,dest.y,0,0);
}
inline void portal(void* p){
 bool returning=state.active;
 if(returning&&!state.awarded)return;
 auto q=returning?exitPad:gate;
 if(!inside(pos(p),q,68))return;
 auto& id=state.portals[returning?1:0];
 if(League::Allocate&&(!id||!Curses::Find(state.game,2,id))){
  auto* room=League::RoomAt(SoulHarvest::Room(p),q.x,q.y);
  if(room&&League::RoomArea(room)==Area)
   if(auto* o=League::Allocate(2,returning?595:594,q.x,q.y,state.game,room,1,2,0,nullptr))id=Barbarian::Id(o);
 }
 if(state.last<state.cooldown||!inside(pos(p),q,4))return;
 playerHop(p,returning?back:landing);
 if(arena(pos(p))!=returning)state.cooldown=state.last+25;
}
#include "council_combat.h"
}
