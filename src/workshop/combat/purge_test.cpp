#define main AuraTests
#include "aura_test.cpp"
#undef main
Unit king,enemy,shot;
int main(){
 AuraTests();
 Ramp::GetUnit=GetUnit;Ramp::SetUnit=SetUnit;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Curses::Find=[](void*,int type,unsigned id)->void*{
  if(!type&&id==player.id)return &player;
  if(type==1&&id==king.id)return &king;
  if(type==1&&id==enemy.id)return &enemy;
  return nullptr;
 };
 Arena::Level=[](const void* p) noexcept{return static_cast<const Unit*>(p)->room;};
 Amazon::OriginalHit=[](void*,void*,void*,int)->int{return 1;};
 Curses::OriginalDamage=[](void*,void* a,void* v,void* p){
  assert(a==&player&&v==&enemy&&Curses::ProcDepth&&Domain::activeBurn==p);
  int d=Barbarian::ReadDamage(p,0x134);
  assert(d==200*256&&Barbarian::ReadDamage(p,0x20)==d);
  enemy.stats[6]-=d;
 };
 player={};player.id=42;player.stats[6]=1000;player.room=Throne::Area;
 king.type=1;king.id=54;king.cls=Throne::King;king.stats[6]=king.stats[7]=Throne::fullLife;king.room=Throne::Area;
 enemy.type=1;enemy.id=55;enemy.cls=200;enemy.stats[6]=40000*256;
 shot.type=3;shot.id=100;shot.cls=Purge::Missile;
 Pulse::Params p{};p.owner=&player;p.missile=1187;p.skill=507;
 auto& s=Throne::state;s={};s.game=game;s.active=true;s.boss=king.id;
 auto cast=[&](unsigned n){
  Frame(n);++shot.id;assert(Purge::filter(game,&p));Purge::created(game,&p,&shot);
  assert(!Purge::filter(game,&p));
 };
 auto hit=[&](unsigned n,void* u){
  Frame(n);assert(Amazon::MissileHit(game,&shot,u,0)==1);
 };
 auto advance=[](unsigned n){Frame(n);Purge::frame(game);Purge::frame(game);};
 alignas(8) unsigned char packet[0x180]{};packet[4]=3;
 assert(BlockBossOpeningHit(game,&king,packet)&&!(packet[4]&2));
 hit(79,&king);advance(90);assert(s.hp==100000*256);
 cast(100);advance(109);assert(s.hp==100000*256);
 hit(110,&king);hit(111,&king);hit(111,&enemy);
 advance(111);assert(s.hp==99800*256);advance(159);assert(s.hp==90200*256);
 advance(160);assert(s.hp==90000*256&&king.stats[6]==s.hp&&enemy.stats[6]==40000*256);
 advance(224);assert(!Purge::filter(game,&p));
 cast(225);hit(324,&king);advance(349);
 cast(350);hit(351,&enemy);advance(401);
 assert(s.hp==80000*256&&enemy.stats[6]==30000*256&&!Domain::activeBurn&&!Curses::ProcDepth);
 cast(475);s.riseUntil=500;hit(476,&king);s.riseUntil=0;advance(530);assert(s.hp==80000*256);
 cast(600);hit(601,&enemy);++enemy.id;advance(655);assert(enemy.stats[6]==30000*256);
 cast(725);hit(726,&king);advance(1);advance(800);assert(s.hp==80000*256);
 cast(900);enemy.stats[172]=1;hit(901,&enemy);advance(951);assert(enemy.stats[6]==30000*256);
 std::puts("PASS Purge collision, 50 fixed ticks, cooldown, overlapping flights, shield, session reset and target safety.");
 return 0;
}
