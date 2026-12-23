#define main BaselineAuraTests
#include "aura_test.cpp"
#undef main
static Unit oldWolf,newWolf;
static unsigned stormCasts=0,stormStrikes=0,emptyPulses=0;
void CheckShieldAndStorm(){
 // Shields bypass the reservation path even when cast a second time.
 AuraBuffs::OriginalBuff=Ordinary;
 for(int sid:{68,235}){
  assert(AuraBuffs::Index(sid)<0&&!ReservedClassBuffs::Handles(sid));
  assert(!AuraFeatures::Enabled(&player,sid));
  assert(AuraBuffs::Toggle(game,&player,sid,10)==123);
  assert(AuraBuffs::Toggle(game,&player,sid,10)==123);
  assert(!AuraBuffs::Reservation(game,&player)&&GetUnit(&player,9,0)==2000*256);
 }
 AuraBuffs::OriginalBuff=Aura;
 const int storm=AuraBuffs::Index(57);
 assert(storm>=0&&AuraBuffs::Definitions[storm].function==29);
 auto prior=AuraBuffs::Native[storm];
 player.levels[57]=1;Frame(1080);
 // Native success without creation of state 38 must still roll back.
 AuraBuffs::Native[storm]=[](void*,void*,int,int)->int{return 1;};
 assert(!AuraBuffs::Toggle(game,&player,57,1));
 assert(!AuraFeatures::Enabled(&player,57)&&!AuraBuffs::Reservation(game,&player));
 assert(!GetList(&player,38)&&GetUnit(&player,9,0)==2000*256);
 AuraBuffs::Native[storm]=[](void*,void* u,int sid,int level)->int{
  assert(sid==57&&level>0);
  if(GetList(u,38)){
   if(emptyPulses<2){++emptyPulses;return 0;}
   ++stormStrikes;return 1;
  }
  ++stormCasts;
  auto& state=static_cast<Unit*>(u)->lists[38];
  state.expiry=Ramp::Frame(game)+75;return 1;
 };
 Curses::Evaluate=[](unsigned char version,void* u,int formula,int skill,int level)->int{
  // Model both a slow first rank and a faster high-level interval.
  if(skill==57&&formula==50)return level==1?109:39;
  return Evaluate(version,u,formula,skill,level);
 };
 Frame(1101);
 assert(AuraBuffs::Toggle(game,&player,57,1)==1);
 assert(AuraBuffs::Reservation(game,&player)==135*256&&stormCasts==1);
 for(unsigned f=1102;f<=1319;++f){
  Frame(f);AuraBuffs::OnFrame(game);
  assert(GetList(&player,38)&&AuraFeatures::Enabled(&player,57));
  assert(stormCasts==1&&emptyPulses==(f-1101)/109&&!stormStrikes);
  assert(AuraBuffs::Reservation(game,&player)==135*256);
 }
 player.levels[57]=10;
 for(unsigned f=1320;f<=1467;++f){Frame(f);AuraBuffs::OnFrame(game);}
 assert(stormCasts==1&&emptyPulses==2&&stormStrikes==2&&GetList(&player,38));
 assert(AuraBuffs::Reservation(game,&player)==337*256);
 assert(AuraBuffs::Toggle(game,&player,57,10)==1);
 Frame(1510);AuraBuffs::OnFrame(game);
 assert(!GetList(&player,38)&&!AuraBuffs::Reservation(game,&player)&&stormStrikes==2);
 assert(AuraBuffs::Toggle(game,&player,57,10)==1);
 player.levels[57]=0;
 Frame(1515);AuraBuffs::OnFrame(game);Frame(1516);
 assert(!GetList(&player,38)&&!AuraBuffs::Reservation(game,&player));
 Curses::Evaluate=Evaluate;AuraBuffs::Native[storm]=prior;
}
int main(){
 BaselineAuraTests();Frame(1000);AuraBuffs::Reset(game);player.lists.clear();player.stats.clear();player.levels.clear();
 player.stats[6]=1000;player.stats[9]=2000*256;player.stats[8]=2000*256;
 AuraBuffs::OriginalBuff=Aura;AuraBuffs::ReservedPulse=ReservedClassBuffs::Pulse;
 player.levels[40]=player.levels[50]=1;
 assert(AuraBuffs::Toggle(game,&player,40,1)==1);
 auto first=pulses;Frame(1051);AuraBuffs::OnFrame(game);assert(pulses==first&&GetList(&player,10));
 assert(AuraBuffs::Toggle(game,&player,50,1)==1);
 assert(!AuraBuffs::Players[0].costs[AuraBuffs::Index(40)]&&AuraBuffs::Players[0].costs[AuraBuffs::Index(50)]);
 assert(AuraBuffs::Toggle(game,&player,50,1)==1);Frame(1053);assert(!GetList(&player,88));
 CheckShieldAndStorm();
 mercenary.type=1;mercenary.id=900;mercenary.stats[PoeMythicals::Nimis]=1;
 Curses::MinionOwner=[](void* u)->void*{return u==&mercenary?&player:nullptr;};
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 assert(PoeMythicals::NimisOwner(game,&mercenary));mercenary.stats[PoeMythicals::Nimis]=0;player.stats[PoeMythicals::Nimis]=1;
 assert(!PoeMythicals::NimisOwner(game,&mercenary));mercenary.stats[PoeMythicals::Nimis]=1;
 Unit projectile;projectile.type=3;projectile.id=103;Pulse::Params p{};p.owner=&mercenary;p.missile=0;p.skill=0;
 PoeMythicals::Created(game,&p,&projectile);auto& f=PoeMythicals::Flights[103];assert(f.ownerType==1&&f.owner==900&&f.extra);
 oldWolf.type=newWolf.type=1;oldWolf.id=400;newWolf.id=401;oldWolf.stats[6]=100;oldWolf.stats[7]=1000;
 Curses::MinionOwner=[](void* u)->void*{return u==&oldWolf||u==&newWolf?&player:nullptr;};
 void* oldPtr=&oldWolf;std::memcpy(game+0x2630,&oldPtr,8);
 SC2Items::NativeSummon=[](void* g,void*,int,int)->int{newWolf.stats[6]=500;newWolf.stats[7]=1000;void* p=&newWolf;std::memcpy(static_cast<unsigned char*>(g)+0x2638,&p,8);return 1;};
 assert(SC2Items::Summon(game,&player,227,1)==1&&newWolf.stats[6]==1000&&oldWolf.stats[6]==100);
 newWolf.stats[6]=300;SC2Items::NativeSummon=[](void*,void*,int,int)->int{return 0;};
 assert(SC2Items::Summon(game,&player,237,1)==0&&newWolf.stats[6]==300&&oldWolf.stats[6]==100);
 std::memset(game+0x2630,0,16);
 puts("PASS: new wolves full HP, injured existing pets untouched, failed summons do not heal.");
 puts("PASS: normal Bone/Cyclone Armor, Thunder Storm rollback without state, empty pulses, resumed strikes, scaling, mercenary Nimis ownership and projectile tracking.");
}
