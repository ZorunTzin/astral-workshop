#include "paragon.cpp"
#include <cassert>
#include <iostream>
unsigned char playerUnit[0x180]{},monsterUnit[0x180]{},mercUnit[0x180]{};
int mockLevel=70;
unsigned char gameData[0x3000]{};
bool enumerating=false;
void* __fastcall MockGame(void*){return gameData;}
void* __fastcall MockPlayerData(void* unit){return unit==playerUnit?playerUnit:nullptr;}
Inventory::Result __cdecl MockLocal(const PluginContext*,PlayerHandle* player)noexcept{*player=1;return Inventory::Result::Success;}
Inventory::Result __cdecl MockItems(const PluginContext* c,PlayerHandle,const Inventory::ItemFilter*,Inventory::ItemCallback cb,void* raw)noexcept{enumerating=true;Items::ItemInfo item{};item.handle=1;cb(c,&item,raw);enumerating=false;return Inventory::Result::Success;}
Items::Result __cdecl MockNative(const PluginContext* c,ItemHandle,Items::NativeItemEditCallback cb,void* raw)noexcept{assert(!enumerating);cb(c,monsterUnit,raw);return Items::Result::Success;}
void* __fastcall MockFind(void*,int type,unsigned id){if(type==0&&id==42)return playerUnit;if(type==1&&id==99)return monsterUnit;if(type==1&&id==43)return mercUnit;return nullptr;}
void* __fastcall MockMinion(void*){return playerUnit;}
Stats::Result __cdecl MockRead(const PluginContext*,void* unit,uint32_t stat,uint32_t,Stats::ValueKind,int32_t* value)noexcept{*value=unit==monsterUnit&&stat==13?100000:unit==playerUnit&&stat==12?mockLevel:0;return Stats::Result::Success;}
int main(){
 using Paragon::Threshold;using Paragon::Allocate;using Paragon::Encode;using Paragon::Decode;using Paragon::Write;using Paragon::Read;using Paragon::Reset;
 StateMutex.lock();State.xp=Threshold(2000);for(unsigned i=0;i<32;++i)assert(Allocate(State,i,50));Loaded=true;CharacterLevel=70;StateMutex.unlock();
 Active=true;Solo=true;WorkshopPlayer::Id=42;
 auto test=[](unsigned stat,int native,int expected){Stats::StatRuleEvent e{};e.owner.type=Lifecycle::UnitType::Player;e.owner.id=42;e.statId=stat;e.nativeValue=native;e.value=native;Rule(nullptr,&e,nullptr);assert(e.value==expected);assert(e.nativeValue==native);};
 test(0,0,250);test(2,0,250);test(3,0,150);test(1,0,250);
 test(21,10,160);test(23,10,160);test(25,0,150);test(37,0,50);test(9,25600,358400);test(7,25600,358400);test(93,0,100);test(105,0,100);test(329,0,50);test(330,0,50);test(331,0,50);test(332,0,50);test(96,0,50);test(79,0,500);test(80,0,100);test(27,0,250);test(39,0,50);test(256,0,50);test(257,0,50);test(465,0,50);test(466,0,50);test(496,0,50);test(497,0,50);test(36,0,50);test(74,0,5120);test(13,12345,12345);test(12,120,120);
 assert(WorkshopParagonBonusV1(42,14)==50&&WorkshopParagonBonusV1(43,14)==0&&WorkshopParagonBonusV1(42,32)==0);

 CharacterLevel=69;test(37,0,0);CharacterLevel=120;test(37,0,50);Solo=false;test(37,0,0);Solo=true;
 Stats::StatRuleEvent merc{};merc.owner.type=Lifecycle::UnitType::Monster;merc.owner.id=42;merc.statId=37;Rule(nullptr,&merc,nullptr);assert(merc.value==0);
 // Monster rules are opt-in to a current owned summon identity, never a mercenary/enemy.
 merc.statId=39;merc.owner.id=99;merc.owner.classId=777;Pets.emplace(99,777);Rule(nullptr,&merc,nullptr);assert(merc.value==50);
 merc.owner.classId=778;merc.value=0;Rule(nullptr,&merc,nullptr);assert(merc.value==0);Pets.clear();
 Paragon::State original=State,decoded;auto encoded=Encode(original);assert(Decode(encoded,decoded));assert(decoded.xp==original.xp&&decoded.points==original.points);
 for(size_t i=0;i<encoded.size()-1;++i)assert(!Decode(encoded.substr(0,i),decoded));
 auto damaged=encoded;damaged[6]='9';assert(!Decode(damaged,decoded));
 std::string legacy="WPAR1 "+std::to_string(Threshold(52)/Paragon::XpCostMultiplier);for(int i=0;i<16;++i)legacy+=(i==0?" 13":" 0");
 assert(Decode(legacy+" "+std::to_string(Paragon::Checksum(legacy))+"\n",decoded));assert(decoded.xp==Threshold(52));for(auto n:decoded.points)assert(n==0);
 // WPAR2 preserves allocations, level and fractional progress; WPAR4 is idempotent.
 auto legacy2=[&](uint64_t xp,unsigned strength){std::string body="WPAR2 "+std::to_string(xp);for(unsigned i=0;i<32;++i)body+=" "+std::to_string(i==0?strength:0);return body+" "+std::to_string(Paragon::Checksum(body))+"\n";};
 bool migrated=false;auto oldXp=Threshold(52)/Paragon::XpCostMultiplier+12345;
 assert(Decode(legacy2(oldXp,7),decoded,&migrated)&&migrated);
 assert(decoded.xp==oldXp*Paragon::XpCostMultiplier&&Paragon::Level(decoded.xp)==52&&decoded.points[0]==7);
 auto upgraded=Encode(decoded);auto kept=decoded;assert(Decode(upgraded,decoded,&migrated)&&!migrated&&decoded.xp==kept.xp&&decoded.points==kept.points);
 assert(!Decode(legacy2(0,1),decoded));assert(!Decode(legacy2(UINT64_MAX,0),decoded));
 auto legacy3=[&](uint64_t xp){std::string body="WPAR3 "+std::to_string(xp);for(unsigned i=0;i<32;++i)body+=" "+std::to_string(i==0?7:0);return body+" "+std::to_string(Paragon::Checksum(body))+"\n";};
 auto previousXp=Threshold(52)/10+12345;
 assert(Decode(legacy3(previousXp),decoded,&migrated)&&migrated);
 assert(decoded.xp==previousXp*10&&Paragon::Level(decoded.xp)==52&&decoded.points[0]==7);
 auto current=Encode(decoded);assert(Decode(current,decoded,&migrated)&&!migrated&&decoded.xp==previousXp*10);
 assert(!Decode(legacy3(UINT64_MAX),decoded));
 assert(Decode(legacy3(Threshold(Paragon::MaxLevel)/10),decoded)&&Paragon::Level(decoded.xp)==Paragon::MaxLevel);
 auto badLegacy=legacy;badLegacy.replace(badLegacy.find(" 13"),3," 14");assert(!Decode(badLegacy+" "+std::to_string(Paragon::Checksum(badLegacy))+"\n",decoded));
 auto dir=std::filesystem::temp_directory_path()/("workshop-paragon-test-"+std::to_string(GetCurrentProcessId()));
 auto a=dir/"Alpha-0.wpar",b=dir/"Beta-0.wpar";
 assert(Write(a,original));assert(Read(a,decoded));assert(decoded.points==original.points);assert(Read(b,decoded)&&decoded.xp==0);
 Reset(original);assert(Write(a,original));assert(Read(a,decoded)&&decoded.points==original.points);assert(Read(a.wstring()+L".bak",decoded)&&decoded.points==State.points);
 std::filesystem::remove(a);std::filesystem::remove(a.wstring()+L".bak");std::filesystem::remove(dir);
 StatService service{};service.refreshUnitStat=[](const PluginContext*,void*,uint32_t)noexcept{return Stats::Result::Success;};service.readUnitStat=MockRead;StatsApi=&service;Find=MockFind;GetMinionOwner=MockMinion;
 unsigned monsterType=1;std::memcpy(mercUnit,&monsterType,4);
 State={};Rewarded.clear();Failed=false;
 Lifecycle::MonsterDeathEvent death{};death.monster.type=Lifecycle::UnitType::Monster;death.monster.id=99;death.killer.type=Lifecycle::UnitType::Player;death.killer.id=42;
 mockLevel=69;DeathPlayer(playerUnit,nullptr,&death);assert(State.xp==0);
 mockLevel=70;DeathPlayer(playerUnit,nullptr,&death);assert(State.xp==100000);DeathPlayer(playerUnit,nullptr,&death);assert(State.xp==100000);
 Rewarded.clear();death.killer.type=Lifecycle::UnitType::Monster;death.killer.id=43;mockLevel=120;DeathPlayer(playerUnit,nullptr,&death);assert(State.xp==200000);
 Rewarded.clear();death.killer.type=Lifecycle::UnitType::Invalid;DeathPlayer(playerUnit,nullptr,&death);assert(State.xp==200000);
 // Regression: native access must happen AFTER the enumeration callback returns.
 InventoryService inv{};inv.getLocalPlayer=MockLocal;inv.forEachInventoryItem=MockItems;InventoryApi=&inv;
 ItemService items{};items.editNativeItem=MockNative;ItemApi=&items;GetGame=MockGame;
 bool resolved=false;assert(Resolve([](void* p,void* game,void* result){assert(p==playerUnit&&game==gameData);*static_cast<bool*>(result)=true;},&resolved));assert(resolved);
 // Internal storage units in the player bucket must not disable a solo character.
 void* local=playerUnit;void* storage=mercUnit;std::memcpy(gameData+0x2230,&local,8);std::memcpy(playerUnit+0x158,&storage,8);std::memset(mercUnit,0,sizeof(mercUnit));GetPlayerData=MockPlayerData;
 mockLevel=114;TickPlayer(playerUnit,gameData,nullptr);assert(Solo&&CharacterLevel==114);
 // The native scan admits owned summons, excludes hirelings and removes stale IDs.
 unsigned cls=777,mid=99;std::memcpy(monsterUnit,&monsterType,4);std::memcpy(monsterUnit+4,&cls,4);std::memcpy(monsterUnit+8,&mid,4);
 cls=271;mid=43;std::memcpy(mercUnit,&monsterType,4);std::memcpy(mercUnit+4,&cls,4);std::memcpy(mercUnit+8,&mid,4);
 void* pet=monsterUnit;void* hireling=mercUnit;std::memcpy(gameData+0x2630,&pet,8);std::memcpy(monsterUnit+0x158,&hireling,8);RefreshPets(gameData,playerUnit);assert(Pets.size()==1&&Pets.at(99)==777);
 pet=nullptr;std::memcpy(gameData+0x2630,&pet,8);RefreshPets(gameData,playerUnit);assert(Pets.empty());
 // Death observation copies only identifiers; native work happens later.
 death.structSize=Lifecycle::MonsterDeathEventSize;Death(nullptr,&death,nullptr);assert(DeathQueue.size()==1);DeathQueue.clear();
 std::cout<<"PASS actual stat rules, player/merc isolation, XP/level unchanged, storage roundtrip, corruption rejection, atomic replacement and backup\n";
 std::cout<<"PASS death callback: unlock, duplicate exclusion, mercenary credit, level 120, missing killer\n";
 std::cout<<"PASS server resolution outside enumeration, level 114 with storage units, deferred death observation\n";
}
