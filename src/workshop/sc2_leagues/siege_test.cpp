#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main
#include <memory>
std::vector<std::unique_ptr<Unit>> mobs;
unsigned char spawnedRankData[128]{};
int created=0,deleted=0,portalsDeleted=0,arenaCasts=0;bool full=false,blockSpawn=false;
D2RL::PluginContext ctx{};
int __fastcall AX(void* p){return static_cast<Unit*>(p)->x;}
int __fastcall AY(void* p){return static_cast<Unit*>(p)->y;}
void* __fastcall ARoom(void* p){return reinterpret_cast<void*>(uintptr_t(static_cast<Unit*>(p)->room));}
int __fastcall ALevel(const void* p) noexcept{return static_cast<const Unit*>(p)->room;}
void* __fastcall AFind(void*,int type,unsigned id){if(!type&&id==player.id)return &player;for(auto& p:mobs)if(p&&p->id==id)return p.get();return nullptr;}
void __fastcall ATarget(void*,void*){}
void __fastcall ADelete(void*,void* p){if(static_cast<Unit*>(p)->type==2){++portalsDeleted;return;}for(auto& u:mobs)if(u.get()==p){u.reset();++deleted;}}
int removed=0;
void __fastcall ARoomDelete(void*,unsigned,unsigned){++removed;}
void* __fastcall ASpawn(void*,void*,int x,int y,int cls,int,int,unsigned short){if(blockSpawn)return nullptr;auto p=std::make_unique<Unit>();p->type=1;p->id=100+unsigned(mobs.size());p->cls=cls;p->room=player.room;p->x=x;p->y=y;p->stats[6]=p->stats[7]=1000;p->stats[12]=100;p->stats[13]=Progression::NativeHellXP[100];void* rankData=spawnedRankData;std::memcpy(p->native,&rankData,8);auto raw=p.get();mobs.push_back(std::move(p));return raw;}
int calls=0;
int main(){setbuf(stdout,nullptr);SC2League::Game=SC2Ground::Game=MonsterRuntime::Game=game;
 Ramp::GetUnit=GetUnit;Ramp::SetUnit=SetUnit;Curses::X=AX;Curses::Y=AY;Curses::Find=AFind;
 SoulHarvest::Room=ARoom;Assassin::SetTarget=ATarget;MonsterRuntime::Spawn=ASpawn;Arena::Level=ALevel;
 League::RoomAt=[](void* r,int,int)->void*{return r;};
 League::RoomArea=[](const void* r) noexcept->int{return int(reinterpret_cast<uintptr_t>(r));};
 Amazon::Relocate=[](void*,void* u,void*,int x,int y,int,int){assert(u==&player);player.x=x;player.y=y;++calls;};
 Arena::SealPortal::Original=[](void*,void*,void*,int,int,int,void**,int,int)->int{assert(false);return 0;};
 void* p=&player;std::memcpy(game+0x2230,&p,8);player.stats[6]=10000;player.room=171;
 unsigned n=100;
 assert(Siege::floorPoint(16,3).y==6&&Siege::floorPoint(632,99).y==101);
 assert(Siege::floorPoint(206,100).y==106&&Siege::floorPoint(206,204).y==198);
 assert(Siege::floorPoint(601,150).x==598&&Siege::floorPoint(615,150).x==616);
 for(int x=0;x<=720;++x){
  auto inner=Siege::floorPoint(x,150);
  if(inner.x!=x)continue;
  int lo=150,hi=150;
  while(Siege::floorPoint(x,lo-1).y==lo-1&&Siege::floorPoint(x,lo-1).x==x)--lo;
  while(Siege::floorPoint(x,hi+1).y==hi+1&&Siege::floorPoint(x,hi+1).x==x)++hi;
  std::printf("SAFE %d %d %d\n",x,lo,hi);
 }
 auto step=[&](int x,int y){player.x=x;player.y=y;Frame(n+=5);Siege::Frame(game);};
 step(13576,10150);
 int count=0;for(auto& s:Siege::slots)if(s.building()&&!s.dead)++count;
 assert(count==50);
 assert(!calls);
 step(13576,10150);
 for(auto& s:Siege::slots)if(s.building()){assert(s.spawned);s.next=999999;}
 for(int j=0;j<12;++j)step(13576,10150);
 for(auto& s:Siege::slots){
  assert(s.spawned);
  int factor=s.cls==Siege::Nexus?84:s.cls==Siege::Gate?50:s.building()?32:2;
  assert(GetUnit(AFind(game,1,s.id),13,0)==League::LevelCurve[game[0x104]][120][2]*factor/2);
 }
 blockSpawn=true;
 step(Siege::X+585,10150);
 assert(!calls&&!Domain::f.id&&Siege::waitForRooms);
 blockSpawn=false;
 step(Siege::X+536,10150);
 for(auto c:Domain::f.stones)assert(c.id&&Domain::find(c.id,Domain::Crystal));
 assert(!Domain::f.id);
 step(Siege::X+585,10150);assert(calls==1&&player.x==Siege::X+631&&Arena::SiegeTargets==-2);
 step(Siege::X+621,10150);assert(calls==1);
 n+=25;step(Siege::X+621,10150);assert(calls==2&&player.x==Siege::X+575);
 assert(Siege::Layout(41).back().x!=Siege::Layout(43).back().x||Siege::Layout(41).back().y!=Siege::Layout(43).back().y);
 for(auto& s:Siege::slots){s.next=999999;step(s.x,s.y);for(auto& t:Siege::slots)t.next=999999;assert(s.spawned);s.next=999999;std::printf("POS %d %d %d\n",s.x-13560,s.y-10000,s.cls);}
 assert(mobs.size()>Siege::slots.size());
 auto& v=Siege::slots;
 auto first=std::find_if(v.begin(),v.end(),[](auto& s){return s.cls==Siege::Pylon;});
 assert(!Siege::Shield(*first)&&Siege::Shield(first[2]));
 first->dead=true;assert(Siege::Shield(first[2]));
 first[1].dead=true;assert(!Siege::Shield(first[2]));first->dead=first[1].dead=false;
 auto old=first->id;
 mobs[old-100]->stats[6]=777;
 n+=1600;step(first->x,first->y);assert(first->id==old&&!first->dead);
 mobs[old-100].reset();step(first->x,first->y);assert(first->id==old);
 n+=50;step(first->x,first->y);assert(first->id!=old&&mobs[first->id-100]->stats[6]==777);
 Siege::Death(game,first->id,first->cls,n);mobs[first->id-100].reset();
 n+=100;step(first->x,first->y);assert(first->dead&&!mobs[first->id-100]);
 n=0;step(13576,10150);assert(!Siege::cooldown);
 static int aimed=0;
 Barbarian::ModeInfo=[](void*,int mode,void*){assert(mode==5);};
 Barbarian::ModeChange=[](void*,void* raw,int)->int{
  auto* bytes=static_cast<unsigned char*>(raw);void* target=nullptr;int x,y;
  std::memcpy(&target,bytes+0x10,8);std::memcpy(&x,bytes+0x18,4);std::memcpy(&y,bytes+0x1c,4);
  assert(target==&player&&x==player.x&&y==player.y);++aimed;return 1;
 };
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 Siege::Slot shot{player.x-8,player.y+3,Siege::Cannon,100};
 Unit tower{};tower.x=shot.x;tower.y=shot.y;tower.type=1;tower.cls=Siege::Cannon;
 Siege::Shoot(shot,&tower,&player,player.x,player.y,100);
 Siege::Shoot(shot,&tower,&player,player.x,player.y,105);
 assert(aimed==1&&shot.impact==115&&shot.next==127);
 tower.x=player.x-103;tower.y=player.y;shot.impact=0;
 Siege::Shoot(shot,&tower,&player,player.x,player.y,150);assert(aimed==1);
 tower.x++;Siege::Shoot(shot,&tower,&player,player.x,player.y,155);assert(aimed==2&&shot.impact==200);
 SC2League::Building cannon{};tower.x=player.x-10;tower.y=player.y;
 SC2League::ShootCannon(cannon,&tower,&player,player.x,player.y,200,75);
 assert(aimed==3&&cannon.impact==215&&cannon.next==240&&cannon.tx==player.x&&cannon.ty==player.y);
 tower.x=player.x-102;
 Siege::Shoot(shot,&tower,&player,player.x,player.y,185);
 assert(aimed==4&&shot.impact==200&&shot.extra.impact==230&&shot.next==208);
 // 1,600 frames, polled at 5-frame intervals. Keep both long flights distinct.
 Siege::Slot repeat{tower.x,tower.y,Siege::Cannon,100};
 for(unsigned tick=300;tick<1900;tick+=5)
  Siege::Shoot(repeat,&tower,&player,player.x,player.y,tick);
 assert(aimed==64);
 assert(Domain::stoneLife==1000000*256);
 // The domain never calls the old level portal.
 Amazon::Relocate=[](void*,void* u,void*,int x,int y,int,int){auto* v=static_cast<Unit*>(u);v->x=x;v->y=y;};
 GuardianCombat::ToggleState=[](void*,int,int){};
 Barbarian::ModeInfo=nullptr;Barbarian::ModeChange=nullptr;
 player.mode=1;player.stats[6]=1000;player.stats[7]=2000;player.stats[8]=400;player.stats[9]=500;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 static int stepHits=0;
 static Unit stepCarrier{};
 auto* boundary=ASpawn(game,nullptr,115,100,12,1,-1,0);
 auto* outside=ASpawn(game,nullptr,116,100,12,1,-1,0);
 auto* ally=ASpawn(game,nullptr,104,100,12,1,-1,0);SetUnit(ally,172,1,0);
 std::memcpy(game+0x2630,&boundary,8);std::memcpy(game+0x2638,&outside,8);std::memcpy(game+0x2640,&ally,8);
 Pulse::OriginalCreate=[](void*,void* raw)->void*{
  auto* a=static_cast<Pulse::Params*>(raw);
  if(a->missile!=1175)return nullptr;
  assert(a->owner==&player&&a->skill==727);
  SetUnit(&stepCarrier,21,111,0);SetUnit(&stepCarrier,54,22,0);SetUnit(&stepCarrier,56,50,0);
  return &stepCarrier;
 };
 Curses::NativeMissileHit=[](void*,void* m,void* v,int){
  assert(AX(v)==115&&GetUnit(m,21,0)==222&&GetUnit(m,54,0)==44&&GetUnit(m,56,0)==50);
  ++stepHits;return 1;
 };
 Domain::teleport=[](void*,void*,int skill,int){assert(skill==727);player.x=100;player.y=100;return 1;};
 assert(Domain::step(game,&player,1)&&player.stats[6]==1400&&player.stats[8]==500);
 Domain::teleport=[](void*,void*,int,int){return 0;};
 assert(!Domain::step(game,&player,1)&&player.stats[6]==1400);
 assert(stepHits==1);std::memset(game+0x2630,0,24);
 Curses::NativeMissileHit=nullptr;Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 n=500;step(14210,10150);
 auto& fight=Domain::f;
 const auto opened=n;
 assert(fight.openingUntil==opened+75);
 auto* boss=Domain::find(fight.id,Domain::Boss);assert(boss&&Domain::immune(game,boss));
 assert(EliteResistance::Scale(boss,100)==0);
 static int focus=0;
 Assassin::SetTarget=[](void* u,void* v){if(Domain::boss(u)&&v==&player)++focus;};
 Domain::pursue(boss,&player,Domain::pos(&player),n);
 Domain::pursue(boss,&player,Domain::pos(&player),n+5);
 assert(focus==2&&GetUnit(boss,21,0)>0);
 assert(GetUnit(boss,13,0)==League::LevelCurve[game[0x104]][120][2]*2);
 assert(GetUnit(boss,12,0)==120&&GetUnit(boss,7,0)==4000000*256);
 SetUnit(boss,6,0,0);step(14210,10150);
 assert(!fight.won&&GetUnit(boss,6,0)==4000000*256);
 unsigned char blocked[512]{};blocked[4]=3;
 int blast=500000;std::memcpy(blocked+0x134,&blast,4);
 assert(Domain::block(game,boss,blocked)&&blocked[4]==1&&Barbarian::ReadDamage(blocked,0x134)==0);
 League::Game=game;Barbarian::RoomDelete=ARoomDelete;Barbarian::DeleteUnit=ADelete;
 assert(fight.stones.size()==1);
 for(auto c:fight.stones){
  assert(Domain::immune(game,boss)&&GetUnit(Domain::find(c.id,1853),6,0)==Domain::stoneLife);
  static_cast<Unit*>(Domain::find(c.id,1853))->mode=12;
  Siege::Death(game,c.id,Domain::Crystal,n);
 }
 // Removing the first crystal instantly must not bypass the opening.
 assert(!Domain::shield()&&Domain::immune(game,boss));
 // A separately delivered hit/leech packet must be suppressed as well.
 Curses::BlockOpeningHit=BlockBossOpeningHit;
 static int leechCalls=0;
 Curses::OriginalHitLeech=[](void*,void*,void*,void*){++leechCalls;};
 SetUnit(boss,6,123,0);SetUnit(boss,7,456,0);
 blocked[4]=3;std::memcpy(blocked+0x134,&blast,4);
 Curses::OnHitLeech(game,&player,boss,blocked);
 assert(!leechCalls&&blocked[4]==1&&Barbarian::ReadDamage(blocked,0x134)==0);
 assert(GetUnit(boss,6,0)==Domain::bossLife&&GetUnit(boss,7,0)==Domain::bossLife);
 fight.last=opened+74;
 blocked[4]=3;
 std::memcpy(blocked+0x134,&blast,4);
 Domain::limit(game,boss,blocked);
 assert(Domain::immune(game,boss)&&blocked[4]==1&&Barbarian::ReadDamage(blocked,0x134)==0);
 assert(fight.life==4000000*256);
 ++fight.last;
 assert(!Domain::immune(game,boss));
 Curses::OnHitLeech(game,nullptr,boss,blocked);assert(leechCalls==1);
 // Resume the isolated attack rotation with the opening already elapsed.
 fight.last=n;fight.openingUntil=0;
 int mx=GetUnit(boss,7,0);
 unsigned char packet[512]{};int hit=mx/3;std::memcpy(packet+0x134,&hit,4);
 Domain::limit(game,boss,packet);assert(fight.life==mx-hit/4&&Barbarian::ReadDamage(packet,0x134)==hit/4);
 {
  auto original=fight;
  fight.next[1]=fight.next[4]=fight.waveAt=n+1000;
  fight.life=2640000*256+1;
  Domain::tick(&player);assert(!fight.haste&&GetUnit(boss,67,0)==75);
  --fight.life;Domain::tick(&player);assert(fight.haste&&GetUnit(boss,67,0)==163&&GetUnit(boss,68,0)==50);
  auto site=Domain::pos(boss);
  unsigned char burst[512]{};int burstDamage=2*mx;std::memcpy(burst+0x134,&burstDamage,4);
  Domain::limit(game,boss,burst);assert(fight.life==1320000*256&&Domain::shield()&&!fight.lethal);
  blockSpawn=true;Domain::tick(&player);assert(fight.crystalDue&&fight.escaped);
  blockSpawn=false;Domain::tick(&player);
  assert(fight.stones.size()==1&&Domain::inside(site,fight.stones[0].at,0)&&!Domain::inside(site,Domain::pos(boss),3));
  assert(fight.marks.size()==20&&!fight.rainDue&&fight.rotation==original.rotation);
  fight.life=mx;Domain::tick(&player);fight.life=mx/4;Domain::tick(&player);
  assert(fight.stones.size()==1&&fight.marks.size()==20&&fight.haste);
  fight=original;fight.life=1320000*256;fight.next[1]=fight.next[4]=n+1000;
  SetUnit(boss,68,100,0);SetUnit(boss,67,100,0);blockSpawn=true;
  for(int j=0;j<11;++j)Domain::tick(&player);
  assert(!fight.crystalDue&&fight.pending==1&&fight.escaped&&!Domain::shield());
  assert(GetUnit(boss,68,0)==150&&GetUnit(boss,67,0)==150);
  blockSpawn=false;
  fight=original;Domain::clearScene();SC2Ground::Relocate(boss,site.x,site.y);
  SetUnit(boss,67,75,0);SetUnit(boss,68,0,0);
 }
 int corpses=removed;static int sounds=0;Domain::warn=[](){++sounds;};
 for(int j=0;j<4;j++)step(14210,10150);
 assert(removed==corpses&&fight.stones.empty());
 assert(fight.marks.size()==1);
 auto cone=fight.marks.front();
 assert(sounds==1&&cone.radius==21.28f);
 assert(cone.kind==Domain::Wave&&cone.contains({14210,10150})&&!cone.contains({14216,10153}));
 auto sector=cone;sector.at={0,0};sector.direction={1,0};
 assert(sector.contains({21,0})&&!sector.contains({22,0})&&!sector.contains({-1,0}));
 for(int sign:{-1,1})assert(sector.contains({10,sign*17})&&!sector.contains({10,sign*18}));
 assert(fight.next[1]==n+110);
 fight.waveAt=n+5;
 step(14210,10150);auto firstWave=fight.stones.size();
 assert(firstWave>=1&&firstWave<=3&&fight.waveAt==n+300&&Domain::immune(game,boss));
 fight.waveAt=n+5;step(14210,10150);
 assert(fight.stones.size()>firstWave&&fight.stones.size()<=firstWave+3);
 fight.waveAt=n+5000;
 SetUnit(&player,6,12000*256,0);SetUnit(&player,7,10000*256,0); // Overheal to measure the full lethal hit.
 for(int j=0;j<3;j++)step(14210,10150);
 assert(GetUnit(&player,6,0)==1400*256);
 step(14210,10150);step(14210,10150);
 assert(fight.marks.back().kind==Domain::Blade);
 SetUnit(&player,6,10000*256,0);
 for(int j=0;j<5;j++)step(14210,10150);
 assert(GetUnit(&player,6,0)==5400*256);
 fight.marks.clear();fight.rifts.clear();
 fight.rotation=2;fight.next[1]=n+5;fight.next[4]=n+1000;
 SetUnit(&player,6,10000*256,0);step(14225,10150);
 assert(fight.marks.size()==20&&sounds==2);
 for(int i=0;i<20;++i){
  auto& m=fight.marks[i];
  assert(m.radius==7.8f&&m.due==n+50&&m.kind==Domain::Plasma&&m.pct==75&&m.flat==10000);
  assert(abs(m.at.x-Domain::cx)<=47&&abs(m.at.y-Domain::cy)<=47);
  assert(abs(m.at.x-(Siege::X+Siege::Return))>6||abs(m.at.y-Domain::cy)>6);
  for(int j=0;j<i;++j)assert(!Domain::inside(m.at,fight.marks[j].at,15.6f));
 }
 assert(fight.next[1]==n+135);
 for(auto& glow:Domain::display.shapes)if(glow.radius==7.8f)assert(glow.end-glow.start==50);
 auto impact=fight.marks.front().at;
 SetUnit(&player,6,60000*256,0);SetUnit(&player,7,60000*256,0);
 for(int j=0;j<9;j++)step(14225,10150);
 assert(GetUnit(&player,6,0)==60000*256&&fight.marks.size()==20);
 step(impact.x,impact.y);assert(GetUnit(&player,6,0)==5000*256);
 assert(removed==corpses+1);
 SetUnit(&player,7,10000*256,0);
 Domain::Strike strike{boss,&player,2000*256,false,false,false};Domain::strike=&strike;
 int flat=800*256;std::memcpy(packet+0x134,&flat,4);
 Domain::resolve(game,boss,&player,packet);Domain::resolve(game,boss,&player,packet);
 assert(strike.used&&Barbarian::ReadDamage(packet,0x134)==2800*256);Domain::strike=nullptr;
 // Native resolution, missile-source fallback, and a carrier which does nothing.
 static Unit carrier{};
 static int scenario=0;
 Pulse::OriginalCreate=[](void*,void* raw)->void*{
  auto* a=static_cast<Pulse::Params*>(raw);
  assert((a->missile==1086||a->missile==1174)&&a->target==&player);
  assert(a->missile==(scenario==0&&!GetUnit(&carrier,56,0)?1174:1086));return &carrier;
 };
 Curses::NativeMissileHit=[](void* g,void* missile,void* v,int){
  if(GetUnit(missile,54,0)){assert(GetUnit(missile,56,0)==50&&GetUnit(missile,54,0)==600*256);
   unsigned char coldPacket[512]{};int cold=600*256;
   std::memcpy(coldPacket+0x2c,&cold,4);std::memcpy(coldPacket+0x134,&cold,4);
   Domain::resolve(g,Domain::strike->source,v,coldPacket);
   assert(Domain::strike->cold==cold&&Domain::strike->base==cold);
   SetUnit(v,6,GetUnit(v,6,0)-Barbarian::ReadDamage(coldPacket,0x134),0);
   return 1;}
  assert(GetUnit(missile,50,0)==10000*256);
  if(scenario==2)return 0;
  unsigned char packet[512]{};int flat=800*256;
  std::memcpy(packet+0x134,&flat,4);
  Domain::resolve(g,scenario?missile:Domain::strike->source,v,packet);
  SetUnit(v,6,GetUnit(v,6,0)-Barbarian::ReadDamage(packet,0x134),0);
  return 1;
 };
 SetUnit(&player,6,12000*256,0);
 Domain::hurt(boss,MonsterRuntime::Key(&player),cone);
 assert(GetUnit(&carrier,56,0)==50&&GetUnit(&player,6,0)==1400*256);
 for(;scenario<3;++scenario){
  SetUnit(&player,41,scenario==2?100:0,0);
  SetUnit(&player,6,10000*256,0);
  Domain::hurt(boss,MonsterRuntime::Key(&player),{{},0,2,75,10000,false,false,Domain::Plasma});
  assert(GetUnit(&player,6,0)==(scenario==2?2500:1700)*256);
 }
 SetUnit(&player,41,0,0);
 Curses::NativeMissileHit=nullptr;Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 {
  // Same mark, different max life. Resolve each pet by id even when an
  // earlier target disappears and invalidates the game's linked list.
  auto owner=Curses::Owner;
  Curses::Owner=[](void*,void* v)->void*{return static_cast<Unit*>(v)->cls==12?nullptr:&player;};
  auto member=[&](int slot,int cls){
   auto* u=static_cast<Unit*>(ASpawn(game,nullptr,player.x,player.y,cls,1,-1,0));
   u->stats[6]=u->stats[7]=50000*256;
   std::memcpy(game+0x2630+slot*8,&u,8);
   return u;
  };
  auto* pet=member(0,363);
  auto* hire=member(1,271);
  auto* primal=member(2,SC2Items::PrimalZerglingClass);
  auto* hostile=member(3,12);
  auto* distantPet=member(4,363);distantPet->x+=10;
  auto* otherArea=member(5,363);otherArea->room=172;
  auto* dead=member(6,363);dead->mode=12;
  SetUnit(&player,6,10000*256,0);SetUnit(&player,7,10000*256,0);
  Domain::Mark sample{Domain::pos(&player),n,5,80,0};
  Domain::impacts(&player,{sample});
  assert(player.stats[6]==2000*256&&pet->stats[6]==10000*256&&hire->stats[6]==30000*256);
  for(auto* u:{primal,hostile,distantPet,otherArea,dead})assert(u->stats[6]==50000*256);
  int seen=0;
  Domain::forTargets(game,&player,171,[&](void* v){
   if(v==&player)ADelete(game,pet);
   else assert(v==hire||v==distantPet);
   ++seen;
  });
  assert(seen==3);
  std::memset(game+0x2630,0,7*8);Curses::Owner=owner;
  puts("PASS 75 opening frames, 80% per victim, hireling half, Primal exclusion, area, radius and despawn");
 }
 std::fill(std::begin(fight.next),std::end(fight.next),n+1000);
 fight.melee=n+1000;
 SetUnit(&player,6,10000*256,0);
 auto warned=sounds; Domain::mark(boss,{14210,10150},5,25,52,true);assert(sounds==warned);
 for(int i=0;i<4;i++)step(14210,10150);
 assert(fight.rifts.empty());step(14210,10150);assert(fight.rifts.size()==1);
 const auto rift=fight.rifts.front();
 assert(rift.radius(n)==2.5f&&rift.radius(n+125)==3.125f&&rift.radius(n+250)==3.75f&&rift.radius(n+500)==3.75f);
 int beforePulse=GetUnit(&player,6,0);
 for(int j=0;j<4;j++)step(14210,10150);
 assert(GetUnit(&player,6,0)==beforePulse);
 step(14210,10150);assert(GetUnit(&player,6,0)==beforePulse-(2500+52)*256-128);
 Domain::pause();assert(fight.marks.empty());Domain::restoreSchedule(n);
 fight.rifts.clear();fight.grace=0;
 static int burnPackets=0;
 Curses::OriginalDamage=[](void*,void* src,void* target,void* raw){
  assert(Domain::boss(src)&&raw==Domain::activeBurn);
  int damage=Barbarian::ReadDamage(raw,0x134);
  assert(damage>0&&damage==Barbarian::ReadDamage(raw,0x20));
  SetUnit(target,6,std::max(0,GetUnit(target,6,0)-damage),0);++burnPackets;
 };
 fight.life=mx/2;
 Domain::prison(boss,&player,{14210,10150});
 for(auto id:fight.walls)assert(GetUnit(Domain::find(id,340),6,0)==Domain::wallLife);
 assert(fight.meteor==n+75&&fight.walls.size()==24);
 Domain::pursue(boss,&player,{14220,10150},n);
 assert(Domain::pos(boss).x>=14215);
 Domain::pursue(boss,&player,{14210,10150},n);
 assert(Domain::inside(Domain::pos(boss),fight.prison,3));
 Domain::publish({14210,10150},n);
 assert(Domain::display.shapes.back().style==4);
 static int red=0,labels=0;
 static D2RL::OverlayService overlay{};
 overlay.drawLine=[](const D2RL::PluginContext*,const D2RL::Overlay::LineRequest* r)noexcept{
  assert(std::isfinite(r->start.x)&&std::isfinite(r->end.y)&&r->thickness>0);
  if(r->color.red>.9f&&r->color.green<.2f)++red;
  return D2RL::Overlay::Result::Success;
 };
 overlay.drawText=[](const D2RL::PluginContext*,const D2RL::Overlay::TextRequest*)noexcept{
  ++labels;return D2RL::Overlay::Result::Success;
 };
 Arena::OverlayApi=&overlay;
 D2RL::Overlay::Frame screen{};
 for(int h:{720,1080,1440,2160}){
  screen.screenWidth=h*16.f/9;screen.screenHeight=float(h);
  Domain::draw(nullptr,&screen);
 }
 assert(red>=4*40&&labels==12&&Domain::display.crystals==int(fight.stones.size()));
 Arena::OverlayApi=nullptr;
 Domain::pause();
 assert(fight.walls.empty()&&fight.marks.empty()&&Domain::display.shapes.empty());
 Domain::restoreSchedule(n);
 fight.grace=0;fight.melee=n+3000;
 Domain::prison(boss,&player,{14210,10150});
 int previous=GetUnit(&player,6,0);
 Pulse::OriginalCreate=[](void*,void*)->void*{return &carrier;};
 Curses::NativeMissileHit=[](void*,void*,void*,int){return 0;};
 for(int j=0;j<14;j++)step(14210,10150);
 assert(GetUnit(&player,6,0)==previous&&fight.meteor==n+5&&fight.walls.size()==24);
 step(14210,10150);
 assert(!GetUnit(&player,6,0)&&fight.life==mx/2+mx/10&&!fight.meteor&&fight.walls.empty());
 assert(burnPackets==1);
 Curses::NativeMissileHit=nullptr;
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 step(14210,10150);assert(fight.paused);
 SetUnit(&player,6,9000,0);step(14210,10150);fight.grace=0;
 Domain::prison(boss,&player,{14210,10150});
 for(int j=0;j<15;j++)step(14220,10150);
 assert(GetUnit(&player,6,0)==9000&&!fight.meteor);
 Curses::OriginalDamage=nullptr;
 fight.rotation=1;fight.next[1]=n+5;step(14260,10150);
 assert(fight.bolts==1&&std::any_of(fight.marks.begin(),fight.marks.end(),[](auto& m){return m.kind==Domain::Storm&&m.pct==50&&m.radius==6.5f;}));
 unsigned ready=fight.next[1];
 for(int j=0;j<12;j++)step(14250,10150);
 assert(!fight.bolts&&fight.next[1]==ready);
 auto oldBoss=fight.id;
 // Rebind a restored unit with another runtime id without spawning a second boss.
 auto* loaded=static_cast<Unit*>(boss);
 void* addr=loaded;std::memcpy(game+0x2630,&addr,8);
 fight.id=999999;assert(Domain::core(&player)==boss&&fight.id==oldBoss);
 std::memset(game+0x2630,0,8);
 int saved=fight.life;mobs[oldBoss-100].reset();
 for(int i=0;i<25;i++)step(14250,10150);
 assert(fight.id==oldBoss);
 step(14250,10150);boss=Domain::find(fight.id,Domain::Boss);
 assert(boss&&fight.id!=oldBoss&&GetUnit(boss,6,0)==saved);
 for(int phase=2;phase<=4;++phase){
  fight.life=int(int64_t(mx)*(13-3*phase)/10);
  for(int i=0;i<160;i++)step(14250,10150);
  assert(fight.stage==phase);
  for(auto& u:mobs)assert(!u||u->cls!=Domain::Shade);
 }
 assert(!fight.rifts.empty());
 for(auto c:fight.stones)Siege::Death(game,c.id,Domain::Crystal,n);
 std::memcpy(packet+0x134,&mx,4);
 Domain::limit(game,boss,packet);assert(fight.lethal&&!fight.won);
 Siege::Death(game,fight.id,Domain::Boss,n);assert(fight.confirmed);
 static int payouts=0;
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)->uintptr_t{assert(tc==(payouts==0?2431:payouts==1?2442:2222));++payouts;return 1;};
 for(int i=0;i<2;i++)Domain::loot(game,boss,&player,2431,0,0,0,0,0,0);
 assert(fight.paid&&payouts==2);
 step(14250,10150);assert(fight.stones.empty()&&fight.rifts.empty()&&fight.walls.empty()&&Domain::display.shapes.empty());
 for(int i=0;i<16;i++)step(Siege::X+575,10150);
 assert(fight.won&&payouts==2);
 fight.paid=false;
 Unit other{};other.type=1;other.cls=12;
 Domain::loot(game,&other,&player,10,0,0,0,0,0,0);
 assert(!fight.paid&&payouts==2);
 Unit nexus{};nexus.type=1;nexus.cls=Siege::Nexus;nexus.id=81234;
 Siege::Slot ns{0,0,Siege::Nexus,100};ns.spawned=true;ns.id=nexus.id;Siege::slots.push_back(ns);
 for(int i=0;i<2;++i)assert(Siege::Loot(game,&nexus,&player,2220,0,0,0,0,0,0));
 assert(payouts==12&&SC2League::RewardTotal(120)==20); // Boss + proof, ten tier-2 rolls for this Nexus.
 // Live walls must enter native death before any retirement.
 fight.remnants.clear();
 auto* wall=ASpawn(game,nullptr,14230,10151,340,1,-1,0);
 unsigned wallId=Barbarian::Id(wall);
 static Unit* dying=nullptr;
 Barbarian::ModeInfo=[](void* u,int mode,void*){assert(mode==0);dying=static_cast<Unit*>(u);};
 static int transitions=0;
 Barbarian::ModeChange=[](void*,void*,int){if(++transitions==1)return 0;dying->mode=0;return 1;};
 fight.remnants.push_back({wallId,340,n});
 Domain::reap();assert(dying==wall&&dying->mode==1);
 fight.last+=25;Domain::reap();assert(dying->mode==0&&transitions==2);
 fight.last+=80;Domain::reap();assert(Domain::find(wallId,340));
 dying->mode=12;fight.last+=5;Domain::reap();
 fight.last+=74;Domain::reap();assert(Domain::find(wallId,340));
 int beforeCleanup=removed;
 ++fight.last;Domain::reap();assert(removed==beforeCleanup+1&&Domain::find(wallId,340));
 Frame(1);Siege::Frame(game);
 assert(!fight.id&&fight.marks.empty()&&fight.stones.empty()&&fight.remnants.empty());
 // Streaming in an existing boss must initialize its life even without spawn().
 player.room=171;player.x=14210;player.y=10150;
 void* adopted=ASpawn(game,nullptr,Domain::cx,Domain::cy,Domain::Boss,1,-1,0);
 std::memcpy(game+0x2630,&adopted,8);
 fight.prepared=true;fight.last=50;fight.grace=99;
 Domain::tick(&player);
 assert(fight.id==Barbarian::Id(adopted)&&fight.life==Domain::bossLife&&fight.stage==1&&!fight.haste);
 assert(GetUnit(adopted,6,0)==Domain::bossLife&&GetUnit(adopted,7,0)==Domain::bossLife);
 assert(Domain::immune(game,adopted)&&fight.openingUntil==125);
 // Native deaths can arrive at Drop before any damage or death callback.
 payouts=0;
 auto drop=[&](){assert(Siege::Loot(game,adopted,&player,2431,0,0,0,0,0,0));};
 auto* actor=static_cast<Unit*>(adopted);
 actor->mode=12;fight.escaped=true;drop(); // Opening.
 Frame(125);fight.last=125;fight.escaped=false;drop(); // Mandatory crystal still ahead.
 fight.escaped=true;fight.crystalDue=true;drop();fight.crystalDue=false;
 fight.stones.push_back({98765,{},1});drop();fight.stones.clear();
 fight.paused=125;drop();fight.paused=0;
 ++actor->id;drop();--actor->id;
 actor->mode=1;drop(); // Non-death treasure request.
 assert(!fight.lethal&&!fight.paid&&!payouts);
 SetUnit(actor,6,0,0);drop();
 assert(fight.life==0&&fight.lethal&&fight.finish==125&&fight.paid&&payouts==2);
 Siege::Death(game,fight.id,Domain::Boss,125);drop();
 assert(fight.confirmed&&payouts==2);
 puts("PASS siege, adopted boss life, opening leech and ten Nexus rolls");
}
