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
 using namespace Council;
 Ramp::OriginalList=GetList;Ramp::Get=Get;Ramp::Set=Set;Ramp::SetExpiry=Expiry;Ramp::Schedule=Schedule;
 Curses::OriginalApply=Apply;Curses::Update=Update;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 WC3::Game=League::Game=game;
 Barbarian::RoomDelete=ARoomDelete;
 Domain::warn=[](){++warnings;};
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)->uintptr_t{drops.push_back(tc);return 1;};
 DamageWatch::Begin=DeathRecap::Begin;DamageWatch::End=DeathRecap::End;
 D2RL::OverlayService api{};
 api.drawLine=[](const D2RL::PluginContext*,const D2RL::Overlay::LineRequest* l)noexcept{
  for(float f:{l->start.x,l->start.y,l->end.x,l->end.y,l->thickness})assert(std::isfinite(f));
  auto c=l->color;
  for(float f:{c.red,c.green,c.blue,c.alpha})assert(f>=0&&f<=1);
  assert(l->thickness>0);
  ++lines;return D2RL::Overlay::Result::Success;
 };
 Arena::OverlayApi=&api;
 D2RL::Overlay::Frame screen{};screen.screenWidth=3840;screen.screenHeight=2160;
 unsigned tick=100;
 auto jump=[](Point q){player.x=q.x;player.y=q.y;};
 auto advance=[&](unsigned frames=1){while(frames--){
  player.stats[6]=player.stats[7]=10000*256;
  Frame(++tick);WC3::Last=SC2Ground::Last=tick;Domain::reset(game,tick);Council::frame(game);
 }};
 assert(clear(entry)&&clear(center)&&clear(gate)&&clear(back)&&clear(exitPad)&&clear(landing));
 assert(squared(gate,landing)<=40*40&&squared(exitPad,back)<=40*40);
 for(auto q:seats)assert(clear(q)&&arena(q)&&inside(center,q,18));
 for(unsigned seed=1;seed<=20;seed++){
  state=Battle{};state.seed=seed;layout();
  int buildings=0;
  for(auto& site:state.sites){
   assert(clear(site.at)&&!arena(site.at));
   if(site.cls>=Necropolis)++buildings;
   else assert(site.cls==WC3::Ghoul||site.cls==WC3::CryptFiend||site.cls==WC3::Necromancer||site.cls==WC3::Abomination);
  }
  assert(buildings==20&&state.sites.size()>200);
 }
 auto enter=[&](){
  state=Battle{};player.room=Area;player.mode=1;
  advance();assert(state.entered&&squared(pos(&player),entry)==0);
 };
 auto enterRing=[&](){
  jump({gate.x-4,gate.y});blockLanding=true;advance();
   assert(!state.active&&!state.ready&&!display.hud&&pos(&player).x==gate.x-4);
   blockLanding=false;blockCenter=true;advance();
   assert(!state.active&&!state.ready&&!display.hud&&squared(pos(&player),landing)==0);
   blockCenter=false;advance();assert(squared(pos(&player),center)==0&&state.active&&state.ready&&display.hud);
  for(int i=0;i<3;i++){
   auto* u=lord(i);assert(u&&squared(pos(u),seats[i])==0&&GetUnit(u,7,0)==maxHP[i]);
   assert(indexOf(u)==i&&noRegen(game,u)&&block(game,u,nullptr));
   assert(GetUnit(u,67,0)==(i?95:50)&&GetUnit(u,68,0)==(i?195:150));
   assert(GetUnit(u,105,0)==50);
  }
  assert(state.taken(0,10000)==2000&&state.taken(1,10000)==2000&&state.taken(2,10000)==2500);
  assert(state.nextPact==state.n-1+375&&state.nextNova==state.n-1+113);
  assert(state.nextDig==state.n-1+206&&state.nextSpike==state.n-1+38);
 };
 // Delay Kel past the entire normal opening. Protection starts when all three are present.
 {
  enter();jump(center);
  MonsterRuntime::Spawn=[](void* g,void* room,int x,int y,int cls,int a,int b,unsigned short c)->void*{
   return cls==Lich?nullptr:ASpawn(g,room,x,y,cls,a,b,c);
  };
  advance(80);
  assert(state.active&&!state.ready&&!state.openingUntil&&!lord(2));
  for(int i:{0,1})assert(lord(i)&&block(game,lord(i),nullptr));
  MonsterRuntime::Spawn=ASpawn;advance();
  unsigned deadline=tick+75;
  assert(state.ready&&state.openingUntil==deadline);
  auto probe=[&](bool shielded){
   for(int i=0;i<3;i++){
    auto* u=lord(i);assert(u&&block(game,u,nullptr)==shielded);
    alignas(8) unsigned char attack[0x180]{};attack[4]=3;
    int amount=10000,before=state.bosses[i].hp;
    for(unsigned off:{0x18u,0x134u})std::memcpy(attack+off,&amount,4);
    incoming(game,&player,u,attack);
    std::memcpy(&amount,attack+0x134,4);
    assert(!(attack[4]&2)&&amount==(shielded?0:state.taken(i,10000)));
    assert(state.bosses[i].hp==before-amount);
   }
  };
  probe(true);
  player.mode=17;advance();player.mode=1;advance();
  assert(state.ready&&state.openingUntil==deadline);
  advance(72);assert(tick+1==deadline);probe(true);
  advance();assert(tick==deadline);probe(false);
  player.mode=17;advance();player.mode=1;advance();
  assert(state.ready&&state.openingUntil==deadline);
  for(int i=0;i<3;i++)assert(!block(game,lord(i),nullptr));
  puts("PASS Council opening: delayed third member, 75 protected ticks, no re-entry refresh");
 }
 // Player, pets and mercenary occupy different points. Use the real target scan and
 // damage fallback, with separate life pools and the native owner fields.
 {
  enter();enterRing();
  Point impact{center.x+12,center.y};
  unsigned buckets=0;
  auto addPet=[&](int cls,Point at){
   auto* u=static_cast<Unit*>(ASpawn(game,nullptr,at.x,at.y,cls,1,-1,0));
   std::memcpy(reinterpret_cast<unsigned char*>(u)+0xec,&player.id,4);
   std::memcpy(game+0x2630+8*buckets++,&u,8);
   u->stats[6]=u->stats[7]=20000*256;
   u->stats[37]=u->stats[43]=80;
   return u;
  };
  auto* pet=addPet(Curses::SkeletonClass,{impact.x,impact.y+3});
  auto* hire=addPet(271,impact);
  auto* outside=addPet(Curses::SkeletonClass,{impact.x,impact.y+4});
  auto* corridor=addPet(Curses::SkeletonClass,gate);
  auto* remote=addPet(Curses::SkeletonClass,impact);remote->room=172;
  auto* corpse=addPet(Curses::SkeletonClass,impact);corpse->mode=12;
  auto* primal=addPet(SC2Items::PrimalZerglingClass,impact);
  auto* enemy=addPet(WC3::Ghoul,impact);
  std::memset(reinterpret_cast<unsigned char*>(enemy)+0xec,0,4);
  auto refresh=[&](){
   for(auto* u:{pet,hire,outside,&player}){u->stats[6]=u->stats[7];u->lists.clear();}
  };
  player.stats[37]=player.stats[43]=80;
  danger(Spike,{impact.x-4,impact.y},{impact.x+4,impact.y},3,0);
  detonate(&player);
  assert(pet->stats[6]==9999*256&&hire->stats[6]==20000*256-10001*128);
  assert(player.stats[6]==10000*256&&outside->stats[6]==20000*256);
  refresh();
  danger(Nova,impact,{},3,0);detonate(&player);
  assert(pet->stats[6]==6750*256&&hire->stats[6]==13375*256);
  assert(GetUnit(pet,67,0)==-35&&GetUnit(hire,67,0)==-35&&GetUnit(outside,67,0)==0);
  assert(player.stats[6]==10000*256&&outside->stats[6]==20000*256);
  refresh();
  // Two overlapping circles around the pets, one separate circle on the player.
  state.n=10;
  for(auto q:{impact,impact,center})danger(Barrage,q,{},3,0);
  detonate(&player);
  assert(pet->stats[6]==9750*256&&hire->stats[6]==14875*256);
  assert(player.stats[6]==4250*256&&outside->stats[6]==20000*256);
  assert(GetUnit(pet,67,0)==-35&&GetUnit(hire,67,0)==-35&&GetUnit(outside,67,0)==0);
  refresh();
  auto& knight=state.bosses[0];
  knight.hp=maxHP[0]/2;
  jump(impact);shoot(lord(0),&player);jump(center);
  state.n+=travel(state.shots.back());projectiles(&player);
  assert(knight.hp==maxHP[0]/2+maxHP[0]/40&&player.stats[6]==10000*256);
  assert(pet->stats[6]==12750*256&&hire->stats[6]==16375*256&&outside->stats[6]==20000*256);
  refresh();
  state.pulse=state.n;frost(lord(2),&player);
  assert(player.stats[6]==9500*256&&pet->stats[6]==19000*256&&hire->stats[6]==19500*256);
  assert(outside->stats[6]==19000*256&&state.pulse==state.n+25);
  refresh();
  auto original=Curses::OriginalDamage;
  Curses::OriginalDamage=[](void*,void*,void* victim,void* raw){
   assert(static_cast<unsigned char*>(raw)[4]&2);SetUnit(victim,6,0,0);
  };
  danger(Emergence,impact,{},3,0);detonate(&player);
  Curses::OriginalDamage=original;
  assert(!pet->stats[6]&&hire->stats[6]==10000*256&&squared(pos(hire),impact)>0);
  assert(player.stats[6]==10000*256&&outside->stats[6]==20000*256);
  for(auto* u:{corridor,remote,corpse,primal,enemy})assert(u->stats[6]==20000*256);
  std::memset(game+0x2630,0,8*buckets);
  player.stats[37]=player.stats[43]=0;
  puts("PASS Council summon damage, hireling DR, arena ownership, one Coil heal and per-victim Barrage");
 }
 enter();
 for(int cls:{Necropolis,Slaughter,Tower}){
  auto& site=*std::find_if(state.sites.begin(),state.sites.end(),[&](auto& t){return t.cls==cls;});
  jump(site.at);advance(10);auto* building=living(site.id,cls);assert(building);
   assert(GetUnit(building,13,0)==League::LevelCurve[game[0x104]][120][2]*16);
   assert(GetUnit(building,105,0)==50&&GetUnit(building,67,0)==50);
  for(int i=0;i<5;i++){site.next=state.n;advance(5);}
  if(cls==Tower){
    assert(!state.shots.empty()&&site.next==state.n+40);
    player.stats[41]=80;
    advance(9);
    assert(player.stats[6]==7000*256);
   }
  else assert(site.reinforcements.size()==(cls==Slaughter?3:12));
  death(game,site.id,cls);assert(site.spent);
 }
 enterRing();
 // Register only Kel's real private missile. No extra unit, no damage,
 // no trail once the slot is recycled or the arena closes.
 {
  Unit bolt{};bolt.type=3;bolt.cls=iceBoltId;bolt.id=92000;
  bolt.x=center.x+3;bolt.y=center.y-7;bolt.room=Area;
  Pulse::Params cast{};cast.missile=iceBoltId;cast.owner=lord(2);
  auto testFind=Curses::Find;static Unit* m=&bolt;
  Curses::Find=[](void* g,int type,unsigned id)->void*{
   return type==3&&id==m->id?m:AFind(g,type,id);
  };
  auto count=[](){return std::count_if(display.shapes.begin(),display.shapes.end(),[](auto& s){return s.kind==Comet;});};
  cast.owner=lord(0);iceCreated(game,&cast,m);snapshot(center);assert(count()==0);
  cast.owner=lord(2);cast.missile=1;iceCreated(game,&cast,m);snapshot(center);assert(count()==0);
  cast.missile=iceBoltId;
  iceCreated(game,&cast,m);iceCreated(game,&cast,m);snapshot(center);assert(count()==1);
  m->x+=3;snapshot(center);assert(count()==1);
  for(auto& shape:display.shapes)if(shape.kind==Comet)assert(!squared(shape.from,pos(m))&&!squared(shape.to,pos(lord(2))));
  ++m->cls;snapshot(center);assert(count()==0);
  --m->cls;iceCreated(game,&cast,m);state.iceFlights[0].born=state.n-46;snapshot(center);assert(count()==0);
  iceCreated(game,&cast,m);snapshot(center);assert(count()==1);
  ++m->id;snapshot(center);assert(count()==0);
  Curses::Find=testFind;m=nullptr;
  puts("PASS native ice comet owner, class, ID, flight position, expiry and recycling");
 }
 player.stats[43]=80;
 // Real detonation paths, 10k max life and 80% resistance.
 auto testImpact=[&](Effect effect,int remaining){
  player.stats[6]=10000*256;
  danger(effect,center,{center.x+5,center.y},5,0);
  detonate(&player);
  assert(player.stats[6]==remaining*256);
 };
 testImpact(Nova,2750);
 testImpact(Barrage,4250);
 testImpact(Spike,4999);
 state.pulse=state.n;
 frost(lord(2),&player);
 assert(player.stats[6]==4499*256&&state.pulse==state.n+25);
 assert(DeathRecap::Find(&player)->history.recorded>=500*256);
 player.stats[37]=80;player.stats[6]=10000*256;
 state.shots.push_back({state.bosses[0].id,Knight,center,center,center,state.n});
 state.n+=9;projectiles(&player);
 assert(player.stats[6]==5750*256);
 alignas(8) unsigned char packet[0x180]{};
 auto damage=[&](int n,int offset=0x18){std::memset(packet,0,sizeof packet);std::memcpy(packet+offset,&n,4);std::memcpy(packet+0x134,&n,4);};
 auto total=[&](){int n=0;std::memcpy(&n,packet+0x134,4);return n;};
 game[0x104]=2;
 damage(1000,0x2c);AuraFeatures::Hit(game,lord(2),&player,packet);assert(total()==1000);
 incoming(game,lord(2),&player,packet);assert(total()==1250);
 damage(1000);AuraFeatures::Hit(game,lord(0),&player,packet);assert(total()==1500);
 Domain::Strike strike{lord(0),&player,0,false,false,false};strike.council=true;Domain::strike=&strike;
 damage(1000,0x30);AuraFeatures::Hit(game,lord(0),&player,packet);assert(total()==1000);
 strike.source=lord(2);damage(1000,0x2c);incoming(game,lord(2),&player,packet);assert(total()==1000);
 Domain::strike=nullptr;
 bool saw[32]{};unsigned peak=0;bool healed=false,dug=false,pacted=false;
 for(unsigned i=0;i<1500;i++){
  advance();lines=0;draw(&ctx,&screen);
  assert(lines>0&&lines<=3000&&display.hud);peak=std::max(lines,peak);
  for(auto& m:display.shapes)saw[m.kind]=true;
  if(!state.adds.empty()&&!healed){
   auto* gh=living(state.adds[0].id,Guard);assert(state.adds.size()==8&&gh);
   int top=GetUnit(gh,7,0);assert(top==360000*256&&GetUnit(gh,68,0)==113&&GetUnit(gh,13,0)==0);
   SetUnit(gh,6,top/2,0);
   damage(200);after(game,gh,&player,packet);assert(GetUnit(gh,6,0)==top/2+top/20);healed=true;
  }
  if(state.dig){
   damage(5000);assert(block(game,lord(1),packet)&&!total());dug=true;
  }
  if(state.swarm)assert(state.flies.size()==12);
  if(state.pact==state.n+1){
   for(int j=0;j<3;j++)state.bosses[j].hp=maxHP[j]/2;
   advance();
   for(int j=0;j<3;j++)assert(state.bosses[j].hp>=maxHP[j]/100*70);
   pacted=true;
  }
 }
 assert(pacted&&dug&&healed&&warnings>10);
 for(auto t:{Pact,Offering,Spawn,Coil,Council::Swarm,Spike,Shard,Burrow,Emergence,Eruption,Nova,IceWave,Barrage,Ice,IceBurst,Decay})assert(saw[t]);
 auto ids=state.bosses;
 player.mode=17;advance();assert(!display.hud&&!state.active);
 player.mode=1;advance();assert(state.active&&state.ready);
 for(int j=0;j<3;j++){
  assert(ids[j].id==state.bosses[j].id);
  assert(GetUnit(lord(j),67,0)==(j?95:50)&&GetUnit(lord(j),68,0)==(j?195:150));
 }
 printf("PASS attacks, ghoul, pact, burrow, 1500 frames, overlay peak %u lines\n",peak);
 std::array<int,3> order={0,1,2};
 do{
  drops.clear();enter();enterRing();advance(Domain::openingTicks);
  for(int k=0;k<3;k++){
   int i=order[k];auto* b=lord(i);auto& m=state.bosses[i];
   unsigned short tc=static_cast<unsigned short>(2111+i);
   assert(loot(game,b,&player,tc,0,0,0,0,0,0)&&int(drops.size())==2*k);
   for(int j=0;j<4&&!m.lethal;++j){damage(1000000000);incoming(game,&player,b,packet);}
   assert(m.lethal&&m.hp==0&&state.lost()==k+1);
   Unit echo{};echo.type=1;echo.cls=Knight+i;echo.id=m.id+100000;
   assert(loot(game,&echo,&player,tc,0,0,0,0,0,0)&&int(drops.size())==2*k&&!m.paid);
   if(k%2)death(game,m.id,Knight+i);
   for(int j=0;j<2;j++)assert(loot(game,b,&player,tc,0,0,0,0,0,0));
   death(game,m.id,Knight+i);
   assert(drops.at(2*k)==2111+i&&drops.back()==2122+i&&state.awarded==(k==2));
   if(k==0)assert(state.scaled(spellDamage)==7500&&state.delay(100)==75);
   if(k==1)assert(state.scaled(spellDamage)==9375&&state.delay(100)==56);
   if(i==2)assert(state.taken(0,10000)==2500&&state.taken(1,10000)==2500);
   advance();
  }
  assert(drops.size()==7&&drops[5]==2114&&!display.hud);
  jump(exitPad);blockReturn=true;advance();assert(state.active&&squared(pos(&player),exitPad)==0);
   blockReturn=false;advance();assert(!state.active&&squared(pos(&player),back)==0);
 }while(std::next_permutation(order.begin(),order.end()));
 // No tracked hit, native Drop first and MonsterDeath second. A protected
 // or unrelated actor must not pay, even with a subsequent notification.
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,
                                   uintptr_t output,uintptr_t count,uintptr_t)->uintptr_t{
  if(tc>=2111&&tc<=2113)assert(output==4&&count==5);
  else assert(output==0&&count==0);
  drops.push_back(tc);return 1;
 };
 drops.clear();enter();enterRing();
 auto* openingLord=static_cast<Unit*>(lord(0));openingLord->mode=12;
 assert(loot(game,openingLord,&player,2111,0,0,0,0,0,0));
 death(game,openingLord->id,Knight);
 assert(loot(game,openingLord,&player,2111,0,0,0,0,0,0));
 assert(drops.empty()&&!state.lost());
 enter();enterRing();advance(Domain::openingTicks);
 for(int i=0;i<3;i++){
  auto* actor=static_cast<Unit*>(lord(i));auto& m=state.bosses[i];
  auto drop=[&](){assert(loot(game,actor,&player,static_cast<unsigned short>(2111+i),0,0,0,4,5,0));};
  drop();actor->mode=12;
  ++actor->id;drop();--actor->id;
  if(i==1){state.dig=state.n+10;drop();state.dig=0;}
  assert(!m.lethal&&!m.paid&&drops.size()==2*i);
  drop();assert(m.lethal&&m.paid&&!m.hp);
  death(game,actor->id,Knight+i);drop();
  assert(m.dead&&drops.at(2*i)==2111+i&&drops.back()==2122+i);
 }
 assert(state.awarded&&drops.size()==7&&drops[5]==2114);
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)->uintptr_t{drops.push_back(tc);return 1;};
 // Three complete cycles as the final survivor. Burrow may not crowd
 // out the second volley, and the two ice attacks must remain readable.
 for(int solo:{1,2}){
  enter();enterRing();advance(Domain::openingTicks);
  for(int j=0;j<3;j++)if(j!=solo)death(game,state.bosses[j].id,Knight+j);
  unsigned digs=0,spikes=0,iceHits=0,previous=0;
  for(unsigned frame=0;frame<1400;++frame){
   advance();
   for(const auto& m:state.danger)if(m.start==state.n){
    if(m.kind==Spike){assert(m.end-m.start==23);++spikes;}
    if(m.kind==Emergence){
     if(digs)assert(spikes>=6);
     ++digs;spikes=0;
    }
    if((m.kind==Nova||m.kind==Barrage)&&previous!=m.start){
     assert(m.end-m.start==25&&(!previous||m.start-previous>=13));
     previous=m.start;++iceHits;
    }
   }
  }
  assert(solo==1?digs>=3:iceHits>=22);
 }
 puts("PASS Council solo cooldowns, complete Impale volleys and staggered frost casts");
 reset(game,1);assert(!state.active&&!state.entered&&!state.awarded);
 puts("PASS Council: both routes, portal, damage, Frozen Bond, six kill orders, 3 fragments and 1 charm");
 return 0;
}
