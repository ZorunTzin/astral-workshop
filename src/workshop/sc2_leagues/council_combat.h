// Included inside Council. Only simulation ticks (25 Hz) advance attacks.
// The new paint pass replaces scripted carriers only when it is available.
// The Vampire's real ice bolt is always left to the native AI.
inline bool hasPaint(){return Arena::OverlayApi&&Arena::OverlayApi->drawLine;}
inline void warn(){if(Domain::warn)Domain::warn();}
inline void danger(Effect kind,Point from,Point to,float size,unsigned duration){
 state.danger.push_back({kind,from,to,size,state.n,state.n+duration});
}
inline void hit(void* b,void* p,int pct,int flat,Domain::Kind kind,int stun=0){
 if(!b||!MonsterRuntime::Living(p))return;
 Domain::Mark m{pos(p),state.last,1,float(pct),state.active?state.scaled(flat):flat,false,false,kind};
 Domain::hurt(b,MonsterRuntime::Key(p),m,false,Area,stun);
}
template<class F> inline void arenaTargets(void* player,F fn){
 // The approach and the Council room share a level. A pet left at the gate is outside.
 Domain::forTargets(state.game,player,Area,[&](void* v){if(arena(pos(v)))fn(v);});
}
inline void projectiles(void* player){
 for(auto& shot:state.shots){
  auto* from=living(shot.id,shot.cls);
  if(!from||state.n-shot.born>=42||!MonsterRuntime::Living(player)){shot.id=0;continue;}
  bool coil=shot.cls==Knight;
  int duration=travel(shot);
  float t=std::min(1.f,float(state.n-shot.born)/duration);
  shot.at={shot.start.x+int(std::round((shot.aim.x-shot.start.x)*t)),shot.start.y+int(std::round((shot.aim.y-shot.start.y)*t))};
  if(state.n==shot.born&&(!coil||!hasPaint())&&squared(shot.start,shot.aim))SC2Ground::DirectedVisual(from,coil?WC3::CoilVisual:FX::storm_bolt,shot.start.x,shot.start.y,shot.aim.x,shot.aim.y,duration);
  if(t<1)continue;
  tail(coil?Feast:Blast,shot.at,{},3,12);
  if(coil){
   bool drained=false;
   arenaTargets(player,[&](void* v){
    if(!inside(pos(v),shot.at,3))return;
    auto key=MonsterRuntime::Key(v);
    int before=Ramp::GetUnit(v,6,0);
    hit(from,v,30,spellDamage,Domain::Blade);
    if(MonsterRuntime::Find(key)!=v||Ramp::GetUnit(v,6,0)<before)drained=true;
   });
   if(drained)state.restore(0,25); // One heal per projectile, even through a stack of minions.
  }else if(inside(pos(player),shot.at,3)){
   // Price the tower hit here so Domain's native and fallback paths agree.
   hit(from,player,0,5000*BossEvent::damageFactor,Domain::Storm);
  }
  shot.id=0;
 }
 state.shots.erase(std::remove_if(state.shots.begin(),state.shots.end(),[](auto& q){return !q.id;}),state.shots.end());
}
inline void bury(void* u,bool on){
 if(!u)return;
 SC2Ground::State(u,CloakState,on);SC2Ground::State(u,146,on);
}
inline void sacrifice(Minion& ghoul){
 if(!ghoul.sacrificed&&living(ghoul.id,Guard)){
  ghoul.sacrificed=true;
  Domain::f.remnants.push_back({ghoul.id,Guard,state.last});
 }
}
inline void guards(void* b,void* player){
 auto& s=state;
 s.adds.erase(std::remove_if(s.adds.begin(),s.adds.end(),[](auto& a){return a.sacrificed||!living(a.id,Guard);}),s.adds.end());
 if(!b){s.pact=0;return;}
 if(s.n>=s.nextCoil&&!s.pact){shoot(b,player);s.nextCoil=s.n+s.delay(125);}
 if(s.pact){
  if(s.n>=s.pact){
   tail(Feast,pos(b),{},10,25);
   for(auto& a:s.adds)if(auto* u=living(a.id,Guard)){
    tail(Offering,pos(u),pos(b),4,15);sacrifice(a);
    for(int i=0;i<3;i++)state.restore(i,25);
   }
   s.pact=0;
  }
  return;
 }
 if(s.n>=s.nextRaise){
  for(int i=int(s.adds.size());i<8;i++){
   for(int k=0;k<6;k++){
    Point pt=safe(polar(pos(b),float(6+k),turn*i/8+k*.31f),true);
    if(auto* u=spawn(player,pt,Guard,false)){
     s.adds.push_back({Barbarian::Id(u),Guard});tail(Spawn,pos(u),{},3,30);break;
    }
   }
  }
  s.nextRaise=s.n+s.delay(300);
 }
 if(s.n>=s.nextPact&&!s.dig&&!s.lanes){
  if(s.adds.empty()){s.nextPact=s.nextRaise;return;}
  s.nextPact=s.n+s.delay(500);s.pact=s.n+100;
  SC2Ground::Animate(b,player);warn();
 }
}
// Raven-like insects are points with a visual trail. No targetable unit,
// collision mask or summon cap is involved in their outbound/return paths.
inline void locusts(void* b,void* player){
 auto& s=state;
 if(!b){s.flies.clear();s.swarm=0;return;}
 auto at=pos(b);
 if(s.n>=s.nextSwarm&&!s.dig){
  s.swarm=s.n+250;s.nextSwarm=s.n+s.delay(500);
  s.flies.clear();
  for(int i=0;i<12;i++){
   Point q=polar(at,4,turn*i/12);
   s.flies.push_back({float(q.x),float(q.y),4,false,s.n+2*i,pos(player)});
  }
 }
 if(s.n>=s.swarm){s.flies.clear();s.swarm=0;return;}
 for(auto& bug:s.flies){
  if(!bug.hits||s.n<bug.next||!MonsterRuntime::Living(player))continue;
  auto dst=bug.returning?at:pos(player);bug.goal=dst;
  float dx=dst.x-bug.x,dy=dst.y-bug.y,d=std::hypot(dx,dy);
  float v=std::min(1.f,1.05f/std::max(.01f,d));
  bug.x+=dx*v;bug.y+=dy*v;
  if(!hasPaint()&&(s.n-bug.next)%6==0&&d>3)
   SC2Ground::DirectedVisual(b,WC3::LocustVisual,int(bug.x),int(bug.y),dst.x,dst.y,6);
  if(d>2)continue;
  if(bug.returning){s.restore(1,2);--bug.hits;}
  else hit(b,player,0,155,Domain::Physical);
  bug.returning=!bug.returning;bug.next=s.n+8;
 }
}
inline void crypt(void* b,void* player){
 auto& s=state;
 locusts(b,player);
 if(!b){s.lanes=s.dig=0;return;}
 if(!s.dig&&s.n>=s.nextDig&&!s.lanes&&!s.pact){
  s.nextDig=s.n+s.delay(625);s.dig=s.n+150;s.tunnel=pos(b);
  SC2Ground::Visual(b,FX::burrow,s.tunnel.x,s.tunnel.y,16);bury(b,true);
 }
 if(s.dig){
  // Five seconds of tracking and one second locked on the floor.
  if(s.n+25<s.dig){
   auto target=pos(player);
   if(s.n%2==0)s.tunnel=safe(towards(s.tunnel,target,std::min(2.f,float(std::sqrt(squared(s.tunnel,target))))),true);
   if(s.n%5==0)tail(Burrow,s.tunnel,{},3,16);
  }else if(std::none_of(s.danger.begin(),s.danger.end(),[](auto& m){return m.kind==Emergence;})){
   s.dig=s.n+25;
   s.locked=s.tunnel;danger(Emergence,s.locked,{},15,25);warn();
  }
  return;
 }
 if(s.n>=s.nextSpike&&!s.lanes&&!s.pact&&s.n+76<s.nextDig){
  s.lanes=3;s.nextLane=s.n;s.nextSpike=s.n+s.delay(175);
 }
 if(s.lanes&&s.n>=s.nextLane){
  Point start=pos(b),target=pos(player);
  if(!squared(start,target))++target.x;
  Point end=start;
  for(int i=1;i<=82;i++){
   auto pt=towards(start,target,float(i));
   if(!clear(pt)||!arena(pt))break;
   end=pt;
  }
  danger(Spike,start,end,3,23);warn();--s.lanes;s.nextLane=s.n+25;
 }
}
inline void frost(void* b,void* p){
 auto& s=state;
 if(!b)return;
 if(s.n>=s.pulse){
  s.pulse=s.n+25;
  arenaTargets(p,[&](void* v){hit(b,v,5,0,Domain::Burn);});
 }
 if(s.n>=s.nextNova){
  // Avoid a simultaneous Nova and Barrage impact as their clocks converge.
  s.nextBarrage=std::max(s.nextBarrage,s.n+13);
  s.nextNova=s.n+s.delay(150);danger(Nova,pos(b),{},18,25);warn();
  SC2Ground::Animate(b,p);
 }
 if(s.n>=s.nextBarrage){
  s.nextNova=std::max(s.nextNova,s.n+13);
  s.nextBarrage=s.n+s.delay(255);warn();
  Point points[5]{};
  for(int j=0;j<5;++j){
   for(int k=0;k<24;++k){
    points[j]=safe(polar(j?center:pos(p),j?float(6+roll(24)):float(roll(4)),turn*roll(360)/360),true);
    if(std::none_of(points,points+j,[&](Point q){return inside(q,points[j],10);}))break;
   }
   danger(Barrage,points[j],pos(b),5,25);
  }
 }
}
inline void detonate(void* player){
 auto& s=state;
 bool barrageResolved=false;
 for(auto& m:s.danger){
  bool insect=m.kind==Spike||m.kind==Emergence;
  auto* b=lord(insect?1:2);
  if(!b){m.end=s.n;continue;}
  if(s.n<m.end)continue;
  if(m.kind==Spike){
   tail(Shard,m.from,m.to,m.r,18);
   if(!hasPaint()&&squared(m.from,m.to))SC2Ground::DirectedVisual(b,FX::spines,m.from.x,m.from.y,m.to.x,m.to.y,15);
   arenaTargets(player,[&](void* v){
    if(lineHit(m.from,m.to,pos(v),m.r))hit(b,v,50,1,Domain::Physical,13);
   });
  }else if(m.kind==Emergence){
   // Leave enough time for two complete three-lane volleys even
    // when Burrow uses the last survivor's shorter cooldown.
    bury(b,false);s.dig=0;s.nextSpike=s.n+s.delay(40);
   move(b,m.from);tail(Eruption,m.from,{},m.r,28);
   if(!hasPaint())SC2Ground::Visual(b,FX::spines,m.from.x,m.from.y,16);
   arenaTargets(player,[&](void* v){
    auto p=pos(v);
    if(!inside(p,m.from,m.r))return;
    auto key=MonsterRuntime::Key(v);
    hit(b,v,100,0,Domain::Burn);
    if(MonsterRuntime::Find(key)==v&&MonsterRuntime::Living(v)){
     if(!squared(m.from,p))++p.x;
     move(v,safe(towards(p,{2*p.x-m.from.x,2*p.y-m.from.y},6),true));
    }
   });
  }else if(m.kind==Nova){
   tail(IceWave,m.from,{},m.r,21);
   arenaTargets(player,[&](void* v){
    if(!inside(pos(v),m.from,m.r))return;
    auto key=MonsterRuntime::Key(v);
    hit(b,v,60,spellDamage,Domain::Wave);
    if(MonsterRuntime::Find(key)==v&&MonsterRuntime::Living(v))WC3::Debuff(b,v,WC3::SlowState,67,-35,50);
   });
  }else if(m.kind==Barrage){
   tail(Ice,m.from,{},m.r,150);tail(IceBurst,m.from,{},m.r,22);
   if(barrageResolved)continue;
   barrageResolved=true;
   // Each unit can be struck by one of the simultaneous circles, never twice.
   arenaTargets(player,[&](void* v){
    auto p=pos(v);
    for(auto& q:s.danger)if(q.kind==Barrage&&q.end<=s.n&&inside(p,q.from,q.r)){
     hit(b,v,45,spellDamage,Domain::Wave);break;
    }
   });
  }
 }
 s.danger.erase(std::remove_if(s.danger.begin(),s.danger.end(),[&](auto& m){return m.end<=s.n;}),s.danger.end());
 if(auto* b=lord(2);b&&s.n%5==0&&std::any_of(s.tails.begin(),s.tails.end(),[&](auto& q){return q.kind==Ice&&q.end>s.n;})){
  arenaTargets(player,[&](void* v){
   for(auto& pool:s.tails)if(pool.kind==Ice&&pool.end>s.n&&inside(pos(v),pool.from,pool.r)){
    WC3::Debuff(b,v,WC3::SlowState,67,-35,12);break;
   }
  });
 }
}
inline void leave(){
 auto& s=state;
 if(s.dig)bury(lord(1),false);
 Domain::stopSound();
 s.dig=s.swarm=s.lanes=s.pact=0;
 s.iceFlights={};s.active=s.ready=false;s.danger.clear();s.shots.clear();s.tails.clear();s.flies.clear();
 present();
}
inline void start(){
 auto& s=state;s.active=true;
 s.shots.clear();s.tails.clear();
 s.nextRaise=s.n+s.delay(45);s.nextCoil=s.n+s.delay(90);s.nextPact=s.n+s.delay(500);
 s.nextSwarm=s.n+s.delay(175);s.nextDig=s.n+s.delay(275);s.nextSpike=s.n+s.delay(50);
 s.nextNova=s.n+s.delay(150);s.nextBarrage=s.n+s.delay(110);
 s.pulse=s.heal=s.n+second;s.command=s.n;
}
inline bool muster(void* p){
 auto& s=state;
 bool ready=true;
 for(int i=0;i<3;i++){
  auto& m=s.bosses[i];
  if(!m.alive()||living(m.id,Knight+i)){m.missing=0;continue;}
  // Let streamed-out rooms come back before re-creating a missing member.
  if(m.id){
   if(!m.missing)m.missing=s.last;
   if(s.last-m.missing<100){ready=false;continue;}
  }
  void* u=nullptr;
  for(int j=0;j<5&&!u;j++)u=spawn(p,j?polar(seats[i],3,turn*(j-1)/4):seats[i],Knight+i,true);
  if(!u){ready=false;continue;}
  m.id=Barbarian::Id(u);m.missing=0;
 }
 return ready;
}
inline void settle(void* p){
 for(int i=0;i<3;i++){
  auto& m=state.bosses[i];
  if(m.dead||!m.lethal||state.last-m.killFrame<12)continue;
  auto* u=find(m.id,Knight+i);
  if(!u)continue;
  auto mode=static_cast<unsigned*>(u)[3];
  if(mode==12){m.dead=true;continue;}
  if(mode==0||!Barbarian::ModeInfo||!Barbarian::ModeChange)continue;
  alignas(8) unsigned char info[0x80]{};
  Barbarian::ModeInfo(u,0,info);std::memcpy(info+0x10,&p,8);
  m.killFrame=state.last;
  if(!Barbarian::ModeChange(state.game,info,0)&&!m.paid){
   m.hp=256;m.lethal=false;Ramp::SetUnit(u,6,256,0);
  }
 }
}
inline void rally(void* p){
 auto& s=state;
 bool heal=s.n>=s.heal;
 if(heal)s.heal=s.n+25;
 auto* knight=lord(0);
 int haste=s.lost()==1?15:s.lost()==2?30:0;
 for(int i=0;i<3;++i)if(auto* u=lord(i)){
  auto& m=s.bosses[i];
  if(heal&&knight&&i!=0)m.hp=std::min(maxHP[i],m.hp+maxHP[i]/400);
  if(Ramp::GetUnit(u,6,0)!=m.hp)Ramp::SetUnit(u,6,m.hp,0);
  if(s.n<s.command)continue;
  int aura=knight&&i!=0?30:0;
  if(haste+aura)WC3::Debuff(u,u,WC3::UnholyState,67,BossEvent::faster(haste+aura),20);
  if(haste+aura)WC3::Debuff(u,u,WC3::UnholyState,68,BossEvent::faster(aura),20);
  if(i==1&&s.dig)continue;
  if(Assassin::SetTarget)Assassin::SetTarget(u,p);
  // Kel'Thuzad uses the Vampire caster brain, including its ranged spacing.
  if(i!=2&&!(i==0&&s.pact)&&!inside(pos(u),pos(p),5)&&static_cast<unsigned*>(u)[3]==1)
   Goblins::Move(s.game,u,2,pos(p).x,pos(p).y);
 }
 for(auto& gh:s.adds)if(!gh.sacrificed)if(auto* u=living(gh.id,Guard)){
  if(knight){
   if(heal)WC3::Heal(u,Ramp::GetUnit(u,7,0)/400);
   if(s.n>=s.command)for(int stat:{67,68})WC3::Debuff(knight,u,WC3::UnholyState,stat,30,20);
  }
  if(s.lost()==3)sacrifice(gh);
 }
 if(s.n>=s.command)s.command=s.n+12;
}
inline void fight(void* p){
 auto& s=state;
 if(!s.ready){s.ready=muster(p);if(!s.ready)return;}
 if(s.n%25==0&&s.lost()<3&&!muster(p)){s.ready=false;return;}
 // Start together after the last spawn. A room reload or re-entry keeps this deadline.
 if(!s.openingUntil)s.openingUntil=s.last+Domain::openingTicks;
 if(s.n%5==0)Domain::reap();
 rally(p);
 if(s.lost()>=3){s.iceFlights={};s.danger.clear();s.shots.clear();s.flies.clear();s.pact=s.dig=0;return;}
 detonate(p);
 if(!MonsterRuntime::Living(p))return;
 guards(lord(0),p);
 crypt(lord(1),p);
 if(!MonsterRuntime::Living(p))return;
 frost(lord(2),p);
}
inline void reset(void* g,unsigned now){
 if(g!=state.game||now<state.last){
  present();state=Battle{};state.game=g;state.seed=unsigned(GetTickCount())|1;
 }
 state.last=now;
}
inline void frame(void* g){
 if(!g||SC2League::Game!=g||SC2Ground::Game!=g||MonsterRuntime::Game!=g||
  !Arena::Level||!League::RoomAt||!League::RoomArea||!MonsterRuntime::Spawn)return;
 auto now=Ramp::Frame(g);auto& s=state;
 if(g==s.game&&s.last==now)return;
 reset(g,now);
 void* p=nullptr;
 AuraFeatures::Units(g,0,[&](void* v){if(!p&&Arena::Level(v)==Area&&MonsterRuntime::Living(v))p=v;});
 if(!p){
  if(s.active||!s.shots.empty()||!s.tails.empty())leave();
  return;
 }
 if(!s.entered){
  layout();s.entered=true;
  if(Amazon::Relocate)Amazon::Relocate(g,p,nullptr,entry.x,entry.y,0,0);
  return;
 }
 auto at=pos(p);
 if(!clear(at)){move(p,safe(at,arena(at)));return;}
 if(arena(at)==s.active)portal(p);
 if(arena(pos(p))!=s.active){
  if(s.active)leave();
  else{
   // The center may stream in one frame after landing. Do not start the
   // encounter or its attack clocks until the first arrival is centered.
   if(!s.bosses[0].id&&!s.bosses[1].id&&!s.bosses[2].id&&!inside(pos(p),center,2)){
    playerHop(p,center);
    if(!inside(pos(p),center,2))return;
   }
   start();
  }
 }
 ++s.n;
 s.tails.erase(std::remove_if(s.tails.begin(),s.tails.end(),[&](auto& q){return q.end<=s.n;}),s.tails.end());
 if(s.active){
  settle(p);fight(p);
 }else if(s.n%5==0){
  Domain::reap();populate(p);
 }
 if(MonsterRuntime::Living(p))projectiles(p);
 snapshot(pos(p));
}
