#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main
static unsigned drops=0;static unsigned short lastTC=0;
static std::uintptr_t __fastcall DropStub(void*,void*,void*,unsigned short tc,std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t){++drops;lastTC=tc;return 1;}
int main(){ExistingAuraTests();using namespace SC2League;::Frame(100);Reset(game);MonsterRuntime::OriginalDrop=DropStub;
 // Native TZ level applies to troops and buildings, but never overrides Trial waves.
 auto oldEval=Curses::Evaluate;
 Curses::Evaluate=[](unsigned char,void*,int,int skill,int){assert(skill==League::TerrorZoneHelper);return 1;};
 Event terror;terror.level=1;Unit tz;tz.type=1;
 for(int diff=0;diff<3;++diff){game[0x104]=diff;
  for(int cls:{Units[0],Units[11],Buildings[0],Buildings[1],Buildings[2],Buildings[3],PhotonCannon,1855,1856,1857}){tz.cls=cls;tz.stats[12]=90;
   Balance(&tz,terror,100,100);assert(tz.stats[12]==90);
   int factor=cls==Units[0]||cls==Units[11]||cls==1855?1:3;
   assert(tz.stats[7]==League::LevelCurve[diff][90][0]*256*factor&&tz.stats[6]==tz.stats[7]&&tz.stats[21]==League::LevelCurve[diff][90][1]);
  }
 }
 terror.trial=true;terror.level=511;tz.cls=Buildings[2];
 Balance(&tz,terror,4200,0);assert(tz.stats[7]==0x7fffff00&&tz.stats[6]==tz.stats[7]);
 game[0x104]=0;terror.trial=true;terror.level=40;tz.stats[12]=90;
 Balance(&tz,terror,100,100);assert(tz.stats[12]==40);
 Curses::Evaluate=oldEval;terror.trial=false;tz.stats[12]=90;
 Balance(&tz,terror,100,100);assert(tz.stats[12]==40);
 puts("PASS Protoss/Zerg TZ combat scaling; ordinary zones and Trial wave levels unchanged.");
 Unit nexus;nexus.type=1;nexus.cls=Buildings[2];nexus.id=190;nexus.mode=1;
 Event event;event.level=80;event.start=100;event.buildings.resize(2);event.buildings[0].id=190;event.buildings[0].cls=nexus.cls;event.buildings[0].kind=2;event.buildings[1].kind=0;Events={event};
 // Lethal periodic damage must never reach native regen while protected.
 auto oldBefore=Ramp::BeforeRegen;auto oldSchedule=Ramp::Schedule;auto oldRegen=Ramp::OriginalRegen;auto oldBlock=Ramp::BlockRegen;
 Ramp::BeforeRegen=[](void*) noexcept {};
 Ramp::BlockRegen=[](void* g,void* u){return SC2League::Game==g&&SC2League::Immune(u);};
 static int regenCalls=0,successors=0;
 Ramp::Schedule=[](void* g,void*,int type,int when,int,int,int){assert(type==3&&when==int(Ramp::Frame(g)+1));++successors;};
 Ramp::OriginalRegen=[](void*,void* u,int,int){++regenCalls;static_cast<Unit*>(u)->stats[6]=0;};
 nexus.stats[6]=256;nexus.stats[74]=-100000;
 Ramp::OnRegen(game,&nexus,0,0);Ramp::OnRegen(game,&nexus,0,0);
 assert(nexus.stats[6]==256&&regenCalls==0&&successors==2);
 Events[0].buildings[1].dead=true;Ramp::OnRegen(game,&nexus,0,0);assert(regenCalls==1&&nexus.stats[6]==0&&successors==2);
 Events[0].buildings[1].dead=false;nexus.stats[6]=256;
 Unit gate;gate.type=1;gate.cls=Buildings[1];gate.id=191;gate.mode=1;
 Events[0].buildings[0].id=gate.id;Events[0].buildings[0].cls=gate.cls;Events[0].buildings[0].kind=1;
 gate.stats[6]=256;Ramp::OnRegen(game,&gate,0,0);assert(gate.stats[6]==256&&regenCalls==1&&successors==3);
 Events[0].buildings[1].dead=true;Ramp::OnRegen(game,&gate,0,0);assert(gate.stats[6]==0&&regenCalls==2);
 // Nydus and ordinary monsters must retain their ordinary periodic damage path.
 gate.cls=Buildings[3];Ramp::OnRegen(game,&gate,0,0);assert(regenCalls==3);
 gate.cls=5;Ramp::OnRegen(game,&gate,0,0);assert(regenCalls==4);
 Events={event};Ramp::BeforeRegen=oldBefore;Ramp::Schedule=oldSchedule;Ramp::OriginalRegen=oldRegen;Ramp::BlockRegen=oldBlock;
 puts("PASS protected Nexus/Warpgate block lethal regen/Burn ticks; one successor per tick; damage resumes after release; Nydus and ordinary monsters unchanged.");
 assert(Immune(&nexus));assert(Loot(game,&nexus,&player,1000,0,0,0,0,0,0)&&drops==0);
 Events[0].buildings[1].dead=true;assert(!Immune(&nexus));assert(Loot(game,&nexus,&player,1000,0,0,0,0,0,0)&&drops==16&&lastTC==1002);
 Loot(game,&nexus,&player,1000,0,0,0,0,0,0);assert(drops==16);
 Events[0].buildings[0].paid=false;::Frame(1600);Loot(game,&nexus,&player,1000,0,0,0,0,0,0);assert(drops==16);
 ::Frame(1599);Loot(game,&nexus,&player,1000,0,0,0,0,0,0);assert(drops==32);
 for(int count:{4,5}){drops=0;Event z;z.race=1;z.level=120;z.start=100;z.buildings.resize(count);Events={z};
  for(int i=0;i<count;++i){nexus.id=200+i;nexus.cls=Buildings[3];auto& b=Events[0].buildings[i];b.id=nexus.id;b.cls=nexus.cls;b.kind=3;Loot(game,&nexus,&player,1200,0,0,0,0,0,0);}
  assert(drops==20&&lastTC==1202);
 }
 Unit wave;wave.type=1;wave.cls=Units[11];wave.id=500;assert(Canonical(wave.cls)==1791);SC2Ground::CanonicalClass=Canonical;assert(SC2Ground::KindOf(&wave)==SC2Ground::Kind::Zealot);unsigned old=drops;assert(Loot(game,&wave,&player,1000,0,0,0,0,0,0)&&drops==old);wave.cls=5;assert(!Loot(game,&wave,&player,1000,0,0,0,0,0,0));
 Events[0].trial=true;assert(TrialBusy());Events[0].done=true;assert(!TrialBusy());
 // Extra Mythical roll is Trial-only, once per eligible building, and uses its own pool.
 ::Frame(100);Event trial;trial.trial=true;trial.start=100;trial.level=80;trial.buildings.resize(1);nexus.cls=Buildings[2];nexus.id=901;trial.buildings[0].id=901;trial.buildings[0].cls=nexus.cls;trial.buildings[0].kind=2;Events={trial};Seed=0;drops=0;
 assert(Loot(game,&nexus,&player,1000,0,0,0,0,0,0));assert(drops==9&&lastTC==MythicalTreasure);
 Loot(game,&nexus,&player,1000,0,0,0,0,0,0);assert(drops==9);
 Events={trial};Events[0].trial=false;drops=0;Seed=0;Loot(game,&nexus,&player,1000,0,0,0,0,0,0);assert(drops==16&&lastTC==1002);
 Events={trial};drops=0;Seed=0;::Frame(1600);Loot(game,&nexus,&player,1000,0,0,0,0,0,0);assert(drops==0);
 // Five Nydus channels split the level 120 pool first: four rolls become two each.
 ::Frame(100);drops=0;Event z;z.trial=true;z.race=1;z.level=120;z.start=100;z.buildings.resize(5);Events={z};
 for(int i=0;i<5;++i){
  auto& b=Events[0].buildings[i];nexus.id=b.id=300+i;nexus.cls=b.cls=Buildings[3];b.kind=3;
  Seed=1;assert(!MythicalWin(3,Arena::Current.lootRollPercent(),270369));
  Loot(game,&nexus,&player,1200,0,0,0,0,0,0);
 }
 assert(drops==10&&lastTC==1202);
 puts("PASS Trial-only building Mythical bonus, single payout, separate guaranteed pool, no timeout loot.");
 puts("PASS SC2 native loot adapter: immunity, one payout, deadline boundary, 4/5 reward equality, loot-free clones and ability aliases");
}
