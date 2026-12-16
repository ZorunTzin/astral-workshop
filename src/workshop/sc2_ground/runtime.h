#pragma once
#include "rules.h"
#include "../sc2_leagues/event_balance.h"
#include <functional>
#include <unordered_set>
#include "bindings.h"
#include "fx_bindings.h"
#include "damage_bindings.h"
namespace SC2Ground {
#include "visual_bindings.h"
using Id=MonsterModifiers::Id;
constexpr Id Invalid=MonsterModifiers::Invalid;
struct Actor {Id id=Invalid;Kind kind=Kind::Unknown;unsigned next=0,seen=0,barrierUntil=0,revealUntil=0;int barrier=0;bool cloaked=false,shieldShown=false;Shield shield;Burrow burrow;};
struct Child {Id id=Invalid,owner=Invalid;unsigned until=0;};
struct Effect {Id owner=Invalid;Kind kind=Kind::Unknown;int x=0,y=0,damage=0,pulses=1;unsigned at=0,until=0,nextVisual=0;Id exclude=Invalid,target=Invalid;double flightX=0,flightY=0;int sweepX=0,sweepY=0;};
struct Corpse {Id id;unsigned until;};inline std::vector<Corpse> Corpses;
inline std::unordered_set<Id> accelerated;
inline std::array<Actor,1024> Actors{};inline std::vector<Child> Children;inline std::vector<Effect> Effects;
inline void* Game=nullptr;inline unsigned Last=0,Next=0;inline bool Emitting=false;
inline Id Key(void* u){return MonsterRuntime::Key(u);}
inline void* Find(Id id){return id==Invalid?nullptr:Curses::Find(Game,MonsterModifiers::Type(id),MonsterModifiers::Number(id));}
inline bool Alive(void* u){return MonsterRuntime::Living(u);}
inline int (*CanonicalClass)(int)=nullptr;
inline bool Ultralisk(void* u){if(!Curses::Monster(u))return false;int cls=static_cast<int*>(u)[1];return (CanonicalClass?CanonicalClass(cls):cls)==1780;}
inline Kind KindOf(void* u){if(!Curses::Monster(u))return Kind::Unknown;int cls=static_cast<int*>(u)[1];if(CanonicalClass)cls=CanonicalClass(cls);for(int i=0;i<16;++i)if(Classes[i]==cls)return static_cast<Kind>(i);return Kind::Unknown;}
inline int X(void* u){return Assassin::Coordinate(u,false);}inline int Y(void* u){return Assassin::Coordinate(u,true);}
inline void Reset(void* g){unsigned now=Ramp::Frame(g);if(Game!=g||now<Last){Actors={};accelerated.clear();Children.clear();Effects.clear();Corpses.clear();Game=g;Next=0;}Last=now;}
inline Actor* Track(void* u){const Kind k=KindOf(u);if(k==Kind::Unknown)return nullptr;Id id=Key(u);for(auto& a:Actors)if(a.id==id){a.seen=Last;return &a;}for(auto& a:Actors)if(a.id==Invalid||Last>a.seen+750){a={};a.id=id;a.kind=k;unsigned delay=25+Barbarian::Id(u)%25;a.next=Last+(BossEvent::enemy(Game,u)?BossEvent::interval(delay):delay);a.seen=Last;if(Protoss(k)){
  a.shield.init(Ramp::GetUnit(u,7,0));
  // Actors can expire and be tracked again while the native unit persists.
  if(Ramp::SetUnit&&accelerated.insert(id).second){
   int rate=Ramp::GetUnit(u,68,0);
   Ramp::SetUnit(u,68,rate+(std::max(100,rate)+2)/4,0);
  }
 }return &a;}return nullptr;}
inline void Visual(void* u,int missile,int x,int y,unsigned duration){MonsterRuntime::Visual(u,missile,x,y,duration);}
inline void Refresh(void* u,int state){if(SoulHarvest::MarkGfxDirty)SoulHarvest::MarkGfxDirty(u,state,1);if(SoulHarvest::Refresh)SoulHarvest::Refresh(u);if(Curses::Update)Curses::Update(u,"SC2 ground ability",0);}
inline void State(void* u,int state,bool enabled){if(GuardianCombat::ToggleState){GuardianCombat::ToggleState(u,state,enabled?1:0);Refresh(u,state);}}
inline void Buff(void* source,void* target,int state,int frames,int stat,int value){
 if(!Curses::OriginalApply||!Ramp::OriginalList)return;void* list=Ramp::OriginalList(target,state);
 if(!list){Curses::Curse request{source,target,0,1,frames,-1,0,state,nullptr};list=Curses::OriginalApply(&request);}
 if(!list)return;Curses::Write(Game,list,stat,value);Ramp::SetExpiry(list,Last+frames);Ramp::Schedule(Game,target,12,Last+frames,0,0,0);Refresh(target,state);
}
inline void Expire(void* u,int state){if(Ramp::OriginalList)if(void* list=Ramp::OriginalList(u,state)){Ramp::SetExpiry(list,Last+1);Ramp::Schedule(Game,u,12,Last+1,0,0,0);}State(u,state,false);}
inline void Animate(void* u,void* target){if(!Barbarian::ModeInfo||!Barbarian::ModeChange)return;alignas(8) unsigned char mode[0x80]{};Barbarian::ModeInfo(u,5,mode);std::memcpy(mode+0x10,&target,8);int x=target?X(target):X(u),y=target?Y(target):Y(u);std::memcpy(mode+0x18,&x,4);std::memcpy(mode+0x1c,&y,4);Barbarian::ModeChange(Game,mode,0);}
inline void Relocate(void* u,int x,int y){if(Amazon::Relocate)Amazon::Relocate(Game,u,nullptr,x,y,0,0);}
inline void Targets(void* source,double radius,const std::function<void(void*)>& f){for(int type:{0,1})AuraFeatures::Units(Game,type,[&](void* u){if(MonsterRuntime::Opponent(u)&&MonsterRuntime::Near(source,u,radius))f(u);});}
inline void Area(Id owner,int x,int y,int damage,int element,double radius){if(!Alive(Find(owner)))return;MonsterRuntime::Area(owner,x,y,damage,element,radius);}
inline void DirectedVisual(void* u,int missile,int x,int y,int tx,int ty,unsigned frames){
 Pulse::Params p{};p.flags=0x8021;p.owner=u;p.origin=u;p.missile=missile;p.level=1;p.x=x;p.y=y;p.targetX=tx;p.targetY=ty;p.range=frames;
 if(void* m=Pulse::OnCreate(Game,&p))if(Amazon::PublishMissiles){void* list[]={m};Amazon::PublishMissiles(u,list,1,nullptr,nullptr,0);}
}
// Dispatch the native client skill event, as used by Assassin visual casts.
inline void CastAreaVisual(void* anchor,int skill){
 if(!anchor||!Curses::Cast)return;
 Curses::Cast(anchor,skill,1,anchor,0);
}
// The beam mesh extends along local -Z. Reverse only its visual heading.
inline void Beam(void* u,int x,int y,int length,int frames){
 int ax=X(u),ay=Y(u);
 DirectedVisual(u,FX::beam_a+std::clamp(length,1,20)-1,ax,ay,2*ax-x,2*ay-y,frames);
}
inline void SweepBeam(void* u,const Effect& e,int offset){
 int x=e.x+offset*e.sweepX,y=e.y+offset*e.sweepY;
 double length=std::hypot(double(x-X(u)),double(y-Y(u)));
 if(length>=1)Beam(u,x,y,int(std::round(length)),5);
}
inline void Line(void* u,void* target,int damage,int element,bool draw=true){
 double ax=X(u),ay=Y(u),dx=X(target)-ax,dy=Y(target)-ay,len=std::sqrt(dx*dx+dy*dy);if(len<1)return;dx/=len;dy/=len;
 const double reach=std::min(20.0,len+2.0);
 if(draw&&element==1)Beam(u,X(target),Y(target),int(std::round(len)),20);
 else if(draw)for(double i=1;i<=reach;i+=2.0){int x=int(std::round(ax+dx*i)),y=int(std::round(ay+dy*i));DirectedVisual(u,FX::spines,x,y,int(ax+dx*25),int(ay+dy*25),15);}
 Targets(u,20,[&](void* v){double vx=X(v)-ax,vy=Y(v)-ay,dot=vx*dx+vy*dy,cross=std::abs(vx*dy-vy*dx);if(dot>=0&&dot<=reach&&cross<1.4)Area(Key(u),X(v),Y(v),damage,element,.3);});
}
inline unsigned LivingChildren(Id owner){unsigned n=0;for(auto& c:Children)if(c.owner==owner&&c.until>Last&&Alive(Find(c.id)))++n;return n;}
inline void SpawnLocusts(void* u,void* target){
 if(!MonsterRuntime::Spawn||Children.size()>=256)return;unsigned wanted=SpawnBudget(LivingChildren(Key(u)));
 for(unsigned n=0;n<wanted;++n){void* child=nullptr;for(auto d:std::array<std::pair<int,int>,8>{{{3,0},{0,3},{-3,0},{0,-3},{3,3},{-3,3},{3,-3},{-3,-3}}}){child=MonsterRuntime::Spawn(Game,SoulHarvest::Room(u),X(u)+d.first,Y(u)+d.second,Classes[int(Kind::Locust)],1,-1,0);if(child)break;}
  if(!child)break;int hp=std::clamp(Ramp::GetUnit(u,7,0)/5,256,0x3fffffff);Ramp::SetUnit(child,7,hp,0);Ramp::SetUnit(child,6,hp,0);Ramp::SetUnit(child,12,Ramp::GetUnit(u,12,0),0);
  if(Assassin::SetTarget&&target)Assassin::SetTarget(child,target);if(MonsterRuntime::ChildSpawned)MonsterRuntime::ChildSpawned(u,child);
  // HP was derived from the already scaled Host. Scale only the child's
  // own rates before taking the maximum with the parent's current rates.
  if(BossEvent::enemy(Game,u))BossEvent::lesserSummon(child,true);
  // Swarm Host children inherit its faster combat cadence without double-stacking Trial bonuses.
  for(int stat:{67,68,105})Ramp::SetUnit(child,stat,std::max(Ramp::GetUnit(child,stat,0),Ramp::GetUnit(u,stat,0)),0);
  Children.push_back({Key(child),Key(u),Last+LocustLifetime});
 }
}
inline void Queue(void* u,Kind kind,int x,int y,int damage,unsigned delay,int pulses=1){if(Effects.size()<512)Effects.push_back({Key(u),kind,x,y,damage,pulses,Last+delay});}
// Re-aim short native flight segments every five frames. Damage waits for arrival
// or the three-second lifetime, never the launch position's original travel time.
inline void GuideEcho(Effect& e){
 if(e.kind!=Kind::Disruptor||Last>=e.at||Last<e.nextVisual)return;
 void* owner=Find(e.owner);void* target=Find(e.target);if(!Alive(owner)||!Alive(target)){e.at=Last;return;}
 double dx=X(target)-e.flightX,dy=Y(target)-e.flightY,d=std::hypot(dx,dy);double step=std::min(d,1.875*1.30);
 DirectedVisual(owner,FX::echo,int(std::round(e.flightX)),int(std::round(e.flightY)),X(target),Y(target),5);
 double nx=e.flightX+(d>0?dx/d*step:0),ny=e.flightY+(d>0?dy/d*step:0),first=2;
 for(int type:{0,1})AuraFeatures::Units(Game,type,[&](void* v){
  if(!MonsterRuntime::Opponent(v)||!Barbarian::SameAuraArea(owner,v))return;
  double vx=X(v)-e.flightX,vy=Y(v)-e.flightY,sx=nx-e.flightX,sy=ny-e.flightY,sq=sx*sx+sy*sy;
  double t=sq>0?std::clamp((vx*sx+vy*sy)/sq,0.,1.):0.;double rx=vx-t*sx,ry=vy-t*sy;
  if(rx*rx+ry*ry<=1&&t<first)first=t;
 });
 if(first<=1){nx=e.flightX+(nx-e.flightX)*first;ny=e.flightY+(ny-e.flightY)*first;e.at=std::min(e.at,Last+5);}
 e.flightX=nx;e.flightY=ny;
 e.x=int(std::round(e.flightX));e.y=int(std::round(e.flightY));e.nextVisual=Last+5;
 if(d<=step+1)e.at=std::min(e.at,Last+5);
}
inline void Incoming(void* g,void* attacker,void* defender,void* packet){
 if(!g||!defender||!packet)return;Reset(g);
 int total=0;std::memcpy(&total,static_cast<unsigned char*>(packet)+0x134,4);if(total<=0)return;
 if(!MonsterRuntime::Depth&&(KindOf(attacker)==Kind::Archon||Ultralisk(attacker))&&MonsterRuntime::Opponent(defender)&&Effects.size()<512){
  Queue(attacker,Ultralisk(attacker)?Kind::Ultralisk:Kind::Archon,X(defender),Y(defender),std::max(1,total/(Ultralisk(attacker)?256:512)),1);Effects.back().exclude=Key(defender);
 }
 if(!GuardianCombat::Hostile(g,defender))return;Actor* a=Track(defender);int remaining=total;
 if(a){if(Protoss(a->kind))remaining=a->shield.absorb(remaining,Last);if(a->barrierUntil>Last){int used=std::min(a->barrier,remaining);a->barrier-=used;remaining-=used;}}
 bool guarded=false;for(auto& s:Actors)if(s.id!=Invalid&&s.kind==Kind::Sentry){void* u=Find(s.id);if(Alive(u)&&MonsterRuntime::Near(u,defender,30)){guarded=true;break;}}
 if(guarded)remaining=int(std::int64_t(remaining)*67/100);
 if(remaining<total)AuraFeatures::ScaleResolvedDamage(packet,remaining,total);
}
inline int ReferenceDamage(void* u,bool disruptor){
 int diff=std::clamp(int(static_cast<unsigned char*>(Game)[0x104]),0,2),level=std::clamp(Ramp::GetUnit(u,12,0),1,511);
 int lo,hi;if(disruptor){int dm=League::LevelCurve[diff][level][1];lo=dm*10;hi=(dm*150/100)*10;}
 else{lo=RavagerDamage[diff][0];hi=RavagerDamage[diff][1];}
 unsigned seed=Last*1664525u+Barbarian::Id(u)*1013904223u;int damage=lo+int(seed%unsigned(std::max(1,hi-lo+1)));
 if(Arena::ArenaLevel(u))damage=int(std::min<int64_t>(1000000,int64_t(damage)*Arena::Current.damagePercent()/100));
 return damage;
}
inline void Act(Actor& a,void* u,void* target){
 if(Ramp::Log){static unsigned reports=0;if(reports++<80){char msg[160]{};std::snprintf(msg,sizeof(msg),"SC ground ability: class=%u kind=%d frame=%u target=%u",static_cast<unsigned*>(u)[1],int(a.kind),Last,Barbarian::Id(target));Ramp::Log(msg);}}
 const int damage=SpellDamage(Ramp::GetUnit(u,12,0));const int tx=X(target),ty=Y(target);Animate(u,target);
 switch(a.kind){
 case Kind::Queen:{void* best=nullptr;double fraction=1;AuraFeatures::Units(Game,1,[&](void* v){if(!Alive(v)||!GuardianCombat::Hostile(Game,v)||!MonsterRuntime::Near(u,v,15))return;int max=Ramp::GetUnit(v,7,0),hp=Ramp::GetUnit(v,6,0);if(max>0&&double(hp)/max<fraction){fraction=double(hp)/max;best=v;}});if(best){int maximum=Ramp::GetUnit(best,7,0);Ramp::SetUnit(best,6,MonsterRuntime::HealedLife(Ramp::GetUnit(best,6,0),maximum,5),0);Visual(best,::GravityField,X(best),Y(best),25);}break;}
 case Kind::Ravager:{unsigned flight=EchoFrames(tx-X(u),ty-Y(u));DirectedVisual(u,FX::bile,X(u),Y(u),tx,ty,flight);Queue(u,a.kind,tx,ty,ReferenceDamage(u,false),flight);break;}
 case Kind::Lurker:if(a.burrow.attacks())Line(u,target,damage,0);break;
 case Kind::Infestor:CastAreaVisual(target,fungalVisualSkill);Targets(u,30,[&](void* v){int dx=X(v)-tx,dy=Y(v)-ty;if(dx*dx+dy*dy<=81)Buff(u,v,SlowState,75,67,-65);});Queue(u,a.kind,tx,ty,damage/2,1,3);break;
 case Kind::SwarmHost:if(a.burrow.attacks())SpawnLocusts(u,target);break;
 case Kind::Zealot:Buff(u,u,ChargeState,50,67,BossEvent::enemy(Game,u)?BossEvent::faster(100):100);break;
 case Kind::Adept:Visual(u,::GravityField,tx,ty,50);Queue(u,a.kind,tx,ty,0,50);break;
 case Kind::Stalker:{double dx=X(u)-tx,dy=Y(u)-ty,len=std::max(1.0,std::sqrt(dx*dx+dy*dy));Visual(u,::GravityField,X(u),Y(u),15);Relocate(u,X(u)+int(dx/len*7),Y(u)+int(dy/len*7));break;}
 case Kind::Sentry:break; // Passive 33% allied damage reduction, applied in Incoming.
 case Kind::HighTemplar:CastAreaVisual(target,storm_cloudVisualSkill);if(Effects.size()<512){Queue(u,a.kind,tx,ty,damage,20,4);Effects.back().until=Last+StormDuration;Effects.back().nextVisual=Last;}break;
 case Kind::DarkTemplar:{double dx=X(u)-tx,dy=Y(u)-ty,len=std::max(1.0,std::hypot(dx,dy));Visual(u,::GravityField,X(u),Y(u),15);Relocate(u,tx+int(dx/len*2),ty+int(dy/len*2));a.revealUntil=Last+50;break;}
 case Kind::Archon:break; // Native melee A1 triggers splash in Incoming.
 case Kind::Immortal:a.barrier=Ramp::GetUnit(u,7,0)/2;a.barrierUntil=Last+75;Visual(u,::GravityField,X(u),Y(u),75);break;
 case Kind::Colossus:{
  Line(u,target,damage*2,1,Effects.size()>=512);
  if(Effects.size()<512){
   Queue(u,a.kind,tx,ty,damage,20,2);
   auto& e=Effects.back();e.until=Last+70;e.nextVisual=Last+5;
   // Quantize the perpendicular to eight directions so the five fire tiles stay distinct.
   double dx=tx-X(u),dy=ty-Y(u),len=std::max(1.0,std::hypot(dx,dy));
   e.sweepX=int(std::round(-dy/len));e.sweepY=int(std::round(dx/len));
   if(!e.sweepX&&!e.sweepY)e.sweepX=1;
   SweepBeam(u,e,-2);
  }
  break;
 }
 case Kind::Disruptor:{if(Effects.size()<512){Queue(u,a.kind,X(u),Y(u),ReferenceDamage(u,true),75);auto& e=Effects.back();e.target=Key(target);e.flightX=X(u);e.flightY=Y(u);GuideEcho(e);}break;}
 default:break;
 }
}
inline void Tick(void* g){
 if(!g||!Curses::Find||!Ramp::GetUnit)return;Reset(g);if(Emitting||Last<Next)return;Next=Last+5;MonsterRuntime::Reset(g);Emitting=true;
 std::vector<Id> units;AuraFeatures::Units(g,1,[&](void* u){int cls=static_cast<int*>(u)[1];if(CanonicalClass)cls=CanonicalClass(cls);if(cls>=1780&&cls<=1802){unsigned mode=static_cast<unsigned*>(u)[3];if(mode==0||mode==12){if(cls==Classes[int(Kind::Sentry)])State(u,FX::ShieldState,false);Id id=Key(u);if(Corpses.size()<1024&&std::none_of(Corpses.begin(),Corpses.end(),[&](auto& c){return c.id==id;}))Corpses.push_back({id,Last+75});return;}
  if(cls==1781)Ramp::SetUnit(u,68,BossEvent::enemy(g,u)?BossEvent::faster(180):180,0);
  if(cls==1780)Buff(u,u,FX::UltraliskSpeedState,20,67,BossEvent::enemy(g,u)?BossEvent::faster(50):50);
 }if(KindOf(u)!=Kind::Unknown&&units.size()<1024)units.push_back(Key(u));});
 for(auto& c:Corpses)if(Last>=c.until){void* u=Find(c.id);if(u&&Barbarian::RoomDelete&&Barbarian::DeleteUnit){if(void* room=SoulHarvest::Room(u))Barbarian::RoomDelete(room,1,MonsterModifiers::Number(c.id));Barbarian::DeleteUnit(g,u);}c.id=Invalid;}Corpses.erase(std::remove_if(Corpses.begin(),Corpses.end(),[](auto& c){return c.id==Invalid||!Find(c.id);}),Corpses.end());
 for(Id id:units){void* u=Find(id);if(!Alive(u)||!GuardianCombat::Hostile(g,u))continue;Actor* a=Track(u);if(!a)continue;if(Protoss(a->kind))a->shield.regen(Last);void* target=MonsterModifierSpells::Target(g,u);if(a->kind==Kind::Sentry&&!a->shieldShown){State(u,FX::ShieldState,true);a->shieldShown=true;}
  if(a->kind==Kind::DarkTemplar){unsigned mode=static_cast<unsigned*>(u)[3];if(mode==4||mode==5)a->revealUntil=Last+50;bool cloak=target&&Last>=a->revealUntil&&(Last%125)<75;if(cloak!=a->cloaked){a->cloaked=cloak;State(u,CloakState,cloak);State(u,146,cloak);}}
  if(a->kind==Kind::SwarmHost||a->kind==Kind::Lurker){int state=a->kind==Kind::SwarmHost?HostBurrowState:LurkerBurrowState;int transition=a->burrow.step(Last,target!=nullptr);if(transition==1){Animate(u,target);Visual(u,FX::burrow,X(u),Y(u),35);}if(transition==2)State(u,state,true);if(transition==3)State(u,state,false);if(a->burrow.rooted())Buff(u,u,RootState,15,67,-100);if(transition==4)Expire(u,RootState);if(!a->burrow.attacks())continue;}
  if(!target||a->kind==Kind::Locust||a->kind==Kind::Archon||Last<a->next)continue;
  unsigned delay=ScaledCooldown(AttackInterval(a->kind),Ramp::GetUnit(u,105,0));
  a->next=BossEvent::enemy(g,u)?BossEvent::deadline(Last,a->next,delay):Last+delay;
  Act(*a,u,target);
 }
 for(auto& e:Effects){
  void* owner=Find(e.owner);if(!Alive(owner)){e.pulses=0;e.until=0;continue;}
  GuideEcho(e);
  if(e.kind==Kind::Colossus&&Last<e.at&&Last>=e.nextVisual){
   int phase=4-int((e.at-Last+4)/5);
   SweepBeam(owner,e,phase==3?2:phase-2);
   e.nextVisual=Last+5;
  }
  if(Last<e.at||e.pulses<=0)continue;
  if(e.kind==Kind::Colossus){if(e.pulses==2)for(int offset=-2;offset<=2;++offset)Visual(owner,FX::firewall,e.x+offset*e.sweepX,e.y+offset*e.sweepY,50);Area(e.owner,e.x,e.y,e.damage,1,3);}
  else if(e.kind==Kind::Adept)Relocate(owner,e.x,e.y);
  else {int element=e.kind==Kind::Ultralisk?0:e.kind==Kind::Ravager?1:e.kind==Kind::Infestor?5:e.kind==Kind::HighTemplar||e.kind==Kind::Archon?3:4;
   if(e.kind!=Kind::HighTemplar&&e.kind!=Kind::Infestor&&e.kind!=Kind::Archon&&e.kind!=Kind::Ultralisk)Visual(owner,e.kind==Kind::Disruptor?FX::detonation : ::Explosion,e.x,e.y,20);
   if(e.kind==Kind::Archon||e.kind==Kind::Ultralisk){for(int type:{0,1})AuraFeatures::Units(Game,type,[&](void* v){int dx=X(v)-e.x,dy=Y(v)-e.y;if(Key(v)!=e.exclude&&MonsterRuntime::Opponent(v)&&dx*dx+dy*dy<=9)Area(e.owner,X(v),Y(v),e.damage,element,.3);});}
   else Area(e.owner,e.x,e.y,e.damage,element,e.kind==Kind::HighTemplar||e.kind==Kind::Infestor?9:e.kind==Kind::Disruptor?4:3);
  }--e.pulses;e.at=Last+25;
 }
 Effects.erase(std::remove_if(Effects.begin(),Effects.end(),[](auto& e){return e.pulses<=0&&Last>=e.until;}),Effects.end());
 for(auto& c:Children){void* child=Find(c.id);if(!child){c.id=Invalid;continue;}if(ExpireChild(Last,c.until,Alive(Find(c.owner)))){if(Barbarian::RoomDelete&&Barbarian::DeleteUnit){if(void* room=SoulHarvest::Room(child))Barbarian::RoomDelete(room,1,MonsterModifiers::Number(c.id));Barbarian::DeleteUnit(g,child);}c.id=Invalid;}}
 Children.erase(std::remove_if(Children.begin(),Children.end(),[](auto& c){return c.id==Invalid;}),Children.end());Emitting=false;
}
}
