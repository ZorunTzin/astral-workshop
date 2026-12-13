#define main PreviousAuraTests
#include "../combat/aura_test.cpp"
#undef main
static Unit host,locust,protoss;
static unsigned spawned=0;static std::array<Unit,4> babies;
static void* __fastcall Lookup(void*,int type,unsigned id){for(Unit* u:{&host,&locust,&protoss,&player})if(u->type==unsigned(type)&&u->id==id)return u;for(auto& u:babies)if(u.type==unsigned(type)&&u.id==id)return &u;return nullptr;}
int main(){
 PreviousAuraTests();fflush(stdout);using namespace SC2Ground;Curses::Owner=[](void*,void*)->void*{return nullptr;};Curses::MinionOwner=[](void*)->void*{return nullptr;};
 ::Frame(100);Reset(game);Curses::Find=Lookup;host.type=locust.type=protoss.type=1;host.id=100;locust.id=101;protoss.id=102;host.cls=Classes[int(Kind::SwarmHost)];locust.cls=Classes[int(Kind::Locust)];protoss.cls=Classes[int(Kind::Immortal)];
 for(Unit* u:{&host,&locust,&protoss}){u->stats[6]=u->stats[7]=4000;u->stats[12]=20;}
 assert(KindOf(&host)==Kind::SwarmHost&&KindOf(&player)==Kind::Unknown);
 auto* a=Track(&protoss);assert(a&&a->shield.value==1000);
 assert(protoss.stats[68]==25&&Track(&protoss)==a&&protoss.stats[68]==25);
 assert(AttackInterval(Kind::Colossus)==60&&AttackInterval(Kind::Queen)==125);
 alignas(8) unsigned char packet[0x200]{};int value=1500;std::memcpy(packet+0x134,&value,4);std::memcpy(packet+0x18,&value,4);
 Incoming(game,&player,&protoss,packet);std::memcpy(&value,packet+0x134,4);assert(value==500&&a->shield.value==0);
 a->barrier=300;a->barrierUntil=200;Incoming(game,&player,&protoss,packet);std::memcpy(&value,packet+0x134,4);assert(value==200&&a->barrier==0);
 Buff(&host,&player,SlowState,75,67,-65);assert(GetUnit(&player,67,0)==-65);
 ::Frame(176);assert(GetUnit(&player,67,0)==0);
 Last=100;Children={{Key(&locust),Key(&host),400}};assert(LivingChildren(Key(&host))==1);locust.mode=12;assert(LivingChildren(Key(&host))==0);locust.mode=1;
 host.mode=12;assert(ExpireChild(Last,400,Alive(Find(Key(&host)))));host.mode=1;
 Effects.clear();for(int i=0;i<600;++i)Queue(&host,Kind::Ravager,20,20,50,35);assert(Effects.size()==512&&Effects[0].at==135);
 ::Frame(1);Reset(game);assert(Children.empty()&&Effects.empty()&&Actors[0].id==Invalid);
 Children.clear();Last=200;host.mode=1;Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
 SoulHarvest::Room=[](void*)->void*{return reinterpret_cast<void*>(1);};
 MonsterRuntime::Spawn=[](void*,void*,int,int,int cls,int,int,unsigned short)->void*{assert(cls==Classes[int(Kind::Locust)]&&spawned<4);auto& u=babies[spawned];u.type=1;u.id=500+spawned++;u.cls=cls;return &u;};
 MonsterRuntime::ChildSpawned=nullptr;Assassin::SetTarget=nullptr;Barbarian::ModeInfo=nullptr;Barbarian::ModeChange=nullptr;
 for(int stat:{67,68,105})host.stats[stat]=25;
 Actor summoner;summoner.kind=Kind::SwarmHost;summoner.id=Key(&host);
 Act(summoner,&host,&player);assert(spawned==0);
 summoner.burrow.step(200,true);Act(summoner,&host,&player);assert(spawned==0);
 summoner.burrow.step(235,true);Act(summoner,&host,&player);assert(spawned==2&&Children.size()==2);
 Act(summoner,&host,&player);assert(spawned==4&&Children.size()==4);
 Act(summoner,&host,&player);assert(spawned==4&&LivingChildren(Key(&host))==4);
 for(auto& u:babies){assert(u.stats[6]==800&&u.stats[12]==20);for(int stat:{67,68,105})assert(u.stats[stat]==25);}for(auto& c:Children)assert(c.until==500&&c.owner==Key(&host));
 puts("PASS native summon adapter: no surface/digging summons, two per cycle, four total, inherited life/level, owner and lifetime.");
 puts("PASS SC2 runtime: class isolation, real damage shield/barrier scaling, timed fungal slow, live-child tracking, owner death, bounded effects and session reset.");
 MonsterRuntime::Reset(game);std::memset(static_cast<unsigned char*>(game)+0x2230,0,1024);std::memset(static_cast<unsigned char*>(game)+0x2630,0,1024);
 std::vector<Pulse::Params> visuals;static std::vector<Pulse::Params>* captured;captured=&visuals;
 Pulse::OriginalCreate=[](void*,void* raw)->void*{captured->push_back(*static_cast<Pulse::Params*>(raw));return nullptr;};
 player.mode=1;player.stats[6]=1000;host.x=10;host.y=10;player.x=16;player.y=10;Last=300;Effects.clear();Actor attacker;attacker.kind=Kind::Disruptor;
 Act(attacker,&host,&player);assert(visuals.size()==1&&visuals[0].missile==FX::echo&&visuals[0].x==10&&visuals[0].targetX==16&&visuals[0].range==5);assert(Effects.size()==1&&Effects[0].at==375&&std::abs(Effects[0].flightX-12.4375)<.001);
 static int nativeSkill=0;static void* nativeOrigin=nullptr;Curses::Cast=[](void* u,int skill,int level,void* target,int)->int{assert(u==target&&level==1);nativeSkill=skill;nativeOrigin=u;return 1;};
 player.mode=1;player.stats[6]=1000;player.y=16;Last=305;GuideEcho(Effects[0]);assert(visuals.back().targetY==16&&Effects[0].flightY>10&&Effects[0].at<=375);player.y=10;Last=300;
 visuals.clear();Effects.clear();attacker.kind=Kind::HighTemplar;Act(attacker,&host,&player);assert(visuals.empty()&&nativeSkill==storm_cloudVisualSkill&&nativeOrigin==&player);assert(Effects[0].damage==SpellDamage(host.stats[12]));assert(Effects[0].pulses==4&&Effects[0].at==320&&Effects[0].until==400&&Cooldown(attacker.kind)==200);
 visuals.clear();Line(&host,&player,40,0);assert(!visuals.empty());for(auto& v:visuals)assert(v.missile==FX::spines);
 visuals.clear();Line(&host,&player,40,1);assert(visuals.size()==1&&visuals[0].missile==FX::beam_f&&visuals[0].x==10&&visuals[0].targetX==4);
 visuals.clear();Effects.clear();attacker.kind=Kind::Infestor;Act(attacker,&host,&player);assert(visuals.empty()&&nativeSkill==fungalVisualSkill&&nativeOrigin==&player&&Effects[0].pulses==3);
 puts("PASS attack visuals: moving Disruptor origin and flight, storm duration/cooldown/pulses, spike and beam IDs, fungal cloud.");

 Effects.clear();player.mode=1;player.stats[6]=1000;host.cls=Classes[int(Kind::Archon)];value=25600;std::memcpy(packet+0x134,&value,4);MonsterRuntime::Depth=0;Incoming(game,&host,&player,packet);assert(Effects.size()==1&&Effects[0].damage==50&&Effects[0].exclude==Key(&player));MonsterRuntime::Depth=1;Incoming(game,&host,&player,packet);assert(Effects.size()==1);MonsterRuntime::Depth=0;
 puts("PASS Archon melee splash excludes primary victim and cannot recurse from area damage");
 // A second opponent intersecting the flight path detonates the projectile too.
 Children.clear();Effects.clear();Actors={};Corpses.clear();host.mode=1;player.mode=1;player.x=30;player.y=10;protoss.type=0;protoss.mode=1;protoss.x=11;protoss.y=10;protoss.stats[6]=1000;
 void* blocker=&protoss;std::memcpy(game+0x2230+8*(protoss.id&127),&blocker,8);Last=350;
 Effect flight;flight.owner=Key(&host);flight.kind=Kind::Disruptor;flight.target=Key(&player);flight.flightX=10;flight.flightY=10;flight.at=425;GuideEcho(flight);assert(flight.at==355&&flight.x==11);
 std::memset(game+0x2230,0,1024);protoss.type=1;Effects.clear();visuals.clear();flight.at=400;flight.x=14;flight.y=12;flight.damage=0;Effects.push_back(flight);
 ::Frame(400);Tick(game);assert(Effects.empty());assert(std::count_if(visuals.begin(),visuals.end(),[](auto& v){return v.missile==FX::detonation&&v.x==14&&v.y==12;})==1);
 visuals.clear();::Frame(405);Tick(game);assert(visuals.empty());
 puts("PASS Disruptor contact with another target, expiry explosion at final position, exactly one detonation");
 // Passive Sentry aura: exact reduction, range, death, and no activation window.
 Actors={};host.cls=Classes[int(Kind::Sentry)];host.mode=1;host.x=10;host.y=10;locust.x=12;locust.y=10;locust.mode=1;Track(&host);
 auto incoming=[&](){int n=10000;std::memcpy(packet+0x134,&n,4);std::memcpy(packet+0x18,&n,4);Incoming(game,&player,&locust,packet);std::memcpy(&n,packet+0x134,4);return n;};
 assert(incoming()==6700);locust.x=40;assert(incoming()==6700);locust.x=41;assert(incoming()==10000);locust.x=12;host.mode=12;assert(incoming()==10000);host.mode=1;
 Effects.clear();visuals.clear();Last=405;attacker.kind=Kind::Colossus;Act(attacker,&host,&player);assert(Effects.size()==1&&Effects[0].at==425&&Effects[0].until==475&&Effects[0].pulses==2);
 assert(Effects[0].damage==SpellDamage(host.stats[12])&&Effects[0].sweepY==1);
 assert(visuals.back().targetY==12);
 for(unsigned t:{410u,415u,420u}){::Frame(t);Tick(game);}
 assert(visuals.size()==4&&visuals.back().targetY==8);
 ::Frame(425);Tick(game);assert(std::count_if(visuals.begin(),visuals.end(),[](auto& v){return v.missile==FX::firewall&&v.range==50;})==5);
 visuals.clear();::Frame(450);Tick(game);assert(visuals.empty());::Frame(475);Tick(game);assert(Effects.empty());
 puts("PASS passive Sentry 33% reduction/range/death and Colossus delayed two-second firewall");
 assert(ScaledCooldown(200,0)==200&&ScaledCooldown(200,100)==100&&ScaledCooldown(200,200)==67&&ScaledCooldown(200,-50)==200);
 Actors={};Effects.clear();host.cls=1780;host.mode=1;player.mode=1;player.stats[6]=1000;value=25600;std::memcpy(packet+0x134,&value,4);Incoming(game,&host,&player,packet);assert(Effects.size()==1&&Effects[0].kind==Kind::Ultralisk&&Effects[0].damage==100&&Effects[0].exclude==Key(&player));
 MonsterRuntime::Depth=1;Incoming(game,&host,&player,packet);assert(Effects.size()==1);MonsterRuntime::Depth=0;
 Amazon::Relocate=[](void*,void* u,void*,int x,int y,int,int){static_cast<Unit*>(u)->x=x;static_cast<Unit*>(u)->y=y;};
 host.x=10;host.y=10;player.x=20;player.y=10;attacker.kind=Kind::Stalker;Act(attacker,&host,&player);assert(host.x==3&&host.y==10);
 attacker.kind=Kind::DarkTemplar;Act(attacker,&host,&player);assert(host.x==18&&host.y==10&&attacker.revealUntil==Last+50);Amazon::Relocate=nullptr;
 for(int diff=0;diff<3;++diff){static_cast<unsigned char*>(game)[0x104]=static_cast<unsigned char>(diff);host.stats[12]=80;int dmg=ReferenceDamage(&host,false);assert(dmg>=RavagerDamage[diff][0]&&dmg<=RavagerDamage[diff][1]);dmg=ReferenceDamage(&host,true);int base=League::LevelCurve[diff][80][1];assert(dmg>=base*10&&dmg<=(base*150/100)*10);}
 static_cast<unsigned char*>(game)[0x104]=0;
 puts("PASS FCR cooldown formula, full Ultralisk splash without recursion, opposite blink directions, native damage reference ranges.");
 // Native death cleanup must wait for the death animation and remove the client-room object too.
 Children.clear();Effects.clear();Actors={};Corpses.clear();host.cls=1780;host.mode=12;void* dead=&host;std::memcpy(game+0x2630+8*(host.id&127),&dead,8);static int deleted=0,roomDeleted=0;
 Barbarian::RoomDelete=[](void*,unsigned type,unsigned id){assert(type==1&&id==host.id);++roomDeleted;};
 Barbarian::DeleteUnit=[](void*,void* u){assert(u==&host);++deleted;void* empty=nullptr;std::memcpy(game+0x2630+8*(host.id&127),&empty,8);};
 ::Frame(500);Tick(game);assert(Corpses.size()==1&&deleted==0);::Frame(570);Tick(game);assert(deleted==0);::Frame(575);Tick(game);assert(deleted==1&&roomDeleted==1&&Corpses.empty());
 puts("PASS native corpse cleanup: original SC2 roster included, three-second delay, client-room removal and no early deletion.");

}
