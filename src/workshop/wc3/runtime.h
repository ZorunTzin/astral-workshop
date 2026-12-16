#pragma once
#include "bindings.h"
#include "../sc2_leagues/event_balance.h"
#include "fx_bindings.h"
#include "native_bindings.h"
// Local encounter prototype. Persist unit IDs only; summons never enter spawn pools.
namespace WC3 {
using Id=MonsterModifiers::Id;
constexpr Id Invalid=MonsterModifiers::Invalid;
constexpr unsigned InfernalDeathFrames=125; // Source Death clip is 4.87 seconds.
struct Actor {Id id=Invalid;unsigned next=0,summon=0,seen=0,cycle=0,aura=0,ultimate=0,secondary=0;BossEvent::Cadence cadence{};};
struct Child {Id id=Invalid,owner=Invalid;int cls=0;unsigned until=0;};
struct Dead {Id id=Invalid;unsigned until=0;};
struct Field {Id owner=Invalid;int x=0,y=0,damage=0;unsigned next=0,until=0;};
struct Locust {Id owner=Invalid,target=Invalid;double x=0,y=0;unsigned until=0,next=0;int hits=4;bool returning=false;};
inline std::vector<Locust> Locusts;
struct DeathCast {Id id;unsigned attempts=0;};
inline std::vector<DeathCast> DeathNovas;
inline std::array<Actor,1024> Actors{};
inline std::vector<Child> Children;
inline std::vector<Dead> Corpses;inline std::vector<Field> Fields;
inline void* Game=nullptr;inline unsigned Last=0,Next=0;
inline bool Busy=false;
inline void* Casting=nullptr;inline void* CastTarget=nullptr;inline int CastSkill=0;
struct ImpaleFlight {Id missile,owner;int x,y,tx,ty;unsigned until;};
inline std::vector<ImpaleFlight> Impales;
inline std::vector<void*> Missiles;
inline Id Key(void* u){return MonsterRuntime::Key(u);}
inline void* Find(Id id){return id==Invalid?nullptr:Curses::Find(Game,MonsterModifiers::Type(id),MonsterModifiers::Number(id));}
inline int Class(void* u){
 const int cls=Curses::Monster(u)?static_cast<int*>(u)[1]:-1;
 // Private blue Army skins share the WC3 brains, never their loot tables.
 return cls>=1874&&cls<=1877?Ghoul+cls-1874:cls;
}
inline bool Known(void* u){for(int c:Classes)if(Class(u)==c)return true;return false;}
inline bool Alive(void* u){return MonsterRuntime::Living(u);}
inline int X(void* u){return Assassin::Coordinate(u,false);}inline int Y(void* u){return Assassin::Coordinate(u,true);}
inline void Reset(void* g){unsigned n=Ramp::Frame(g);if(Game!=g||n<Last){Actors={};Children.clear();Corpses.clear();Fields.clear();Locusts.clear();DeathNovas.clear();Impales.clear();Next=0;Game=g;}Last=n;}
inline unsigned Count(Id owner,int cls=-1){unsigned n=0;for(auto& c:Children)if(c.owner==owner&&(cls<0||c.cls==cls)&&Last<c.until&&Alive(Find(c.id)))++n;return n;}
inline void Remove(Id id){void* u=Find(id);if(!u||!Barbarian::DeleteUnit||!Barbarian::RoomDelete)return;if(void* room=SoulHarvest::Room(u))Barbarian::RoomDelete(room,1,MonsterModifiers::Number(id));Barbarian::DeleteUnit(Game,u);}
inline void Cleanup(){for(auto& c:Children){if(!Find(c.id)){c.id=Invalid;continue;}if(Last>=c.until||!Alive(Find(c.owner))){Remove(c.id);c.id=Invalid;}}Children.erase(std::remove_if(Children.begin(),Children.end(),[](auto& c){return c.id==Invalid;}),Children.end());}
inline void* Spawn(void* owner,void* target,int cls,unsigned lifetime,int x,int y){
 if(!MonsterRuntime::Spawn||Children.size()>=256)return nullptr;
 void* u=nullptr;for(auto d:std::array<std::pair<int,int>,8>{{{2,0},{0,2},{-2,0},{0,-2},{3,3},{-3,3},{3,-3},{-3,-3}}}){u=MonsterRuntime::Spawn(Game,SoulHarvest::Room(owner),x+d.first,y+d.second,cls,1,-1,0);if(u)break;}
 if(!u)return nullptr;
 if(MonsterRuntime::ChildSpawned)MonsterRuntime::ChildSpawned(owner,u);
 if(BossEvent::enemy(Game,owner))BossEvent::lesserSummon(u,false);
 if(target&&Assassin::SetTarget)Assassin::SetTarget(u,target);
 Children.push_back({Key(u),Key(owner),cls,Last+lifetime});return u;
}
inline void Summon(void* owner,void* target,int cls,unsigned cap,unsigned lifetime){unsigned count=Count(Key(owner),cls);for(unsigned n=count;n<cap;++n)if(!Spawn(owner,target,cls,lifetime,X(owner),Y(owner)))break;}
inline bool SummonedClass(int c){return c==Skeleton||c==Mage||c==Beetle||c==Infernal;}
inline bool Raise(void* owner,void* target,bool mage){
 if(Count(Key(owner))>=6||!RedemptionLife::Original)return false;
 std::vector<Id> corpses;AuraFeatures::Units(Game,1,[&](void* v){if(corpses.size()<64&&!SummonedClass(Class(v))&&std::none_of(Children.begin(),Children.end(),[&](const auto& c){return c.id==Key(v);})&&MonsterRuntime::Edible(owner,v))corpses.push_back(Key(v));});
 for(Id id:corpses){void* corpse=Find(id);if(!corpse)continue;int x=X(corpse),y=Y(corpse);
  if(!RedemptionLife::Original(Game,owner,corpse,131,1,1))continue;
  return Spawn(owner,target,mage?Mage:Skeleton,375,x,y)!=nullptr;
 }return false;
}
inline bool Filter(void*,void* raw) noexcept {
 if(!Casting||!CastTarget||!raw)return true;auto& p=*static_cast<Pulse::Params*>(raw);
 // Area spells keep their destination; initial ranged bolts start at the caster.
 if(CastSkill==38||CastSkill==47||CastSkill==594||CastSkill==NativeCoil){p.owner=Casting;p.origin=Casting;p.x=X(Casting);p.y=Y(Casting);p.targetX=X(CastTarget);p.targetY=Y(CastTarget);p.target=nullptr;p.flags=(p.flags|0x21U)&~0x402U;}return true;
}
inline void Created(void*,void*,void* m){if(Casting&&m&&Missiles.size()<64)Missiles.push_back(m);}
inline int Cast(void* u,void* target,int skill,int level){
 if(Casting||!MonsterModifierSpells::Learn||!Curses::Cast||!Assassin::GetTarget||!Assassin::SetTarget)return 0;
 MonsterModifierSpells::Learn(u,skill,level,1);GuardianCombat::SkillScope selected(u,skill);if(!selected.valid)return 0;
 void* old=Assassin::GetTarget(Game,u);Assassin::SetTarget(u,target);Casting=u;CastTarget=target;CastSkill=skill;Missiles.clear();
 int result=Curses::Cast(u,skill,level,target,0);
 const auto created=Missiles.size();Casting=CastTarget=nullptr;CastSkill=0;
 if(Amazon::PublishMissiles&&!Missiles.empty())Amazon::PublishMissiles(u,Missiles.data(),static_cast<unsigned char>(Missiles.size()),nullptr,nullptr,0);
 Missiles.clear();Assassin::SetTarget(u,old);if(Ramp::Log){static unsigned reports=0;if(reports++<200){char text[192]{};std::snprintf(text,sizeof(text),"WC3 cast: class=%d skill=%d level=%d result=%d serverMissiles=%u published=%d",Class(u),skill,level,result,unsigned(created),Amazon::PublishMissiles?1:0);Ramp::Log(text);}}return result;
}
inline bool Debuff(void* u,void* v,int state,int stat,int value,unsigned frames){
 if(!Game||!Ramp::OriginalList||!Curses::OriginalApply)return false;
 void* list=Ramp::OriginalList(v,state);
 // Avoid singular native diminishing-speed arithmetic (reported 0x351707).
 // Account for other active curses and exclude this state's existing value.
 if(value<0&&(stat==67||stat==68||stat==105)){
  int own=list&&Ramp::Get?Ramp::Get(Ramp::Version(Game),list,stat,0):0;
  value=std::min(0,std::max(value,-60-(Ramp::GetUnit(v,stat,0)-own)));
 }
 if(!list){
  // Native apply needs an actual initial stat, not the mock-only -1 sentinel.
  // Use the existing curse-stacking hook for players AND their summons.
  Curses::Context context{v,state,true,Curses::Active};Curses::Active=&context;
  Curses::Curse request{u,v,state==DecrepifyState?87:state==LowerResistState?91:0,1,int(frames),stat,value,state,nullptr};
  list=Curses::OriginalApply(&request);Curses::Active=context.previous;
  if(Ramp::Log){static unsigned reports=0;if(reports++<80){char text[160]{};std::snprintf(text,sizeof(text),"WC3 effect: source=%d target=%u state=%d stat=%d attached=%d",Class(u),MonsterModifiers::Number(Key(v)),state,stat,list?1:0);Ramp::Log(text);}}
 }
 if(!list)return false;Curses::Write(Game,list,stat,value);Ramp::SetExpiry(list,Last+frames);Ramp::Schedule(Game,v,12,Last+frames,0,0,0);SC2Ground::Refresh(v,state);return true;
}
inline void Slow(void* u,void* v){Debuff(u,v,SlowState,67,-35,75);Debuff(u,v,SlowState,68,-25,75);}
inline bool Arch(void* u){return Class(u)==Archimonde;}
inline bool Ignore(void*,void*,void* defender,void*){return Arch(defender);}
inline Curses::MissileHitFn OriginalImpact=nullptr;
inline int __fastcall Impact(void* g,void* missile,void* target,int mode){
 // Expose zero fire resistance ONLY to the synchronous native Burn impact.
 // All ordinary fire hits and the displayed resistance remain immune.
 bool burn=missile&&static_cast<int*>(missile)[1]==Sorceress::BurnMissile&&Arch(target)&&Curses::BaseGet;
 int base=0;Id id=Invalid;
 if(burn){base=Curses::BaseGet(target,39,0);id=Key(target);Ramp::SetUnit(target,39,base-Ramp::GetUnit(target,39,0),0);}
 auto watch=DamageWatch::Begin?DamageWatch::Begin(g,target,nullptr,false):DamageWatch::Observation{};
 if(watch.valid&&missile){constexpr int stats[]={21,48,54,50,52};for(unsigned i=0;i<5;++i)watch.weights[i]=std::max(0,Ramp::GetUnit(missile,stats[i],0));}
 int result=OriginalImpact(g,missile,target,mode);
 if(DamageWatch::End)DamageWatch::End(g,target,watch);
 if(burn&&Curses::Find(g,1,MonsterModifiers::Number(id))==target)Ramp::SetUnit(target,39,base,0);
 return result;
}
inline bool Install(const D2RL::PluginContext*){
 // Amazon already owns and validates the native missile-impact hook.
 // Chain its continuation instead of patching the same entry a second time.
 // The second byte check used to reject Amazon's installed jump and abort
 // the entire combat plugin, including every WC3 frame callback.
 if(Amazon::OriginalHit==&Impact)return OriginalImpact!=nullptr;
 if(!Amazon::OriginalHit)return false;
 OriginalImpact=Amazon::OriginalHit;
 Amazon::OriginalHit=&Impact;
 if(Ramp::Log)Ramp::Log("WC3 abilities initialized: Burn impact chained through existing Amazon hook");
 return true;
}
// Keep native Burn attribution/death processing while excluding poison, wounds,
// positive regeneration and any unrelated stat-74 contribution for this boss.
inline bool Regen(void* g,void* u,int a,int b) noexcept {
 if(!Arch(u))return false;
 void* burn=Ramp::OriginalList?Ramp::OriginalList(u,115):nullptr;
 int rate=burn&&Ramp::Get?Ramp::Get(Ramp::Version(g),burn,74,0):0;
 if(rate>=0||!Curses::BaseGet||!Ramp::OriginalRegen){if(Ramp::Schedule)Ramp::Schedule(g,u,3,Ramp::Frame(g)+1,a,b,0);return true;}
 int base=Curses::BaseGet(u,74,0),total=Ramp::GetUnit(u,74,0);Id id=Key(u);
 Ramp::SetUnit(u,74,base+rate-total,0);
 auto watch=DamageWatch::Begin?DamageWatch::Begin(g,u,nullptr,true):DamageWatch::Observation{};
 Ramp::OriginalRegen(g,u,a,b);
 void* alive=Curses::Find(g,1,MonsterModifiers::Number(id));
 if(alive==u){Ramp::SetUnit(u,74,base,0);if(DamageWatch::End)DamageWatch::End(g,u,watch);}return true;
}
inline void Burn(void* u,void* v,int level){if(!Curses::NativeMissileHit)return;if(void* m=Curses::CreateAt(Game,u,Sorceress::BurnMissile,Sorceress::BurnSkill,level,X(v)-1,Y(v),X(v)+1,Y(v),v,1))Curses::NativeMissileHit(Game,m,v,0);}
inline void Hit(void*,void* u,void* v,void*){if(Class(u)==CryptFiend&&MonsterRuntime::Opponent(v))Slow(u,v);}
inline bool Dread(int c){return c==Malganis||c==Varimathras||c==Tichondrius;}
inline bool Undead(int c){return c==Ghoul||c==CryptFiend||c==Abomination||c==Necromancer||c==Skeleton||c==Mage||c==Beetle||c==DeathKnight||c==Lich||c==LichKing||c==CryptLord;}
inline bool Revivable(int c){return c==Ghoul||c==CryptFiend||c==Abomination||c==Necromancer;}
inline bool Revive(void* owner,void* target){
 if(Count(Key(owner))>=3||!RedemptionLife::Original)return false;
 std::vector<Id> ids;AuraFeatures::Units(Game,1,[&](void* v){if(ids.size()<64&&Revivable(Class(v))&&MonsterRuntime::Edible(owner,v)&&std::none_of(Children.begin(),Children.end(),[&](const auto& c){return c.id==Key(v);}))ids.push_back(Key(v));});
 for(Id id:ids){void* corpse=Find(id);if(!corpse)continue;int cls=Class(corpse),x=X(corpse),y=Y(corpse);
  if(!RedemptionLife::Original(Game,owner,corpse,131,1,1))continue;
  // Hostile equivalent of Revive: same allied species, consumed corpse, bounded lifetime.
  if(void* unit=Spawn(owner,target,cls,1500,x,y)){Ramp::SetUnit(unit,6,Ramp::GetUnit(unit,7,0),0);return true;}
 }return false;
}
inline void DreadAura(void* u){
 if(!MonsterRuntime::Init||MonsterModifiersNative::RawHas(u,30))return;
 void* data=nullptr;std::memcpy(&data,static_cast<unsigned char*>(u)+0x10,8);if(!data)return;
 auto* mods=static_cast<unsigned char*>(data)+0x20;
 for(unsigned i=0;i<9;++i)if(!mods[i]){
  // Aura selection seeds its RNG from the unique NAME seed, not the unit seed.
  // Ordinary prototype spawns had an identical uninitialized name seed.
  unsigned short rank=0;std::memcpy(&rank,static_cast<unsigned char*>(data)+0x1a,2);rank|=8;std::memcpy(static_cast<unsigned char*>(data)+0x1a,&rank,2);
  MonsterRuntime::Init(u,1,1);mods[i]=30;MonsterRuntime::Init(u,30,1);return;
 }
}
inline void Heal(void* u,int hp){if(Alive(u))Ramp::SetUnit(u,6,int(std::min<int64_t>(Ramp::GetUnit(u,7,0),int64_t(Ramp::GetUnit(u,6,0))+std::max(0,hp))),0);}
template<class F> inline void Enemies(void* source,int x,int y,int radius,F f){
 std::vector<Id> ids;for(int type:{0,1})AuraFeatures::Units(Game,type,[&](void* v){if(ids.size()<256&&MonsterRuntime::Opponent(v)&&Barbarian::SameAuraArea(source,v)){int dx=X(v)-x,dy=Y(v)-y;if(dx*dx+dy*dy<=radius*radius)ids.push_back(Key(v));}});
 for(Id id:ids)if(void* v=Find(id))f(v);
}
template<class F> inline void Allies(void* source,int radius,F f){
 std::vector<Id> ids;AuraFeatures::Units(Game,1,[&](void* v){if(ids.size()<256&&Known(v)&&Alive(v)&&GuardianCombat::Hostile(Game,v)&&MonsterRuntime::Near(source,v,radius))ids.push_back(Key(v));});
 for(Id id:ids)if(void* v=Find(id))f(v);
}
// These three monster skills create their own server missiles. Never also run
// the donor's client skill (Bone Spear) or send a second damaging nova.
// Moving missiles require both target offsets to be strictly below 100.
constexpr int FlightFrames=45,AimDistance=64;
inline void* Launch(void* u,int skill,int missile,int x,int y,int tx,int ty){
 return Curses::CreateAt(Game,u,missile,skill,3,x,y,tx,ty,u,FlightFrames);
}
inline unsigned Nova(void* u,int skill){
 // A dead Abomination cannot be relied on to select a skill or an AI target.
 if(!Game||!u||!Pulse::OriginalCreate||Casting)return 0;
 const int x=X(u),y=Y(u),missile=skill==NativeFrostNova?FrostMissile:PoisonMissile;
 if(!x&&!y)return 0;
 unsigned created=0,published=0;
 constexpr int rays=64;
 for(int i=0;i<rays;++i){
  const double angle=i*6.283185307179586/rays;
  const int tx=x+int(std::round(AimDistance*std::cos(angle))),ty=y+int(std::round(AimDistance*std::sin(angle)));
  if(void* m=Launch(u,skill,missile,x,y,tx,ty)){
   ++created;
   // Send each successful creation immediately, as in BigShot::NovaVisual.
   if(Amazon::PublishMissiles){void* list[]={m};Amazon::PublishMissiles(u,list,1,nullptr,nullptr,0);++published;}
  }
 }
 if(Ramp::Log){static unsigned reports=0;if(reports++<80){char text[160]{};
  std::snprintf(text,sizeof(text),"WC3 nova: class=%d skill=%d missile=%d x=%d y=%d created=%u published=%u",Class(u),skill,missile,x,y,created,published);Ramp::Log(text);}}
 return created;
}
inline void Impale(void* u,void* target){
 if(!Game||!u||!target||!Pulse::OriginalCreate||Casting)return;
 const int x=X(u),y=Y(u),dx=X(target)-x,dy=Y(target)-y;
 const double len=std::hypot(double(dx),double(dy));
 if(len<1)return;
 // Aim past the victim, so the one piercing physical projectile can continue.
 const int tx=x+int(std::round(dx*AimDistance/len)),ty=y+int(std::round(dy*AimDistance/len));
 if(void* m=Launch(u,NativeImpale,ImpaleMissile,x,y,tx,ty)){
  Impales.push_back({Key(m),Key(u),x,y,tx,ty,Last+FlightFrames});
  SC2Ground::DirectedVisual(u,FX::spines,x,y,tx,ty,15);
 }
}
inline void TrailImpales(){
 // Sample the actual projectile, even between AI scans. No spikes past walls,
 // no extra damage, no pointers to units retained across frames.
 for(auto& f:Impales){
  void* m=Find(f.missile);void* u=Find(f.owner);
  if(!m||!u||Last>=f.until||static_cast<int*>(m)[1]!=ImpaleMissile){f.missile=Invalid;continue;}
  const int x=X(m),y=Y(m),dx=x-f.x,dy=y-f.y;
  if((x||y)&&1LL*dx*dx+1LL*dy*dy>=4){
   SC2Ground::DirectedVisual(u,FX::spines,x,y,f.tx,f.ty,15);
   f.x=x;f.y=y;
  }
 }
 Impales.erase(std::remove_if(Impales.begin(),Impales.end(),[](auto& f){return f.missile==Invalid;}),Impales.end());
}
inline void Passives(Actor& a,void* u){
 if(Last<a.aura)return;a.aura=Last+50;int c=Class(u);
 if(c==Infernal){
  // MonHolyFire (368) is the original monster aura; player Holy Fire was reworked.
  auto native=AuraBuffs::Native[AuraBuffs::Index(102)];
  if(native){if(MonsterModifierSpells::Learn)MonsterModifierSpells::Learn(u,368,4,1);GuardianCombat::SkillScope scope(u,368);if(scope.valid){int result=native(Game,u,368,4);if(Ramp::Log){static unsigned reports=0;if(reports++<30){char text[128]{};std::snprintf(text,sizeof(text),"WC3 Infernal Holy Fire: unit=%u result=%d",MonsterModifiers::Number(Key(u)),result);Ramp::Log(text);}}}}
 }
 else if(c==DeathKnight){Allies(u,15,[&](void* v){if(Undead(Class(v))){Heal(v,std::max(1,Ramp::GetUnit(v,7,0)/100));Debuff(u,v,UnholyState,67,15,65);}});}
 else if(c==Lich||c==LichKing){Allies(u,12,[&](void* v){if(Undead(Class(v)))Debuff(u,v,FrostArmorState,171,60,100);});}
 else if(Dread(c))DreadAura(u);
}
inline void Swarm(void* owner){
 unsigned count=0;for(auto& l:Locusts)if(l.owner==Key(owner)&&Last<l.until)++count;
 for(unsigned i=count;i<6&&Locusts.size()<192;++i)Locusts.push_back({Key(owner),Invalid,double(X(owner))+int(i%3)-1,double(Y(owner))+int(i/3)-1,Last+250,Last+i*5,4,false});
}
inline void FlyLocusts(){
 for(auto& l:Locusts){void* owner=Find(l.owner);if(!Alive(owner)){l.until=0;continue;}if(Last>=l.until||Last<l.next)continue;l.next=Last+5;
  void* target=l.returning?owner:Find(l.target);
  if(!l.returning&&(!MonsterRuntime::Opponent(target)||!MonsterRuntime::Near(owner,target,20))){target=MonsterModifierSpells::Target(Game,owner);l.target=Key(target);}
  if(!target)target=owner;
  double dx=X(target)-l.x,dy=Y(target)-l.y,len=std::hypot(dx,dy),step=std::min(3.0,len);
  if(len>0){l.x+=dx*step/len;l.y+=dy*step/len;}
  int tx=X(target),ty=Y(target);if(tx==int(l.x)&&ty==int(l.y))++tx;
  SC2Ground::DirectedVisual(owner,LocustVisual,int(l.x),int(l.y),tx,ty,6);
  if(len>3)continue;
  if(l.returning){Heal(owner,std::max(256,Ramp::GetUnit(owner,7,0)/500));l.returning=false;l.target=Invalid;if(--l.hits<=0)l.until=0;}
  else if(target!=owner){MonsterRuntime::Area(l.owner,X(target),Y(target),4+Ramp::GetUnit(owner,12,0),0,1);l.returning=true;}
 }
 Locusts.erase(std::remove_if(Locusts.begin(),Locusts.end(),[](auto& l){return Last>=l.until;}),Locusts.end());
}
inline void After(void* g,void* attacker,void* target,void* packet){
 if(!g||!packet||!attacker||!target)return;Reset(g);int damage=0;unsigned short flags=0;std::memcpy(&damage,static_cast<unsigned char*>(packet)+0x134,4);std::memcpy(&flags,static_cast<unsigned char*>(packet)+4,2);
 if(damage<=0)return;
 if(Ramp::OriginalList(target,SleepState))SC2Ground::Expire(target,SleepState);
 if((flags&1)&&!(flags&32)&&Ramp::OriginalList(target,FrostArmorState)&&MonsterRuntime::Opponent(attacker))Slow(target,attacker);
 if(!(flags&1)||(flags&32)||!Known(attacker)||!GuardianCombat::Hostile(g,attacker)||!MonsterRuntime::Opponent(target))return;
 for(auto& a:Actors){void* lord=Find(a.id);if(lord&&Dread(Class(lord))&&Alive(lord)&&MonsterRuntime::Near(attacker,lord,15)){Heal(attacker,int(int64_t(damage)*15/100));break;}}
}
inline void Act(Actor& a,void* u,void* v){
 int c=Class(u),level=std::clamp(Ramp::GetUnit(u,12,0),1,100),damage=8+level*2;
 const unsigned period=c==Necromancer?50:c==CryptFiend?45:75;
 a.next=BossEvent::enemy(Game,u)?a.cadence.next(Last,a.next,period):Last+period;
 // Ordinary melee and passive auras must never restart an attack from afar.
 if(c==Ghoul||c==Abomination||c==Infernal||c==Skeleton||c==Beetle||c==Felguard||c==Felhound)return;
 // Spell dispatch owns its client animation; do not interrupt locomotion with
 // a fake A2 melee animation (especially visible on the mounted Death Knight).
 if(c==Necromancer)Raise(u,v,(a.cycle++&1)!=0);
 else if(c==Mage){constexpr int skills[]={38,47,594};Cast(u,v,skills[a.cycle++%3],1);}
 else if(c==CryptFiend)Cast(u,v,594,1);
 else if(c==CryptLord){
  if(Last>=a.summon){Summon(u,v,Beetle,6,375);a.summon=Last+400;}
  Impale(u,v);
  if(Last>=a.ultimate){Swarm(u);a.ultimate=Last+400;}
  a.next=Last+100;
 }
 else if(Dread(c)){
  if(Last>=a.summon){Summon(u,v,Infernal,3,750);a.summon=Last+775;}
  // Carrion Swarm: a widening physical-damage cone, independently of its FX.
  double dx=X(v)-X(u),dy=Y(v)-Y(u),len=std::max(1.0,std::hypot(dx,dy));dx/=len;dy/=len;
  for(int side=-1;side<=1;++side)SC2Ground::DirectedVisual(u,SwarmVisual,X(u),Y(u),X(u)+int(30*dx-4*side*dy),Y(u)+int(30*dy+4*side*dx),25);
  Enemies(u,X(u),Y(u),20,[&](void* target){double tx=X(target)-X(u),ty=Y(target)-Y(u),dot=tx*dx+ty*dy;if(dot>=0&&std::abs(tx*dy-ty*dx)<=2+dot*.2)MonsterRuntime::Area(Key(u),X(target),Y(target),damage*2,0,.3);});
  if(Last>=a.secondary){for(int stat:{68,105})Debuff(u,v,SleepState,stat,-25,50);a.secondary=Last+300;}
  a.next=Last+100;
 }
 else if(c==Archimonde){if(Last>=a.summon){Summon(u,v,Infernal,3,750);Summon(u,v,DoomGuard,2,750);a.summon=Last+775;}Burn(u,v,3);a.next=Last+100;}
 else if(c==DoomGuard){Cast(u,v,(a.cycle++&1)?244:225,3);MonsterRuntime::Area(Key(u),X(v),Y(v),damage,4,2);a.next=Last+100;}
 else if(c==Mannoroth){SC2Ground::Line(u,v,damage*2,0);Cast(u,v,225,5);a.next=Last+100;}
 else if(c==Succubus){
  Ramp::SetUnit(u,Curses::MasteryStat,1,0);
  for(int s:{67,68,105})Debuff(u,v,DecrepifyState,s,-35,200);
  Debuff(u,v,DecrepifyState,36,-30,200);Debuff(u,v,DecrepifyState,25,-35,200);
  a.next=Last+150;
 }
 else if(c==Lich||c==LichKing){
  Nova(u,NativeFrostNova);
  a.next=Last+100;
 }
 else if(c==DeathKnight){
  if(Last>=a.summon){Summon(u,v,Ghoul,6,375);a.summon=Last+400;}
  void* wounded=nullptr;double fraction=.70;
  Allies(u,18,[&](void* ally){int max=Ramp::GetUnit(ally,7,0);if(Undead(Class(ally))&&max>0&&double(Ramp::GetUnit(ally,6,0))/max<fraction){fraction=double(Ramp::GetUnit(ally,6,0))/max;wounded=ally;}});
  if(wounded)Heal(wounded,Ramp::GetUnit(wounded,7,0)/5);else Cast(u,v,NativeCoil,3);
  a.next=Last+100;
 }
}
inline void Tick(void* g){
 if(!g||!Curses::Find||!Ramp::GetUnit||Busy)return;Reset(g);
 if(!Impales.empty()){Busy=true;TrailImpales();Busy=false;}
 if(Last<Next)return;Next=Last+5;Busy=true;Cleanup();
 std::vector<Id> ids;AuraFeatures::Units(g,1,[&](void* u){
  if(Class(u)==Abomination&&!Alive(u)){
   const Id id=Key(u);
   auto it=std::find_if(DeathNovas.begin(),DeathNovas.end(),[&](auto& d){return d.id==id;});
   if(it==DeathNovas.end()&&DeathNovas.size()<4096){
    DeathNovas.push_back({id});it=DeathNovas.end()-1;
   }
   // Retry only a completely failed launch during the death transition.
   if(it!=DeathNovas.end()&&it->attempts<3){++it->attempts;if(Nova(u,NativePoisonNova))it->attempts=3;}
  }
  if(Class(u)==Infernal&&!Alive(u)&&Corpses.size()<256){Id id=Key(u);if(std::none_of(Corpses.begin(),Corpses.end(),[&](auto& c){return c.id==id;}))Corpses.push_back({id,Last+InfernalDeathFrames});}
  if(Known(u)&&ids.size()<1024)ids.push_back(Key(u));
 });
 for(auto& c:Corpses)if(Last>=c.until){Remove(c.id);c.id=Invalid;}
 Corpses.erase(std::remove_if(Corpses.begin(),Corpses.end(),[](auto& c){return c.id==Invalid||!Find(c.id);}),Corpses.end());
 for(Id id:ids){void* u=Find(id);if(!Alive(u)||!GuardianCombat::Hostile(g,u))continue;
  Actor* actor=nullptr;for(auto& a:Actors)if(a.id==id){actor=&a;break;}if(!actor)for(auto& a:Actors)if(a.id==Invalid||Last>a.seen+750){a={};a.id=id;a.next=Last+(BossEvent::enemy(g,u)?BossEvent::interval(25):25);actor=&a;break;}if(!actor)continue;actor->seen=Last;
  if(Class(u)==Ghoul)Ramp::SetUnit(u,68,BossEvent::enemy(g,u)?BossEvent::faster(75):75,0);
  Passives(*actor,u);
  void* v=MonsterModifierSpells::Target(g,u);if(v&&Last>=actor->next)Act(*actor,u,v);
 }
 FlyLocusts();
 for(auto& f:Fields){void* u=Find(f.owner);if(!Alive(u)){f.until=0;continue;}if(Last>=f.next&&Last<f.until){f.next=Last+25;bool locust=Class(u)==CryptLord;int x=locust?X(u):f.x,y=locust?Y(u):f.y;
  MonsterRuntime::Visual(u,::FX::fungal,x,y,25);MonsterRuntime::Area(f.owner,x,y,f.damage,locust?0:4,locust?10:5);
  if(locust){bool victim=false;Enemies(u,x,y,10,[&](void*){victim=true;});if(victim)Heal(u,Ramp::GetUnit(u,7,0)/500);}
 }}
 Fields.erase(std::remove_if(Fields.begin(),Fields.end(),[](auto& f){return Last>=f.until;}),Fields.end());Busy=false;
}
}
