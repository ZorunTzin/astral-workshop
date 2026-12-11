#define main BaseAuraTests
#include "aura_test.cpp"
#undef main
#include <set>
Unit target,ally,ancient,tickMissile;std::array<Unit,6> bodies;
bool ancientDeleted=false,deleteQueued=false;
unsigned rockCreates=0,rainCasts=0,petAiCalls=0,pathSteps=0;
unsigned tickCount=0,unsummons=0,redeems=0,ancientCasts=0;int lastTick=0;
std::set<unsigned> consumed;
int __fastcall BX(void* u){return static_cast<Unit*>(u)->x;}
int __fastcall BY(void* u){return static_cast<Unit*>(u)->y;}
void* __fastcall BRoom(void* u){return reinterpret_cast<void*>(std::uintptr_t(static_cast<Unit*>(u)->room));}
void* __fastcall BMinion(void* u){return u==&ancient?&player:nullptr;}
void* __fastcall BNoOwner(void*,void*){return nullptr;}
void* __fastcall BFind(void*,int type,unsigned id){
 if(type==0){if(id==player.id)return &player;if(id==ally.id)return &ally;}
 if(type==1){if(id==target.id)return &target;if(id==ancient.id&&!ancientDeleted)return &ancient;for(auto& b:bodies)if(id==b.id)return &b;}
 return nullptr;
}
int BLevel(void*,void* u,int skill){return static_cast<Unit*>(u)->levels[skill];}
void Place(Unit& u,unsigned cls,unsigned id){u.type=1;u.cls=cls;u.id=id;u.stats[6]=1000*256;u.stats[7]=1000*256;void* p=&u;std::memcpy(game+0x2630+8*(id&127),&p,8);}
void* __fastcall BCreate(void*,void* raw){auto& p=*static_cast<Pulse::Params*>(raw);if(p.missile==Barbarian::RockControl){assert(p.skill==Barbarian::RainSkill&&p.range>0);++rockCreates;return &tickMissile;}if(p.missile==Barbarian::RockHit){assert(p.skill==140&&p.range==1);tickMissile.stats[21]=500;tickMissile.stats[22]=1000;tickMissile.stats[48]=250;tickMissile.stats[56]=75;lastTick=100;return &tickMissile;}assert(p.skill==Barbarian::TickSkill&&p.missile==Barbarian::TickMissile&&p.range==1);lastTick=GetUnit(p.owner,AuraBuffs::ChargeStat,0);return &tickMissile;}
int __fastcall BMissile(void*,void*,void* u,int){if(Barbarian::StompDispatch)assert(Curses::ProcDepth==0);++tickCount;static_cast<Unit*>(u)->stats[6]-=lastTick*256;return 1;}
int __fastcall BCast(void*,int skill,int level,void* target,int){if(skill==Barbarian::RainSkill){assert(level>=1&&target);++rainCasts;return 1;}if(skill==3){++unsummons;static_cast<Unit*>(target)->stats[6]=0;return 1;}for(int s:Barbarian::AncientAttacks)if(skill==s){++ancientCasts;return 1;}assert(skill==Barbarian::PullSkill);return 1;}
int __fastcall BRedeem(void*,void*,void* u,int skill,int,int skip){assert(skill==131&&skip==1);if(!consumed.insert(static_cast<Unit*>(u)->id).second)return 0;++redeems;static_cast<Unit*>(u)->mode=0;return 1;}
void __fastcall BRemove(void*,void* owner,unsigned id,int kill){assert(owner==&player&&kill==0&&id==ancient.id);}
void __fastcall BRoomDelete(void* room,unsigned type,unsigned id){assert(room==BRoom(&ancient)&&type==1&&id==ancient.id);deleteQueued=true;}
void __fastcall BDelete(void*,void* unit){assert(unit==&ancient&&deleteQueued&&!ancientDeleted);++unsummons;ancientDeleted=true;ancient.stats[6]=0;}
void __fastcall BModeInfo(void* unit,int mode,void* raw){void* skills=nullptr;std::memcpy(&skills,static_cast<unsigned char*>(unit)+0x100,8);if(skills){void* empty=nullptr;std::memcpy(static_cast<unsigned char*>(skills)+0x18,&empty,8);}std::memcpy(static_cast<unsigned char*>(raw)+8,&unit,8);std::memcpy(raw,&mode,4);}
int __fastcall BModeChange(void*,void* raw,int){void* unit=nullptr;std::memcpy(&unit,static_cast<unsigned char*>(raw)+8,8);unsigned mode=0;std::memcpy(&mode,raw,4);if(mode==14&&GuardianCombat::BindNativeSkills&&Barbarian::UsedSkill(unit)!=Barbarian::AncientAttacks[0])return 0;static_cast<Unit*>(unit)->mode=mode;if(mode!=1)++ancientCasts;return 1;}
void __fastcall BPetAi(void*,void*,void*){++petAiCalls;}
void* __fastcall BPath(void* u){return u;}
void __fastcall BStep(void* path,unsigned char step){assert(path==&ancient&&step==1);++pathSteps;}
int __fastcall BMissileTick(void*,void*){assert(Curses::ProcDepth>0);return 1;}
int __fastcall BWarcry(void*,void*,int skill,int){assert(skill!=131);if(skill==Barbarian::RainSkill){++rainCasts;return 1;}return 789;}
alignas(8) unsigned char privateExtra[0x200]{};
bool rejectBuff=false;
void* __fastcall BExtra(unsigned char,int cls){assert(cls>=int(Barbarian::AncientClasses[0])&&cls<=int(Barbarian::AncientClasses[2]));return privateExtra;}
void* __fastcall BAuraApply(void* raw);
void* __fastcall BEligibleApply(void* raw){auto& request=*static_cast<Curses::Curse*>(raw);assert((privateExtra[5]&2)!=0);assert(privateExtra[4]==0x20);return rejectBuff?nullptr:BAuraApply(raw);}
int __fastcall BAuraArea(const void* raw) noexcept{return static_cast<const Unit*>(raw)->room/100+1;}
int __fastcall BFormula(unsigned char version,void* u,int formula,int skill,int level){return formula==1901?12:formula==1902?20:Evaluate(version,u,formula,skill,level);}
int __fastcall BAuraOwnerType(void*){return 0;}
int __fastcall BAuraOwnerId(void* raw){return static_cast<Unit*>(static_cast<List*>(raw)->owner)->id;}
void* __fastcall BAuraApply(void* raw){auto* list=static_cast<List*>(Apply(raw));list->owner=static_cast<Curses::Curse*>(raw)->caster;return list;}
alignas(8) unsigned char packet[0x180]{};
void Damage(int physical=100){std::memset(packet,0,sizeof(packet));unsigned short flags=1;int fixed=physical*256;std::memcpy(packet+4,&flags,2);std::memcpy(packet+0x18,&fixed,4);std::memcpy(packet+0x134,&fixed,4);}
void Fresh(unsigned frame){Frame(frame);Barbarian::Session=nullptr;Barbarian::Reset(game);target.stats[6]=target.stats[7]=1000*256;target.stats[36]=0;player.levels.clear();player.lists.clear();std::memset(player.native,0,sizeof(player.native));}

