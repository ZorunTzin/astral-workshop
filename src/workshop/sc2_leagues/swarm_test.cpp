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
 using namespace Swarm;
 Ramp::OriginalList=GetList;Ramp::Get=Get;Ramp::Set=Set;Ramp::SetExpiry=Expiry;Ramp::Schedule=Schedule;
 Curses::OriginalApply=Apply;Curses::Update=Update;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 static unsigned cocoon=0;
 GuardianCombat::ToggleState=[](void* u,int state,int enabled){
  if(state==CocoonState){assert(unit(u,Queen));cocoon=enabled?Barbarian::Id(u):0;}
 };
 Amazon::Relocate=[](void*,void* u,void*,int x,int y,int,int){auto* v=static_cast<Unit*>(u);v->x=x;v->y=y;};
 static int drops=0,alerts=0,pet=0;
 Druid::SetPrivateSkill=[](void* u,int s,int l,int,const char*,int){assert(s==729);static_cast<Unit*>(u)->levels[s]=l;};
 SC2Items::NativeSummon=[](void*,void*,int s,int){assert(s==729&&player.levels[s]==1);++pet;return 1;};
 Domain::warn=[](){++alerts;};
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)->uintptr_t{assert(tc==(drops<20?2202:drops==20?6000:6011));++drops;return 1;};
 player.room=109;player.stats[6]=10000;player.stats[7]=20000;
 {
  // A closer charm proc must not divert an enemy away from the player.
  Unit enemy{},ling{};
  enemy.type=ling.type=1;enemy.id=88;ling.id=89;
  enemy.room=ling.room=player.room;enemy.stats[6]=ling.stats[6]=1000;
  enemy.x=16;ling.x=17;
  auto owner=Curses::Owner;
  Curses::Owner=[](void*,void*)->void*{return &player;};
  void* unit=&ling;std::memcpy(game+0x2630,&unit,8);
  ling.cls=1827;
  assert(SC2Items::ZerglingPet(&ling)&&MonsterRuntime::Opponent(&ling));
  assert(MonsterModifierSpells::Target(game,&enemy)==&ling);
  ling.cls=1866;
  assert(SC2Items::ZerglingPet(&ling)&&!MonsterRuntime::Opponent(&ling));
  assert(Curses::SkeletonOwner(game,&ling)==&player);
  assert(MonsterModifierSpells::Target(game,&enemy)==&player);
  std::memset(game+0x2230,0,8);
  assert(!MonsterModifierSpells::Target(game,&enemy));
  Curses::Find=[](void* g,int type,unsigned id)->void*{
   void* u=nullptr;std::memcpy(&u,game+0x2630,8);
   return type==1&&id==89?u:AFind(g,type,id);
  };
  Frame(5);SC2Items::Frame(game);
  assert(SC2Items::Pets[0].id==89&&SC2Items::Pets[0].until==755&&ling.stats[36]==1000);
  Frame(750);SC2Items::Frame(game);assert(SC2Items::Pets[0].id==89);
  static int expired=0;
  Barbarian::RoomDelete=[](void*,unsigned type,unsigned id){assert(type==1&&id==89);};
  Barbarian::RemovePet=[](void*,void* o,unsigned id,int){assert(o==&player&&id==89);};
  Barbarian::DeleteUnit=[](void*,void* u){assert(Barbarian::Id(u)==89);++expired;};
  Frame(755);SC2Items::Frame(game);
  assert(expired==1&&SC2Items::Pets[0].id==SC2Items::Invalid);
  Barbarian::RoomDelete=nullptr;Barbarian::RemovePet=nullptr;Barbarian::DeleteUnit=nullptr;
  ling.cls=1808;assert(!SC2Items::ZerglingPet(&ling));
  Curses::Find=AFind;Curses::Owner=owner;
  std::memset(game+0x2630,0,8);std::memcpy(game+0x2230,&p,8);
  puts("PASS Primal Brood: skipped by enemies, owned and protected for 30 s; regular pet remains targetable.");
 }
 Frame(1);assert(cast(game,&player,1));assert(!cast(game,&player,1));
 for(int i:{93,96,105})assert(GetUnit(&player,i,0)==50);
 assert(GetUnit(&player,36,0)==25);
 for(int i=1;i<=250;i++){Frame(i+1);buffTick(i+1);}
 assert(player.stats[6]==16000&&GetUnit(&player,36,0)==0);
 assert(!cast(game,&player,1));Frame(751);assert(cast(game,&player,1));
 Unit mob{};mob.type=1;
 for(unsigned i=1;i<200;++i){mob.id=50+i;after(game,&player,&mob);buffTick(751);}
 assert(pet>0&&pet<150);
 Frame(1100);buffTick(1100);assert(player.levels[729]==1);
 Frame(1511);buffTick(1511);assert(!player.levels[729]);
 Swarm::Evolution evo;
 for(int i=0;i<101;++i){evo.gain(1);assert(evo.life==evo.maximum());}
 assert(evo.maximum()==2048000000&&evo.mutations()==3);
 evo.life=evo.threshold(49);evo.heal(5,50);assert(evo.life==evo.threshold(50));evo.gain(-15);assert(evo.points==86);
 evo.points=150;evo.life=evo.threshold(30);evo.gain(1);
 assert(evo.life==evo.threshold(30)+evo.maximum()/1000&&evo.effective()==251LL*base/100);
 assert(evo.resolved(251)==200);
 evo.life=256;evo.gain(-10);assert(evo.life==256);
 for(int seed=1;seed<=20;++seed){
  h=Hive{};h.seed=seed;layout();int ny=0,tu=0;
  for(auto& site:h.sites){assert(clear(site.at)&&!inArena(site.at));ny+=site.cls==Nydus;tu+=site.cls==Tumor;}
  assert(ny==7&&tu==14);
 }
 assert(clear(entry)&&clear(center)&&clear(exitPad)&&clear(gate));
 for(int i=0;i<500;++i){
  auto q=safe({X+720+int(roll(820)),Y+int(roll(313))},i%2!=0);
  assert(clear(q)&&inArena(q)==bool(i%2));
 }
 Shape beam{Charge,center,{center.x+20,center.y},4,0,38};
 assert(beam.hit({center.x+4,center.y+4})&&!beam.hit({center.x+10,center.y+5}));
 player.room=Area;player.stats[6]=player.stats[7]=2000000;
 auto jump=[](Swarm::Point q){player.x=q.x;player.y=q.y;};
 unsigned tick=100;
 auto advance=[&](unsigned frames=1){while(frames--){
  Frame(++tick);Domain::reset(game,tick);Swarm::frame(game);
 }};
 h=Hive{};advance();assert(h.entered&&inside(pos(&player),entry,1));advance(5);
 assert(GetUnit(&player,45,0)==-25);
 for(auto& site:h.sites)if(site.cls==Nydus){
  jump(site.at);advance(6);
  auto* siteUnit=living(site.id,Nydus);assert(siteUnit);
  for(int twice=0;twice<2;++twice)assert(loot(game,siteUnit,&player,2200,0,0,0,0,0,0));
  death(game,site.id,Nydus);
 }
 assert(drops==20);jump(gate);advance();assert(h.arena&&h.boss);
 auto* b=living(h.boss,Queen);assert(b&&GetUnit(b,6,0)==4000000*256);
 auto old=h.boss;assert(block(game,b,nullptr)&&h.openingUntil==h.n+Domain::openingTicks);
 player.mode=17;advance(200);assert(h.paused&&display.evo==-1&&h.evo.points==20);
 h.attack=h.n+3000; // Isolate passive Evolution from attack-generated stacks.
 player.mode=1;advance();assert(h.boss==old&&block(game,b,nullptr));
 advance(73);assert(h.opening()&&block(game,b,nullptr));
 advance();assert(!block(game,b,nullptr));
 jump(center);h.attack=h.n+3000;
 auto start=h.evo.points;advance(75);assert(h.evo.points==start+1);
 auto hit=[&](int amt){
  unsigned char packet[0x180]{};packet[4]=3;
  std::memcpy(packet+0x134,&amt,4);limit(game,b,packet);std::memcpy(&amt,packet+0x134,4);return amt;
 };
 assert(hit(1000)==250);hit(2000000000);hit(2000000000);assert(h.incubating&&h.phase==2);
 advance();assert(h.totalPods()==3&&hit(100000)==0&&cocoon==h.boss);
 for(auto& site:h.pods){assert(site.id);death(game,site.id,Pod);}
 advance();assert(!h.incubating&&h.phase==2&&!cocoon);
 h.evo.gain(80);
 sync(b);auto prior=h.evo.life;h.evo.life=h.evo.threshold(40);
 h.evo.gain(20);assert(h.evo.points==100&&prior>0);
 h.attack=h.n+3000;h.consume=h.attack;
 h.evo.life=h.evo.threshold(40);h.nextEvo=h.n+75;advance(25);assert(h.evo.life==h.evo.threshold(40)+h.evo.maximum()/400);
 h.nextEvo=h.n+75;h.evo.life=h.evo.threshold(50);advance(50);assert(h.evo.life==h.evo.threshold(50));
 h.infect=h.n+125;jump(offset(center,17,0));advance();assert(!h.infect);
 jump(center);h.infect=h.n+1;auto army=h.army.size();advance();assert(h.army.size()>=army+10&&h.sites.back().cls==Tumor);
 assert(h.nextUltra==h.stage&&h.stage>h.n);
 h.evo.gain(-50);consume(b,&player);h.n+=75;int points=h.evo.points;consume(b,&player);
 assert(h.stacks>=10&&h.evo.points==points+h.stacks);
 h.evo.life=h.evo.threshold(44);
 hit(2000000000);assert(h.pendingFinal&&h.phase==3);advance();
 assert(h.final&&h.totalPods()==3);
 auto life=h.evo.life;hit(2000000000);hit(2000000000);assert(!h.lethal&&h.evo.life==256);h.evo.life=life;
 auto permanent=[](){return std::count_if(h.army.begin(),h.army.end(),[](auto& a){return a.permanent;});};
 assert(permanent()==1);
 for(auto& a:h.army)if(a.permanent)assert(block(game,living(a.id,Ultra),nullptr));
 unsigned deadline=h.stage;
 advance(deadline-h.n-1);assert(!h.apoc&&permanent()==1);
 advance();assert(h.apoc&&h.apocUsed&&alerts&&permanent()==2&&h.stage==deadline+500);
 for(auto q:h.shelters)assert(clear(q));
 jump(h.shelters[0]);advance(88);assert(!h.apoc&&h.exposed>h.n);
 auto beforeHit=h.evo;
 assert(hit(500)==beforeHit.resolved(500));advance(100);beforeHit=h.evo;assert(hit(500)==beforeHit.resolved(125));
 advance(h.stage-h.n);assert(permanent()==3&&h.apoc&&h.stage==deadline+1000);
 jump(h.shelters[1]);advance(88);assert(!h.apoc);
 h.evo.life=400;hit(5000);assert(h.lethal);
 for(int i=0;i<2;++i)assert(loot(game,b,&player,6000,0,0,0,0,0,0));
 assert(drops==22);static_cast<Unit*>(b)->mode=12;advance();assert(h.done);
 Frame(1);player.room=109;Swarm::frame(game);assert(!h.entered&&!h.boss&&display.evo<0);
 h=Hive{};h.game=game;h.entered=h.arena=true;h.paused=false;h.n=100;h.last=tick;
 Frame(tick);player.lists.clear();player.room=Area;player.stats[6]=player.stats[7]=2000000;player.mode=1;
 blockSpawn=true;assert(!Swarm::boss(&player)&&!h.openingUntil);blockSpawn=false;
 auto* actor=Swarm::boss(&player);assert(actor&&h.openingUntil==h.n+75);
 Curses::BlockOpeningHit=BlockBossOpeningHit;
 static int reactions=0;
 Curses::OriginalHitLeech=[](void*,void*,void*,void*){++reactions;};
 SetUnit(actor,6,99,0);SetUnit(actor,7,100,0);
 unsigned char proc[0x180]{};proc[4]=3;
 int rawHit=1000;std::memcpy(proc+0x134,&rawHit,4);
 Curses::OnHitLeech(game,&player,actor,proc);
 assert(reactions==0&&proc[4]==1&&Barbarian::ReadDamage(proc,0x134)==0);
 assert(GetUnit(actor,6,0)==base&&GetUnit(actor,7,0)==base);
 auto firstQueen=h.boss;
 death(game,firstQueen,Queen);
 assert(!h.lethal&&!h.done&&!h.boss);
 assert(loot(game,actor,&player,6000,0,0,0,0,0,0)&&drops==22);
 static_cast<Unit*>(actor)->mode=12;
 actor=Swarm::boss(&player);assert(actor&&h.boss!=firstQueen);
 auto openingHit=[&](){
  int amount=1000;unsigned char packet[0x180]{};packet[4]=3;
  std::memcpy(packet+0x134,&amount,4);limit(game,actor,packet);
  std::memcpy(&amount,packet+0x134,4);return amount;
 };
 assert(openingHit()==0);h.n+=74;assert(openingHit()==0&&h.evo.life==base);
 ++h.n;assert(openingHit()==250);h.evo.life=base;
 Curses::OnHitLeech(game,nullptr,actor,proc);assert(reactions==1);
 jump(center);ringAttack(Blood,center,{},5,250);ringAttack(Blood,center,{},5,250);
 ++h.n;detonate(actor,&player);assert(player.stats[6]==1659040);
 h.n+=24;detonate(actor,&player);assert(player.stats[6]==1659040);
 ++h.n;detonate(actor,&player);assert(player.stats[6]==1318080);
 clearActions();h.rotation=2;h.attack=h.n;
 for(int k=0;k<3;++k){special(actor,&player);assert(h.marks.size()==8*(k+1)&&h.marks.back().end==h.n+19);h.n+=25;}
 assert(h.salvos==0);clearActions();player.stats[6]=2000000;
 static int fatal=0;
 Curses::OriginalDamage=[](void*,void*,void* victim,void* packet){
  int value=0;std::memcpy(&value,static_cast<unsigned char*>(packet)+0x134,4);
  assert(value==GetUnit(victim,6,0));++fatal;
 };
 strike(actor,&player,50,100,Domain::Physical);assert(player.stats[6]==974400);
 strike(actor,&player,100,0,Domain::Burn,true);assert(fatal==1);
 h.attack=h.n;special(actor,&player);
 assert(h.marks.size()==1&&h.marks[0].kind==Nova&&h.marks[0].radius==27&&h.marks[0].end==h.n+50);
 assert(h.marks[0].hit(offset(center,27,0))&&!h.marks[0].hit(offset(center,28,0)));
 h.n+=49;detonate(actor,&player);assert(fatal==1);++h.n;detonate(actor,&player);assert(fatal==2);
 auto first=h.army.size();assert(brood(&player,center,9)==9);
 for(auto i=first;i<h.army.size();++i)for(auto j=first;j<i;++j)assert(h.army[i].cls!=h.army[j].cls);
 h.apoc=h.n+1;h.apocUsed=true;h.infect=h.n+1;pauseFight();assert(!h.apoc&&!h.infect&&!h.apocUsed);
 h.phase=2;h.incubating=true;phases(actor,&player);assert(h.totalPods()==3);
 h.n+=500;fight(&player);assert(h.apoc==h.n+88&&h.incubating&&permanent()==1&&cocoon==h.boss);
 jump(h.shelters[0]);h.n+=88;fight(&player);assert(!h.apoc&&h.incubating);
 h.n+=162;phases(actor,&player);
 Shape storm{Storm,center,center,5,100,350};
 unsigned covered=120;
 for(unsigned n=101;n<350;++n){
  if(auto duration=stormRefresh(storm,n))covered=n+duration;
  assert(covered>n&&covered<=350);
 }
 assert(!stormRefresh(storm,350));
 assert(!cocoon&&!h.incubating&&h.evo.failed==3&&h.evo.mutations()==3);
 h.arena=true;h.apoc=h.n+100;h.sites.push_back({center,Tumor,0,0,true});
 snapshot(center);for(auto& shape:display.shapes)assert(shape.kind!=Cleanse);
 assert(Shape({Charge,center,center,4,0,1}).hit(offset(center,4,0)));
 assert(!Shape({Charge,center,center,4,0,1}).hit(offset(center,5,0)));
 {
  // Use different maximum life values so each hit must be calculated per target.
  h=Hive{};h.game=game;h.arena=true;h.paused=false;h.n=100;h.last=tick;h.boss=Barbarian::Id(actor);
  auto* companion=static_cast<Unit*>(ASpawn(game,nullptr,center.x,center.y,1827,1,-1,0));
  auto* hire=static_cast<Unit*>(ASpawn(game,nullptr,center.x,center.y,338,1,-1,0));
  std::memcpy(game+0x2630,&companion,8);std::memcpy(game+0x2638,&hire,8);
  auto owner=Curses::Owner;auto damage=Curses::OriginalDamage;
  Curses::Owner=[](void*,void* u)->void*{auto cls=static_cast<Unit*>(u)->cls;return cls==1827||cls==338?&player:nullptr;};
  Curses::OriginalDamage=[](void*,void*,void* victim,void*){SetUnit(victim,6,0,0);};
  auto fresh=[&](){
   clearActions();h.evo=Swarm::Evolution{};++h.n;
   for(auto* u:{&player,companion,hire}){u->x=center.x;u->y=center.y;u->mode=1;u->lists.clear();}
   player.stats[6]=player.stats[7]=10000*256;
   companion->stats[6]=companion->stats[7]=20000*256;
   hire->stats[6]=hire->stats[7]=16000*256;
  };
  auto expect=[&](int hero,int ally,int merc){
   assert(player.stats[6]==hero*256&&companion->stats[6]==ally*256&&hire->stats[6]==merc*256);
  };
  fresh();companion->x+=7;
  for(int i=0;i<2;++i)ringAttack(Blood,center,{},5,250);
  detonate(actor,&player);expect(8340,20000,14720);
  ++h.n;companion->x=center.x;detonate(actor,&player);expect(8340,16840,14720);
  h.n+=24;detonate(actor,&player);expect(6680,16840,13440);
  ++h.n;detonate(actor,&player);expect(6680,13680,13440);assert(h.evo.points==10);
  fresh();jump(offset(center,20,0));
  for(int i=0;i<2;++i)ringAttack(Storm,{center.x-10,center.y},{center.x+10,center.y},5,250);
  h.n+=125;detonate(actor,&player);expect(10000,14680,13840);assert(!h.evo.points);
  fresh();for(int i=0;i<8;++i)ringAttack(Barrage,center,offset(center,38,tau*i/8),2.25f,19);
  h.n+=19;detonate(actor,&player);expect(4550,9550,11775);assert(h.evo.points==5&&h.impacts.size()==8);
  fresh();jump(offset(center,20,0));companion->x+=4;hire->x+=7;
  ringAttack(Spike,center,{},6.25f,18);h.n+=18;detonate(actor,&player);
  expect(10000,6380,16000);assert(companion->x==center.x+7);
  fresh();jump(offset(center,20,0));companion->y+=5;hire->y+=6;
  ringAttack(Charge,center,offset(center,9,0),5,25);h.n+=25;detonate(actor,&player);
  expect(10000,0,16000);assert(!h.evo.points&&h.rest==h.n+50);
  // A lethal hit to the player must not skip the remaining targets.
  fresh();hire->x+=27;ringAttack(Nova,center,{},novaRadius,50);h.n+=50;detonate(actor,&player);
  expect(0,0,8000);assert(h.evo.points==5);
  fresh();companion->x+=3;hire->x+=4;h.infect=h.n;infection(actor,&player);infection(actor,&player);
  expect(5000,10000,16000);assert(h.evo.points==5&&h.army.size()==10&&h.sites.size()==1&&h.impacts.size()==1);
  fresh();h.shelters.fill(center);companion->x+=7;hire->x+=6;h.apoc=h.n;apocalypse(actor,&player);
  expect(10000,0,16000);assert(!h.evo.points);
  fresh();jump(offset(center,9,0));companion->x=gate.x;hire->x+=7;h.apoc=h.n;apocalypse(actor,&player);
  expect(0,20000,8000);assert(h.evo.points==5);
  fresh();Curses::Owner=owner;Curses::OriginalDamage=damage;std::memset(game+0x2630,0,16);
  puts("PASS swarm opening, individual area hits and shelters, overlap, infection and hireling reduction");
 }
 // Force custom rolls to test exclusion before the elite slot is consumed.
 Arena::Game=game;game[0x104]=2;
 MonsterRuntime::Init=[](void*,int,int){};
 MonsterRuntime::OriginalRoll=[](void*,void*,unsigned char*,void*){return 0;};
 bool sawTotems=false;
 for(int k=0;k<256;++k){
  auto* elite=Swarm::spawn(&player,center,Ultra);
  assert(elite&&MonsterModifiersNative::Rank(elite)==8);
  auto mask=MonsterRuntime::MaskOf(elite);
  assert(!(mask&MonsterModifiers::Bit(MonsterModifiers::Totems)));
  assert(MonsterModifiers::ModifierCount(mask)>=3&&MonsterModifiers::ModifierCount(mask)<=5);
  auto* control=Swarm::spawn(&player,entry,Ultra);
  assert(control&&Arena::RankWaveMonster(control,2));
  sawTotems|=bool(MonsterRuntime::MaskOf(control)&MonsterModifiers::Bit(MonsterModifiers::Totems));
 }
 assert(sawTotems);
 // A native killing blow bypasses limit(). Drop runs before MonsterDeath.
 h=Hive{};h.game=game;h.entered=h.arena=h.final=true;h.paused=false;
 h.phase=3;h.apocUsed=true;h.boss=1234;h.n=100;drops=20;
 Unit queen{};queen.type=1;queen.cls=Queen;queen.id=h.boss;queen.stats[6]=100;
 auto drop=[&](){assert(loot(game,&queen,&player,6000,0,0,0,0,0,0));};
 drop(); // Non-death request.
 queen.mode=12;++queen.id;drop();--queen.id;
 h.paused=true;drop();h.paused=false;
 h.incubating=true;drop();h.incubating=false;
 h.phase=2;drop();h.phase=3;
 h.pendingFinal=true;drop();h.pendingFinal=false;
 h.apocUsed=false;drop();h.apocUsed=true;
 h.apoc=150;drop();death(game,queen.id,Queen);drop();
 assert(!h.boss&&!h.lethal&&!h.paid&&drops==20);
 h.apoc=0;h.boss=++queen.id;drop();
 assert(h.lethal&&h.paid&&!h.evo.life&&drops==22);
 death(game,h.boss,Queen);drop();assert(drops==22);
 puts("PASS swarm phases, shield, loot, growth, infection, apocalypse, pet skill, HUD reset");
 return 0;
}
