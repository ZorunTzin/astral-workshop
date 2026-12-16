#define main PreviousAuraTests
#include "../combat/aura_test.cpp"
#undef main

static Unit children[6];
static int spawned=0;
static bool pet=false;
static void checkHit(Unit& source,int mult){
 alignas(8) unsigned char packet[0x180]{};
 for(int off:{0x18,0x20,0x24,0x2c,0x30,0x34,0x38,0x134}){
  int value=off*256;std::memcpy(packet+off,&value,4);
 }
 BossEventIncoming(game,&source,&player,packet);
 for(int off:{0x18,0x20,0x24,0x2c,0x30,0x34,0x38,0x134})
  assert(Barbarian::ReadDamage(packet,off)==mult*off*256);
}
int main(){
 Ramp::GetUnit=GetUnit;Ramp::SetUnit=SetUnit;
 SC2League::Game=MonsterRuntime::Game=SC2Ground::Game=WC3::Game=game;
 SC2Ground::CanonicalClass=SC2League::Canonical;
 Arena::Level=[](const void* u)noexcept{return static_cast<const Unit*>(u)->room;};
 Curses::Owner=[](void*,void*)->void*{return pet?&player:nullptr;};
 Curses::Find=Find;
 Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
 Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
 SoulHarvest::Room=[](void*)->void*{return reinterpret_cast<void*>(1);};
 MonsterRuntime::Spawn=[](void*,void*,int,int,int cls,int,int,unsigned short)->void*{
  assert(spawned<6);auto& u=children[spawned++];u.id=100+spawned;
  u.type=1;u.room=player.room;u.cls=cls;u.stats[7]=u.stats[6]=2000;
  u.stats[13]=80;u.stats[68]=100;return &u;
 };
 player.stats[6]=10000;Frame(100);
 for(int diff=0;diff<3;++diff){
  game[0x104]=diff;
  for(int area:{171,172,173}){
   auto check=[&](int cls,bool boosted){
    Unit u;u.id=20;u.type=1;u.cls=cls;u.room=area;u.stats[68]=100;
    SC2League::Event ev;ev.level=120;ev.area=area;
    SC2League::Balance(&u,ev,100,100);
    const bool troop=cls>=1807&&cls<=1826;
    int hp=League::LevelCurve[diff][120][0]*256*(SC2League::Structure(cls)?3:1);
    assert(u.stats[7]==hp*(boosted?2:1)&&u.stats[6]==u.stats[7]);
    assert(u.stats[67]==(boosted?(troop?88:50):(troop?25:0)));
    assert(u.stats[105]==u.stats[67]&&u.stats[68]==100+u.stats[67]);
    assert(u.stats[21]==League::LevelCurve[diff][120][1]);
    checkHit(u,boosted?3:1);
    if(cls==WC3::Abomination){u.mode=12;checkHit(u,3);}
    pet=true;checkHit(u,1);pet=false;
    u.stats[172]=1;checkHit(u,1);
    u.stats[172]=0;u.room=2;checkHit(u,1);
   };
   if(area==171){
    for(int cls:{1799,1803,1804,1805,1851,1853})check(cls,true);
    for(int cls=1818;cls<=1826;cls++)check(cls,true);
    check(Domain::Boss,false);check(340,false);
   }else if(area==172){
    for(int cls=1806;cls<=1817;cls++)check(cls,true);
    check(Swarm::Tumor,true);check(Swarm::Pod,true);check(Swarm::Queen,false);
    check(1858,false);
   }else{
    for(int cls=1828;cls<=1831;cls++)check(cls,true);
    for(int cls=1859;cls<=1865;cls++)check(cls,cls<=1861||cls==1865);
   }
  }
 }
 puts("PASS all event classes, speeds, packet components, dead sources, boss and pet exclusions");
 Unit u;u.type=1;u.id=40;u.cls=1808;u.stats[68]=100;
 SC2League::Event ev;ev.level=120;ev.area=u.room=2;
 SC2League::Balance(&u,ev,100,100);
 int life=League::LevelCurve[2][120][0]*256;
 assert(u.stats[7]==life&&u.stats[67]==25&&u.stats[105]==25&&u.stats[68]==125);checkHit(u,1);
 u={};u.type=1;u.cls=1808;u.id=41;u.stats[68]=100;
 // Stage 1 already has 200% life and +20 speed before the normal +25.
 Arena::Current.stage=1;Arena::Current.wave=1;
 ev.trial=true;ev.area=u.room=Arena::FirstLevel;
 SC2League::Balance(&u,ev,100,100);
 assert(u.stats[7]==2*life&&u.stats[67]==45&&u.stats[105]==45&&u.stats[68]==145);checkHit(u,1);
 ev.trial=false;ev.area=u.room=player.room=172;
 u.cls=1816;u.stats.clear();u.stats[68]=100;
 SC2League::Balance(&u,ev,100,100);
 assert(u.stats[13]==League::LevelCurve[2][120][2]);
 SC2Ground::SpawnLocusts(&u,&player);assert(spawned==2);
 for(int i=0;i<2;++i){
  auto& c=children[i];assert(c.cls==1790&&c.stats[7]==life*2/5&&c.stats[13]==40);
  assert(c.stats[105]==88&&c.stats[68]==188);checkHit(c,3);
 }
 u.room=player.room=173;u.cls=WC3::Necromancer;
 for(int cls:{WC3::Mage,WC3::Skeleton}){
  auto* c=static_cast<Unit*>(WC3::Spawn(&u,&player,cls,375,10,10));
  assert(c&&c->stats[7]==4000&&c->stats[6]==4000&&c->stats[13]==40&&c->stats[68]==150);
  checkHit(*c,3);
 }
 WC3::Actor caster{};int casts=0;
 for(unsigned i=100;i<1100;i+=5)if(i>=caster.next){WC3::Last=i;WC3::Act(caster,&u,&player);++casts;}
 assert(casts==30);
 u.cls=Council::Tower;
 Domain::Strike strike{&u,&player,0,false,false,false};strike.council=true;Domain::strike=&strike;
 checkHit(u,1);Domain::strike=nullptr;
 puts("PASS League and Trial baselines, XP, summoned skeletons, mages, locusts, cadence and tower");
 u.room=172;u.cls=Swarm::Ultra;
 alignas(8) unsigned char packet[0x180]{};
 int total=100*256;std::memcpy(packet+0x134,&total,4);
 SC2Ground::Incoming(game,&u,&player,packet);BossEventIncoming(game,&u,&player,packet);
 assert(Barbarian::ReadDamage(packet,0x134)==300*256&&SC2Ground::Effects.size()==1);
 assert(SC2Ground::Effects[0].damage==100);
 MonsterRuntime::Depth=1;checkHit(u,3);
 assert(BossEvent::life(0x60000000)==0x7fffff00);
 puts("PASS splash samples unscaled damage, secondary hit scales once, HP saturates safely");
}
