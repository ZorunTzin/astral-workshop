// Standalone MSVC integration test. Reuse the native layout stubs and the
// production include order from the aura test, including the missile hook.
#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main
#include <memory>

#undef assert
#define assert(x) do{if(!(x)){std::printf("FAIL line %d at frame %u: %s\n",__LINE__,Ramp::Frame(game),#x);std::exit(1);}}while(0)

namespace TitanTests {
using namespace Titan;
auto& s=Titan::state;
std::vector<std::unique_ptr<Unit>> units;
std::vector<unsigned> cues,drops;
unsigned now=0,warnings=0,deaths=0;
bool denySpawn=false,deathFirst=false;
Unit* pet=nullptr;
Unit shot;
Pulse::Params params{};

void place(Unit& u,Point pt){u.x=pt.x;u.y=pt.y;}
void restore(){
 player.mode=1;
 player.stats[6]=player.stats[7]=100000*256;
}
void* __fastcall lookup(void*,int type,unsigned id){
 if(type==0&&id==player.id)return &player;
 if(type==1)for(auto& u:units)if(u->id==id)return u.get();
 return nullptr;
}
Unit* boss(){return static_cast<Unit*>(lookup(game,1,s.boss));}
Unit* add(unsigned cls,Point pt=Titan::center){
 assert(units.size()<128);
 auto* v=units.emplace_back(std::make_unique<Unit>()).get();
 v->id=100+unsigned(units.size());v->type=1;v->cls=cls;
 v->room=player.room;place(*v,pt);
 v->stats[6]=v->stats[7]=1000*256;
 std::memcpy(game+0x2630+(units.size()-1)*8,&v,8);
 return v;
}
bool roll(void* v){
 return Titan::loot(game,v,&player,6001,0,0,0,0,0,0);
}
void bind(){
 SC2League::Game=SC2Ground::Game=MonsterRuntime::Game=WC3::Game=League::Game=game;
 Ramp::GetUnit=GetUnit;Ramp::SetUnit=SetUnit;
 Curses::X=[](void* v){return static_cast<Unit*>(v)->x;};
 Curses::Y=[](void* v){return static_cast<Unit*>(v)->y;};
 Curses::Find=lookup;
 Curses::Owner=[](void*,void* v)->void*{return v==pet?&player:nullptr;};
 SoulHarvest::Room=[](void* v){return reinterpret_cast<void*>(uintptr_t(static_cast<Unit*>(v)->room));};
 Arena::Level=[](const void* v) noexcept{return static_cast<const Unit*>(v)->room;};
 League::RoomAt=[](void* r,int,int){return r;};
 League::RoomArea=[](const void* r) noexcept{return int(reinterpret_cast<uintptr_t>(r));};
 MonsterRuntime::Spawn=[](void*,void*,int x,int y,int cls,int,int,unsigned short)->void*{
  return denySpawn?nullptr:add(cls,{x,y});
 };
 Arena::SealPortal::Original=[](void*,void*,void*,int,int,int,void**,int,int){return 1;};
 Amazon::Relocate=[](void*,void* v,void*,int x,int y,int,int){place(*static_cast<Unit*>(v),{x,y});};
 Amazon::OriginalHit=[](void*,void*,void*,int){return 1;};
 cue=[](unsigned n){cues.push_back(n);};
 Domain::warn=[](){++warnings;};
 MonsterRuntime::OriginalDrop=[](void*,void*,void*,unsigned short tc,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)->uintptr_t{
  drops.push_back(tc);return 1;
 };
 Curses::OriginalDamage=[](void* g,void* a,void* v,void* packet){
  assert(g==game&&Curses::ProcDepth&&Domain::activeBurn==packet);
  assert(static_cast<unsigned char*>(packet)[4]==3);
  assert(Barbarian::ReadDamage(packet,0x134)==GetUnit(v,6,0));
  assert(Barbarian::ReadDamage(packet,0x20)==GetUnit(v,6,0));
  ++deaths;SetUnit(v,6,0,0);
  if(Titan::actor(v)){
   assert(v==boss()&&a==&player&&s.victory&&!s.hp&&!s.failed);
   if(deathFirst)Titan::death(g,s.boss,Boss);
   assert(roll(v));
   if(!deathFirst)Titan::death(g,s.boss,Boss);
  }
 };
}
void fresh(int area=Area){
 std::memset(game,0,sizeof game);units.clear();cues.clear();drops.clear();
 pet=nullptr;denySpawn=false;deaths=warnings=now=0;
 player={};player.room=area;restore();place(player,center);
 void* p=&player;std::memcpy(game+0x2230,&p,8);
 shot={};shot.type=3;shot.id=1000;shot.cls=Purge::Missile;
 params={};params.owner=&player;params.missile=Purge::Missile;params.skill=507;
 Purge::session=nullptr;Domain::f={};s={};playerCasts.clear();
 Arena::SealPortal::Reset(game,0);Titan::present();
}
void step(){
 Frame(++now);
 WC3::Last=SC2Ground::Last=now;Domain::reset(game,now);
 Titan::frame(game);Purge::frame(game);
 assert(!Domain::activeBurn&&!Curses::ProcDepth);
}
void until(unsigned n){
 assert(now<=n);while(now<n)step();
}
void fire(void* v){
 ++shot.id;
 assert(Purge::filter(game,&params));Purge::created(game,&params,&shot);
 assert(!Purge::filter(game,&params));
 assert(Amazon::MissileHit(game,&shot,v,0)==1);
}
unsigned count(Effect kind){
 return unsigned(std::count_if(display.shapes.begin(),display.shapes.end(),[&](const Shape& m){return m.kind==kind;}));
}
void start(){
 fresh();step();assert(boss()&&s.start==now+75);
 s.freeAt=s.start+duration+1;
 until(s.start);
}
void immunity(void* v){
 alignas(8) unsigned char packet[0x180]{};
 int amount=11111;packet[4]=3;
 std::memcpy(packet+0x134,&amount,4);
 Titan::incoming(&player,v,packet);
 assert(!(packet[4]&2)&&!Barbarian::ReadDamage(packet,0x134));
 packet[4]=3;std::memcpy(packet+0x134,&amount,4);
 Titan::incoming(v,&player,packet);
 assert(!(packet[4]&2)&&!Barbarian::ReadDamage(packet,0x134));
}

void opening(){
 fresh(1);
 auto portal=[](int area){return Arena::SealPortal::Open(game,&player,nullptr,0,0,area,nullptr,60,1);};
 assert(!portal(Area));player.room=109;assert(portal(Area));
 player.room=Area;denySpawn=true;step();
 assert(!s.phase&&!display.hud&&cues.empty()&&!Arena::SealPortal::TitanLocked);
 denySpawn=false;step();
 auto* b=boss();
 assert(b&&b->stats[6]==170000*256&&s.phase==1&&s.start==now+75);
 assert(display.hud&&display.introLeft==75&&display.hp==fullLife&&cues.size()==1);
 assert(Arena::SealPortal::TitanLocked&&!portal(109));
 immunity(b);assert(roll(b)&&drops.empty());
 fire(b);until(s.start-1);
 assert(!s.vulnerable(now)&&!s.cast.warning&&display.introLeft==1);
 assert(!Titan::purgeTick(game,&player,b,1)&&s.hp==fullLife);
 step();assert(s.vulnerable(now)&&!display.introLeft&&s.hp==fullLife);
 assert(!Titan::impact(game,player.id+1,b));
 assert(Titan::purgeTick(game,&player,b,200)&&b->stats[6]==fullLife-200*256);
 immunity(b);player.x=center.x+70;b->y=center.y-70;step();
 assert(inside(pos(&player),center,51)&&inside(pos(b),center,51));
 player.mode=17;step();
 assert(!s.phase&&!display.hud&&!Arena::SealPortal::TitanLocked&&drops.empty());
 until(now+3);assert(cues.size()==2&&cues.back()==6);
 restore();step();
 assert(boss()!=b&&s.hp==fullLife&&display.introLeft==75);
 until(s.start);assert(!Titan::impact(game,player.id,b)&&!Titan::purgeTick(game,&player,b,200));
 player.room=109;step();assert(!s.phase&&!display.hud&&cues.size()==3&&cues.back()==1);
}

void deadline(){
 fresh();step();auto* b=boss();
 pet=add(1);auto* neutral=add(2);
 unsigned seen=0,end=s.start+duration;
 while(now<end-1){
  restore();place(player,{b->x+2,b->y});pet->stats[6]=pet->stats[7]=player.stats[6];
  place(*pet,{b->x,b->y+1});
  step();
  const unsigned passed=now<s.start?0:now-s.start;
  assert(display.hud&&display.elapsed==passed&&s.phase==1+int(passed/900));
  assert(cues.size()==unsigned(s.phase)&&cues.back()==unsigned(s.phase));
  if(s.cast.warning){
   assert(s.cast.kind<=Power+s.phase-1);
   seen|=1u<<s.cast.kind;
  }
 }
 assert(seen==127&&warnings&&s.vulnerable(now)&&!s.vulnerable(end));
 restore();pet->stats[6]=pet->stats[7];fire(b);
 step();
 assert(now==end&&s.failed&&!s.victory&&!s.paid&&s.phase==6&&s.hp==fullLife);
 assert(cues.size()==6&&cues.back()==6&&count(Snap)==1&&display.elapsed==4500);
 assert(!player.stats[6]&&!pet->stats[6]&&neutral->stats[6]&&drops.empty());
 assert(!s.rewind&&!s.drain&&s.pending.empty()&&!s.cast.warning);
 assert(!Arena::SealPortal::TitanLocked&&roll(b)&&drops.empty());
 until(end+29);assert(display.hud&&count(Snap)==1);
 step();assert(!s.phase&&!display.hud&&cues.size()==6&&cues.back()==6);
 restore();step();assert(s.phase==1&&boss()!=b&&s.hp==fullLife);
}
// Suppress the autonomous rotation only in focused scenario tests. The
// preceding 180-second test always runs the real rotation on every frame.
void quiet(unsigned end){
 assert(now<=end);
 while(now<end){s.freeAt=end+1;step();}
}
void missingActor(){
 start();auto* b=boss();
 until(s.start+duration-3);
 // Room streams out just as the countdown expires.
 b->room=109;denySpawn=true;pet=add(SC2Items::PrimalZerglingClass);
 until(s.start+duration);
 assert(s.failed&&s.hp==fullLife&&!player.stats[6]&&!pet->stats[6]&&deaths==2);
 assert(cues.size()==6&&cues.back()==6&&count(Snap)==1&&drops.empty());
 Titan::frame(game);step();
 assert(deaths==2&&cues.size()==6);
 // Re-enter while the 30-frame effect is still on screen.
 denySpawn=false;restore();step();
 assert(s.phase==1&&cues.size()==7&&cues.back()==1&&!s.failed&&!count(Snap));
 assert(boss()!=b&&deaths==2&&s.start==now+75&&s.hp==fullLife);
}
void mirrors(){
 start();auto* b=boss();
 Titan::windup(b,&player,Reality);quiet(s.cast.end);
 assert(s.echoes[0].id&&s.echoes[1].id&&s.echoes[0].id!=s.echoes[1].id);
 auto* first=Titan::find(s.echoes[0].id,Echo);
 auto* other=Titan::find(s.echoes[1].id,Echo);
 assert(first&&other&&s.echoes[1].expires==now+150);
 immunity(first);place(player,pos(first));
 fire(first);assert(s.pending.size()==1&&s.pending[0].kind==Shatter&&!s.echoes[0].id);
 assert(!Titan::impact(game,player.id,first)&&s.pending.size()==1);
 assert(!Titan::purgeTick(game,&player,first,200)&&roll(first)&&drops.empty());
 // Same bolt cannot pass through an echo into the real boss.
 assert(Amazon::MissileHit(game,&shot,b,0)==1);
 assert(s.pending[0].r==13.5f&&s.pending[0].end==now+14);
 quiet(now+13);assert(player.stats[6]==player.stats[7]&&count(Shatter)==1);
 quiet(now+1);assert(s.pending.empty()&&player.stats[6]==45000*256);
 quiet(s.echoes[1].expires);
 assert(!s.echoes[1].id&&s.pending.empty()&&s.hp==fullLife);
 assert(!Titan::impact(game,player.id,other)&&s.pending.empty());
}
void interrupt(){
 start();auto* b=boss();
 Titan::windup(b,&player,Time);quiet(s.cast.end-1);
 fire(b);
 assert(!s.cast.warning&&!s.rewind&&s.freeAt==now+14);
 const auto hit=now;
 quiet(hit+1);assert(s.hp==fullLife-200*256&&count(Disrupt)==1);
 // Burn already in flight must not interrupt a later spell.
 quiet(hit+14);Titan::windup(b,&player,Crush);quiet(s.cast.end);
 assert(player.stats[6]==85600*256&&s.hp==fullLife-33*200*256);
 quiet(hit+50);assert(!s.rewind&&s.hp==fullLife-10000*256);
}
void rewind(){
 start();auto* b=boss();
 assert(Titan::purgeTick(game,&player,b,31000));int saved=s.hp;
 place(player,{center.x+10,center.y});
 Titan::windup(b,&player,Time);quiet(s.cast.end);
 assert(s.saved==saved&&s.rewind==now+100&&count(Time)==1);
 auto anchor=pos(&player);place(player,{center.x-14,center.y+5});
 // Once the cast has committed, a later collision deals damage but
 // cannot prevent the position and the actual boss HP being restored.
 fire(b);quiet(s.rewind-1);
 assert(!inside(pos(&player),anchor,1)&&s.hp==saved-10000*256);
 assert(count(Time)==1&&s.rewind&&s.pending.empty());
 for(auto& m:display.shapes)if(m.kind==Time)assert(!m.warning&&m.inner==float(saved));
 quiet(now+1);
 assert(!s.rewind&&s.hp==saved&&b->stats[6]==saved&&display.hp==saved);
 assert(inside(pos(&player),anchor,0)&&count(Rift)==1&&!count(Time));
 assert(s.pending.size()==1&&s.pending[0].end==now+18&&s.pending[0].r==12);
 assert(Titan::impact(game,player.id,b)&&s.pending.size()==1);
 quiet(now+17);assert(player.stats[6]==player.stats[7]);
 quiet(now+1);assert(s.pending.empty()&&player.stats[6]==15000*256);
 quiet(now+10);assert(player.stats[6]==15000*256);
}
void spells(){
 start();auto* b=boss();
 pet=add(2);pet->stats[6]=pet->stats[7]=50000*256;
 place(player,{center.x+10,center.y});
 Titan::windup(b,&player,Power);
 auto mark=s.cast;
 assert(contains(mark,{center.x+60,center.y})&&!contains(mark,{center.x+61,center.y}));
 assert(contains(mark,{center.x,center.y+20})&&!contains(mark,{center.x+3,center.y+20}));
 assert(contains(mark,{center.x-10,center.y+17})&&contains(mark,{center.x-10,center.y-17}));
 quiet(mark.end);
 assert(player.stats[6]==24000*256&&pet->stats[6]==11500*256);
 restore();pet->room=109;
 Titan::windup(b,&player,Shard);
 assert(contains(s.cast,{center.x+30,center.y+3})&&!contains(s.cast,{center.x+30,center.y+4}));
 player.y+=4;quiet(s.cast.end);assert(player.stats[6]==player.stats[7]);
 Titan::windup(b,&player,Space);auto landing=s.cast.to;
 quiet(s.cast.end);assert(inside(pos(b),landing,0)&&player.stats[6]==35000*256);
 restore();Titan::windup(b,&player,Soul);quiet(s.cast.end);
 player.x=b->x+30;player.y=b->y;quiet(now+25);
 assert(s.drain&&player.stats[6]==90000*256&&count(Soul)==1);
 ++player.x;quiet(now+100);assert(!s.drain&&player.stats[6]==90000*256);
}
void exactHits(){
 start();auto* b=boss();
 place(player,{center.x+10,center.y});
 player.stats[6]=player.stats[7]=10000*256;
 player.stats[37]=0;
 Titan::windup(b,&player,Power);
 quiet(s.cast.end-1);assert(player.stats[6]==10000*256);
 quiet(now+1);assert(player.stats[6]==1500*256&&!deaths);
 // Only the flat magic component is affected by resistance.
 player.stats[6]=player.stats[7];player.stats[37]=50;
 Titan::windup(b,&player,Power);quiet(s.cast.end);
 assert(player.stats[6]==2000*256&&!deaths);
 player.stats[6]=player.stats[7];player.stats[41]=100;
 Titan::windup(b,&player,Shard);
 quiet(s.cast.end-1);assert(player.stats[6]==10000*256);
 quiet(now+1);assert(!player.stats[6]&&deaths==1&&!s.failed);
 start();b=boss();
 Titan::windup(b,&player,Space);
 auto t=s.cast.to;
 place(player,{t.x+16,t.y});
 pet=add(2,{t.x+15,t.y});pet->stats[6]=pet->stats[7]=100000*256;
 quiet(now+19);assert(s.cast.warning&&pet->stats[6]==pet->stats[7]);
 quiet(now+1);assert(!s.cast.warning&&inside(pos(b),t,0));
 assert(player.stats[6]==player.stats[7]&&pet->stats[6]==35000*256);
 std::puts("PASS exact Titan hits: 75% + 1000 magic cones (0 and 50 resist), lethal 100% beam, 20-frame teleport with 15-subtile boundary.");
}
void timing(){
 start();auto* b=boss();
 constexpr unsigned cds[]{100,125,125,100,225,200,190};
 constexpr unsigned leads[]{19,22,22,20,18,15,19};
 for(int k=Crush;k<=Time;++k){
  auto kind=Effect(k);Titan::windup(b,&player,kind);
  assert(s.next[k]==now+cds[k]&&s.cast.end==now+leads[k]&&s.cast.kind==kind);
 }
 assert(s.cast.r==12);
 s.phase=5;s.cast={};s.freeAt=now;
 for(auto& n:s.next)n=now-1;
 s.next[Time]=0;
 Titan::actions(b,&player);
 assert(s.cast.kind==Time);
 assert(Titan::impact(game,player.id,b));
 quiet(now+14);s.freeAt=now;Titan::actions(b,&player);
 assert(s.cast.kind==Space&&s.cast.r==15&&s.cast.end==now+20);
 auto t=s.cast.to;
 assert(contains(s.cast,{t.x+15,t.y})&&!contains(s.cast,{t.x+16,t.y}));
 auto normal=Amazon::Relocate;
 static unsigned attempts;
 Amazon::Relocate=[](void*,void* v,void*,int x,int y,int,int){
  if(++attempts>1)place(*static_cast<Unit*>(v),{x,y});
 };
 quiet(s.cast.end);
 assert(attempts==2&&inside(pos(b),t,3)&&!inside(pos(b),t,1));
 assert(player.stats[6]==35000*256);
 Amazon::Relocate=normal;
}
void caster(){
 start();auto* b=boss();
 auto info=Barbarian::ModeInfo;auto change=Barbarian::ModeChange;
 auto target=Assassin::SetTarget;
 static Point goal;
 static int walks,locks;
 Assassin::SetTarget=[](void* v,void* p){assert(v==boss()&&p==&player);++locks;};
 Barbarian::ModeInfo=[](void* v,int mode,void*){assert(v==boss()&&mode==2);};
 Barbarian::ModeChange=[](void*,void* raw,int){
  auto* buf=static_cast<unsigned char*>(raw);
  std::memcpy(&goal.x,buf+0x18,4);std::memcpy(&goal.y,buf+0x1c,4);
  assert(inside(goal,center,49));++walks;return 1;
 };
 auto dispatch=[&](Point a,Point q){
  place(*b,a);place(player,q);s.stepAt=0;walks=0;
  Titan::actions(b,&player);
  assert(walks==1);Titan::actions(b,&player);assert(walks==1);
  return squared(goal,q)-squared(a,q);
 };
 assert(dispatch(center,{center.x+2,center.y})>0);
 assert(dispatch(center,{center.x+45,center.y})<0);
 dispatch(center,{center.x+20,center.y});assert(goal.x==center.x&&goal.y!=center.y);
 // Against the rim he has to break sideways instead of walking out of bounds.
 assert(dispatch({center.x+48,center.y},{center.x+45,center.y})>0);
 assert(goal.y!=center.y&&locks);
 s.stepAt=0;walks=0;s.cast.warning=true;Titan::actions(b,&player);
 s.cast={};s.rewind=now+100;Titan::actions(b,&player);
 assert(walks==0);
 Barbarian::ModeInfo=info;Barbarian::ModeChange=change;Assassin::SetTarget=target;
}
void victory(bool before){
 start();deathFirst=before;auto* b=boss();
 // Full defeat through the actual cooldown, native hit hook and all
 // 850 Purge ticks. No forged boss state or injected fatal packet.
 unsigned first=now;
 for(unsigned i=0;i<17;++i){
  until(first+i*125);
  assert(!s.victory&&!s.paid&&s.hp==(170000-int(i)*10000)*256);
  fire(b);until(now+49);assert(!s.victory&&drops.empty());
  assert(s.hp==(170000-int(i)*10000-9800)*256);
  step();
 }
 assert(s.victory&&s.hp==0&&s.paid&&s.dead&&deaths==1&&!Arena::SealPortal::TitanLocked);
 assert(drops.size()==2&&drops[0]==6001&&drops[1]==6002);
 Titan::death(game,s.boss,Boss);assert(roll(b)&&drops.size()==2);
 assert(!Titan::purgeTick(game,&player,b,200)&&!Titan::impact(game,player.id,b));
 until(first+duration+3);
 assert(!s.failed&&!display.hud&&deaths==1&&drops.size()==2&&cues.back()!=6);
}
void snap(){
 fresh(2);step();
 auto valid=[](Unit* v){return Titan::ordinary(game,v,pos(&player),player.room);};
 auto use=[](){return Titan::cast(game,&player,1);};
 assert(!use()&&cues.empty()&&!deaths);
 for(unsigned cls:{156u,211u,unsigned(Throne::King),unsigned(Boss),unsigned(Echo),9999u}){
  assert(!valid(add(cls)));
 }
 auto* untargetable=add(1);untargetable->stats[172]=1;
 auto* corpse=add(1);corpse->mode=12;
 auto* distant=add(1,{center.x+38,center.y});
 auto* otherArea=add(1);otherArea->room=3;
 pet=add(1);
 assert(!valid(untargetable)&&!valid(corpse)&&!valid(distant)&&!valid(otherArea)&&!valid(pet));
 unsigned char ranks[128]{};auto* flags=ranks;
 auto* elite=add(1);std::memcpy(elite->native,&flags,8);
 for(unsigned rank:{2,4,8,16}){ranks[0x1a]=static_cast<unsigned char>(rank);assert(!valid(elite));}
 assert(!use()&&cues.empty()&&!deaths);
 const auto excluded=units.size();
 for(int i=0;i<10;++i)assert(valid(add(1,{center.x+37-i,center.y})));
 assert(!Titan::cast(game,&player,0));
 unsigned initial=now;
 assert(use()&&deaths==5&&cues.size()==1&&cues[0]==7);
 assert(!use()&&deaths==5&&cues.size()==1);
 for(size_t i=0;i<excluded;++i)assert(units[i]->stats[6]>0);
 assert(playerCasts.at(player.id).ready==initial+1500);
 player.x+=3;step();
 assert(!display.hud&&count(Charm)==1&&display.shapes[0].from.x==center.x);
 until(initial+23);assert(!count(Charm));
 until(initial+1499);assert(!use()&&deaths==5);
 step();assert(use()&&cues.size()==2&&cues.back()==7&&(deaths==7||deaths==8));
 // Same game pointer reused with a younger clock must clear all cooldowns and visuals.
 Frame(1);Titan::frame(game);
 assert(playerCasts.empty()&&!s.phase&&!display.hud&&display.shapes.empty());
 // A single eligible target must have both possible outcomes.
 unsigned kills=0;
 for(unsigned n=1;n<=64;++n){
  fresh(2);Frame(n);auto* single=add(1);
  assert(use()&&cues.size()==1&&cues[0]==7&&deaths<=1);
  kills+=single->stats[6]==0;
 }
 assert(kills>0&&kills<64);
}
void reward(){
 fresh(2);step();
 auto* target=add(1);
 alignas(8) unsigned char packet[0x180]{};
 auto damage=[&](Unit* v){
  packet[4]=1;
  int hit=1000;std::memcpy(packet+0x134,&hit,4);
  Titan::amplify(&player,v,packet);
  return Barbarian::ReadDamage(packet,0x134);
 };
 player.stats[251]=12;
 assert(damage(target)==1120);
 target->stats[6]=1199;player.stats[251]=30;
 assert(damage(target)==1200&&(packet[4]&2));
 assert(damage(add(Boss))==1000&&damage(add(Echo))==1000);
 Domain::activeBurn=packet;assert(damage(target)==1000);Domain::activeBurn=nullptr;
}
}
int main(){
 using namespace TitanTests;
 setbuf(stdout,nullptr);bind();
 opening();deadline();missingActor();
 mirrors();interrupt();rewind();TitanTests::spells();exactHits();timing();caster();
 victory(true);victory(false);
 snap();reward();
 std::puts("PASS Titan: 180 s rotation, wipes, cues, shields, mirrors, Time, Purge, rewards and Snap.");
 return 0;
}
