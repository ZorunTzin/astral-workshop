// Included inside Swarm. Time advances in simulation frames, never in the render callback.
inline void clearActions(){
 h.marks.clear();h.impacts.clear();h.bloodUntil.clear();h.spikes=h.salvos=0;
 h.novaUntil=h.absorb=h.infect=h.apoc=0;h.rest=h.exposed=0;
}
inline void chambers(int start,int count){
 for(int i=start;i<start+count;++i)
  h.pods.push_back({offset(center,22,tau*(i%3)/3+(i>=3?tau/6:0)),Pod});
}
inline void move(void* u,Point q){
 auto* room=League::RoomAt(SoulHarvest::Room(u),q.x,q.y);
 if(clear(q)&&room&&League::RoomArea(room)==Area&&inArena(q))SC2Ground::Relocate(u,q.x,q.y);
}
inline void cancelPod(Anchor& a){
 if(!a.dead){
  a.dead=true;if(a.id)dismiss({a.id,a.cls});
 }
}
inline void phases(void* b,void* p){
 if(h.incubating){
  if(!h.incubate){
   clearActions();h.stage=h.n+wavePeriod;h.nextUltra=h.n;
   h.incubate=h.n+750;chambers(0,3);
   SC2Ground::State(b,CocoonState,true);
  }
  if(!inside(pos(b),center,2))move(b,center);
  populate(p,h.pods);
  if(h.n<h.incubate&&h.totalPods())return;
  int missed=h.totalPods();
  h.evo.failed+=missed;h.evo.heal(15*missed);
  for(auto& site:h.pods)cancelPod(site);
  h.incubating=false;h.incubate=0;h.attack=h.n+40;h.consume=h.n+500;
  h.rotation=0;SC2Ground::State(b,CocoonState,false);
 }
 if(h.pendingFinal&&!h.apoc){
  auto exposed=h.exposed;
  clearActions();h.pendingFinal=false;h.final=true;
  h.exposed=h.rest=exposed;
  chambers(3,3);h.attack=std::max(h.n+40,h.rest+10);
 }
}
inline void ringAttack(Type kind,Point from,Point to,float size,unsigned duration,int series=0){
 h.marks.push_back({kind,from,to,size,h.n,h.n+duration,series});
}
inline void signal(){if(Domain::warn)Domain::warn();}
inline void burst(Point at,float size){ringAttack(Blast,at,{},size,10);}
template<class F> inline void arenaTargets(void* player,F fn){
 // The approach and arena share a level. Pets waiting at the gate are safe.
 Domain::forTargets(h.game,player,Area,[&](void* v){if(inArena(pos(v)))fn(v);});
}
inline void strike(void* b,void* p,int pct,int flat,Domain::Kind kind,bool fatal=false){
 if(!MonsterRuntime::Living(p)||h.lethal||!b)return;
 if(h.n<h.rage)flat=flat*(100+5*h.stacks)/100;
 Domain::Mark m{pos(p),h.last,1,float(pct),flat,false,fatal,kind};
 bool feedsQueen=Curses::Player(p);
 Domain::hurt(b,MonsterRuntime::Key(p),m,true);
 if(feedsQueen)h.evo.gain(5);
}
inline unsigned stormRefresh(const Shape& m,unsigned now){
 // The initial cloud is emitted by special(). Overlap later clouds by four frames.
 return now>m.start&&now<m.end&&(now-m.start)%10==0?std::min(14u,m.end-now):0;
}
inline void impact(Shape m,unsigned frames){
 m.start=h.n;m.end=h.n+frames;
 h.impacts.push_back(m);
}
inline void detonate(void* b,void* p){
 std::vector<Shape> ready;
 for(auto& m:h.marks){
  if(m.kind==Blood){
   if(h.n<m.end)ready.push_back(m);
  }else if(m.kind==Storm){
   if(auto duration=stormRefresh(m,h.n)){
    auto q=stormPoint(m,h.n);
    SC2Ground::Visual(b,FX::storm_cloud,q.x,q.y,duration);
   }
   if(h.n<m.end&&(h.n-m.start)%25==0){
    auto tick=m;tick.from=stormPoint(m,h.n);
    ready.push_back(tick);
   }
  }else if(h.n>=m.end&&m.kind!=Blast&&m.kind!=Absorb){
   // Capture all eight lanes, even if an earlier spoke ends the fight.
   impact(m,m.kind==Nova?31:m.kind==Spike?19:m.kind==Charge?18:15);
   ready.push_back(m);
  }
 }
 h.marks.erase(std::remove_if(h.marks.begin(),h.marks.end(),[](auto& m){return m.end<=h.n;}),h.marks.end());
 for(auto i=h.bloodUntil.begin();i!=h.bloodUntil.end();){
  if(i->second<=h.n)i=h.bloodUntil.erase(i);else ++i;
 }
 if(ready.empty())return;
 // Resolve the cast once, even if it hits a whole party or nobody.
 bool charged=false;
 for(auto& m:ready){
  switch(m.kind){
   case Spike:
    SC2Ground::Visual(b,FX::spines,m.from.x,m.from.y,12);break;
   case Charge:
    SC2Ground::DirectedVisual(b,FX::needle,m.from.x,m.from.y,m.to.x,m.to.y,8);
    move(b,m.to);charged=true;break;
   case Barrage:
    SC2Ground::DirectedVisual(b,FX::spines,m.from.x,m.from.y,m.to.x,m.to.y,10);break;
   case Storm:
    SC2Ground::Visual(b,FX::storm_bolt,m.from.x,m.from.y,10);break;
   default:break;
  }
 }
 arenaTargets(p,[&](void* v){
  const auto target=pos(v);
  const auto key=MonsterRuntime::Key(v);
  // Overlaps share a hit per victim. Blood starts on that victim's first contact.
  bool hitBarrage=false,hitStorm=false;
  for(auto& m:ready){
   if(!m.hit(target))continue;
   if(h.lethal||MonsterRuntime::Find(key)!=v||!MonsterRuntime::Living(v))return;
   switch(m.kind){
    case Nova:strike(b,v,100,0,Domain::Burn,true);break;
    case Spike:
     strike(b,v,65,620,Domain::Physical);
     if(MonsterRuntime::Find(key)==v&&MonsterRuntime::Living(v)){
      double angle=std::atan2(double(target.y-m.from.y),double(target.x-m.from.x));
      move(v,safe(offset(target,3,angle),true));
     }
     break;
    case Charge:strike(b,v,100,800,Domain::Physical);break;
    case Barrage:
     if(!hitBarrage){strike(b,v,50,450,Domain::Physical);hitBarrage=true;}break;
    case Storm:
     if(!hitStorm){strike(b,v,25,320,Domain::Storm);hitStorm=true;}break;
    case Blood:
     if(h.bloodUntil.emplace(key,h.n+25).second)strike(b,v,15,160,Domain::Burn);
     break;
    default:break;
   }
  }
 });
 if(charged)h.rest=h.n+50;
}
inline void consume(void* b,void* p){
 if(!h.absorb){
  h.absorb=h.n+75;h.consume=h.n+500;
  SC2Ground::Animate(b,p);
 }
 auto at=pos(b);
 for(auto i=h.army.begin();i!=h.army.end();){
  auto* u=living(i->id,i->cls);
  if(!u||i->permanent||!inArena(pos(u))){++i;continue;}
  auto from=pos(u);
  if(h.n<h.absorb){
   if((h.absorb-h.n)%10==0){
    ringAttack(Absorb,from,at,0,10);
    if(!inside(from,at,6))Goblins::Move(h.game,u,2,at.x,at.y);
   }
   ++i;continue;
  }
  dismiss(*i);i=h.army.erase(i);h.evo.gain(1);h.evo.heal(2);++h.stacks;h.rage=h.n+250;
 }
 if(h.n>=h.absorb){h.absorb=0;h.attack=h.n+35;impact({Absorb,at,{},9},21);}
}
inline void apocalypse(void* b,void* p){
 if(!h.apoc){
  clearActions();h.apoc=h.n+88;h.apocUsed=true;h.stage=h.n+wavePeriod;
  move(b,center);signal();
  // One reachable shelter towards the player, two randomized flanks.
  auto q=pos(p);
  double a=std::atan2(double(q.y-center.y),double(q.x-center.x))+(int(roll(21))-10)*.012;
  for(int i=0;i<3;i++){
   int r=i?19+roll(17):std::clamp(int(std::sqrt(double(dist(center,q))))-6,13,56);
   auto pt=safe(offset(center,r,a+tau*i/3),true);
   h.shelters[i]=pt;
   SC2Ground::Visual(b,FX::shield,pt.x,pt.y,88);
  }
 }
 if(h.n<h.apoc){if(!inside(pos(b),center,2))move(b,center);return;}
 impact({Apocalypse,center,{},104},38);
 h.apoc=0;h.exposed=h.rest=h.n+100;h.attack=h.rest+10;
 for(auto i=h.army.begin();i!=h.army.end();){
  auto* u=living(i->id,i->cls);
  if(!i->permanent&&u&&inArena(pos(u))&&!h.sheltered(pos(u))){
   dismiss(*i);i=h.army.erase(i);
  }else ++i;
 }
 for(int i=0;i<12;++i){
  auto q=offset(center,20,tau*i/12);SC2Ground::Visual(b,1164,q.x,q.y,15);
 }
 arenaTargets(p,[&](void* v){
  if(!h.sheltered(pos(v)))strike(b,v,100,0,Domain::Burn,true);
 });
}
inline void special(void* b,void* p){
 auto target=pos(p),at=pos(b);
 if(h.spikes||h.salvos){
  if(h.n<h.volley)return;
  if(h.spikes){
   ringAttack(Spike,target,{},6.25f,18);--h.spikes;h.volley=h.n+20;
  }else{
   int j=3-h.salvos;
   for(int i=0;i<8;i++){
    auto q=offset(h.origin,38,tau*i/8+tau*j/16);
    ringAttack(Barrage,h.origin,q,2.25f,19,j);
   }
   --h.salvos;h.volley=h.n+25;
  }
  signal();return;
 }
 if(h.phase>=2&&h.n+75>=h.stage)return;
 if(h.phase>=2&&h.n>=h.consume){consume(b,p);return;}
 if(h.n<h.attack)return;
 constexpr Type early[]={Spike,Charge,Barrage,Nova};
 constexpr Type late[]={Storm,Spike,Nova,Infection,Charge,Barrage};
 auto kind=h.phase==1?early[h.rotation%std::size(early)]:late[h.rotation%std::size(late)];
 ++h.rotation;
 if(kind==Nova){
  h.novaUntil=h.n+50;h.rest=h.novaUntil;
  ringAttack(Nova,at,{},novaRadius,50);signal();
 }
 h.attack=h.n+(h.final?83:110);
 SC2Ground::Animate(b,p);
 if(kind==Spike){h.spikes=3;h.volley=h.n;special(b,p);}
 if(kind==Barrage){h.salvos=3;h.origin=at;h.volley=h.n;special(b,p);}
 if(kind==Charge){
  double a=std::atan2(double(target.y-at.y),double(target.x-at.x));
  auto dst=target;
  for(int i=1;i<=16;++i){auto q=offset(target,i,a);if(!inArena(q)||!clear(q))break;dst=q;}
  ringAttack(Charge,at,dst,5,25);signal();h.attack=std::max(h.attack,h.n+100);
 }
 if(kind==Storm){
  int count=3+roll(3);
  for(int i=0;i<count;++i){
   double a=tau*i/count;
   Point from=safe(offset(target,14,a),true),to=safe(offset(target,22,a+2.6),true);
   ringAttack(Storm,from,to,5,250);SC2Ground::Visual(b,FX::storm_cloud,from.x,from.y,20);
  }
 }
 if(kind==Infection){h.infect=h.n+125;SC2Ground::Visual(b,FX::fungal,target.x,target.y,15);}
}
inline void infection(void* b,void* p){
 if(!h.infect)return;
 auto q=pos(p);
 bool clean=!h.creep(q);
 for(int i=0;i<3;++i)if(inside(q,offset(center,17,tau*i/3),4))clean=true;
 if(clean){h.infect=0;burst(q,4);return;}
 if(h.n<h.infect)return;
 const Shape blast{Infection,q,{},3};
 impact(blast,25);
 h.infect=0;brood(p,q,10,true,false,true);h.sites.push_back({q,Tumor});
 arenaTargets(p,[&](void* v){if(blast.hit(pos(v)))strike(b,v,50,0,Domain::Burn);});
}
inline void finish(){
 Domain::stopSound();clearActions();h.done=true;
 for(auto& site:h.pods)cancelPod(site);
 for(auto& site:h.sites)if(inArena(site.at))cancelPod(site);
 for(auto& a:h.army){
  auto* u=living(a.id,a.cls);
  if(u&&inArena(pos(u)))dismiss(a);
 }
 h.army.clear();present();
}
inline void* boss(void* p){
 auto original=h.boss;
 auto* b=living(h.boss,Queen);
 if(!b||h.n%25==0){
  AuraFeatures::Units(h.game,1,[&](void* u){
   if(unit(u,Queen)&&Arena::Level(u)==Area&&MonsterRuntime::Living(u)){
    if(!b){b=u;h.boss=Barbarian::Id(u);}
    else if(Barbarian::Id(u)!=h.boss)dismiss({Barbarian::Id(u),Queen});
   }
  });
 }
 if(!b){
  if(h.boss){
   if(!h.missing)h.missing=h.last;
   if(h.last-h.missing<125)return nullptr;
  }
  b=Swarm::spawn(p,center,Queen);if(!b)return nullptr;
  h.boss=Barbarian::Id(b);
 }
 // Start on the first successful spawn. Pausing or reloading a room never renews it.
 if(!h.openingUntil)h.openingUntil=h.n+Domain::openingTicks;
 if(h.boss!=original&&h.incubating&&h.incubate)SC2Ground::State(b,CocoonState,true);
 h.missing=0;return b;
}
inline void sync(void* b){
 syncLife(b);
 int speed=(100+h.evo.points)*(h.phase>=2?150:100)/100;
 int run=h.channel()?-100:175*speed/100-100;
 if(Ramp::GetUnit(b,67,0)!=run)Ramp::SetUnit(b,67,run,0);
 if(Ramp::GetUnit(b,68,0)!=speed)Ramp::SetUnit(b,68,speed,0);
}
inline void fight(void* p){
 auto* b=boss(p);if(!b)return;
 phases(b,p);
 if(h.n>=h.nextEvo){h.evo.gain(1);h.nextEvo=h.n+75;}
 if(h.n>=h.regen){
  if(h.evo.mutations()==3&&h.evo.life<h.evo.threshold(50)){
   h.evo.life=std::min(h.evo.threshold(50),h.evo.life+h.evo.maximum()/400);
  }
  h.regen=h.n+25;
 }
 sync(b);
 if(h.phase>=2){
  if(h.final)populate(p,h.pods);
  if(h.n>=h.nextUltra&&brood(p,center,1,false,true))h.nextUltra=h.n+wavePeriod;
  if(h.apoc||h.n>=h.stage){apocalypse(b,p);return;}
 }
 if(h.incubating)return;
 if(h.n<h.rest){detonate(b,p);infection(b,p);return;}
 if(h.n>=h.reinforce){
  brood(p,offset(center,24,tau*roll(360)/360.),h.evo.mutations()>=2?10:5,false);
  h.reinforce=h.n+200;
 }
 if(h.n>=h.rage)h.stacks=0;
 detonate(b,p);
 if(!MonsterRuntime::Living(p)||h.lethal||h.n<h.rest)return;
 infection(b,p);
 if(!MonsterRuntime::Living(p)||h.lethal)return;
 if(h.absorb){consume(b,p);return;}
 special(b,p);
 if(h.channel()||h.spikes||h.salvos||h.n<h.pursue)return;
 auto q=pos(p);h.pursue=h.n+15;
 if(Assassin::SetTarget)Assassin::SetTarget(b,p);
 if(!inside(pos(b),q,5)&&static_cast<unsigned*>(b)[3]==1)Goblins::Move(h.game,b,2,q.x,q.y);
}
inline void pauseFight(){
 Domain::stopSound();
 if(auto* b=living(h.boss,Queen))Ramp::SetUnit(b,67,0,0);
 if(h.apoc){h.apocUsed=false;h.stage=h.n+40;}
 clearActions();h.attack=std::max(h.attack,h.n+40);
}
inline void settle(void* p){
 auto* b=find(h.boss,Queen);
 if(!b||static_cast<unsigned*>(b)[3]==12){
  if(!h.paid&&Ramp::Log)Ramp::Log("Swarm death without native reward callback");
  finish();return;
 }
 if(!h.killFrame)h.killFrame=h.last;
 if(p&&!h.requested&&h.last-h.killFrame>=10&&static_cast<unsigned*>(b)[3]!=0&&Barbarian::ModeInfo&&Barbarian::ModeChange){
  alignas(8) unsigned char mode[0x80]{};
  Barbarian::ModeInfo(b,0,mode);std::memcpy(mode+0x10,&p,8);
  h.killFrame=h.last;
  h.requested=Barbarian::ModeChange(h.game,mode,0)!=0;
  if(!h.requested&&++h.retries>=3){
   // A refused native mode must not leave a permanently immune living unit.
   if(h.paid){finish();return;}
   if(Ramp::Log)Ramp::Log("Swarm native death refused, restoring last hit");
   h.lethal=false;h.killFrame=h.retries=0;h.evo.life=256;
   Ramp::SetUnit(b,6,256,0);
  }
 }
}
inline void frame(void* g){
 if(!g||SC2League::Game!=g||SC2Ground::Game!=g||MonsterRuntime::Game!=g||
  !Arena::Level||!League::RoomAt||!League::RoomArea||!MonsterRuntime::Spawn)return;
 auto now=Ramp::Frame(g);auto previous=h.last;
 reset(g,now);buffTick(now);
 if(previous==now&&h.entered)return;
 void* p=nullptr;
 AuraFeatures::Units(g,0,[&](void* u){if(!p&&Arena::Level(u)==Area&&MonsterRuntime::Living(u))p=u;});
 if(h.lethal&&!h.done)settle(p);
 if(!p){
  if(h.entered&&!h.paused){
   if(h.arena&&!h.done){
    auto* viewer=Curses::Find(g,0,h.viewer);
    if(viewer&&!MonsterRuntime::Living(viewer))h.evo.gain(20);
    pauseFight();
   }
   present();h.paused=true;h.arena=false;h.cooldown=0;}
  return;
 }
 if(!h.entered){
  layout();h.entered=true;
  if(Amazon::Relocate)Amazon::Relocate(g,p,nullptr,entry.x,entry.y,0,0);
  return;
 }
 auto at=pos(p);
 if(h.paused&&inArena(at))h.arena=true;
 auto q=safe(at,h.arena);
 if((q.x!=at.x||q.y!=at.y)&&Amazon::Relocate){
  auto* room=League::RoomAt(SoulHarvest::Room(p),q.x,q.y);
  if(room&&League::RoomArea(room)==Area)Amazon::Relocate(g,p,nullptr,q.x,q.y,0,0);
  return;
 }
 bool wasArena=h.arena;portal(p);
 if(wasArena&&!h.arena)pauseFight();
 h.viewer=Barbarian::Id(p);
 if(h.paused){h.paused=false;h.attack=std::max(h.attack,h.n+40);}
 if(h.arena)++h.n;
 if(now%5==0){
  Domain::reap();
  debuff(p);populate(p,h.sites);
 }
 if(now%5==0)troops(p);
 if(h.arena&&!h.done&&!h.lethal)fight(p);
 snapshot(pos(p));
}
