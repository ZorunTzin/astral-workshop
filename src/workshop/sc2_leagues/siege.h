#pragma once
#include "domain.h"
namespace Siege {
constexpr int Base=171,  X=13560,Y=10000;
constexpr int Pylon=1803, Gate=1804, Nexus=1805, Cannon=1851;
struct Slot {
 int x,y,cls,percent;
 unsigned id=0, next=0, impact=0;
 int tx=0,ty=0; unsigned attempts=0;
 bool spawned=false,dead=false,alerted=false,paid=false;
 SC2League::Building gate{};
 unsigned start=0,missingSince=0;
 int savedHp=0;
 bool building() const {return cls==Pylon||cls==Gate||cls==Nexus||cls==Cannon;}
};
inline std::vector<Slot> Layout(unsigned seed){
 std::vector<Slot> v;
 auto put=[&](int x,int y,int c,int scale=100){v.push_back({X+x,Y+y,c,scale});};
 auto platoon=[&](int x,int y,int scale,bool mixed){
  constexpr int roster[]={1818,1820,1821,1819,1822,1823,1824,1825,1799,1826};
  for(int i=0;i<10;++i)put(x+i%5*6,y+i/5*9,roster[mixed?i:i%3],scale);
 };
 for(int x:{54,92,130})for(int y=26;y<=266;y+=40)platoon(x,y,100,false);
 for(int x:{168,206,244})for(int y:{131,160})platoon(x,y,180,false);
 auto outpost=[&](int x,int y,bool nexus){
  put(x-10,y,Pylon);put(x+10,y,Pylon);
  put(x,y-11,Cannon);put(x,y+11,nexus?Nexus:Cannon);put(x,y,Gate);
 };
 for(int y:{124,176})outpost(205,y,false);
 for(int side:{-1,1}){
  for(int dist:{31,98})outpost(307,150+side*dist,dist==31);
  outpost(392,150+side*57,true);outpost(473,150+side*26,false);
  for(int x:{280,335,375,420,460,505}){
   int width=(600-x-25)*2/5;
   for(int a=14;a<=width;a+=32)platoon(x,145+side*a,165,true);
  }
 }
 // Reserve the fixed objectives before placing mobile defenders.
 std::stable_partition(v.begin(),v.end(),[](const Slot& s){return s.building();});
 // Shuffle only the 300 mobile defenders beyond the choke. Leave the portal apron clear.
 for(auto& s:v)if(!s.building()&&s.x>=X+280){
  for(int tries=0;tries<128;++tries){
   int x=278+int(SC2League::Random(seed)%259);
   int margin=((x/5+1-51)/10)*20+10;
   int y=margin+int(SC2League::Random(seed)%(300-2*margin));
   bool clear=true;
   for(auto& other:v){
    if(&other==&s)continue;
    int dx=other.x-X-x,dy=other.y-Y-y;
    if(dx*dx+dy*dy<(other.building()?64:25)){clear=false;break;}
   }
   if(clear){s.x=X+x;s.y=Y+y;break;}
  }
 }
 return v;
}
inline std::vector<Slot> slots;
inline void* session=nullptr;
inline unsigned last=0;
inline bool entered=false;
constexpr int Entrance=585,Return=621;
inline unsigned gates[2]={},cooldown=0;
inline unsigned waitForRooms=0;
inline bool Loot(void* g,void* u,void* killer,unsigned short tc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t h){
 if(g==session&&SC2League::Same(u,Nexus)){
  for(auto& slot:slots)if(slot.spawned&&slot.cls==Nexus&&slot.id==Barbarian::Id(u)){
   if(!slot.paid&&MonsterRuntime::OriginalDrop){
    slot.paid=true;
    for(int i=0;i<SC2League::RewardTotal(120);++i)
     MonsterRuntime::OriginalDrop(g,u,killer,static_cast<unsigned short>(tc+SC2League::RewardTier(120)),a,b,c,d,e,h);
    if(Ramp::Log)Ramp::Log("Domain: Nexus Protoss rewards tier 2");
   }
   return true;
  }
 }
 return Domain::loot(g,u,killer,tc,a,b,c,d,e,h);
}
// DS1 columns relative to tile 148. At a vertical step both adjoining
// edges matter. Keep one subtile of clearance beyond every wall cell.
inline int edge(int tile){
 if(tile<0||tile>120)return 1000;
 if(tile>=36&&tile<=51)return 20;
 return std::max(0,(tile-51)/10*4);
}
inline Domain::Point floorPoint(int x,int y){
 if(x>=610)return {std::clamp(x,616,718),std::clamp(y,101,203)};
 Domain::Point best{16,150};int distance=1000000;
 for(int i=1;i<120;++i){
  int e=std::max({edge(i-1),edge(i),edge(i+1)});
  if(e>=30)continue;
  int left=i*5,right=left+4;
  int px=std::clamp(x,left,right),py=std::clamp(y,e*5+6,298-e*5);
  if(edge(i-2)>e&&px==left)++px;
  if(edge(i+2)>e&&px==right)--px;
  int d=(x-px)*(x-px)+(y-py)*(y-py);
  if(d<distance){distance=d;best={px,py};if(!d)break;}
 }
 return best;
}
inline void Passage(void* g,void* p,int x,int y,unsigned now){
 for(int i=0;i<2;++i){
  int gx=X+(i?Return:Entrance),gy=Y+150;
  if(abs(x-gx)>75||abs(y-gy)>60)continue;
  if(League::Allocate&&(!gates[i]||!Curses::Find(g,2,gates[i]))){
   void* r=League::RoomAt(SoulHarvest::Room(p),gx,gy);
   if(r&&League::RoomArea(r)==Base)
    if(auto* gate=League::Allocate(2,590+i,gx,gy,g,r,1,2,0,nullptr))gates[i]=Barbarian::Id(gate);
  }
  if(now<cooldown||!Amazon::Relocate||abs(x-gx)>4||abs(y-gy)>4)continue;
  int landing=X+(i?Entrance-10:Return+10);
  auto* dst=League::RoomAt(SoulHarvest::Room(p),landing,gy);
  if(!dst||League::RoomArea(dst)!=Base)continue;
  if(!i&&!Domain::f.won&&!Domain::f.id&&!Domain::prepare(p)){
   if(!waitForRooms)waitForRooms=now;
   if(now-waitForRooms<25)continue;
   if(Arena::Context)Arena::Context->LogWarn("Domain: loading distant crystal rooms from landing site");
  }
  waitForRooms=0;
  Amazon::Relocate(g,p,nullptr,landing,gy,0,0);
  cooldown=now+20;return;
 }
}
inline bool Shield(const Slot& b){
 if(!b.building()||b.dead||b.cls==Pylon)return false;
 for(auto& p:slots)if(p.cls==Pylon&&!p.dead&&
   SC2League::Distance({p.x,p.y},{b.x,b.y})<=24*24)return true;
 return false;
}
inline bool Immune(void* game,void* u){
 if(game!=session||!u||!Curses::Monster(u)||Arena::Level(u)!=Base)return false;
 for(auto& s:slots)if(s.spawned&&s.id==Barbarian::Id(u)&&SC2League::Same(u,s.cls))return Shield(s);
 return false;
}
inline void Death(void* g,unsigned id,int cls,unsigned now){
 Domain::death(g,id,cls,now);
 SC2League::Death(g,id,cls,now);
 if(g==session)for(auto& s:slots)if(s.spawned&&s.id==id&&s.cls==cls)s.dead=true;
}
inline void Shoot(Slot& s,void* u,void* player,int x,int y,unsigned now){
 int a=Amazon::X(u),b=Amazon::Y(u);
 if(s.impact&&now>=s.impact){
  s.impact=0;
  MonsterRuntime::Area(MonsterRuntime::Key(u),s.tx,s.ty,650,4,4);
 }
 int dx=a-x,dy=b-y;
 if(!s.impact&&now>=s.next&&dx*dx+dy*dy<=102*102){
  unsigned flight=15*std::max(1,int(std::ceil(std::hypot(double(dx),double(dy))/34.0)));
  s.tx=x;s.ty=y;s.impact=now+flight;s.next=now+40;
  SC2Ground::Animate(u,player);
  SC2Ground::DirectedVisual(u,FX::echo,a,b,x,y,flight);
  SC2Ground::Visual(u,FX::shield,x,y,flight);
 }
}
inline void Frame(void* g){
 if(!g||SC2League::Game!=g||SC2Ground::Game!=g||MonsterRuntime::Game!=g||
    !Arena::Level||!League::RoomAt||!League::RoomArea||!MonsterRuntime::Spawn)return;
 unsigned now=Ramp::Frame(g);
 if(session!=g||now<last){Domain::reset(g,now);session=g;slots=Layout(unsigned(GetTickCount())|1u);entered=false;gates[0]=gates[1]=cooldown=last=waitForRooms=0;}
 if(now-last<5){
  if(g==Domain::f.game&&Domain::f.id&&!Domain::f.lethal&&!Domain::f.paused&&!Domain::f.won){
   auto* viewer=Curses::Find(g,0,Domain::f.viewer);
   if(!viewer||!MonsterRuntime::Living(viewer)||Arena::Level(viewer)!=Base||Amazon::X(viewer)<X+610){Domain::pause();return;}
   if(now>Domain::f.last){
    Domain::f.last=now;

    viewer=Curses::Find(g,0,Domain::f.viewer);
    if(viewer&&MonsterRuntime::Living(viewer)&&Arena::Level(viewer)==Base&&Amazon::X(viewer)>=X+610)
     Domain::publish(Domain::pos(viewer),now);
    else Domain::pause();
   }
  }
  return;
 }
 last=now;
 Domain::reset(g,now);
 void* p=nullptr;
 AuraFeatures::Units(g,0,[&](void* u){if(!p&&Arena::Level(u)==Base&&MonsterRuntime::Living(u))p=u;});
 if(Domain::f.lethal&&!Domain::f.won){
  Domain::finish();
  if(now-Domain::f.finish>=75){
   Domain::f.won=true;
   if(!Domain::f.paid&&Ramp::Log)Ramp::Log("Domain: no native reward callback");
  }
 }
 if(!p){Domain::pause();Arena::SiegeTargets=-1;return;}
 Domain::reap();
 int x=Amazon::X(p),y=Amazon::Y(p);
 if(!entered){
  if(Amazon::Relocate&&(abs(x-X-16)>12||abs(y-Y-150)>12))Amazon::Relocate(g,p,nullptr,X+16,Y+150,0,0);
  entered=true;return;
 }
 SC2League::Event e{};e.area=Base;e.level=120;
 auto safe=floorPoint(x-X,y-Y);
 if(Amazon::Relocate&&(x!=X+safe.x||y!=Y+safe.y)){
  auto* dst=League::RoomAt(SoulHarvest::Room(p),X+safe.x,Y+safe.y);
  if(dst&&League::RoomArea(dst)==Base){
   Amazon::Relocate(g,p,nullptr,X+safe.x,Y+safe.y,0,0);
   x=Amazon::X(p);y=Amazon::Y(p);
  }
 }
 // Stage the first crystal on the approach.
 if(x>=X+500&&x<X+610&&!Domain::f.won&&!Domain::f.id)Domain::prepare(p);
 if(x==X+safe.x&&y==Y+safe.y)Passage(g,p,x,y,now);
 x=Amazon::X(p);y=Amazon::Y(p);
 if(x>=X+610){Arena::SiegeTargets=-2;Domain::f.viewer=Barbarian::Id(p);if(Amazon::Relocate&&GuardianCombat::ToggleState)Domain::tick(p);return;}
 Domain::pause();
 int remaining=0,spawnBudget=64;
 for(auto& s:slots){
  if(s.dead)continue;
  if(s.building())++remaining;
  if(s.spawned){
   if(!s.building()){
    if(!s.alerted&&abs(x-s.x)<=40&&abs(y-s.y)<=40){
     auto* mob=Curses::Find(g,1,s.id);
     if(SC2League::Same(mob,s.cls)&&MonsterRuntime::Living(mob)){Assassin::SetTarget(mob,p);s.alerted=true;}
    }
    continue;
   }
   void* u=Curses::Find(g,1,s.id);
   if(!SC2League::Same(u,s.cls)||Arena::Level(u)!=Base){
    // Confirm absence near the original site before restoring an unloaded building.
    if(abs(x-s.x)>42||abs(y-s.y)>42){s.missingSince=0;continue;}
    void* site=League::RoomAt(SoulHarvest::Room(p),s.x,s.y);
    if(!site||League::RoomArea(site)!=Base){s.missingSince=0;continue;}
    if(!s.missingSince)s.missingSince=now;
    if(now-s.missingSince<50)continue;
   }else{
    s.missingSince=0;s.savedHp=Ramp::GetUnit(u,6,0);
    if(s.savedHp<=0){s.dead=true;continue;}
   bool protectedNow=Shield(s);
   for(int stat:{36,37,39,41,43,45})if(Ramp::GetUnit(u,stat,0)!=(protectedNow?1000:0))Ramp::SetUnit(u,stat,protectedNow?1000:0,0);
   if(s.cls==Gate&&abs(x-s.x)<42&&abs(y-s.y)<42){
    if(!s.start)s.start=now;
    if(now-s.start>=SC2League::SpawnFrames)continue;
    e.start=s.start;
    SC2League::Spawn(e,s.gate,p);
   }
   if(s.cls==Cannon)Shoot(s,u,p,x,y,now);
   continue;
   }
  }
  // Populate every loaded room in advance. Bound work per tick and retry unloaded rooms.
  if(!spawnBudget)continue;
  int sx=s.x,sy=s.y;
  if(s.building()){
   constexpr int offsets[][2]={{0,0},{3,0},{-3,0},{0,3},{0,-3}};
   auto& offset=offsets[s.attempts++%5];sx+=offset[0];sy+=offset[1];
  }
  void* room=League::RoomAt(SoulHarvest::Room(p),sx,sy);
  if(!room||League::RoomArea(room)!=Base)continue;
  --spawnBudget;
  void* u=MonsterRuntime::Spawn(g,room,sx,sy,s.cls,1,-1,0);
  if(!u)continue;
  if(Arena::Level(u)!=Base){League::retire(1,s.cls,Barbarian::Id(u));continue;}
  bool restoring=s.spawned;
  s.spawned=true;s.id=Barbarian::Id(u);s.next=now+30;s.impact=s.missingSince=0;
  if(s.building()){
   SC2League::Balance(u,e,s.cls==Nexus?6200:s.cls==Cannon?4000:2600,0);
   Ramp::SetUnit(u,74,0,0);
   if(restoring&&s.savedHp>0)Ramp::SetUnit(u,6,std::min(s.savedHp,int(Ramp::GetUnit(u,7,0))),0);
   s.savedHp=Ramp::GetUnit(u,6,0);
   if(s.cls==Gate){
    s.gate.at=SC2League::Position(u);
    s.gate.id=s.id;
    if(!restoring)s.gate.roster=SC2League::Composition(0,SC2League::Random(SC2League::Seed));
   }
  }else{
   // Colossus has a native ground class but no League roster index.
   int i=s.cls==1799?18:s.cls-1807;
   SC2League::Balance(u,e,SC2League::LifeWeights[i]*s.percent/100,SC2League::DamageWeights[i]*s.percent/100);
   if(abs(x-s.x)<=40&&abs(y-s.y)<=40){Assassin::SetTarget(u,p);s.alerted=true;}
  }
 }
 Arena::SiegeTargets=remaining;
}
}
