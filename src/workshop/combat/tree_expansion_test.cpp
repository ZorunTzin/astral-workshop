#define main BaselineTests
#include "aura_test.cpp"
#undef main
static std::map<std::pair<void*,unsigned>,int> channels;
static int __fastcall LayeredGet(void* u,int stat,unsigned layer){return stat==251?channels[{u,layer}]:GetUnit(u,stat,layer);}
int main(){
 for(int value:{0,1,9,10,99,100,999,1000,65535}){
  int decoded=0,visible=0;for(int pos=0;pos<5;++pos)for(int d=0;d<10;++d)if(TreeAdvancedStats::DigitVisible(value,pos,d)){decoded=decoded*10+d;++visible;}
  assert(decoded==value&&visible>=1);
 }
 assert(!TreeAdvancedStats::DigitVisible(0,-1,0)&&!TreeAdvancedStats::DigitVisible(0,5,0));
 BaselineTests();Frame(1000);Ramp::GetUnit=LayeredGet;player.lists.clear();player.stats[6]=1000;
 assert(TreeStats::Duration(&player,1500)==1500);
 channels[{&player,0}]=100;assert(TreeStats::Duration(&player,1500)==750);
 channels[{&player,0}]=200;assert(TreeStats::Duration(&player,1500)==500);
 channels[{&player,0}]=50;assert(TreeStats::Duration(&player,1500)==1000);
 assert(TreeStats::Recover(1,100000)==1&&TreeStats::Recover(0,100)==0);
 // Splash routing changes only eligible player-owned splash missiles.
 Pulse::Params p{};p.owner=&player;p.skill=430;
 TreeEffects::Filter(game,&p);assert(p.skill==430);
 channels[{&player,6}]=4;TreeEffects::Filter(game,&p);assert(p.skill==TreeEffects::SplashSkills[0][4]);
 Unit projectile;projectile.type=3;projectile.stats[21]=100;projectile.stats[22]=200;projectile.stats[56]=25;projectile.stats[59]=75;
 TreeEffects::Created(game,&p,&projectile);assert(projectile.stats[21]==100);
 channels[{&player,5}]=50;TreeEffects::Created(game,&p,&projectile);
 assert(projectile.stats[21]==150&&projectile.stats[22]==300&&projectile.stats[56]==25&&projectile.stats[59]==75);
 p.skill=42;TreeEffects::Filter(game,&p);TreeEffects::Created(game,&p,&projectile);assert(p.skill==42&&projectile.stats[21]==150);
 Unit enemy;enemy.type=1;enemy.id=23;enemy.stats[6]=1000;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};Curses::MinionOwner=[](void*)->void*{return nullptr;};
 alignas(8) unsigned char packet[0x140]{};int damage=100;std::memcpy(packet+0x18,&damage,4);std::memcpy(packet+0x134,&damage,4);
 channels[{&player,1}]=40;
 assert(TreeEffects::Evaluate(3,&player,0,TreeEffects::TrapBonusSkill,1)==40);
 Unit trap;trap.type=1;trap.cls=Assassin::NativeSentryClasses[0];
 Curses::MinionOwner=[](void*)->void*{return &player;};
 assert(TreeEffects::Evaluate(3,&trap,0,TreeEffects::TrapBonusSkill,1)==40);
 trap.cls=1;assert(TreeEffects::Evaluate(3,&trap,0,TreeEffects::TrapBonusSkill,1)==0);
 // The final packet must not receive the bonus again (including dummy hits).
 TreeEffects::Incoming(game,&player,&enemy,packet);assert(Barbarian::ReadDamage(packet,0x134)==100);
 // ATMG scales the generated missile using the same calc4 as its tooltip/sheet.
 AssassinPreview::Hit hit{};hit.skill=AssassinPreview::Skill::ATMG;hit.weaponPercent=30;Assassin::ActiveHit=&hit;
 Curses::Evaluate=[](unsigned char,void*,int,int sid,int){return sid==266?42:0;};
 Pulse::Params shot{};shot.owner=&player;shot.missile=Assassin::HitMissile;shot.level=20;
 projectile.stats[21]=1000;projectile.stats[22]=2000;projectile.stats[48]=500;
 Assassin::Projectile(game,&shot,&projectile);
 assert(projectile.stats[21]==420&&projectile.stats[22]==840&&projectile.stats[48]==210);
 Assassin::ActiveHit=nullptr;
 // Layered mask metadata must not leak into cooldown/effect channels.
 channels[{&player,0}]=0;channels[{&player,9}]=4095;assert(TreeStats::Duration(&player,1500)==1500);
 puts("PASS Astral expansion: layered stat isolation, recovery 0/50/100/200%, splash-only routing/damage without duration scaling, trap-only damage.");
}
