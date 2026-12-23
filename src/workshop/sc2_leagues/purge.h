#pragma once
// The Scourge. The native bolt handles aim, travel, walls and first collision.
// Only its registered server missile can start a burn. No unit pointer survives a frame.
namespace Purge {
constexpr unsigned Delay=125,Duration=50;
constexpr int Damage=Throne::purgeLife,PerTick=Damage/Duration;
static_assert(PerTick*Duration==Damage&&Duration==2*Throne::second&&Delay==5*Throne::second);
struct Cast {
 unsigned player=~0u,bolt=~0u,ready=0;
};
struct Burn {unsigned player=~0u,enemy=~0u,cls=0,next=0,left=0;};
inline std::array<Cast,16> casts{};
// A 100-frame flight plus 50 ticks can overlap the next cast by 25 frames.
inline std::array<Burn,32> burns{};
inline void* session=nullptr;
inline unsigned last=0;
inline unsigned sync(void* g) noexcept {
 unsigned n=Ramp::Frame(g);
 if(session!=g||n<last){casts={};burns={};session=g;}
 last=n;return n;
}
inline Cast* slot(unsigned player,unsigned now) noexcept {
 for(auto& c:casts)if(c.player==player)return &c;
 for(auto& c:casts)if(c.player==~0u||now>=c.ready)return &c;
 return nullptr;
}
inline bool filter(void* g,void* raw) noexcept {
 auto* p=static_cast<Pulse::Params*>(raw);
 if(!p||p->missile!=Missile)return true;
 if(!g||!Curses::Player(p->owner)||!MonsterRuntime::Living(p->owner))return false;
 unsigned now=sync(g);
 auto* c=slot(Barbarian::Id(p->owner),now);
 return c&&now>=c->ready;
}
inline void created(void* g,void* raw,void* m) noexcept {
 auto* p=static_cast<Pulse::Params*>(raw);
 if(!g||!m||!p||p->missile!=Missile||!Curses::Player(p->owner))return;
 unsigned n=sync(g),uid=Barbarian::Id(p->owner);
 if(auto* c=slot(uid,n);c&&n>=c->ready){
  *c={uid,Barbarian::Id(m),n+Delay};
 }
}
inline void impact(void* g,void* m,void* v) noexcept {
 if(!g||!m||!Curses::Monster(v)||!GuardianCombat::Hostile(g,v)||!MonsterRuntime::Living(v))return;
 unsigned n=sync(g);
 for(auto& c:casts)if(c.bolt==Barbarian::Id(m)&&c.bolt!=~0u&&n<c.ready){
  c.bolt=~0u;
  if(Titan::actor(v)&&!Titan::impact(g,c.player,v))return;
  // Do not bank blocked hits across the King's army or a phase transition.
  if(SC2League::Same(v,Throne::King)&&(!Throne::isKing(v)||Throne::state.shield()))return;
  for(auto& burn:burns)if(!burn.left){
   burn={c.player,Barbarian::Id(v),static_cast<unsigned*>(v)[1],n+1,Duration};
   break;
  }
  return;
 }
}
inline bool tick(void* g,void* a,void* v){
 if(Titan::actor(v))return Titan::purgeTick(g,a,v,PerTick);
 if(SC2League::Same(v,Throne::King))return Throne::purgeTick(g,a,v,PerTick);
 // Never kill a prop, a retired actor or a scripted phase through the back door.
 if(!Curses::OriginalDamage||Throne::block(g,v,nullptr)||Domain::block(g,v,nullptr)||
    Council::block(g,v,nullptr)||(Swarm::unit(v,Swarm::Queen)&&Swarm::block(g,v,nullptr)))return false;
 // Resolved burn with no weapon, leech, hit or skill procs. Bypass ordinary
 // invulnerability (e.g. Totemic) but respect boss-owned life and transitions.
 int hp=Ramp::GetUnit(v,6,0);
 if(hp<=0)return false;
 int loss=std::min(hp,PerTick*256);
 alignas(8) unsigned char packet[0x180]{};packet[4]=loss==hp?3:1;
 std::memcpy(packet+0x20,&loss,4);std::memcpy(packet+0x134,&loss,4);
 Domain::limit(g,v,packet);Swarm::limit(g,v,packet);
 if(Council::indexOf(v)>=0)Council::incoming(g,a,v,packet);
 auto* previous=Domain::activeBurn;
 Domain::activeBurn=packet;
 ++Curses::ProcDepth;Curses::OriginalDamage(g,a,v,packet);--Curses::ProcDepth;
 Domain::activeBurn=previous;
 return true;
}
inline void frame(void* g){
 if(!g||!Curses::Find)return;
 unsigned n=sync(g);
 for(auto& c:burns)while(c.left&&n>=c.next){
  auto* a=Curses::Find(g,0,c.player);
  auto* v=Curses::Find(g,1,c.enemy);
  --c.left;++c.next;
  if(!Curses::Player(a)||!MonsterRuntime::Living(a)||!SC2League::Same(v,c.cls)||
     !MonsterRuntime::Living(v)||!GuardianCombat::Hostile(g,v)||!tick(g,a,v)){
   c.left=0;break;
  }
 }
}
}
