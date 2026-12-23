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
void* __fastcall ASpawn(void*,void*,int x,int y,int cls,int,int,unsigned short){if(blockSpawn)return nullptr;auto p=std::make_unique<Unit>();p->type=1;p->id=100+unsigned(mobs.size());p->cls=cls;p->room=player.room;p->x=x;p->y=y;p->stats[6]=p->stats[7]=1000;p->stats[12]=100;p->stats[68]=100;p->stats[13]=Progression::NativeHellXP[100];void* rankData=spawnedRankData;std::memcpy(p->native,&rankData,8);auto raw=p.get();mobs.push_back(std::move(p));return raw;}
int calls=0;
#undef assert
#define assert(x) do{if(!(x)){std::printf("FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static unsigned lines=0,warnings=0;
static std::vector<int> drops;
int main(){setbuf(stdout,nullptr);SC2League::Game=SC2Ground::Game=MonsterRuntime::Game=game;
 Ramp::GetUnit=GetUnit;Ramp::SetUnit=SetUnit;Curses::X=AX;Curses::Y=AY;Curses::Find=AFind;
 SoulHarvest::Room=ARoom;Assassin::SetTarget=ATarget;MonsterRuntime::Spawn=ASpawn;Arena::Level=ALevel;
 static bool blockCenter=false,blockLanding=false,blockReturn=false;
 League::RoomAt=[](void* r,int x,int y)->void*{
  if((blockCenter&&x==Council::center.x)||(blockLanding&&x==Council::landing.x)||
     (blockReturn&&x==Council::back.x))return nullptr;
  return r;
 };
 League::RoomArea=[](const void* r) noexcept->int{return int(reinterpret_cast<uintptr_t>(r));};
 Amazon::Relocate=[](void*,void* u,void*,int x,int y,int,int){auto* v=static_cast<Unit*>(u);v->x=x;v->y=y;++calls;};
 Arena::SealPortal::Original=[](void*,void*,void*,int,int,int,void**,int,int)->int{assert(false);return 0;};
 void* p=&player;std::memcpy(game+0x2230,&p,8);player.stats[6]=10000;player.room=171;
 using namespace Throne;
 Ramp::OriginalList=GetList;Ramp::Get=Get;Ramp::Set=Set;Ramp::SetExpiry=Expiry;Ramp::Schedule=Schedule;
 Curses::OriginalApply=Apply;Curses::Update=Update;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 WC3::Game=League::Game=game;
 Barbarian::RoomDelete=ARoomDelete;
 Domain::warn=[](){++warnings;};
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)->uintptr_t{drops.push_back(tc);return 1;};
 static int callsToArmy=0,fatal=0,missiles=0,openings=0;
 static int hungerCalls=0,startCalls=0,ringCalls=0;
 static bool failOpening=false;
 startSound=[](){++startCalls;return !failOpening;};
 ruptureSound=[](){++ringCalls;};
 hungerSound=[](){++hungerCalls;};
 armySound=[](){++callsToArmy;};
 static int killOrder=0;
 Curses::OriginalDamage=[](void* g,void* a,void* v,void* packet){
  ++fatal;assert(Barbarian::ReadDamage(packet,0x134)>=GetUnit(v,6,0));
  if(isKing(v)){
   assert(a==&player&&g==game&&Throne::state.lethal&&!Throne::state.hp);
   assert(Domain::activeBurn==packet&&Curses::ProcDepth&&static_cast<unsigned char*>(packet)[4]==3);
   assert(Barbarian::ReadDamage(packet,0x20)==GetUnit(v,6,0));
   if(killOrder==3)return;
  }
  SetUnit(v,6,0,0);
  if(isKing(v)&&killOrder){
   auto id=Barbarian::Id(v);
   if(killOrder==1)death(g,id,King);
   assert(loot(g,v,a,6001,0,0,0,0,0,0));
   if(killOrder==2)death(g,id,King);
  }
 };
 auto& s=Throne::state;
 unsigned tick=0;
 auto step=[&](){
  Frame(++tick);WC3::Last=SC2Ground::Last=tick;if(tick==1||tick%5==0)Domain::reset(game,tick);
  Throne::frame(game);
 };
 auto at=[](Unit& u,Point q){u.x=q.x;u.y=q.y;};
 auto restore=[](){player.stats[6]=player.stats[7]=10000*256;};
 auto rewind=[&](){tick=0;Throne::state=Battle{};Throne::auras.clear();Domain::f=Domain::Fight{};mobs.clear();restore();at(player,center);};
 Arena::SealPortal::Original=[](void*,void*,void*,int,int,int,void**,int,int)->int{++openings;return 1;};
 auto open=[](int lvl){return Arena::SealPortal::Open(game,&player,nullptr,0,0,lvl,nullptr,60,1);};
 assert(!open(Area));player.room=109;assert(open(Area)&&openings==1);
 static bool rejectRise=false;
 static unsigned char actorRow[32]{};
 Barbarian::AncientExtra=[](unsigned char,int cls)->void*{assert(cls==Rising);return actorRow;};
 auto modes=[](){
  Barbarian::ModeInfo=[](void* u,int mode,void* info){
   std::memcpy(info,&u,sizeof u);std::memcpy(static_cast<char*>(info)+8,&mode,4);
  };
  Barbarian::ModeChange=[](void*,void* info,int)->int{
   Unit* u=nullptr;std::memcpy(&u,info,sizeof u);
   int request=0;std::memcpy(&request,static_cast<char*>(info)+8,4);
   if(introClass(u->cls)){
    if(request==5){
     assert(u->cls==Rising&&u->stats[68]==100&&GetUnit(u,68,0)==16&&actorRow[5]==0&&GetList(u,24));
     if(rejectRise)return 0;
    }else assert(request==12);
   }
   u->mode=request;
   return 1;
  };
 };
 auto enter=[&](){
  modes();
  int beforeStart=startCalls;
  at(player,{18108,10108});step();
  assert(!s.boss&&!s.active&&s.introActor.cls==Rising&&display.intro&&!display.riseLeft);
  at(player,{seat.x+5,seat.y+5});
  for(int i=0;i<145;i++)step();
  auto* seated=static_cast<Unit*>(alive(s.introActor.id,Rising));
  assert(seated&&seated->mode==1&&!s.active&&seated->stats[68]==100);
  at(player,{seat.x+4,seat.y+4});
  rejectRise=true;
  for(int i=0;i<12;i++){
   step();assert(!s.riseUntil&&!s.active&&!s.boss&&s.introActor.id==seated->id);
  }
  rejectRise=false;
  blockSpawn=true;step();blockSpawn=false;
  assert(seated->mode==5&&seated->id==s.introActor.id);
  assert(startCalls==beforeStart+1&&s.openingPlayed);
  assert(Arena::SealPortal::ThroneLocked&&s.active&&s.riseUntil==tick+125&&s.introActor.cls==Rising);
  const unsigned rising=s.introActor.id;
  for(unsigned i=0;i<125;i++){
   assert(startCalls==beforeStart+1);
   assert(!s.boss&&s.shield()&&s.n==0&&s.hp==fullLife&&s.introActor.id==rising);
   assert(display.intro&&display.riseLeft==125-i&&!display.hud&&s.cages.empty());
   assert(block(game,alive(rising,Rising),nullptr)&&!block(game,&player,nullptr));
   assert(!purgeTick(game,&player,alive(rising,Rising),200));
   step();
  }
  assert(startCalls==beforeStart+1&&display.hp==fullLife);
  assert(s.boss&&!s.shield()&&!s.riseUntil&&!s.introActor.id&&s.n==1&&display.hud);
  assert(static_cast<Unit*>(Throne::find(rising,Rising))->mode==12);
  Barbarian::ModeInfo=nullptr;Barbarian::ModeChange=nullptr;
 };
 player.room=Area;rewind();enter();
 auto* b=static_cast<Unit*>(alive(s.boss,King));
 assert(b&&b->stats[6]==fullLife&&b->stats[7]==fullLife&&b->stats[68]==65&&b->stats[67]==31);
 assert(s.active&&s.cages.size()==2&&!open(109));
 alignas(8) unsigned char packet[0x180]{};
 auto damage=[&](int n){std::memset(packet,0,sizeof packet);packet[4]=1;std::memcpy(packet+0x18,&n,4);std::memcpy(packet+0x134,&n,4);};
 auto total=[&](){return Barbarian::ReadDamage(packet,0x134);};
 auto attack=[&](int n){
  damage(n);packet[4]|=2;incoming(game,&player,b,packet);
  assert(!total()&&!(packet[4]&2));
 };
 auto purge=[&](int life){return purgeTick(game,&player,b,life);};
 static_assert(fullLife==100000*256);
 attack(4000);assert(s.hp==fullLife&&b->stats[6]==s.hp);
 damage(1800000000);packet[4]|=2;assert(block(game,b,packet)&&!total()&&!(packet[4]&2));
 assert(!purge(0)&&!purge(-1)&&!purgeTick(nullptr,&player,b,200));
 assert(!purgeTick(game,b,b,200)&&!purgeTick(game,&player,&player,200));
 player.room=109;assert(!purge(200));player.room=Area;
 player.stats[6]=0;assert(!purge(200));restore();
 assert(!purgeTick(game,&player,alive(s.cages.front().id,Cage),200));
 assert(s.hp==fullLife);
 for(int i=1;i<=50;i++){
  assert(purge(200));
  attack(1800000000);
  assert(s.hp==(100000-i*200)*256&&b->stats[6]==s.hp);
 }
 b->stats[6]=0;b->stats[7]=512;step();
 assert(b->stats[6]==90000*256&&b->stats[7]==fullLife&&display.hp==s.hp&&s.n==2);
 player.stats[251]=8;damage(1000);crown(&player,packet);assert(total()==920);player.stats[251]=0;
 s.souls=50;damage(1000);incoming(game,b,&player,packet);
 assert(total()==1500+player.stats[7]/20&&s.souls==53);
 assert(s.flat(5000)==7650&&std::abs(s.scale(50)-76.5)<.01&&s.scale(75)==99);
 s.gain(60);
 for(int i=1;i<12;i++){step();assert(!s.hunger&&s.souls==100);}
 step();assert(s.hunger==s.n+75&&hungerCalls==1);
 auto cage=s.cages.front().id;death(game,cage,Cage);death(game,cage,Cage);
 assert(!s.hunger&&s.souls==93);
 assert(std::count_if(s.tails.begin(),s.tails.end(),[](auto& m){return m.kind==SoulFlight;})==1);
 s.gain(5);step();s.hp=fullLife/2+fullLife/5;
 for(int i=0;i<75;i++)step();
 assert(hungerCalls==2);
 assert(s.souls==50&&player.stats[6]==100*256&&s.hp==fullLife/10*9);
 // Check both arena sizes and a second player on the opposite rim.
 // Standing in the shadow of an ice pillar must not absorb Hunger.
 auto saved=s;auto oldPos=pos(b);
 for(int phaseId:{1,3}){
  s.phase=phaseId;int r=int(s.radius());
  s.tails.clear();s.souls=100;s.hunger=s.n+1;
  s.locked={center.x-r+3,center.y};at(*b,s.locked);
  at(player,{center.x+r,center.y});restore();
  s.pillars={{0,Ice,center,s.n}};
  assert(covered(s.locked,center,pos(&player),2.5f));
  void* other=ASpawn(nullptr,nullptr,center.x,center.y-r,3,0,0,0);
  void* outside=ASpawn(nullptr,nullptr,center.x,center.y,3,0,0,0);
  for(auto* u:{static_cast<Unit*>(other),static_cast<Unit*>(outside)}){
   u->type=0;u->stats[6]=u->stats[7]=2000*256;
  }
  static_cast<Unit*>(outside)->room=109;
  std::memcpy(game+0x2238,&other,8);std::memcpy(game+0x2240,&outside,8);
  Scene before;describe(before);
  auto mark=before.shapes.back();
  assert(mark.kind==Hunger&&mark.warning&&!squared(mark.from,center)&&mark.r==r);
  ++s.n;actions(b,&player);
  assert(player.stats[6]==100*256&&GetUnit(other,6,0)==20*256&&GetUnit(outside,6,0)==2000*256);
  auto impact=s.tails.back();
  assert(impact.kind==Hunger&&!squared(impact.from,center)&&impact.r==r);
  std::memset(game+0x2238,0,16);mobs.pop_back();mobs.pop_back();
 }
 s=saved;at(*b,oldPos);
 puts("PASS Hunger hits every player in area 174 for 99% at both radii, through cover, no other areas");
 puts("PASS arena entry, portal guard, 100k HP, Purge only (50 x 200), crown reduction, soul scaling, interruption, exact 99% and 20% healing");
 assert(covered(center,{center.x+8,center.y},{center.x+22,center.y+4},2.5f));
 assert(!covered(center,{center.x+8,center.y},{center.x+4,center.y},2.5f));
 assert(!covered(center,center,center,3));
 assert(!covered(center,{center.x+8,center.y},{center.x+22,center.y+10},2.5f));
 assert(cone(center,polar(center,10,0),polar(center,19,1.1f),21));
 assert(!cone(center,polar(center,10,0),polar(center,19,1.35f),21));
 auto inFan=[](int x,int y){return cone(center,center,{center.x+x,center.y+y},cleaveReach);};
 assert(inFan(0,0)&&inFan(26,0)&&!inFan(27,0)&&!inFan(-1,0));
 for(int side:{-1,1})assert(inFan(7,19*side)&&!inFan(6,17*side));
 for(int i=0;i<3;i++)for(int x=0;x<=52;x++){
  auto pt=Point{center.x+x,center.y};
  assert(ringHit(pt,center,i*52.f/3,(i+1)*52.f/3)==(x<=17?i==0:x<=34?i==1:i==2));
 }
 restore();s.souls=0;s.marks.clear();s.hazards.clear();s.n=100;at(player,polar(center,39,0));
 beginRings(b);
 assert(s.nextRings==s.n+275);
 for(int i=0;i<=120;++i){
  if(i==60)at(player,polar(center,6,0));
  if(i==90)at(player,polar(center,28,0));
  detonate(b,&player);rings(b);
  if(i<90){
   assert(s.marks.size()==1&&s.marks[0].kind==Ring);
   assert(s.marks[0].end-s.marks[0].start==30&&s.marks[0].start==100+30*(i/30));
  }else assert(s.marks.empty());
  assert(s.hazards.empty());
  if(i>=30&&i<120){
   const auto& m=s.tails.back();
   assert(m.kind==Ring&&m.start==100+30*(i/30)&&m.end==m.start+impactLife);
   assert(m.inner==(i/30-1)*(52.f/3));
   assert(ringHit(polar(center,17*(i/30)-9,0),m.from,m.inner,m.r));
  }
  assert(bool(s.rupture)==(i<120));++s.n;
 }
 assert(ringCalls==1&&s.rupture==0&&player.stats[6]==player.stats[7]);
 // Walk every subtile radius in both arenas, before, during and after
 // each impact. Entering even one frame late cannot take health or add souls.
 for(int stage:{1,3}){
  s.phase=stage;
  int radius=int(s.radius());
  for(int x=0;x<=radius;x++){
   s.n=250;s.souls=0;s.marks.clear();s.hazards.clear();s.tails.clear();restore();
   beginRings(b);
   for(int j=0;j<=120;j++){
    // Reset each sample independently, including already-hit positions.
    restore();s.souls=0;at(player,polar(center,float(x),0));
    detonate(b,&player);rings(b);
    bool hit=(j==30&&3*x<=radius)||(j==60&&3*x>radius&&3*x<=2*radius)||(j==90&&3*x>2*radius);
    assert((player.stats[6]<player.stats[7])==hit&&s.souls==(hit?15:0));
    assert(s.hazards.empty());
    ++s.n;
   }
  }
  // Dodge the first hit and cross its rim on the first frame of the
  // second warning. Stay inside for both subsequent eruptions.
  s.n=550;s.souls=0;s.marks.clear();s.tails.clear();restore();
  beginRings(b);
  for(int j=0;j<=120;++j){
   at(player,polar(center,float(j<=30?radius-1:radius/3),0));
   detonate(b,&player);rings(b);++s.n;
   assert(!s.souls&&player.stats[6]==player.stats[7]);
  }
 }
 s.phase=1;
 puts("PASS Rupture hits only at +30/+60/+90, full radial sweep and safe re-entry on +31 at both radii");
 restore();s.souls=0;
 s.marks.clear();s.hazards.clear();s.n=300;
 telegraph(Defile,pos(&player),{},bossRange(6),25);
 for(int i=0;i<=50;i++){detonate(b,&player);++s.n;}
 assert(s.hazards.size()==1&&s.hazards[0].shape.r==15);
 s.hazards.clear();s.phase=3;s.souls=0;restore();beginFury(b);
 int start=s.n;for(int i=0;i<=300;i++){
  if(i%25==0&&i<75)at(player,polar(center,12,turn*(i/25)/3));
  if(i%25==1&&i<75)at(player,polar(center,29,turn*(i/25)/3));
  if(i==90||i==160||i==235){
   auto pt=s.pillars.front().at;
   at(player,towards(s.locked,pt,length(s.locked,pt)+6));
  }
  detonate(b,&player);fury(b,&player);++s.n;
 }
 assert(!s.fury&&s.pillars.empty()&&s.blasts==3&&player.stats[6]==player.stats[7]);
 fatal=0;hurt(b,&player,100,0,Domain::Burn,false);assert(fatal==1&&!player.stats[6]);restore();
 puts("PASS three expanding bands and teleport window, Defile, three separate Fury shadows, broken pillars and lethal exposed hit");
 s.phase=1;s.hp=fullLife;s.souls=0;s.marks.clear();s.hazards.clear();
 assert(purge(34000));attack(1800000000);
 assert(s.hp==fullLife/100*66&&total()==0);phase(&player);assert(s.phase==2);
 raiseArmy(&player);assert(s.army.size()==16&&callsToArmy==1);
 assert(std::count_if(s.tails.begin(),s.tails.end(),[](auto& m){return m.kind==Chains;})==16);
 int hp=s.hp;attack(400000);assert(!purge(200)&&!total()&&hp==s.hp);
 unsigned lastId=s.army.back().id;
 for(auto& a:s.army)if(a.id!=lastId)death(game,a.id,a.cls);
 soldiers(b);assert(s.army.size()==1&&s.shield()&&!purge(200));
 auto* z=static_cast<Unit*>(alive(lastId,Soldier+3));assert(z);at(*z,pos(b));s.n+=300;
 soldiers(b);assert(s.army.empty()&&!s.shield()&&s.souls==9&&s.hp==hp+fullLife/100);
 assert(purge(34000));
 phase(&player);assert(s.phase==3&&s.hp==fullLife/100*33&&s.radius()==42);
 assert(purge(23000)&&!purge(200));
 s.nextRings=s.n+126;s.nextDefile=s.n+250;s.nextCleave=s.n+100;
 phase(&player);assert(s.phase==4&&s.hp==fullLife/100*10&&!s.lethal&&s.finish==s.n+500);
 assert(s.nextRings==s.n+126&&s.nextDefile==s.n+250&&s.nextCleave==s.n+100);
 assert(s.pillars.empty()&&s.tails.size()==1&&s.cages.empty());
 assert(s.finalEntry&&s.shield());
 attack(1800000000);assert(!purge(200)&&!total()&&s.hp==fullLife/10);
 restore();s.n=s.drain-1;encounter(b,&player);
 assert(!s.finalEntry&&!s.shield()&&player.stats[6]==9500*256);
 auto beforeDeadline=s;
 s.n=s.finish-1;fatal=0;encounter(b,&player);assert(fatal==1&&!player.stats[6]);
 attack(1800000000);death(game,s.boss,King);restore();assert(s.failed&&!s.lethal&&!total()&&!purge(10000));
 assert(loot(game,b,&player,6001,0,0,0,0,0,0)&&drops.empty());
 s=beforeDeadline;restore();
 attack(1800000000);assert(!s.lethal&&s.hp==10000*256);
 for(int i=1;i<=50;i++)assert(purge(200)&&s.hp==(10000-i*200)*256);
 assert(s.lethal&&!s.hp&&!b->stats[6]&&!Curses::ProcDepth&&!Domain::activeBurn&&!purge(200));
 for(int i=0;i<2;++i)assert(loot(game,b,&player,6001,0,0,0,0,0,0));
 assert(drops.size()==2&&drops.front()==6001&&drops.back()==6007);
 death(game,s.boss,King);finish(&player);
 assert(!Arena::SealPortal::ThroneLocked&&open(109));
 puts("PASS phase gates 66/33/10, Army guard through last mob, cue and absorption, final 500-frame deadline, one reward and one essence");
 // A permanent portal has a town side and an arena side. Only a
 // temporary blue portal may be removed, even after multiple attempts.
 Unit townGate{},arenaGate{},blueGate{};
 auto placeGate=[](Unit& u,int bucket,int room,int cls){
  u.type=2;u.id=900+bucket;u.cls=cls;u.room=room;
  void* ptr=&u;std::memcpy(game+0x2a30+bucket*8,&ptr,8);
 };
 placeGate(townGate,0,109,60);placeGate(arenaGate,1,Area,60);placeGate(blueGate,2,Area,59);
 Barbarian::DeleteUnit=ADelete;portalsDeleted=0;
 player.room=Area;rewind();enter();
 assert(portalsDeleted==1);
 std::memset(game+0x2a30+16,0,8);
 for(int i=0;i<55;++i){restore();step();}
 assert(portalsDeleted==1);
 auto oldKing=s.boss;
 s.hp=fullLife/10;s.phase=3;s.souls=89;s.hunger=s.n+30;
 s.hazards.push_back({{Defile,seat,{},6,s.n,s.n+200},s.n});
 player.stats[6]=0;step();
 assert(!s.active&&!s.boss&&!s.dead&&!s.lethal&&!Arena::SealPortal::ThroneLocked);
 assert(s.hp==fullLife&&s.phase==1&&s.souls==0&&!s.hunger&&s.hazards.empty()&&s.cages.empty());
 assert(!display.hud&&!display.intro);
 player.room=109;restore();step();
 const auto gatesOpened=openings;
 player.room=Area;enter();
 assert(s.boss!=oldKing&&s.hp==fullLife&&GetUnit(alive(s.boss,King),6,0)==fullLife);
 assert(portalsDeleted==1&&openings==gatesOpened&&drops.size()==2);
 player.room=109;step();assert(!s.active);
 player.room=Area;at(player,seat);modes();step();
 for(unsigned i=0;i<introWarmup;i++)step();
 assert(s.riseUntil);
 player.stats[6]=0;step();
 assert(!s.riseUntil&&!s.introActor.id&&!s.active&&!Arena::SealPortal::ThroneLocked);
 std::memset(game+0x2a30,0,24);Barbarian::DeleteUnit=nullptr;
 puts("PASS permanent red gates retained, blue cleanup, wipe, full health, fresh intro, exact 125-frame immunity, no extra loot");
 rewind();player.room=109;step();
 Unit target{};target.type=1;target.id=700;target.stats[6]=10000;target.room=109;
 at(target,polar(center,33,0));void* targetPtr=&target;std::memcpy(game+0x2630,&targetPtr,8);
 Curses::Find=[](void* g,int type,unsigned id)->void*{
  void* unit=nullptr;std::memcpy(&unit,game+0x2630,8);return type==1&&id==700?unit:AFind(g,type,id);
 };
 Pulse::OriginalCreate=[](void*,void* raw)->void*{
  auto& v=*static_cast<Pulse::Params*>(raw);
  assert(v.missile==1177&&v.skill==731&&v.owner==&player&&v.level==1);return &player;
 };
 Curses::NativeMissileHit=[](void*,void*,void* v,int){assert(Barbarian::Id(v)==700);++missiles;return 1;};
 assert(Throne::cast(game,&player,1));assert(!Throne::cast(game,&player,1));
 for(int i=0;i<499;i++)step();
 assert(missiles==10&&Throne::display.shapes.empty()&&!Throne::cast(game,&player,1));
 step();assert(Throne::cast(game,&player,1));
 target.x++;step();assert(missiles==10);
 std::memset(game+0x2630,0,8);Curses::Find=AFind;
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 puts("PASS Crown: ten native cold pulses in 10 s, 22-yard boundary, cooldown 20 s, no out-of-range hit");
 for(int stage=1;stage<=4;++stage){
  Battle sample;sample.phase=stage;
  for(unsigned delay:{125u,200u,225u,250u,300u,500u,750u,1000u}){
   auto base=stage==4?delay/2:stage==3?delay*4/5:delay;
   assert(sample.cooldown(delay)==base+50);
  }
  assert(sample.interval(dashDelay)==(stage==4?30:stage==3?48:60));
  for(int souls=0;souls<=100;++souls){
   sample.souls=souls;
   assert(std::abs(sample.moveRate()-1.25f*std::max(25,souls/2))<=.5f);
  }
 }
 puts("PASS 30-frame ring warnings, instant ring impacts, phase-scaled cooldown plus 50, twice as fast Dash cooldown, 125% movement");
 // Force a teleport between normal path updates. The visible projectile
 // must start at the current echo, even when relocation initially fails.
 player.room=Area;rewind();enter();
 b=static_cast<Unit*>(alive(s.boss,King));
 s.phase=2;s.hp=fullLife/100*60;
 s.nextWinter=s.nextArmy=500;
 for(auto& d:s.nextEcho)d=500;
 at(player,polar(center,48,0));
 while(s.n<12)step();
 auto& knight=s.echoes[0];assert(knight.id);
 auto relocate=Amazon::Relocate;Amazon::Relocate=nullptr;
 s.nextEcho[0]=s.n+1;at(player,polar(center,48,turn/2));
 step();assert(s.marks.empty()&&!inside(knight.at,pos(&player),32));
 Amazon::Relocate=relocate;
 step();assert(s.marks.size()==1&&s.marks[0].kind==Coil&&inside(knight.at,pos(&player),32));
 assert(s.tails.back().kind==CoilFlight&&!squared(knight.at,s.tails.back().from));
 // The three echo telegraphs must each deliver one visible impact.
 for(int i=0;i<3;i++){
  rewind();player.room=Area;enter();
  b=static_cast<Unit*>(alive(s.boss,King));s.phase=2;s.hp=fullLife/100*60;
  s.nextRings=s.nextArmy=s.nextDefile=s.nextDash=s.nextCleave=s.nextFury=s.nextWinter=500;
  for(auto& d:s.nextEcho)d=500;
  s.nextEcho[i]=s.n+1;
  at(player,center);step();
  auto expected=i==0?Coil:i==1?Impale:Nova;
  assert(s.marks.size()==1&&s.marks[0].kind==expected);
  if(i==1){
   auto line=s.marks.front();
   auto pt=towards(line.from,line.to,34);at(player,pt);
   assert(length(line.from,pt)>32&&Council::lineHit(line.from,line.to,pt,line.r));
  }
  auto end=s.marks.front().end;
  while(s.n<end){assert(player.stats[6]==player.stats[7]);step();}
  assert(player.stats[6]<player.stats[7]&&s.souls==15);
  assert(s.marks.empty()&&s.tails.back().kind==expected);
 }
 puts("PASS all three echoes hit a stationary target only after their warning");
 // Permanent ice persists into the blade. Overlapping pools do not
 // stack, and the 10% burn does not scale with the current soul count.
 rewind();player.room=Area;enter();
 b=static_cast<Unit*>(alive(s.boss,King));
 at(player,center);s.souls=60;
 for(s.n=1;s.n<250;s.n++){soulIce(b,&player);assert(!s.onIce&&s.pools.empty());}
 for(;s.n<275;s.n++){soulIce(b,&player);assert(s.onIce&&s.pools.size()==1&&player.stats[6]==player.stats[7]);}
 soulIce(b,&player);assert(s.souls==75&&player.stats[6]==9000*256);
 s.n=500;at(player,{center.x+4,center.y});soulIce(b,&player);
 assert(s.souls==90&&s.pools.size()==2&&player.stats[6]==8000*256);
 s.n=501;at(player,{center.x-10,center.y});soulIce(b,&player);assert(!s.onIce);
 s.n=750;at(player,center);soulIce(b,&player);assert(s.pools.size()==2&&s.nextPool==1000);
 s.phase=3;s.hp=fullLife/10;phase(&player);
 s.n=775;soulIce(b,&player);assert(s.pools.size()==2&&!s.souls&&player.stats[6]==7000*256);
 Scene check{};describe(check);assert(check.onIce&&check.shapes.front().kind==SoulPool);
 player.stats[6]=0;step();assert(!s.onIce&&s.pools.empty());
 puts("PASS 10s soul ice, 10% fixed burn +15/s, overlap, final phase and wipe");
 // Make every shorter attack due during Winter. Full souls must queue
 // until the very last tick, unless a prison cancels the pending cast.
 for(bool interrupt:{false,true}){
  player.room=Area;rewind();enter();
  b=static_cast<Unit*>(alive(s.boss,King));
  s.phase=2;s.hp=fullLife/100*60;
  s.nextWinter=s.n+1;
  s.nextRings=s.nextArmy=s.nextDefile=s.nextDash=s.nextCleave=s.nextFury=s.n+2;
  for(auto& d:s.nextEcho)d=500;
  step();auto start=s.n;
  assert(s.marks.size()==1&&s.marks[0].kind==Winter);
  const auto winter=s.marks.front();
  assert(inside(polar(winter.from,33,0),winter.from,winter.r));
  assert(!inside(polar(winter.from,34,0),winter.from,winter.r));
  for(unsigned t=1;t<198;t++){
   restore();at(player,polar(center,40,0));step();
   if(s.n==75)assert(s.souls==3);
   if(t==100)s.gain(50);
   assert(!s.rupture&&!s.fury&&!s.hunger&&s.army.empty());
   assert(s.marks.size()==unsigned(t<38));
   assert(s.hazards.size()==unsigned(t>=38&&t<188));
   if(!s.hazards.empty())assert(s.hazards.front().shape.kind==Winter);
   if(interrupt&&t==193)death(game,s.cages.front().id,Cage);
  }
  step();assert(s.n==start+198);
  if(interrupt){
   assert(!s.hunger&&s.souls==93&&!s.busy()&&s.n<s.nextCast);
   damage(1000);incoming(game,b,&player,packet);assert(total()>0&&s.souls==96);
  }else assert(s.hunger==s.n+75&&s.souls==100);
 }
 puts("PASS Winter excludes every other King cast, passive +3, prison -7, full soul queue and melee window");
 for(int stage=1;stage<=3;stage++){
  rewind();player.room=Area;enter();
  b=static_cast<Unit*>(alive(s.boss,King));assert(b);
  if(stage>=2){s.hp=fullLife/100*66;step();}
  if(stage==3){s.hp=fullLife/100*33;step();}
  static int walks[3]{},gestures[3]{};
  for(int i=0;i<3;i++)walks[i]=gestures[i]=0;
  Barbarian::ModeInfo=[](void* u,int mode,void* info){
   std::memcpy(info,&u,sizeof u);std::memcpy(static_cast<char*>(info)+8,&mode,4);
  };
  Barbarian::ModeChange=[](void*,void* info,int)->int{
   Unit* u=nullptr;int mode=0;void* target=nullptr;
   auto* bytes=static_cast<char*>(info);
   std::memcpy(&u,bytes,sizeof u);std::memcpy(&mode,bytes+8,4);
   std::memcpy(&target,bytes+0x10,sizeof target);
   if(u->cls>=Shade&&u->cls<Soldier){
    int i=u->cls-Shade;
    if(mode==2){
     assert(!target);
     std::memcpy(&u->x,bytes+0x18,4);std::memcpy(&u->y,bytes+0x1c,4);
     assert(inside(pos(u),center,Throne::state.radius()));walks[i]++;
    }else{
     assert(mode==5&&target==&player);gestures[i]++;
    }
   }
   return 1;
  };
  int seen[32]{};int longest=0,freeTicks=0,dashes=0;
  for(int i=0;i<3700;++i){
   restore();s.souls=0;at(player,polar(center,24,i*.025f));
   if(!s.army.empty()&&s.n>s.armyAt+90)for(auto& a:s.army)death(game,a.id,a.cls);
   step();
   for(auto& m:Throne::display.shapes)++seen[m.kind];
   // A multi-part cast can show its own warning and impact together.
   // One echo may use a recovery or sustained Winter. No second warning.
   int current=-1;
   auto exclusive=[&](Effect k){
    if(k==Impale||k==Nova||k==Coil)return;
    if(current<0)current=k;
    assert(current==k);
   };
   if(s.fury)exclusive(Fury);
   if(s.rupture)exclusive(Ring);
   if(s.hunger)exclusive(Hunger);
   assert(s.marks.size()<=1);
   for(auto& m:s.marks){
    if(m.kind==Impale||m.kind==Coil||m.kind==Nova)assert(!s.channel());
    exclusive(m.kind==Pillar?Fury:m.kind);
    if(m.kind==Impale)assert(!squared(m.from,s.echoes[1].at)&&length(m.from,m.to)>39);
    if(m.kind==Winter)assert(m.r==33.f);
    if(m.kind==Pillar)assert(m.r==6.25f);
    if(m.kind==Cleave)assert(m.r==26.25f);
    if(m.kind==Spirit)assert(m.r==13.125f);
    if(m.kind==Defile)assert(m.r==7.5f);
   }
   for(auto& h:s.hazards)if(h.shape.kind!=Defile)exclusive(h.shape.kind);
   for(auto& m:s.tails){
    if(m.kind==Chains)exclusive(Army);
    if(m.kind==CoilFlight)exclusive(Coil);
    if(m.kind==Cleave||m.kind==Coil||m.kind==Impale||m.kind==Spirit)exclusive(m.kind);
    if(m.kind==Nova&&!s.fury&&m.r>5)exclusive(Nova);
    if(m.kind==Dash&&!s.fury&&!s.rupture)exclusive(Dash);
   }
   if(s.busy()){
    damage(1000);incoming(game,b,&player,packet);assert(total()==0);
   }else if(i>500)++freeTicks;
   longest=std::max(longest,int(Throne::display.shapes.size()));
   if(s.nextDash==s.n+s.interval(dashDelay))++dashes;
   assert(s.phase==stage&&s.active&&longest<110);
  }
  printf("phase %d: cleave=%d dash=%d defile=%d ring=%d winter=%d fury=%d army=%d spirit=%d shapes peak=%d\n",
    stage,seen[Cleave],seen[Dash],seen[Defile],seen[Ring],seen[Winter],seen[Fury],seen[Army],seen[Spirit],longest);
  printf("dash attacks=%d, free ticks=%d\n",dashes,freeTicks);
  assert(freeTicks>=100&&dashes>=(stage==1?22:14));
  assert(seen[Dash]&&seen[Cleave]&&seen[Defile]&&seen[Ring]&&seen[Fury]&&seen[IceFlower]);
  if(stage>=2)assert(seen[Winter]&&seen[Army]&&seen[Chains]&&seen[Impale]&&seen[Coil]&&seen[CoilFlight]&&seen[Nova]);
  if(stage==3)assert(seen[Spirit]);
  if(stage>=2)for(int j=0;j<3;j++){
   printf("echo %d: walks=%d casts=%d\n",j,walks[j],gestures[j]);
   assert(walks[j]&&gestures[j]>=16);
   auto* u=alive(s.echoes[j].id,Shade+j);assert(u);
   damage(1000);incoming(game,u,&player,packet);assert(total()==0);
  }
  Barbarian::ModeInfo=nullptr;Barbarian::ModeChange=nullptr;
 }
 puts("PASS sustained rotations, all phases, no permanent enrage");
 // Start on the stairs, lose the loaded actor mid-clip and ensure the
 // replacement gets its entire 125 ticks before combat starts.
 player.room=Area;rewind();at(player,seat);modes();step();
 for(unsigned i=0;i<introWarmup;i++){assert(!s.riseUntil);step();}
 auto actor=s.introActor.id;assert(actor&&s.riseUntil);
 int callsAfterRise=startCalls;
 for(int i=0;i<32;i++)step();
 static_cast<Unit*>(alive(actor,Rising))->mode=12;
 blockSpawn=true;
 for(int i=0;i<140;i++){step();assert(!s.boss&&s.n==0);}
 blockSpawn=false;step();
 for(unsigned i=0;i<introWarmup;i++){assert(!s.riseUntil);step();}
 assert(s.introActor.id!=actor&&s.riseUntil==tick+125);
 for(int i=0;i<125;i++){assert(!s.boss);step();}
 assert(s.n==1&&s.active&&s.boss&&startCalls==callsAfterRise);
 puts("PASS lost actor restarts a full descent without entering combat early");

 rewind();player.room=Area;at(player,seat);modes();
 for(unsigned j=0;j<=introWarmup+80;j++)step();
 callsAfterRise=startCalls;
 auto* interrupted=static_cast<Unit*>(alive(s.introActor.id,Rising));
 assert(interrupted&&interrupted->mode==5);interrupted->mode=1;
 step();assert(!s.riseUntil&&s.riseBreaks==1);step();step();
 assert(s.riseUntil==tick+125&&interrupted->mode==5);
 for(int j=0;j<125;j++){assert(!s.boss);step();}
 assert(s.n==1&&startCalls==callsAfterRise);
 rewind();player.room=Area;at(player,seat);modes();rejectRise=true;
 for(unsigned j=0;j<200&&!s.n;j++)step();
 rejectRise=false;
 assert(s.n==1&&s.riseRetries==8&&s.boss&&startCalls==callsAfterRise+1);
 rewind();player.room=Area;at(player,seat);modes();
 failOpening=true;
 for(unsigned j=0;j<=introWarmup;j++)step();
 assert(s.riseUntil&&!s.openingPlayed&&startCalls==callsAfterRise+2);
 failOpening=false;
 for(unsigned j=0;j<=riseDuration;j++)step();
 assert(s.n==2&&s.openingPlayed&&startCalls==callsAfterRise+3);
 puts("PASS opening cue at rise, no duplicate on recovery, retry on playback failure");
 puts("PASS rate state, mid-descent interruption and bounded native rejection");
 // A burn landing just before either gate must survive the transition, even
 // if the King needs to finish a multi-ring attack before changing phases.
 for(int stage:{1,2})for(bool channel:{false,true}){
  rewind();player.room=Area;enter();
  b=static_cast<Unit*>(alive(s.boss,King));
  const int gate=stage==1?66000:33000;
  s.phase=stage;s.hp=(gate+200)*256;
  Domain::syncLife(b,fullLife,s.hp);
  s.nextArmy=s.nextWinter=s.nextCleave=500;
  for(auto& d:s.nextEcho)d=500;
  if(channel){beginRings(b);rings(b);}
  const unsigned transition=s.n+1;
  for(int hit=1;hit<=50;hit++){
   assert(purge(200));
   restore();step();
   assert(s.hp==(gate+200-hit*200)*256&&s.hp==b->stats[6]&&s.army.empty());
   assert(s.phase==(channel?stage:stage+1));
   if(stage==1&&!channel)assert(s.nextArmy==transition+50);
  }
  if(channel){
   assert(purge(200)&&!purge(200)&&s.hp==(gate-10000)*256);
   while(s.rupture){restore();step();}
   restore();step();assert(s.phase==stage+1);
  }
 }
 puts("PASS 50 Purge ticks through 66% and 33% during Rupture or immediate transitions, no phase skip or early Army");
 // Run the entire damage pipeline, including overkill on each boundary,
 // missing player frames, a channel at 10%, actual drain and the final award.
 for(int ending=0;ending<4;ending++){
  rewind();player.room=Area;enter();
  auto paidBefore=drops.size();auto id=s.boss;
  b=static_cast<Unit*>(alive(id,King));assert(b);
  auto hitCap=[&](int pct){
   auto life=s.hp;
   for(int i=0;i<6;i++)attack(1800000000);
   assert(s.hp==life&&purge((life-fullLife/100*pct)/256));
   assert(!s.lethal&&s.hp==fullLife/100*pct&&!total());
   step();assert(display.hp==s.hp&&s.boss==id);
  };
  hitCap(66);assert(s.phase==2);
  hitCap(33);assert(s.phase==3);
  beginRings(b);rings(b);assert(s.rupture&&s.marks.size()==1);
  hitCap(10);assert(s.phase==4&&!s.rupture&&s.finalEntry&&s.marks.empty());
  assert(display.finalLeft==500&&display.phase==4&&display.finalEntry&&s.boss==id);
  auto paused=s.n;
  b->room=0;step();
  assert(s.n==paused&&display.hud&&display.phase==4&&display.hp==fullLife/10);
  b->room=Area;
  std::memset(game+0x2230,0,8);
  for(int i=0;i<8;i++)step();
  std::memcpy(game+0x2230,&p,8);
  player.room=0;step();player.room=Area;
  assert(s.n==paused&&s.boss==id&&s.hp==fullLife/10);
  for(int i=0;i<24;i++){
   attack(1800000000);step();assert(s.shield()&&!purge(200)&&s.hp==fullLife/10&&s.boss==id);
   assert(player.stats[6]==player.stats[7]);
  }
  step();assert(!s.shield()&&player.stats[6]==9500*256&&display.finalLeft==475);
  assert(display.hp==fullLife/10&&s.phase==4&&!display.finalEntry);
  assert(loot(game,b,&player,6001,0,0,0,0,0,0));
  assert(!s.lethal&&!s.paid&&drops.size()==paidBefore);
  // Neither a native kill notification nor a dead actor qualifies for loot.
  attack(1800000000);death(game,id,King);
  b->mode=12;b->stats[6]=0;
  assert(loot(game,b,&player,6001,0,0,0,0,0,0)&&!purge(200));
  assert(!s.lethal&&!s.paid&&!s.dead&&s.hp==10000*256&&drops.size()==paidBefore);
  b->mode=1;b->stats[6]=s.hp;
  killOrder=ending;
  assert(purge(10000)&&s.lethal&&!s.hp&&!purge(200));
  killOrder=0;
  if(ending==0){
   // Delayed callbacks only count for the current King.
   death(game,id+1,King);assert(!s.dead&&!s.paid);
  }else if(ending==1||ending==2){
   assert(s.dead&&s.paid&&drops.size()==paidBefore+2);
   step();
  }else{
   // A rejected death mode must never revive the King for another hit.
   static int retries=0;
   Barbarian::ModeInfo=[](void*,int mode,void*){assert(!mode);};
   Barbarian::ModeChange=[](void*,void*,int)->int{++retries;return 0;};
   for(int j=0;j<27;j++)step();
   assert(retries>=2&&s.lethal&&s.hp==0&&s.boss==id&&!s.active);
   Barbarian::ModeInfo=nullptr;Barbarian::ModeChange=nullptr;
  }
  for(int i=0;i<3;i++)assert(loot(game,b,&player,6001,0,0,0,0,0,0));
  death(game,id,King);step();
  assert(s.paid&&s.dead&&s.lethal&&s.hp==0&&drops.size()==paidBefore+2);
  assert(drops[paidBefore]==6001&&drops.back()==6007);
  for(int i=0;i<70;i++)step();
  assert(!s.active&&!Arena::SealPortal::ThroneLocked&&s.boss==id&&s.hp==0);
 }
 puts("PASS phase V overkill guard, player lookup gaps, real 5% drain, native kill ordering, no revival and exactly one award");
 // Two pets, one cast. Use distinct maximum life totals and independently
 // move both companions in and out of marks, cover and overlapping pools.
 {
  rewind();player.room=Area;enter();
  b=static_cast<Unit*>(alive(s.boss,King));
  Curses::Owner=[](void*,void* v)->void*{return v&&static_cast<Unit*>(v)->cls==363?&player:nullptr;};
  auto summon=[&](int slot,int hp){
   auto* u=static_cast<Unit*>(ASpawn(nullptr,nullptr,center.x,center.y,363,0,0,0));
   u->stats[6]=u->stats[7]=hp*256;
   std::memcpy(game+0x2630+slot*8,&u,sizeof u);
   assert(MonsterRuntime::Opponent(u));return u;
  };
  auto* pet=summon(0,20000);
  auto* otherPet=summon(1,40000);
  s.n=100;auto clean=s;
  auto fresh=[&](){
   s=clean;player.stats[6]=player.stats[7]=30000*256;
   for(auto* u:{&player,pet,otherPet}){u->stats[6]=u->stats[7];at(*u,center);}
  };
  Point outside{center.x+30,center.y};
  fresh();at(*otherPet,outside);
  s.marks={{Ring,center,{},17,s.n,s.n}};detonate(b,&player);
  assert(player.stats[6]==10000*256&&pet->stats[6]==5000*256&&otherPet->stats[6]==40000*256&&s.souls==15);
  fresh();at(player,outside);at(*otherPet,outside);
  s.marks={{Defile,center,{},8,s.n,s.n}};detonate(b,&player);
  s.n+=13;detonate(b,&player);
  assert(pet->stats[6]==16000*256&&otherPet->stats[6]==40000*256&&s.souls==0);
  assert(s.hazards.size()==1&&!s.hazards.front().struck&&s.hazards.front().shape.r==8);
  fresh();at(player,outside);at(*otherPet,outside);
  s.pools={{SoulPool,center,{},8,s.n,0},{SoulPool,{center.x+1,center.y},{},8,s.n,0}};
  soulIce(b,&player);s.n+=10;at(*otherPet,center);soulIce(b,&player);
  s.n+=15;soulIce(b,&player);
  assert(!s.onIce&&pet->stats[6]==18000*256&&otherPet->stats[6]==40000*256&&!s.souls);
  s.n+=10;soulIce(b,&player);
  assert(otherPet->stats[6]==36000*256&&!s.souls);
  ++s.n;at(*pet,outside);at(*otherPet,outside);soulIce(b,&player);assert(s.petIce.empty());
  fresh();s.fury=s.n-80;s.placed=3;s.channels=s.n;s.locked=center;
  s.pillars={{0,Ice,{center.x+8,center.y},s.n}};
  at(player,outside);at(*pet,{center.x+16,center.y});at(*otherPet,{center.x,center.y+24});
  fury(b,&player);
  assert(player.stats[6]==30000*256&&pet->stats[6]==20000*256&&!otherPet->stats[6]);
  assert(!s.souls&&s.pillars.empty());
  fresh();damage(1000);incoming(game,b,pet,packet);
  assert(total()==1000+pet->stats[7]/20&&!s.souls);
  fresh();at(*otherPet,outside);s.souls=100;s.hunger=s.n;s.locked=pos(b);
  actions(b,&player);
  assert(player.stats[6]==300*256&&pet->stats[6]==200*256&&otherPet->stats[6]==400*256&&s.souls==50);
  fresh();s.phase=4;s.finalEntry=true;s.finish=s.n+finalDuration;s.drain=s.n+1;s.idle=s.finish;
  encounter(b,&player);
  assert(!s.finalEntry&&player.stats[6]==28500*256&&pet->stats[6]==19000*256&&otherPet->stats[6]==38000*256);
  s.n=s.finish-1;encounter(b,&player);
  assert(s.failed&&!player.stats[6]&&!pet->stats[6]&&!otherPet->stats[6]);
  std::memset(game+0x2630,0,16);
  puts("PASS Throne pets: own life, geometry, shared cover, pool timers, melee, Hunger, final drain and player-only souls");
 }
}
