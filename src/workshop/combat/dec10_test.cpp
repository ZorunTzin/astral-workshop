#define main BaselineAuraTests
#include "aura_test.cpp"
#undef main
static Unit oldWolf,newWolf;
int main(){
 BaselineAuraTests();Frame(1000);AuraBuffs::Reset(game);player.lists.clear();player.stats.clear();player.levels.clear();
 player.stats[6]=1000;player.stats[9]=2000*256;player.stats[8]=2000*256;
 AuraBuffs::OriginalBuff=Aura;AuraBuffs::ReservedPulse=ReservedClassBuffs::Pulse;
 player.levels[40]=player.levels[50]=player.levels[68]=1;
 assert(AuraBuffs::Toggle(game,&player,40,1)==1);
 auto first=pulses;Frame(1051);AuraBuffs::OnFrame(game);assert(pulses==first&&GetList(&player,10));
 assert(AuraBuffs::Toggle(game,&player,50,1)==1);
 assert(!AuraBuffs::Players[0].costs[AuraBuffs::Index(40)]&&AuraBuffs::Players[0].costs[AuraBuffs::Index(50)]);
 assert(AuraBuffs::Toggle(game,&player,50,1)==1);Frame(1053);assert(!GetList(&player,88));
 assert(AuraBuffs::Toggle(game,&player,68,1)==1);auto shield=GetList(&player,14);static_cast<List*>(shield)->stats[100]=17;
 first=pulses;Frame(1101);AuraBuffs::OnFrame(game);assert(pulses==first&&Get(0,shield,100,0)==17);
 player.lists.erase(14);Frame(1151);AuraBuffs::OnFrame(game);assert(!AuraBuffs::Players[0].costs[AuraBuffs::Index(68)]);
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
 puts("PASS: reserved armor renewal, exclusion, toggle off, no absorption refill; mercenary Nimis ownership and projectile tracking.");
}
