#define main BaselineTests
#include "aura_test.cpp"
#undef main
static std::map<std::pair<void*,unsigned>,int> channels;
static int charmTier=-1,standaloneCasts=0;
static int __fastcall SplashCast(void*,int skill,int level,void*,int){assert(skill==430&&level==1&&Curses::ProcDepth==1);++standaloneCasts;return 1;}
static int __fastcall LayeredGet(void* u,int stat,unsigned layer){if(stat==251)return channels[{u,layer}];for(int i=0;i<5;++i)if(stat==TreeEffects::CharmStats[i])return i==charmTier&&layer==unsigned(((430+i)<<6)|1)?100:0;return GetUnit(u,stat,layer);}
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
 // Additive percentage points, with/without every native charm tier.
 Pulse::Params p{};p.owner=&player;p.skill=430;
 Unit projectile;projectile.type=3;
 for(int tier=-1;tier<5;++tier){charmTier=tier;p.skill=430+std::max(0,tier);
  for(int bonus:{0,10,50}){channels[{&player,5}]=bonus;
   int base=tier<0?50:TreeEffects::CharmDamage[tier];projectile.stats[21]=base*100;projectile.stats[56]=25;projectile.stats[59]=75;
   TreeEffects::Created(game,&p,&projectile);
   assert(projectile.stats[21]==((tier<0?0:base)+bonus)*100);
   assert(TreeEffects::TotalPercent(&player)==(tier<0?0:base)+bonus);
   assert(projectile.stats[56]==25&&projectile.stats[59]==75);
  }
 }
 charmTier=0;channels[{&player,5}]=10;channels[{&player,6}]=12;
 assert(TreeEffects::TotalPercent(&player)==60&&TreeEffects::RadiusHalfYards(&player)==20);
 assert(TreeEffects::Evaluate(3,&player,0,TreeEffects::SplashRadiusSkill,1)==12);
 TreeEffects::Filter(game,&p); // No four-rank cap or after-radius skill substitution.
 p.skill=42;projectile.stats[21]=100;TreeEffects::Created(game,&p,&projectile);assert(projectile.stats[21]==100);
 Unit enemy;enemy.type=1;enemy.id=23;enemy.stats[6]=1000;
 Curses::Owner=[](void*,void*)->void*{return nullptr;};Curses::MinionOwner=[](void*)->void*{return nullptr;};
 alignas(8) unsigned char packet[0x140]{};int damage=100;std::memcpy(packet+0x18,&damage,4);std::memcpy(packet+0x134,&damage,4);
 unsigned short landed=1;std::memcpy(packet+4,&landed,2);Curses::Cast=SplashCast;Amazon::CurrentHitMissile=nullptr;Curses::ProcDepth=0;
 TreeEffects::Hit(game,&player,&enemy,packet);assert(standaloneCasts==0); // Charm owns its native trigger.
 charmTier=-1;TreeEffects::Hit(game,&player,&enemy,packet);assert(standaloneCasts==1);
 Curses::ProcDepth=1;TreeEffects::Hit(game,&player,&enemy,packet);assert(standaloneCasts==1);Curses::ProcDepth=0;
 landed=33;std::memcpy(packet+4,&landed,2);TreeEffects::Hit(game,&player,&enemy,packet);assert(standaloneCasts==1);
 landed=1;std::memcpy(packet+4,&landed,2);int ranged=2;std::memcpy(packet,&ranged,4);TreeEffects::Hit(game,&player,&enemy,packet);assert(standaloneCasts==1);ranged=0;std::memcpy(packet,&ranged,4);
 channels[{&player,1}]=40;
 assert(TreeEffects::Evaluate(3,&player,0,TreeEffects::TrapBonusSkill,1)==40);
 Unit trap;trap.type=1;
 auto originalOwner=Curses::MinionOwner;
 Curses::MinionOwner=[](void*)->void*{assert(false);return nullptr;};
 for(unsigned cls:Assassin::NativeSentryClasses){
  trap.cls=cls;trap.id=4000+cls;
  unsigned client[]={1,cls,trap.id};
  auto bonus=[&](){return TreeEffects::Evaluate(3,client,0,TreeEffects::TrapBonusSkill,1);};
  assert(bonus()==0);
  Assassin::BindSentry(&trap,&player,1000);
  assert(bonus()==40);
  ++client[1];assert(bonus()==0);--client[1];
  Assassin::SentryStats::Clear();assert(bonus()==0);
 }
 Curses::MinionOwner=originalOwner;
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
