#pragma once
#include "engine.h"
#include "bindings.h"
#include "event_balance.h"
namespace SC2League {
struct Mob {unsigned id;int cls;};
struct Event {int race=0,area=0,level=1;unsigned owner=0,start=0,nextWave=0;bool trial=false,done=false;std::vector<Building> buildings;std::vector<Mob> mobs;};
inline std::vector<Event> Events;
inline void* Game=nullptr;inline unsigned Last=0,Next=0,Seed=1;
inline std::array<bool,133> Visited{};
inline std::array<Point,133> Entry{};
inline std::array<unsigned,133> Pending{},Retry{},Attempts{};
inline Point Position(void* u){return {Amazon::X(u),Amazon::Y(u)};}
inline bool Same(void* u,int cls){return u&&Curses::Monster(u)&&static_cast<int*>(u)[1]==cls;}
inline int Canonical(int cls){for(unsigned i=0;i<std::size(Units);++i)if(Units[i]==cls)return Originals[i];return cls;}
inline bool Private(int cls){return cls==PhotonCannon||std::find(std::begin(Units),std::end(Units),cls)!=std::end(Units)||std::find(std::begin(Buildings),std::end(Buildings),cls)!=std::end(Buildings);}
inline void Log(const char* text,int area,int race){League::log(text,area,race+3);}
inline void Reset(void* game){unsigned now=Ramp::Frame(game);if(Game!=game||now<Last){Game=game;Events.clear();Visited={};Entry={};Pending={};Retry={};Attempts={};Next=0;Seed=unsigned(GetTickCount())|1;}Last=now;}
inline void Finish(Event& e){if(e.done)return;e.done=true;for(auto& b:e.buildings)League::retire(1,b.cls,b.id);for(auto& m:e.mobs)League::retire(1,m.cls,m.id);Log("SC2 event removed",e.area,e.race);}
inline bool Immune(void* unit){if(!unit)return false;unsigned id=Barbarian::Id(unit);for(auto& e:Events)if(!e.done)for(unsigned i=0;i<e.buildings.size();++i)if(e.buildings[i].id==id&&Same(unit,e.buildings[i].cls))return Protected(e.buildings,i);return false;}
inline int WeightedDamage(int diff,int level,int weight,bool trial){
 int damage=League::LevelCurve[diff][level][1]*weight/100;
 return trial?int(std::min<int64_t>(1000000,int64_t(damage)*Arena::Current.damagePercent()/100)):damage;
}
inline void Balance(void* unit,const Event& e,int hpWeight,int damageWeight){
 int diff=std::clamp(int(static_cast<unsigned char*>(Game)[0x104]),0,2),level=e.trial?std::clamp(e.level,1,511):League::SpawnLevel(Game,unit,e.level);
 int hp=int(std::clamp<int64_t>(int64_t(League::LevelCurve[diff][level][0])*hpWeight*256/100,256,0x3fffffff));
 if(e.trial)hp=int(std::clamp<int64_t>(int64_t(hp)*Arena::Current.lifePercent()/100,256,0x3fffffff));
 // Apply once to the scaled HP, preserving the fixed-point life limit.
 const int cls=static_cast<int*>(unit)[1];
 const bool boosted=!e.trial&&BossEvent::member(e.area,cls);
 if(Structure(cls))hp=int(std::min<int64_t>(0x7fffff00,3LL*hp));
 if(boosted)hp=BossEvent::life(hp);
 Ramp::SetUnit(unit,12,level,0);Ramp::SetUnit(unit,7,hp,0);Ramp::SetUnit(unit,6,hp,0);
 // Stronghold defenders and gate reinforcements share the level-120 League curve.
 // Preserve zero XP for event waves outside the Stronghold and disposable hazards.
 int xp=0;
 if(!e.trial&&(e.area==171||e.area==172)){
  int factor=cls==1806?84:cls==1856?32:cls==1855?2:cls==1805?84:cls==1804?50:(cls==1803||cls==1851)?32:
   (cls==1799||cls==1852||std::find(std::begin(Units),std::end(Units),cls)!=std::end(Units))?2:0;
  xp=int(std::min<int64_t>(0x7fffffff,int64_t(League::LevelCurve[diff][120][2])*factor));
 }
 Ramp::SetUnit(unit,13,boosted?xp/2:xp,0);
 for(int stat:{21,22,23,24,48,49,50,51,52,53,54,55,57,58})Ramp::SetUnit(unit,stat,0,0);
 int damage=WeightedDamage(diff,level,damageWeight,e.trial);
 Ramp::SetUnit(unit,21,damage,0);Ramp::SetUnit(unit,22,damage*5/4,0);
 if(e.trial)Arena::MonsterBonuses(unit);
 // Troops only: native movement/attack speed and custom spell attack cadence.
 if(std::find(std::begin(Units),std::end(Units),static_cast<int*>(unit)[1])!=std::end(Units))
  for(int stat:{67,68,105})Ramp::SetUnit(unit,stat,Ramp::GetUnit(unit,stat,0)+25,0);
 if(boosted)BossEvent::haste(unit);
}
inline bool Clear(void* player,Point at,int radius,bool trial){
 auto* room=League::RoomAt(SoulHarvest::Room(player),at.x,at.y);if(!room||League::RoomArea(room)!=Arena::Level(player))return false;
 if(trial&&!Arena::SafePosition(at.x,at.y))return false;
 for(int x=-radius;x<=radius;++x)for(int y=-radius;y<=radius;++y){League::Point q{at.x+x,at.y+y},found=q;if(!League::FreePosition(room,&found,&found,1,0x3e01,0xc01,0)||found.x!=q.x||found.y!=q.y)return false;}
 return true;
}
inline bool Place(void* player,int race,bool trial){
 Event e;e.race=race;e.area=Arena::Level(player);e.owner=Barbarian::Id(player);e.trial=trial;
 e.level=trial?Progression::WaveLevel(Arena::Current.wave):League::ZoneBaseline[std::clamp(int(static_cast<unsigned char*>(Game)[0x104]),0,2)][e.area][0];
 Point origin=Position(player);
 // A full base must fit even when the player is standing at an arena edge.
 // Largest Protoss footprint: 24 offset + 14 spread + 5 clearance subtiles.
 if(trial){int left=(2000+100*(Arena::Current.stage-1))*5;
  origin.x=std::clamp(origin.x,left+55,left+105);origin.y=std::clamp(origin.y,10055,10105);}
 const unsigned count=(race?4u:7u)+Random(Seed)%2;std::vector<Point> positions;std::vector<int> kinds;
 for(int attempt=0;attempt<12;++attempt){positions.clear();kinds.clear();double angle=(Random(Seed)%6283)/1000.;
  Point center{origin.x+int(24*std::cos(angle)),origin.y+int(24*std::sin(angle))};
  for(unsigned i=0;i<count;++i){Point p;int kind;
   if(!race){static constexpr Point offsets[]={{0,0},{-14,-10},{14,10},{-14,10},{14,-10},{0,-13},{0,13},{-14,0}};
    kind=i==0?2:i<3?0:i<5?1:CannonKind;p={center.x+offsets[i].x,center.y+offsets[i].y};}
   else{double a=angle+6.28318530718*i/count;double radius=NydusRadius(Random(Seed));p={origin.x+int(radius*std::cos(a)),origin.y+int(radius*std::sin(a))};kind=3;}
   if((!trial&&Distance(p,Entry[e.area])<45*45)||!Clear(player,p,kind==2?5:4,trial))break;
   positions.push_back(p);kinds.push_back(kind);
  }
  if(positions.size()==count)break;
 }
 if(positions.size()!=count)return false;
 for(unsigned i=0;i<count;++i){Point p=positions[i];int k=kinds[i];auto* room=League::RoomAt(SoulHarvest::Room(player),p.x,p.y);
  const int cls=k==CannonKind?PhotonCannon:Buildings[k];
  void* u=MonsterRuntime::Spawn(Game,room,p.x,p.y,cls,1,-1,0);
  if(!u||Arena::Level(u)!=e.area||Distance(Position(u),p)>4){if(u)League::retire(1,cls,Barbarian::Id(u));for(auto& b:e.buildings)League::retire(1,b.cls,b.id);return false;}
  Building b;b.id=Barbarian::Id(u);b.cls=cls;b.kind=k;b.at=Position(u);if(k==1||k==3){b.roster=Composition(race,Random(Seed));if(trial){const auto original=b.roster.size();for(size_t n=0;n<(original+1)/2;++n)b.roster.push_back(b.roster[n]);}}
  Balance(u,e,k==2?4200:k==0?1600:k==CannonKind?4000:2500,0);e.level=std::max(e.level,Ramp::GetUnit(u,12,0));Ramp::SetUnit(u,74,0,0);
  const int xpFactor=k==2?84:(k==0||k==CannonKind)?32:50;const int diff=std::clamp(int(static_cast<unsigned char*>(Game)[0x104]),0,2);
  const int level=std::clamp(Ramp::GetUnit(u,12,0),1,511);
  // Match the Stronghold shot (~650 at level 120 Normal) without a native melee hit.
  if(k==CannonKind)b.shotDamage=WeightedDamage(diff,level,465,trial);
  Ramp::SetUnit(u,13,int(std::min<int64_t>(0x7fffffff,int64_t(League::LevelCurve[diff][level][2])*xpFactor)),0);
  e.buildings.push_back(std::move(b));
 }
 e.start=Last;e.nextWave=Last;Events.push_back(std::move(e));Log("SC2 event started (30s waves, 60s deadline)",e.area,race);return true;
}
inline void Spawn(Event& e,Building& b,void* player){
 unsigned elapsed=Last-e.start;
 unsigned wave=!e.trial&&e.area==171?elapsed*3/250:elapsed/125;
 unsigned slice=std::min<unsigned>(unsigned(b.roster.size()),(wave+1)*(unsigned(b.roster.size())+5)/6);
 int tries=0;while(b.cursor<slice&&tries++<8&&e.mobs.size()<200){int index=b.roster[b.cursor];double a=(Random(Seed)%6283)/1000.;Point p{b.at.x+int(6*std::cos(a)),b.at.y+int(6*std::sin(a))};
  auto* room=League::RoomAt(SoulHarvest::Room(player),p.x,p.y);if(!room)continue;
  void* u=MonsterRuntime::Spawn(Game,room,p.x,p.y,Units[index],1,-1,0);if(!u)continue;
  if(Arena::Level(u)!=e.area){League::retire(1,Units[index],Barbarian::Id(u));continue;}
  Balance(u,e,LifeWeights[index],DamageWeights[index]);Assassin::SetTarget(u,player);e.mobs.push_back({Barbarian::Id(u),Units[index]});++b.cursor;
 }
}
// Called by the native TC hook before any item is made. Timeout never calls this.
inline bool Loot(void* game,void* unit,void* killer,unsigned short tc,std::uintptr_t a5,std::uintptr_t a6,std::uintptr_t a7,std::uintptr_t a8,std::uintptr_t a9,std::uintptr_t a10){
 if(!Curses::Monster(unit)||!Private(static_cast<int*>(unit)[1]))return false;
 if(Game!=game)return true;unsigned now=Ramp::Frame(game);
 for(auto& e:Events)if(!e.done&&now-e.start<DeadlineFrames)for(unsigned i=0;i<e.buildings.size();++i){auto& b=e.buildings[i];
  if(b.id!=Barbarian::Id(unit)||!Same(unit,b.cls))continue;
  if(b.paid||Protected(e.buildings,i)||(b.kind!=2&&b.kind!=3))return true;
  b.paid=true;int rolls=RewardTotal(e.level);if(b.kind==3)rolls=RewardShare(rolls,int(e.buildings.size()),int(i));
  if(e.trial)rolls=Arena::Current.halfLoot(rolls);
  for(int n=0;n<rolls;++n)MonsterRuntime::OriginalDrop(game,unit,killer,static_cast<unsigned short>(tc+RewardTier(e.level)),a5,a6,a7,a8,a9,a10);
  if(e.trial&&MythicalWin(b.kind,Arena::Current.lootRollPercent(),Random(Seed)))MonsterRuntime::OriginalDrop(game,unit,killer,MythicalTreasure,a5,a6,a7,a8,a9,a10);
  Log("SC2 building reward",e.area,e.race);return true;
 }return true;
}
inline void Death(void* game,unsigned id,int cls,unsigned now){
 if(Game!=game)return;for(auto& e:Events)if(!e.done)for(auto& b:e.buildings)if(b.id==id&&b.cls==cls&&!b.dead){b.dead=true;b.diedAt=now;}
}
inline bool TrialBusy(){for(auto& e:Events)if(e.trial&&!e.done)return true;return false;}
inline void TrialSpawn(void* player,unsigned now){Reset(Arena::Game);if(Place(player,Arena::Current.bonuses[int(Arena::Mod::LeagueWave)]-4,true)){Arena::Pending=0;Arena::Current.phase=Arena::Phase::Fighting;Arena::Publish("Destroy the buildings within 60 seconds. Waves stop after 30 seconds.");}else if(now>=Arena::SpawnDeadline){
 // Placement is not a victory or a failure. Keep this wave pending, like ordinary waves.
 Arena::SpawnDeadline=now+250;Arena::ReadyAt=now+25;
 Arena::Publish("Waiting for free ground for the invasion buildings.");}}
struct CannonShot{unsigned impact=0;int tx=0,ty=0;BossEvent::Cadence cadence{};};
template<class Tower>
inline void ShootCannon(Tower& s,void* u,void* player,int x,int y,unsigned now,int damage,CannonShot* extra=nullptr){
 int a=Amazon::X(u),b=Amazon::Y(u);
 auto resolve=[&](auto& shot){
  if(shot.impact&&now>=shot.impact){
   shot.impact=0;
   MonsterRuntime::Area(MonsterRuntime::Key(u),shot.tx,shot.ty,damage,4,4);
  }
 };
 resolve(s);
 if(extra)resolve(*extra);
 int dx=a-x,dy=b-y;
 if((!s.impact||(extra&&!extra->impact))&&now>=s.next&&dx*dx+dy*dy<=102*102){
  unsigned flight=15*std::max(1,int(std::ceil(std::hypot(double(dx),double(dy))/34.0)));
  // A long-range shot can take 45 frames. Allow the next event shot
  // to launch on time without shortening its warning or losing the first.
  if(s.impact){extra->impact=now+flight;extra->tx=x;extra->ty=y;}
  else{s.tx=x;s.ty=y;s.impact=now+flight;}
  s.next=extra?extra->cadence.next(now,s.next,40):now+40;
  SC2Ground::Animate(u,player);
  SC2Ground::DirectedVisual(u,FX::echo,a,b,x,y,flight);
  SC2Ground::Visual(u,FX::shield,x,y,flight);
 }
}
inline void Frame(void* game){
 if(!game||!League::Allocate||!League::RoomAt||!League::FreePosition)return;Reset(game);if(Last<Next)return;Next=Last+5;
 for(auto& e:Events){if(e.done)continue;
  bool trialActive=Arena::Current.phase==Arena::Phase::Fighting||Arena::Current.phase==Arena::Phase::Countdown;
  if((e.trial&&(!trialActive||!Arena::ArenaLevel(Arena::Player())))||Last-e.start>=DeadlineFrames){Finish(e);continue;}
  void* player=Curses::Find(game,0,e.owner);if(!player||Arena::Level(player)!=e.area)continue;
  for(auto& b:e.buildings){void* u=Curses::Find(game,1,b.id);if(!Same(u,b.cls))continue;if(!MonsterRuntime::Living(u)&&!b.dead){b.dead=true;b.diedAt=Last;}}
  for(unsigned i=0;i<e.buildings.size();++i){auto& b=e.buildings[i];void* u=Curses::Find(game,1,b.id);if(!Same(u,b.cls))continue;
   if(b.dead){if(Last>=b.diedAt+75)League::retire(1,b.cls,b.id);continue;}
   // Resistance also blocks poison/periodic damage outside direct hit callbacks.
   bool shield=Protected(e.buildings,i);for(int stat:{36,37,39,41,43,45})Ramp::SetUnit(u,stat,shield?1000:0,0);
   if(b.kind==CannonKind&&MonsterRuntime::Living(player))
    ShootCannon(b,u,player,Amazon::X(player),Amazon::Y(player),Last,b.shotDamage);
   if(Last-e.start<SpawnFrames&&!b.roster.empty())Spawn(e,b,player);
  }
  for(auto& m:e.mobs){void* u=Curses::Find(game,1,m.id);if(Same(u,m.cls)&&MonsterRuntime::Living(u))Assassin::SetTarget(u,player);}
  if(std::all_of(e.buildings.begin(),e.buildings.end(),[](auto& b){return b.dead;})){Finish(e);}
 }
 AuraFeatures::Units(game,0,[&](void* p){if(!MonsterRuntime::Living(p))return;int area=Arena::Level(p);if(area<0||area>=133||!Outdoor(area)||Last<100)return;
  if(!Visited[area]){Visited[area]=true;Entry[area]=Position(p);Pending[area]=TestMask(area)?TestMask(area):Roll(Seed);League::log("SC2 independent roll mask",area,int(Pending[area]));}
  if(!Pending[area]||Last<Retry[area]||Distance(Position(p),Entry[area])<60*60)return;
  Retry[area]=Last+75;++Attempts[area];for(int race=0;race<2;++race)if((Pending[area]&(1u<<race))&&Place(p,race,false))Pending[area]&=~(1u<<race);
  // Keep a winning roll pending while exploring; crowded initial rooms must not erase it.
  if(Pending[area]&&Attempts[area]%30==0)League::log("SC2 waiting for open space",area,int(Pending[area]));
 });
}
inline void Install(){League::AdditionalDeath=Death;SC2Ground::CanonicalClass=Canonical;MonsterRuntime::CustomLoot=Loot;Arena::SpawnSC2Wave=TrialSpawn;Arena::SC2WaveBusy=TrialBusy;}
}
