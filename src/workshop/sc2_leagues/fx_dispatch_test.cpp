// Use the combat test's fake game, stats and units. Exercise simulation -> scene
// snapshots here, separately from any graphics backend or live D2R session.
#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main

namespace {
Unit regent,queen,ling;
void place(Unit& u,Domain::Point p){u.x=p.x;u.y=p.y;}
bool same(Domain::Point a,Domain::Point b){return a.x==b.x&&a.y==b.y;}
void setup(){
 SC2League::Game=SC2Ground::Game=MonsterRuntime::Game=game;
 Ramp::GetUnit=GetUnit;Ramp::SetUnit=SetUnit;
 Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
 Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
 Curses::Find=[](void*,int type,unsigned id)->void*{
  for(auto u:{&player,&regent,&queen,&ling})if(u->type==type&&u->id==id)return u;
  return nullptr;
 };
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Arena::Level=[](const void* u)noexcept{return static_cast<const Unit*>(u)->room;};
 SoulHarvest::Room=[](void* p)->void*{return p;};
 League::RoomAt=[](void* r,int,int)->void*{return r;};
 League::RoomArea=[](const void* r)noexcept{return static_cast<const Unit*>(r)->room;};
 Pulse::OriginalCreate=[](void*,void*)->void*{return nullptr;};
 MonsterRuntime::Spawn=[](void*,void*,int,int,int,int,int,unsigned short)->void*{return nullptr;};
 Amazon::Relocate=[](void*,void* u,void*,int x,int y,int,int){place(*static_cast<Unit*>(u),{x,y});};
 regent.type=queen.type=ling.type=1;
 regent.id=101;queen.id=102;ling.id=103;
 regent.cls=Domain::Boss;queen.cls=Swarm::Queen;ling.cls=Swarm::Ling;
 player.room=regent.room=171;queen.room=ling.room=Swarm::Area;
 for(auto u:{&player,&regent,&queen,&ling})u->stats[6]=u->stats[7]=2000000;
}

void domainEvents(){
 using namespace Domain;
 Point at{cx,cy},dir{-2,3};
 place(regent,at);place(player,at);
 struct Case{Kind kind;bool meteor;int warning,impact;};
 for(auto test:{Case{Wave,false,Sector,Glacier},Case{Burn,true,Countdown,Furnace},Case{Plasma,false,Danger,Pillar},
                Case{Storm,false,Danger,Thunder},Case{Blade,false,Danger,Vortex}}){
  reset(game,100);
  f.prepared=true;f.id=regent.id;f.life=4000000*256;
  f.waveAt=f.next[1]=f.next[4]=f.melee=2000;
  mark(&regent,at,4,0,0,false,test.meteor,test.kind,dir);
  auto due=f.marks.front().due;
  reset(game,due-1);tick(&player);
  assert(sparks.empty()&&display.shapes.size()==1&&display.shapes[0].style==test.warning);
  reset(game,due);tick(&player);
  assert(f.marks.empty()&&display.shapes.size()==1);
  auto fx=display.shapes[0];
  assert(fx.style==test.impact&&same(fx.at,at)&&fx.radius==4&&fx.start==due&&fx.end>due);
  if(test.kind==Wave)assert(same(fx.dir,dir));
  reset(game,fx.end);tick(&player);
  assert(display.shapes.empty()&&sparks.empty());
 }
 auto start=f.last;
 mark(&regent,at,2.5f,25,52,true);
 reset(game,start+25);tick(&player);
 assert(f.rifts.size()==1&&std::any_of(display.shapes.begin(),display.shapes.end(),[](auto& s){
  return s.style==Rift&&s.radius==2.5f;
 }));
 reset(game,start+275);tick(&player);
 assert(display.shapes.size()==1&&display.shapes[0].style==1&&display.shapes[0].radius==3.75f);
 reset(game,1);assert(display.shapes.empty()&&f.rifts.empty());
}

void swarmEvents(){
 using namespace Swarm;
 player.room=Area;
 auto start=[](){
  h=Hive{};h.arena=true;h.paused=false;h.game=game;h.boss=queen.id;
  h.n=h.last=h.attack=100;h.stage=2000;
  player.stats[6]=player.stats[7];place(player,center);place(queen,center);
 };
 auto check=[](Type kind,size_t count=1){
  snapshot(pos(&player));
  assert(display.impacts.size()==count);
  for(auto& fx:display.impacts)assert(fx.kind==kind&&fx.start==h.n&&fx.end>h.n);
 };
 int rotation=0;
 for(auto kind:{Spike,Charge,Barrage,Nova}){
  start();h.rotation=rotation++;
  special(&queen,&player);
  auto marks=h.marks;
  assert(marks.size()==(kind==Barrage?8u:1u)&&marks[0].kind==kind);
  h.n=marks[0].end-1;detonate(&queen,&player);snapshot(center);
  assert(display.impacts.empty()&&display.shapes.size()==marks.size());
  ++h.n;detonate(&queen,&player);check(kind,marks.size());
  assert(h.marks.empty());
  for(auto& m:marks)assert(std::any_of(display.impacts.begin(),display.impacts.end(),[&](auto& fx){
   return same(m.from,fx.from)&&same(m.to,fx.to)&&m.radius==fx.radius;
  }));
  // Eight spokes overlapping at the hub deal just one hit.
  if(kind==Barrage)assert(player.stats[6]==2000000-1000000-450*256);
  auto hp=player.stats[6];
  h.n=display.impacts.front().end;detonate(&queen,&player);snapshot(center);
  assert(display.impacts.empty()&&hp==player.stats[6]);
 }

 // A lethal first hit cannot truncate the other seven visual spokes.
 start();h.rotation=2;special(&queen,&player);
 player.stats[6]=1;
 Curses::OriginalDamage=[](void*,void*,void* victim,void*){SetUnit(victim,6,0,0);};
 h.n=h.marks.front().end;detonate(&queen,&player);check(Barrage,8);
 assert(!player.stats[6]);Curses::OriginalDamage=nullptr;

 start();
 auto dst=offset(center,20,0);
 ringAttack(Storm,center,dst,5,250);ringAttack(Blood,dst,{},5,250);
 h.n+=125;detonate(&queen,&player);snapshot(center);
 assert(display.impacts.empty()&&display.shapes.size()==2);
 assert(same(display.shapes[0].from,offset(center,10,0))&&same(display.shapes[1].from,dst));
 h.n+=125;detonate(&queen,&player);snapshot(center);assert(display.shapes.empty());

 start();h.infect=h.n+125;
 place(player,offset(center,17,0));infection(&queen,&player);snapshot(center);
 assert(!h.infect&&display.impacts.empty());
 clearActions();place(player,center);h.infect=h.n+125;
 h.n=h.infect-1;infection(&queen,&player);snapshot(center);
 assert(display.infection&&display.impacts.empty());
 ++h.n;infection(&queen,&player);check(Infection);
 assert(!display.infection&&same(display.impacts[0].from,center));

 start();place(ling,offset(center,3,0));h.army.push_back({ling.id,Ling,false,true});
 consume(&queen,&player);h.n=h.absorb-10;consume(&queen,&player);snapshot(center);
 assert(display.impacts.empty()&&display.shapes.size()==1&&display.shapes[0].kind==Absorb);
 assert(same(display.shapes[0].from,pos(&ling))&&same(display.shapes[0].to,center));
 h.n=h.absorb;detonate(&queen,&player);consume(&queen,&player);check(Absorb);
 assert(!h.absorb&&h.army.empty()&&h.evo.points==1);

 start();apocalypse(&queen,&player);
 place(player,h.shelters[0]);h.n=h.apoc-1;apocalypse(&queen,&player);snapshot(pos(&player));
 assert(display.impacts.empty()&&display.apocalypse&&display.shapes.size()==4);
 ++h.n;apocalypse(&queen,&player);check(Apocalypse);
 for(int i=0;i<3;i++)assert(same(display.shelters[i],h.shelters[i]));
 assert(!display.apocalypse&&display.shapes.empty()&&h.evo.points==0);
 clearActions();snapshot(center);assert(h.impacts.empty()&&display.impacts.empty());
}
}

int main(){
 setup();domainEvents();swarmEvents();
 std::puts("PASS: 15 boss effects, warning handoff, impact geometry, moving hazards, overlap damage, expiry and reset.");
 return 0;
}