int AreaTestBonus=50;
int __cdecl TestParagon(unsigned id,unsigned stat)noexcept{return id==player.id?(stat==19?100:stat==18?AreaTestBonus:50):0;}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);BaseAuraTests();player.cls=0;player.stats.clear();Place(target,1,20);Curses::Find=BFind;Curses::X=BX;Curses::Y=BY;SoulHarvest::Room=BRoom;Curses::MinionOwner=BMinion;Curses::Owner=BNoOwner;Barbarian::TestLevel=BLevel;
 assert(ParagonBridge::Bonus(&player,14)==0);ParagonBridge::TestBonus=TestParagon;
 assert(ParagonBridge::Bonus(&player,14)==50&&ParagonBridge::Bonus(&target,14)==0);
 Fresh(500);player.stats[256]=100;player.stats[257]=100;Damage();Barbarian::Before(game,&player,&target,packet);Barbarian::Hit(game,&player,&target,packet);
 auto t=Barbarian::Track(&target,500);assert(t->bleed==105*256&&t->impales[0].amount==15*256&&t->impales[0].hits==5);
 assert(TreeStats::Value(&player,TreeStats::Bleed)==50);
 assert(ParagonBridge::Radius(6.0,&player)==12.0&&ParagonBridge::Radius(6.0,&target)==6.0);
 player.stats[AuraBuffs::EffectStat]=0;
 assert(AuraFeatures::NovaDamage(1,&player)==75&&AuraFeatures::NovaRadiusPercent(1,&player)==100);
 Druid::Zone z{};z.tx=1;z.level=1;assert(!Druid::Cone(z,20,0));assert(!Druid::Cone(z,20,0));
 player.stats[251]=0;assert(TreeEffects::Evaluate(0,&player,0,TreeEffects::SplashRadiusSkill,1)==8);
 ParagonBridge::TestBonus=nullptr;assert(TreeEffects::Evaluate(0,&player,0,TreeEffects::SplashRadiusSkill,1)==0);
 AreaTestBonus=1;ParagonBridge::TestBonus=TestParagon;player.stats[363]=1;tickMissile.stats[21]=10000;Pulse::Params splash{};splash.owner=&player;splash.skill=TreeEffects::SplashSkills[0][0];TreeEffects::Created(game,&splash,&tickMissile);assert(tickMissile.stats[21]==10100);
 puts("PASS Paragon combat bridge: missing/foreign module fallback, actual bleed/impale snapshots, melee splash scaling; aura nova/cone remain unchanged.");
}
