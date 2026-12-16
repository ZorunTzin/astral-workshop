#define main PreviousAuraTests
#include "../combat/aura_test.cpp"
#undef main
static Unit boss,corpse,carrier;static std::array<Unit,32> children;static unsigned spawned=0,deleted=0,consumed=0,casts=0;
static void* __fastcall Lookup(void*,int type,unsigned id){for(Unit* u:{&boss,&corpse,&player,&carrier})if(u->type==unsigned(type)&&u->id==id)return u;for(auto& u:children)if(u.id==id&&u.type==unsigned(type))return &u;return nullptr;}
int main(){
 PreviousAuraTests();using namespace WC3;player.mode=1;player.stats[6]=10000;
 Curses::Find=Lookup;Curses::Owner=[](void*,void*)->void*{return nullptr;};Curses::MinionOwner=[](void*)->void*{return nullptr;};
 Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
 SoulHarvest::Room=[](void*)->void*{return reinterpret_cast<void*>(1);};
 Curses::BaseGet=[](void* p,int stat,unsigned){return static_cast<Unit*>(p)->stats[stat];};
 boss.type=corpse.type=1;boss.id=100;corpse.id=101;boss.cls=CryptLord;boss.stats[6]=boss.stats[7]=10000;boss.stats[12]=12;boss.mode=1;
 ::Frame(100);Reset(game);SC2Ground::Reset(game);MonsterRuntime::Reset(game);
 assert(Known(&boss)&&!Known(&player));
 MonsterRuntime::Spawn=[](void*,void*,int x,int y,int cls,int,int,unsigned short)->void*{assert(spawned<children.size());auto& u=children[spawned];u.type=1;u.id=500+spawned++;u.cls=cls;u.x=x;u.y=y;u.stats[6]=u.stats[7]=1000;return &u;};
 MonsterRuntime::ChildSpawned=nullptr;Assassin::SetTarget=nullptr;Barbarian::ModeInfo=nullptr;Barbarian::ModeChange=nullptr;
 Barbarian::RoomDelete=[](void*,unsigned type,unsigned){assert(type==1);};Barbarian::DeleteUnit=[](void*,void* p){++deleted;static_cast<Unit*>(p)->id=0xffffffff;};
 Summon(&boss,&player,Beetle,6,375);Summon(&boss,&player,Beetle,6,375);assert(spawned==6&&Count(Key(&boss))==6);for(auto& c:Children)assert(c.until==475);
 Last=474;Cleanup();assert(deleted==0);Last=475;Cleanup();assert(deleted==6&&Children.empty());
 boss.cls=Malganis;Summon(&boss,&player,Infernal,3,750);Summon(&boss,&player,Infernal,3,750);assert(spawned==9);for(auto& c:Children)assert(c.until==1225);
 boss.mode=12;Cleanup();assert(deleted==9&&Children.empty());boss.mode=1;
 // One corpse consumed per skeleton, never summoned corpses. Bounded by six.
 boss.cls=Necromancer;corpse.cls=Ghoul;corpse.mode=12;void* ptr=&corpse;std::memcpy(game+0x2630+8*(corpse.id&127),&ptr,8);
 Curses::OriginalCheck=[](void* p,int){return static_cast<Unit*>(p)->stats[999];};
 RedemptionLife::Original=[](void*,void*,void* p,int skill,int,int)->int{assert(skill==131);auto& u=*static_cast<Unit*>(p);if(u.stats[999])return 0;u.stats[999]=1;++consumed;return 1;};
 assert(Raise(&boss,&player,false)&&consumed==1&&Count(Key(&boss))==1);assert(!Raise(&boss,&player,true)&&consumed==1);
 corpse.stats[999]=0;corpse.cls=Skeleton;assert(!Raise(&boss,&player,true));corpse.cls=Ghoul;assert(Raise(&boss,&player,true)&&consumed==2);
 assert(Children.back().cls==Mage&&Children.back().until==Last+375);
 std::memset(game+0x2630,0,1024);
 // Level-one native mage spells rotate, targeting the actual victim.
 static std::vector<int> skillIds;static void* currentTarget=nullptr;
 MonsterModifierSpells::Learn=[](void*,int,int,int){};GuardianCombat::BindNativeSkills=false;
 Assassin::GetTarget=[](void*,void*)->void*{return currentTarget;};Assassin::SetTarget=[](void*,void* p){currentTarget=p;};
 Curses::Cast=[](void* p,int skill,int level,void* v,int)->int{assert(p==&boss&&(v==&player||v==&boss)&&level>=1);++casts;skillIds.push_back(skill);return 1;};
 boss.cls=Mage;Actor a;Act(a,&boss,&player);Act(a,&boss,&player);Act(a,&boss,&player);assert((skillIds==std::vector<int>{38,47,594})&&currentTarget==nullptr);
 // Curse Mastery prototype keeps both independent timed lists alive.
 boss.cls=Succubus;SC2Ground::Last=Last;Act(a,&boss,&player);assert(player.lists.count(DecrepifyState)&&!player.lists.count(LowerResistState));assert(player.lists[DecrepifyState].stats[67]==-35);
 // Archimonde: direct hits blocked, native Burn only; unrelated DoTs excluded
 // and base regeneration restored even when poison overlaps Burn.
 boss.cls=Archimonde;boss.lists.clear();boss.stats[74]=25;boss.stats[6]=10000;
 auto& poison=boss.lists[2];poison.expiry=9999;poison.stats[74]=-100;
 static int regenCalls=0;Ramp::OriginalRegen=[](void*,void* p,int,int){++regenCalls;auto& u=*static_cast<Unit*>(p);u.stats[6]+=GetUnit(p,74,0);};DamageWatch::Begin=nullptr;DamageWatch::End=nullptr;
 assert(Ignore(game,&player,&boss,nullptr));unsigned events=scheduled;assert(Regen(game,&boss,0,0));assert(regenCalls==0&&scheduled==events+1&&boss.stats[6]==10000);
 auto& burn=boss.lists[115];burn.expiry=9999;burn.stats[74]=-7;
 assert(Regen(game,&boss,0,0));assert(regenCalls==1&&boss.stats[6]==9993&&boss.stats[74]==25);
 burn.expiry=0;assert(Regen(game,&boss,0,0));assert(regenCalls==1);boss.cls=Ghoul;assert(!Regen(game,&boss,0,0)&&!Ignore(game,&player,&boss,nullptr));
 // Regression: ranged animation calls must never interrupt plain melee/aura units.
 static int animationCalls=0;
 Barbarian::ModeInfo=[](void*,int,void*){++animationCalls;};Barbarian::ModeChange=[](void*,void*,int)->int{return 1;};
 for(int cls:{Ghoul,Abomination,Infernal,Felguard,Felhound,Skeleton,Beetle}){boss.cls=cls;Act(a,&boss,&player);}assert(animationCalls==0);
 // The genuine monster Holy Fire pulse runs without needing a selected enemy.
 static int holyFireCalls=0;
 AuraBuffs::Native[AuraBuffs::Index(102)]=[](void* g,void* u,int skill,int level)->int{assert(g==game&&u==&boss&&skill==368&&level==4);++holyFireCalls;return 1;};
 boss.cls=Infernal;a.aura=0;Last=600;Passives(a,&boss);assert(holyFireCalls==1&&animationCalls==0);Last=649;Passives(a,&boss);assert(holyFireCalls==1);Last=650;Passives(a,&boss);assert(holyFireCalls==2);
 // Strict native-style adapter rejects the old stat=-1 placeholder. Both
 // visible curse lists still attach and stack with a valid initial stat.
 Curses::OriginalApply=[](void* raw)->void*{auto& request=*static_cast<Curses::Curse*>(raw);assert(request.stat>=0&&Curses::Active&&Curses::Active->stack&&Curses::Active->target==request.target);return Apply(raw);};
 player.lists.clear();boss.cls=Succubus;Act(a,&boss,&player);assert(player.lists[DecrepifyState].stats[25]==-35&&!player.lists.count(LowerResistState));assert(Curses::Active==nullptr);
 // Real fire immunity is retained outside the one native Burn dispatch.
 boss.cls=Archimonde;boss.stats[39]=1000;Unit burnMissile;burnMissile.type=3;burnMissile.cls=Sorceress::BurnMissile;
 OriginalImpact=[](void*,void* missile,void* target,int)->int{assert(GetUnit(target,39,0)==(static_cast<Unit*>(missile)->cls==Sorceress::BurnMissile?0:1000));return 2;};
 // No loader API is available here: installation must reuse the already
 // validated Amazon continuation and must not patch/recheck native bytes.
 auto nativeImpact=OriginalImpact;Amazon::OriginalHit=nullptr;
 assert(!WC3::Install(nullptr));Amazon::OriginalHit=nativeImpact;
 assert(WC3::Install(nullptr)&&Amazon::OriginalHit==&Impact&&OriginalImpact==nativeImpact);
 assert(WC3::Install(nullptr)&&OriginalImpact==nativeImpact); // no self-recursion
 assert(Amazon::OriginalHit(game,&burnMissile,&boss,0)==2&&boss.stats[39]==1000);
 std::puts("PASS WC3 initialization: existing Amazon hook reused, no second native patch, idempotent chain and Burn resistance restored.");
 assert(Impact(game,&burnMissile,&boss,0)==2&&boss.stats[39]==1000);burnMissile.cls=1;Impact(game,&burnMissile,&boss,0);assert(boss.stats[39]==1000);
 // Hero passives and casts work independently of the visual state.
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 corpse.cls=Ghoul;corpse.mode=1;corpse.stats[6]=1000;corpse.stats[7]=5000;corpse.stats[999]=0;ptr=&corpse;std::memcpy(game+0x2630+8*(corpse.id&127),&ptr,8);
 boss.cls=DeathKnight;boss.stats[6]=boss.stats[7];::Frame(660);Last=660;Act(a,&boss,&player);assert(corpse.stats[6]==2000&&Count(Key(&boss),Ghoul)==6);a.aura=0;Passives(a,&boss);assert(corpse.stats[6]==2050&&corpse.lists[UnholyState].stats[67]==15);
 Fields.clear();boss.cls=Lich;a.ultimate=0;a.aura=0;Act(a,&boss,&player);assert(Fields.empty());Passives(a,&boss);assert(corpse.lists[FrostArmorState].stats[171]==60);
 boss.cls=CryptLord;a.summon=0;a.ultimate=0;a.aura=0;Act(a,&boss,&player);assert(Count(Key(&boss),Beetle)==6&&Fields.empty()&&Locusts.size()==6);Passives(a,&boss);assert(!boss.lists.count(CarapaceState));
 // Speed effects cannot push the combined rate into the native singular range.
 player.lists.clear();player.stats[67]=-45;Debuff(&boss,&player,WC3::SlowState,67,-35,75);assert(GetUnit(&player,67,0)==-60);
 Debuff(&boss,&player,WC3::SlowState,67,-35,75);assert(GetUnit(&player,67,0)==-60);player.stats[67]=0;player.lists.clear();
 // Revive consumes one ordinary allied corpse, retains species, rejects bosses
 // and cannot recycle the consumed corpse. Reanimated units are time-bounded.
 auto savedChildren=Children;Children.clear();corpse.cls=Ghoul;corpse.mode=12;corpse.stats[999]=0;boss.cls=DeathKnight;
 unsigned consumedBefore=consumed;assert(Revive(&boss,&player));assert(consumed==consumedBefore+1&&Children.back().cls==Ghoul&&Children.back().until==Last+1500);
 assert(!Revive(&boss,&player));corpse.stats[999]=0;corpse.cls=Lich;assert(!Revive(&boss,&player));corpse.cls=Ghoul;corpse.mode=1;Children=savedChildren;
 // Autonomous insects return and heal only after their attack leg, expire
 // after a bounded hit budget, and disappear with their owner.
 boss.cls=CryptLord;boss.stats[6]=1000;Locusts.clear();Locusts.push_back({Key(&boss),Key(&player),double(X(&boss)),double(Y(&boss)),Last+250,Last,1,true});
 FlyLocusts();assert(boss.stats[6]>1000&&Locusts.empty());WC3::Swarm(&boss);WC3::Swarm(&boss);assert(Locusts.size()==6);boss.mode=12;FlyLocusts();assert(Locusts.empty());boss.mode=1;
 puts("PASS feedback: cumulative speed floor, single curse, bounded allied Revive, six autonomous returning locusts, no Decay/Carapace.");
 // Native Aura Enchanted is installed once, retaining existing affix slots.
 alignas(8) unsigned char monsterData[0x80]{};void* dataPtr=monsterData;std::memcpy(boss.native,&dataPtr,8);
 static int auraInitializations=0;MonsterRuntime::Init=[](void*,int modifier,int unique){assert(unique==1);assert(modifier==(auraInitializations==0?1:30));++auraInitializations;};
 boss.cls=Malganis;a.aura=0;Passives(a,&boss);a.aura=0;Passives(a,&boss);assert(auraInitializations==2&&monsterData[0x20]==30);std::memset(boss.native,0,8);MonsterRuntime::Init=nullptr;
 // Exercise the real direction loop, not a stub that pretends to create a ring.
 static std::vector<Pulse::Params> launched;
 static unsigned published=0,skip=0;
 static Unit fx;
 Pulse::FilterCreate=&Filter;Pulse::AfterCreate=nullptr;
 Pulse::OriginalCreate=[](void* g,void* raw)->void*{
  auto& p=*static_cast<Pulse::Params*>(raw);
  assert(g==game&&p.owner==&boss&&p.origin==&boss&&!p.target&&p.flags==0x8021);
  assert(std::abs(p.targetX-p.x)<100&&std::abs(p.targetY-p.y)<100);
  if(skip){--skip;return nullptr;}
  launched.push_back(p);
  if(p.missile==ImpaleMissile){
   carrier.type=3;carrier.id=5010;carrier.cls=p.missile;carrier.x=p.x;carrier.y=p.y;
   return &carrier;
  }
  return &fx;
 };
 Amazon::PublishMissiles=[](void* owner,void** ms,unsigned char n,void*,void*,unsigned short){
  assert(owner==&boss&&n==1&&ms[0]==&fx);++published;
 };
 auto checkRing=[](int skill,int missile){
  assert(launched.size()==64&&published==64);
  for(unsigned i=0;i<64;i++){
   const auto& p=launched[i];const auto& opposite=launched[(i+32)%64];
   assert(p.x==boss.x&&p.y==boss.y&&p.skill==skill&&p.missile==missile&&p.range==45&&p.level==3);
   assert(p.targetX+opposite.targetX==2*p.x&&p.targetY+opposite.targetY==2*p.y);
   assert(std::abs(std::hypot(p.targetX-p.x,p.targetY-p.y)-64)<1);
   for(unsigned j=0;j<i;++j)assert(p.targetX!=launched[j].targetX||p.targetY!=launched[j].targetY);
  }
  launched.clear();published=0;
 };
 corpse.stats[6]=corpse.stats[7];boss.stats[6]=boss.stats[7];skillIds.clear();animationCalls=0;
 boss.x=31;boss.y=39;player.x=43;player.y=39;
 for(int cls:{Lich,LichKing}){
  boss.cls=cls;Act(a,&boss,&player);checkRing(NativeFrostNova,FrostMissile);
 }
 skip=2;assert(Nova(&boss,NativeFrostNova)==62&&published==62);launched.clear();published=0;
 boss.cls=DeathKnight;Act(a,&boss,&player);
 assert((skillIds==std::vector<int>{NativeCoil})&&animationCalls==0);
 boss.cls=CryptLord;Act(a,&boss,&player);
 assert(Impales.size()==1&&launched.size()==2&&launched.front().missile==ImpaleMissile);
 assert(launched.front().skill==NativeImpale&&launched.front().targetX>player.x&&launched.front().targetY==boss.y);
 assert(launched.back().missile==FX::spines&&published==1);
 carrier.x++;TrailImpales();assert(published==1);
 carrier.x++;player.y+=5;TrailImpales();
 assert(published==2&&launched.back().missile==FX::spines&&launched.back().x==carrier.x&&launched.back().targetY==boss.y);
 carrier.id++;TrailImpales();assert(Impales.empty()&&published==2);
 launched.clear();published=0;
 // A corpse cannot select a skill or a target. Both death modes share one ring.
 std::memset(game+0x2630,0,1024);ptr=&boss;std::memcpy(game+0x2630+8*(boss.id&127),&ptr,8);
 boss.cls=Abomination;DeathNovas.clear();Next=0;Tick(game);assert(launched.empty());
 auto learn=MonsterModifierSpells::Learn;MonsterModifierSpells::Learn=nullptr;
 skip=64;boss.mode=0;Next=0;Tick(game);assert(!skip&&launched.empty()&&!published);
 Next=0;Tick(game);boss.mode=12;Next=0;Tick(game);
 checkRing(NativePoisonNova,PoisonMissile);assert(DeathNovas.size()==1);
 MonsterModifierSpells::Learn=learn;boss.mode=1;player.x=player.y=boss.x=boss.y=20;
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 puts("PASS WC3: caster rings, failed rays, death once without Learn, one physical Impale with ground-only trail stopping at removal.");
 // Vampiric aura heals once from an actual melee hit, never from a projectile.
 boss.cls=Malganis;boss.stats[6]=5000;Actors[0].id=Key(&boss);alignas(8) unsigned char packet[0x200]{};unsigned short hitFlags=1;int dealt=1000;std::memcpy(packet+4,&hitFlags,2);std::memcpy(packet+0x134,&dealt,4);
 After(game,&boss,&player,packet);assert(boss.stats[6]==5150);hitFlags=33;std::memcpy(packet+4,&hitFlags,2);After(game,&boss,&player,packet);assert(boss.stats[6]==5150);
 std::memset(game+0x2630,0,1024);
 puts("PASS hero kits: Death Coil healing, Unholy Aura, caster-centered Frost Nova, Frost Armor, six beetles, autonomous locusts and melee-only Vampiric Aura.");
 // Infernal corpses are removed after the death-animation grace even if they
 // were not entered in the summon tracker (e.g. a previous test spawn).
 Children.clear();Corpses.clear();Fields.clear();Actors={};boss.cls=Infernal;boss.mode=12;boss.id=100;ptr=&boss;std::memcpy(game+0x2630+8*(boss.id&127),&ptr,8);
 unsigned beforeDelete=deleted;::Frame(700);Tick(game);assert(Corpses.size()==1&&deleted==beforeDelete);::Frame(820);Tick(game);assert(deleted==beforeDelete);::Frame(825);Tick(game);assert(deleted==beforeDelete+1&&Corpses.empty());std::memset(game+0x2630,0,1024);
 ::Frame(1);Reset(game);assert(Children.empty()&&Actors[0].id==Invalid&&Fields.empty());
 puts("PASS WC3 fixes: no ranged melee animations, native Holy Fire cadence, strict initial curse stat and stacking, fire-immunity/Burn exception, dead Infernal cleanup.");
 puts("PASS WC3: summon caps/15s/30s, owner death, corpse consumption/reuse guard, native mage level-one rotation, Decrepify only, Burn-only native regeneration, session reset.");
}
