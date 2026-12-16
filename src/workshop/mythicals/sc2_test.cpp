#define main ExistingTests
#include "../combat/aura_test.cpp"
#undef main
static bool marks[4]{};
static int lifeOnKill=0;
static int __fastcall ItemStats(void* u,int stat,unsigned layer){if(stat==251&&layer==14)return lifeOnKill;if(stat==258&&layer>=46&&layer<=49)return static_cast<Unit*>(u)->type==4?static_cast<Unit*>(u)->stats[258]:marks[layer-46];return GetUnit(u,stat,layer);}
int main(){
 ExistingTests();using namespace SC2Items;
 assert(GoldLines("first\nsecond")=="\xee\x81\xbe" "4first\n\xee\x81\xbe" "4second\xee\x81\xbe" "0");
 Ramp::GetUnit=ItemStats;player.lists.clear();player.stats.clear();player.mode=1;player.stats[6]=1000*256;player.stats[9]=1000*256;Game=nullptr;::Frame(0);Reset(game);
 static int refreshes=0;SoulHarvest::MarkGfxDirty=[](void* u,int state,int set){assert(u==&player&&state==ItemState&&set==1);++refreshes;};
 marks[0]=marks[1]=true;PlayerTick(game,&player);auto p=Track(&player);assert(p->ward==0);assert(GetUnit(&player,52,0)==1000&&GetUnit(&player,53,0)==1000);
 assert(refreshes==1);PlayerTick(game,&player);assert(refreshes==1);
 player.stats[9]=1500*256;PlayerTick(game,&player);assert(GetUnit(&player,52,0)==1500&&GetUnit(&player,53,0)==1500&&refreshes==2);
 marks[0]=false;PlayerTick(game,&player);assert(GetUnit(&player,52,0)==0&&GetUnit(&player,53,0)==0&&refreshes==3);
 marks[0]=true;player.stats[9]=1000*256;PlayerTick(game,&player);assert(refreshes==4);
 ::Frame(99);Reset(game);PlayerTick(game,&player);assert(p->ward==0);
 ::Frame(100);Reset(game);PlayerTick(game,&player);assert(p->ward==500*256);
 alignas(8) unsigned char packet[0x200]{};packet[4]=1;PoeMythicals::Write(packet,0x134,200*256);PoeMythicals::Write(packet,0x18,200*256);After(game,nullptr,&player,packet);assert(p->ward==300*256&&PoeMythicals::Read(packet,0x134)==0);
 ::Frame(199);Reset(game);PlayerTick(game,&player);assert(p->ward==300*256);
 ::Frame(200);Reset(game);PlayerTick(game,&player);assert(p->ward==500*256);
 ::Frame(300);Reset(game);PlayerTick(game,&player);assert(p->ward==500*256);
 packet[4]=0;PoeMythicals::Write(packet,0x134,100*256);After(game,nullptr,&player,packet);assert(p->ward==500*256);
 player.stats[6]-=256;::Frame(305);Reset(game);PlayerTick(game,&player);assert(p->quiet==305&&p->nextWard==405);
 marks[1]=false;PlayerTick(game,&player);assert(p->ward==0);
 assert(Stacks(499)==0&&Stacks(500)==1&&Stacks(999)==1&&Stacks(1000)==2);
 static int count=0;NativeSummon=[](void*,void*,int s,int){if(s!=ZerglingSkill)return 77;++count;return 1;};player.stats[468]=1;
 marks[2]=false;assert(Summon(game,&player,ZerglingSkill,1)==0&&count==0);marks[2]=true;
 assert(Summon(game,&player,ZerglingSkill,1)==1&&count==10);assert(Summon(game,&player,ZerglingSkill,1)==0&&count==10);
 ::Frame(1804);assert(Summon(game,&player,ZerglingSkill,1)==0);::Frame(1805);assert(Summon(game,&player,ZerglingSkill,1)==1&&count==20);assert(Summon(game,&player,5,1)==77);

 static Unit claw;claw.type=4;claw.id=999;claw.stats[Counter]=499;claw.stats[258]=1;marks[3]=true;
 LeagueStorage::Inventory=[](void*)->void*{return &player;};LeagueStorage::First=[](void*)->void*{return &claw;};LeagueStorage::Next=[](void*)->void*{return nullptr;};AmazonMasteries::Body=[](void*)->unsigned char{return 4;};
 Curses::Find=[](void*,int t,unsigned id)->void*{if(t==0&&id==player.id)return &player;if(t==4&&id==claw.id)return &claw;return nullptr;};
 SC2Items::Apply=[](bool expansion,int source,void* owner,void* item,void*,int,int,int,const D2RL::Items::PropertySpec* prop,int,unsigned flags,void*){assert(expansion&&source==7&&owner==nullptr&&item==&claw&&flags==0x40);assert(prop->propertyId==KillProperty&&prop->minimum==1&&prop->maximum==1);++claw.stats[Counter];};
 ::Frame(1806);Reset(game);Hits[42]={42,player.id,claw.id,Last};D2RL::Lifecycle::MonsterDeathEvent event{};event.structSize=D2RL::Lifecycle::MonsterDeathEventSize;event.monster.id=42;event.killer.id=player.id;event.killer.type=static_cast<D2RL::Lifecycle::UnitType>(0);Death(nullptr,&event,nullptr);Death(nullptr,&event,nullptr);assert(Pending.size()==1);SC2Items::Frame(game);assert(claw.stats[Counter]==500&&Pending.empty());

 static Unit off,bag,swap,victim;off.type=bag.type=swap.type=4;off.id=1000;bag.id=1001;swap.id=1002;
 off.stats[258]=bag.stats[258]=swap.stats[258]=1;off.stats[Counter]=499;bag.mode=0;victim.type=1;victim.id=43;event.monster.id=43;
 claw.stats[999]=4;off.stats[999]=5;bag.stats[999]=0;swap.stats[999]=11;
 static std::array<Unit*,4> inventory{&claw,&off,&bag,&swap};
 LeagueStorage::Inventory=[](void*)->void*{return &player;};LeagueStorage::First=[](void*)->void*{return inventory[0];};LeagueStorage::Next=[](void* item)->void*{for(unsigned i=0;i+1<inventory.size();++i)if(inventory[i]==item)return inventory[i+1];return nullptr;};AmazonMasteries::Body=[](void* item)->unsigned char{return static_cast<Unit*>(item)->stats[999];};
 Curses::Find=[](void*,int t,unsigned id)->void*{if(t==0&&id==player.id)return &player;for(auto item:inventory)if(t==4&&id==item->id)return item;return nullptr;};
 SC2Items::Apply=[](bool,int,void* owner,void* item,void*,int,int,int,const D2RL::Items::PropertySpec*,int,unsigned,void*){assert(owner==nullptr);++static_cast<Unit*>(item)->stats[Counter];};
 PoeMythicals::Write(packet,0x18,256);Before(game,&player,&victim,packet);assert(Hits[43].item==claw.id&&Hits[43].offhand==off.id);
 Death(nullptr,&event,nullptr);Death(nullptr,&event,nullptr);assert(Pending.size()==2);SC2Items::Frame(game);assert(claw.stats[Counter]==501&&off.stats[Counter]==500&&bag.stats[Counter]==0&&swap.stats[Counter]==0);
 PlayerTick(game,&player);assert(GetUnit(&player,25,0)==20&&GetUnit(&player,60,0)==2);
 off.mode=0;victim.id=44;event.monster.id=44;Hits={};Death(nullptr,&event,nullptr);assert(Pending.size()==1);SC2Items::Frame(game);assert(claw.stats[Counter]==502&&off.stats[Counter]==500);
 puts("PASS dual wield: both equipped claws gain one kill, duplicate death ignored, backpack/swap excluded, both evolution stacks active, unequipped claw stops counting.");
 D2RL::Items::ItemInfo info{};info.runtimeId=claw.id;assert(TooltipKills(nullptr,{},info)==502);
 assert(CountedDeaths.size()==3);
 D2RL::ItemService service{};service.getItemInfo=[](const D2RL::PluginContext*,D2RL::ItemHandle,D2RL::Items::ItemInfo* info)noexcept{info->code=D2RL::Items::MakeItemCode("Y92");return D2RL::Items::Result::Success;};PoeMythicals::Items=&service;LeagueStorage::LocalPlayer=[]()->void*{return &player;};
 char buffer[1024]{};D2RL::SharedEvents::ItemTooltipEvent tip{};tip.text=buffer;tip.capacity=sizeof(buffer);player.stats[9]=1864*256;Tooltip(nullptr,&tip,nullptr);
 assert(std::string(buffer)==GoldLines("Gain Flat Magic damage to attacks\nequal to 100% of your maximum mana\ncurrent: 1864"));PoeMythicals::Items=nullptr;
 puts("PASS live mana tooltip: third gold line current: 1864; authoritative kill snapshot 502; player kill without hit snapshot; duplicate deaths ignored.");
 marks[3]=false;lifeOnKill=321;player.stats[6]=100*256;player.stats[7]=600*256;
 event.monster.id=79;event.killer.id=player.id;Death(nullptr,&event,nullptr);Death(nullptr,&event,nullptr);
 assert(player.stats[6]==421*256&&Pending.empty());
 event.monster.id=80;event.killer.type=static_cast<D2RL::Lifecycle::UnitType>(3);
 Hits[80]={80,player.id,Invalid,Last};Death(nullptr,&event,nullptr);assert(player.stats[6]==600*256);
 event.monster.id=81;event.killer.type=static_cast<D2RL::Lifecycle::UnitType>(0);player.stats[6]=0;
 Death(nullptr,&event,nullptr);assert(!player.stats[6]);
 lifeOnKill=0;event.monster.id=82;player.stats[6]=100*256;Death(nullptr,&event,nullptr);assert(player.stats[6]==100*256);
 puts("PASS Frostmourne life on direct and missile kills, no duplicate, capped, dead or unequipped.");
 Pending.push_back({1,2});::Frame(0);Reset(game);assert(Pending.empty());
 puts("PASS SC2 Mythicals: mana attack damage, shield timing/absorption/misses/non-stacking/life loss/unequip, 500-kill thresholds, summon count/cooldown/forwarding, pending session cleanup.");
 return 0;
}
