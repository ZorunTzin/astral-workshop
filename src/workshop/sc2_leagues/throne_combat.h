// Included inside Throne. All durations use the 25 Hz simulation clock.
inline void hurt(void* b,void* p,float pct,int flat=0,Domain::Kind type=Domain::Wave,bool scaled=true){
 if(!b||!p||!MonsterRuntime::Living(p))return;
 auto& s=state;
 float burn=scaled?s.scale(pct):pct;
 Domain::Mark hit{pos(p),s.last,1,burn,scaled?s.flat(flat):flat,false,burn>=100,flat?type:Domain::Burn};
 Domain::hurt(b,MonsterRuntime::Key(p),hit,false,Area);
}
// Resolve the same cast at each unit's own position and max life. Award
// souls only after every target has received the same pre-impact scaling.
template<class F> inline bool areaHit(void* b,void* p,F match,float pct,int flat=0,Domain::Kind type=Domain::Wave,bool scaled=true,bool red=true){
 bool hitPlayer=false;
 Domain::forTargets(state.game,p,Area,[&](void* v){
  if(!match(pos(v)))return;
  if(v==p)hitPlayer=true;
  hurt(b,v,pct,flat,type,scaled);
 });
 if(hitPlayer&&red)state.gain(5);
 return hitPlayer;
}
inline bool arenaWide(Point){return true;}
inline void prisons(void* p){
 auto& s=state;
 auto& list=s.cages;
 list.erase(std::remove_if(list.begin(),list.end(),[](Actor& a){
  if(!a.id)return true;
  auto* u=find(a.id,Cage);
  if(!u){retire(a);return true;}
  if(!MonsterRuntime::Living(u)){death(state.game,a.id,Cage);return true;}
  return false;
 }),list.end());
 if(s.n<s.nextPrison&&!(s.souls>=80&&list.empty()))return;
 s.nextPrison=s.n+12*second;
 for(int k=0;k<2&&list.size()<4;k++){
  auto pt=polar(s.safe(pos(p),17),14,turn*(s.n%389)/389+k*turn*.5f);
  for(auto& cage:list)if(inside(cage.at,pt,7))pt=polar(pt,8,k?1.f:3.f);
  auto a=Throne::spawn(p,pt,Cage);if(a.id)list.push_back(a);
 }
 if(list.empty())s.nextPrison=s.n+10;
}
inline void raiseArmy(void* p){
 auto& s=state;
 s.armyAt=s.n;s.nextArmy=s.n+s.cooldown(40*second);
 for(int i=0;i<16;++i){
  auto a=Throne::spawn(p,polar(center,i%2?34.f:22.f,turn*i/16),Soldier+(i<8?0:i<12?1:i<14?2:3));
  if(a.id){s.army.push_back(a);tail(Chains,a.at,{},4,23);}
 }
 if(!s.army.empty()&&armySound)armySound();
}
inline void soldiers(void* b){
 auto& s=state;
 for(auto& a:s.army){
  if(!a.id)continue;
  auto* u=alive(a.id,a.cls);
  if(!u){a.id=0;continue;}
  a.at=pos(u);
  if(s.n<a.born+300)continue;
  auto dst=pos(b);
  if(inside(a.at,dst,4)){
   tail(Absorb,a.at,dst,3,14);s.heal(1);s.gain(3);retire(a);
  }else if((s.n-a.born)%4==0){
   // Deterministic return through congested packs. The player can still kill
   // the marked troops before they reach the king.
   auto q=towards(a.at,dst,2.f);move(u,q);
   if(s.n-a.born>=550)retire(a);
  }
 }
 s.army.erase(std::remove_if(s.army.begin(),s.army.end(),[](const Actor& a){return !a.id;}),s.army.end());
}
inline void phase(void* p){
 auto& s=state;
 if(s.phase==4)return;
 if(s.hp>fullLife/100*phasePercent[s.phase])return;
 ++s.phase;
 if(s.phase==2){
  // Let the Purge that triggered the phase complete before the first shield.
  s.nextWinter=s.n+125;s.nextArmy=s.n+2*second;
  s.fastCasts=0;s.dashed=false;
  for(int i=0;i<3;i++)s.nextEcho[i]=s.n+5+20*i;
 }else if(s.phase==3){
  s.nextSpirit=s.n+40;
  // Keep the casting actors through the arena shrink. ghosts() pulls
  // anyone on the lost rim back into the smaller arena before the next cast.
  for(auto& a:s.cages)if(!inside(a.at,center,41))retire(a);
  if(!s.fury&&!s.rupture&&!inside(pos(p),center,42))move(p,s.safe(pos(p)));
 }else{
  clearScene();
  s.souls=0;
  // Inside Frostmourne (phase V) is a real handoff at 10% life.
  // Stop burst damage crossing it before the first drain was applied.
  s.finalEntry=true;s.finish=s.n+finalDuration;s.drain=s.n+second;trace("inside Frostmourne");
  s.nextCast=s.drain;
  s.fastCasts=0;s.dashed=false;
  // Don't shorten an existing cooldown on the transition into the blade.
  s.nextCleave=std::max(s.nextCleave,s.n+22);
  s.nextDefile=std::max(s.nextDefile,s.n+55);
  s.nextRings=std::max(s.nextRings,s.n+85);
  s.nextDash=s.n+60;s.nextFury=0;
  tail(Drain,center,pos(p),42,finalDuration);
 }
}
// The echoes have no autonomous damage AI. The server walks them into
// casting range and gives their actual, current position to each spell.
inline Point echoGoal(Point player,int i){
 auto& s=state;
 float angle=turn*(i/3.f+.125f)+s.n*.009f;
 return s.safe(polar(player,i==1?10.f:14.f,angle));
}
inline void ghosts(void* p){
 auto& s=state;Point player=pos(p);
 for(int i=0;i<3;i++){
  auto& e=s.echoes[i];
  auto* u=alive(e.id,Shade+i);
  if(!u){
   if(s.n%10&&s.n!=s.nextEcho[i])continue;
   retire(e);
   e=Throne::spawn(p,echoGoal(player,i),Shade+i);
   u=alive(e.id,Shade+i);
   if(!u)continue;
   s.echoHold[i]=0;
  }
  e.at=pos(u);
  if(s.n<s.echoHold[i])continue;
  bool mustCatchUp=!inside(e.at,player,21)||!inside(e.at,center,s.radius());
  if(!mustCatchUp&&(s.n+2*i)%6)continue;
  auto dst=echoGoal(player,i);
  // Catch up after a long player teleport, otherwise walk in formation.
  if(mustCatchUp){
   move(u,dst);e.at=pos(u);
  }else if(!inside(e.at,dst,3)&&static_cast<unsigned*>(u)[3]==1){
   Goblins::Move(s.game,u,2,dst.x,dst.y);
  }
 }
 if(s.phase!=3)return;
 for(auto& a:s.spirits){
  auto* u=alive(a.id,Wisp);
  if(!u){a.id=0;continue;}
  a.at=pos(u);
  if(!s.channel()&&!inside(player,a.at,4)&&(s.n-a.born)%5==0){
   move(u,towards(a.at,player,1.25f));a.at=pos(u);
  }
 }
 s.spirits.erase(std::remove_if(s.spirits.begin(),s.spirits.end(),[](auto& a){return !a.id;}),s.spirits.end());
}
inline void echoSpell(void* p,int i){
 auto& s=state;auto& e=s.echoes[i];
 auto* u=alive(e.id,Shade+i);
 if(!u)return;
 e.at=pos(u);
 Point v=pos(p);
 SC2Ground::Animate(u,p);
 if(i==0){telegraph(Coil,v,{},9,20);tail(CoilFlight,e.at,v,2,20);}
 if(i==1){
  float reach=std::max(40.f,length(e.at,v)+18.f);
  telegraph(Impale,e.at,towards(e.at,cleaveAim(e.at,v),reach),4.625f,25);
 }
 if(i==2){telegraph(Nova,v,{},15,27);tail(Absorb,e.at,v,2,27);}
 if(!s.echoHold[i])trace(i==0?"Death Coil":i==1?"Impale":"Frost Nova");
 s.nextEcho[i]=s.n+s.interval(85);
 s.echoSlot=s.marks.back().end+5;
 s.echoHold[i]=s.marks.back().end+impactLife;
}
inline void detonate(void* b,void* p){
 auto& s=state;
 for(auto& m:s.marks){
  if(s.n<m.end)continue;
  auto in=[&](Point q){return inside(m.from,q,m.r);};
  switch(m.kind){
   case Cleave:areaHit(b,p,[&](Point q){return cone(m.from,m.to,q,m.r);},75,5000);break;
   case Coil:areaHit(b,p,in,30,5000,Domain::Blade);break;
   case Impale:areaHit(b,p,[&](Point q){return Council::lineHit(m.from,m.to,q,m.r);},45,5000,Domain::Physical);break;
   case Nova:areaHit(b,p,in,50,5000);break;
   case Spirit:areaHit(b,p,in,60);break;
   case Pillar:{
    areaHit(b,p,in,50);
    auto a=Throne::spawn(p,m.from,Ice);
    // The projected shard is authoritative even when the tile is occupied.
    if(!a.id)a={0,Ice,m.from,s.n};
    s.pillars.push_back(a);tail(IceFlower,a.at,{},4,22);continue;
   }
   case Ring:
    // The impact is a single sample. Once the next warning appears, a
    // player may cross the fading spikes without taking damage or feeding souls.
    if(s.n==m.end)areaHit(b,p,[&](Point q){return ringHit(q,m.from,m.inner,m.r);},50,5000);
    tail(Ring,m.from,m.to,m.r,impactLife,m.inner);
    continue;
   case Winter:case Defile:{
    auto duration=m.kind==Winter?winterLife:s.phase==3?750u:500u;
    s.hazards.push_back({{m.kind,m.from,{},m.r,s.n,s.n+duration,m.inner},s.n});
    continue;
   }
   default:continue;
  }
  tail(m.kind,m.from,m.to,m.r,impactLife);
 }
 s.marks.erase(std::remove_if(s.marks.begin(),s.marks.end(),[&](auto& m){return s.n>=m.end;}),s.marks.end());
 for(auto& zone:s.hazards){
  auto& m=zone.shape;
  if(s.n>=m.end||s.n<zone.tick)continue;
  auto in=[&](Point q){return inside(q,m.from,m.r);};
  if(m.kind==Winter){
   zone.tick+=25;
   if(areaHit(b,p,in,25,5000,Domain::Wave,true,!zone.struck))zone.struck=true;
  }else if(m.kind==Defile){
   zone.tick+=((s.n-m.start)%25==0?13:12);
   if(areaHit(b,p,in,10,0,Domain::Burn,true,!zone.struck)){
    zone.struck=true;
    if(s.n!=m.start)m.r+=bossRange(3);
   }
  }
 }
 s.hazards.erase(std::remove_if(s.hazards.begin(),s.hazards.end(),[&](auto& a){return s.n>=a.shape.end;}),s.hazards.end());
}
inline void freeze(void* b,Point at){
 state.locked=at;
 if(!inside(pos(b),at,1))move(b,at);
}
inline void beginRings(void* b){
 auto& s=state;
 if(ruptureSound)ruptureSound();
 tail(Dash,pos(b),center,4,14);freeze(b,center);
 s.rupture=s.n;s.nextRings=s.n+(s.phase==4?175+extraCooldown:s.cooldown(225));s.ring=0;
}
inline void rings(void* b){
 auto& s=state;
 freeze(b,center);
 // detonate() has already sampled the previous band this frame.
 // Retain the original recovery after the third impact.
 if(s.ring<3&&s.n>=s.rupture+s.ring*ringWarning){
  float step=s.radius()/3;
  telegraph(Ring,center,{},(s.ring+1)*step,ringWarning,s.ring*step);++s.ring;
 }
 if(s.n>=s.rupture+ringEnd){s.rupture=0;s.recover(s.n+10);}
}
inline void beginFury(void* b){
 auto& s=state;
 s.fury=s.n;s.placed=s.blasts=0;s.nextFury=s.n+s.cooldown(750);s.locked=pos(b);
}
inline void charge(void* b,int index){
 auto& s=state;
 auto pt=index==0?center:polar(center,s.radius()-5,index==1?turn*.625f:turn*.125f);
 tail(Dash,pos(b),pt,4,14);freeze(b,pt);
 s.channels=s.n+75;warn();
}
inline void fury(void* b,void* p){
 auto& s=state;
 freeze(b,s.locked);
 if(s.placed<3&&s.n>=s.fury+25*s.placed){
  ++s.placed;telegraph(Pillar,pos(p),{},bossRange(5),25);
 }
 if(s.n<s.fury+75)return;
 if(!s.blasts&&!s.channels){charge(b,0);return;}
 if(s.n<s.channels)return;
 // Only a pillar actually intercepting this blast shatters.
 auto& list=s.pillars;
 auto best=list.end();
 for(auto it=list.begin();it!=list.end();++it)if(covered(s.locked,it->at,pos(p),2.5f)&&
    (best==list.end()||squared(s.locked,it->at)<squared(s.locked,best->at)))best=it;
 // Everyone gets cover from the same pillars before the player's shield breaks.
 areaHit(b,p,[&](Point q){
  return std::none_of(list.begin(),list.end(),[&](const Actor& a){return covered(s.locked,a.at,q,2.5f);});
 },100,0,Domain::Burn,false);
 if(best!=list.end()){tail(Nova,best->at,{},5,16);retire(*best);list.erase(best);}
 tail(Fury,s.locked,{},s.radius(),20);
 if(++s.blasts<s.phase){charge(b,s.blasts);return;}
 discard(list);s.fury=s.channels=0;s.recover(s.n+22);
}
inline void dash(void* b,void* p){
 auto& s=state;Point origin=pos(b),q=pos(p);
 float d=length(origin,q);
 auto dst=d>26?towards(origin,q,26):d<1?polar(q,4,s.n*.11f):towards(origin,q,d+3);
 move(b,s.safe(dst));tail(Dash,origin,pos(b),bossRange(3.5f),14);
 auto end=pos(b);
 areaHit(b,p,[&](Point at){return Council::lineHit(origin,end,at,bossRange(3.5f));},0,3200,Domain::Wave,true,false);
 s.nextDash=s.n+s.interval(dashDelay);s.idle=s.n+14;s.dashed=true;
}
inline void actions(void* b,void* p){
 auto& s=state;
 if(s.n%12==1){
  Ramp::SetUnit(b,68,65*(200+s.souls)/200,0);Ramp::SetUnit(b,67,s.moveRate(),0);
  if(!s.busy()&&Assassin::SetTarget)Assassin::SetTarget(b,p);
 }
 if(s.fury){fury(b,p);return;}
 if(s.rupture){rings(b);return;}
 if(s.hunger){
  freeze(b,s.locked);
  if(s.n>=s.hunger){
   s.hunger=0;s.souls=50;s.heal(20);
   // The whole instance is hit. Neither distance to the caster nor Fury cover
   // protects a player. Snapshot targets before strikes can change the unit list.
   tail(Hunger,center,s.locked,s.radius(),26);
   std::vector<Domain::Id> others;
   AuraFeatures::Units(s.game,0,[&](void* v){
    if(v!=p&&Arena::Level(v)==Area&&MonsterRuntime::Living(v))others.push_back(MonsterRuntime::Key(v));
   });
   areaHit(b,p,arenaWide,99,0,Domain::Burn,false,false);
   for(auto key:others)hurt(b,MonsterRuntime::Find(key),99,0,Domain::Burn,false);
   s.recover(s.n+26);
  }
  return;
 }
 if(s.n<s.lock)freeze(b,s.locked);
 // Echoes can use recovery frames and the sustained part of Winter.
 // Never overlap two telegraphs, and keep the three big channels clear.
 if(!s.marks.empty())return;
 auto a=pos(b),q=pos(p);
 int echo=-1;
 if((s.phase==2||s.phase==3)&&s.souls<100&&s.n>=s.echoSlot){
  for(int i=0;i<3;i++){
   auto& e=s.echoes[i];
   if(s.n<s.nextEcho[i]||(echo>=0&&s.nextEcho[i]>=s.nextEcho[echo]))continue;
   if(inside(e.at,q,22)&&inside(e.at,center,s.radius())&&alive(e.id,Shade+i))echo=i;
  }
 }
 if(s.busy()||s.n<s.nextCast){
  // Keep the King's intended one-second melee window after long casts.
  if(echo>=0&&(s.nextCast<=s.n||s.n+27<=s.idle)){echoSpell(p,echo);return;}
  if(s.busy())return;
 }
 if(s.phase<4&&s.souls==100){
  s.hunger=s.n+75;s.locked=pos(b);warn();if(hungerSound)hungerSound();return;
 }
 auto pursue=[&](){
  auto dst=pos(p);
  if(s.n%15==0&&!inside(pos(b),dst,6)&&static_cast<unsigned*>(b)[3]==1)
   Goblins::Move(s.game,b,2,dst.x,dst.y);
 };
 if(s.n<s.nextCast){pursue();return;}
 // A ready echo may borrow a short slot, but the King keeps his turn.
 bool dashDue=s.phase<4&&s.n>=s.nextDash;
 if(dashDue&&!s.dashed){dash(b,p);return;}
 if(echo>=0&&s.fastCasts<2){++s.fastCasts;echoSpell(p,echo);return;}
 if(s.phase<4&&s.n>=s.nextFury){
  s.fastCasts=0;s.dashed=false;beginFury(b);fury(b,p);return;
 }

 // The next regular turn belongs to the oldest ready ability.
 unsigned due=s.n+1;
 Effect pick=Slash; // no scripted cast
 auto offer=[&](Effect spell,unsigned when){
  if(when<due){due=when;pick=spell;}
 };
 offer(Ring,s.nextRings);
 offer(Defile,s.nextDefile);
 if(s.phase==4||inside(a,q,bossRange(26)))offer(Cleave,s.nextCleave);
 Actor* spirit=nullptr;
 if(s.phase==2||s.phase==3){
  if(s.army.empty())offer(Army,s.nextArmy);
  offer(Winter,s.nextWinter);
  if(s.phase==3){
   if(s.spirits.size()<6)offer(Spirit,s.nextSpirit);
   for(auto& w:s.spirits)if(inside(q,w.at,4)&&w.born<due){
    offer(Spirit,w.born);spirit=&w;
   }
  }
 }
 if(pick==Slash){
  if(dashDue){dash(b,p);return;}
  if(echo>=0){echoSpell(p,echo);return;}
  pursue();return;
 }
 s.fastCasts=0;s.dashed=false;
 switch(pick){
  case Army:raiseArmy(p);s.idle=s.n+30;return;
  case Winter:
   if(length(a,center)<4&&length(a,q)<3){move(b,polar(center,7,s.n*.06f));a=pos(b);}
   s.locked=a;s.lock=s.n+winterWarning+winterLife;s.recover(s.lock+10);
   telegraph(Winter,a,{},33.f,winterWarning); // 22 yards, 80% of the former 41.25 subtiles
   s.nextWinter=s.n+s.cooldown(500);return;
  case Ring:beginRings(b);rings(b);return;
  case Defile:
   telegraph(Defile,q,{},bossRange(6),25);s.nextDefile=s.n+s.cooldown(300);
   s.locked=a;s.lock=s.n+25;s.idle=s.lock+10;return;
  case Cleave:
   telegraph(Cleave,a,cleaveAim(a,q),cleaveReach,20);
   s.locked=a;s.lock=s.n+20;s.idle=s.lock+impactLife;s.nextCleave=s.n+s.cooldown(125);
   SC2Ground::Animate(b,p);return;
  case Spirit:
   if(spirit){
    telegraph(Spirit,spirit->at,{},bossRange(10.5f),18);retire(*spirit);s.idle=s.n+18+impactLife;
   }else{
    for(int i=0;i<2&&s.spirits.size()<6;i++){
     auto w=Throne::spawn(p,polar(center,36,s.n*.03f+i*turn/2),Wisp);
     if(w.id)s.spirits.push_back(w);
    }
    s.nextSpirit=s.n+20*second+extraCooldown;s.idle=s.n+12;
   }
   return;
  default:break;
 }
}
// A trail left by the arena, including while the King is channeling.
// One exposure clock per unit across the union prevents stacking and repeated
// entry hits. It survives the shift into the blade, as do the pools.
inline void soulIce(void* b,void* p){
 auto& s=state;
 Point q=pos(p);
 if(s.n>=s.nextPool){
  s.nextPool=s.n+poolInterval;
  if(std::none_of(s.pools.begin(),s.pools.end(),[&](const Shape& m){return !squared(m.from,q);}))
   s.pools.push_back({SoulPool,q,{},soulPoolRadius,s.n,0});
 }
 if(s.pools.empty())return;
 Domain::forTargets(s.game,p,Area,[&](void* v){
  auto at=pos(v);
  bool on=std::any_of(s.pools.begin(),s.pools.end(),[&](const Shape& m){return inside(at,m.from,m.r);});
  if(v==p){
   s.onIce=on;
   if(!on){s.iceTick=0;return;}
   if(!s.iceTick)s.iceTick=s.n+second;
   if(s.n<s.iceTick)return;
   s.iceTick=s.n+second;
   s.gain(5);
  }else{
   if(!on)return;
   auto id=Barbarian::Id(v);
   auto it=std::find_if(s.petIce.begin(),s.petIce.end(),[&](const IceContact& c){return c.id==id;});
   if(it==s.petIce.end()){s.petIce.push_back({id,s.n+second,s.n});return;}
   it->last=s.n;
   if(s.n<it->next)return;
   it->next=s.n+second;
  }
  hurt(b,v,10,0,Domain::Burn,false);
 });
 s.petIce.erase(std::remove_if(s.petIce.begin(),s.petIce.end(),[&](const IceContact& c){return c.last!=s.n;}),s.petIce.end());
}
inline void encounter(void* b,void* p){
 auto& s=state;
 ++s.n;
 s.tails.erase(std::remove_if(s.tails.begin(),s.tails.end(),[&](auto& m){return s.n>=m.end;}),s.tails.end());
 // The final threshold interrupts even a channel and removes its marks.
 if(s.phase==3||(!s.fury&&!s.rupture))phase(p);
 if(!inside(pos(p),center,s.radius()))move(p,s.safe(pos(p)));
 if(!inside(pos(b),center,s.radius()))move(b,s.safe(pos(b)));
 if(s.phase==4){
  if(s.n>=s.finish){
   s.failed=true;areaHit(b,p,arenaWide,100,0,Domain::Burn,false,false);return;
  }
  if(s.n>=s.drain){
   int before=Ramp::GetUnit(p,6,0);
   areaHit(b,p,arenaWide,5,0,Domain::Burn,false,false);
   if(!MonsterRuntime::Living(p)){s.failed=true;return;}
   // An unloaded target cannot consume a drain or release the guard.
   if(Ramp::GetUnit(p,6,0)<before){
    if(s.finalEntry)trace("first drain");
    s.finalEntry=false;s.drain=s.n+second;
   }
  }
 }else{
  if(s.n>=s.passive){s.passive+=75;s.gain(1);}
  prisons(p);soldiers(b);
  if(s.phase>=2)ghosts(p);
 }
 Domain::syncLife(b,fullLife,s.hp);
 detonate(b,p);
 if(MonsterRuntime::Living(p))soulIce(b,p);
 if(MonsterRuntime::Living(p))actions(b,p);
 s.lastBoss=pos(b);
}
inline void describe(Scene& scene){
 auto& s=state;
 scene.hud=true;scene.hp=s.hp;scene.boss=s.lastBoss;scene.souls=s.souls;scene.phase=s.phase;
 scene.radius=s.radius();scene.army=int(s.army.size());
 scene.furyLeft=s.nextFury>s.n?s.nextFury-s.n:0;
 scene.finalLeft=s.finish>s.n?s.finish-s.n:0;
 scene.hungerLeft=s.hunger>s.n?s.hunger-s.n:0;
 scene.onIce=s.onIce;scene.finalEntry=s.finalEntry;
 auto& all=scene.shapes;
 all.insert(all.end(),s.pools.begin(),s.pools.end());
 for(auto& q:s.hazards)all.push_back(q.shape);
 for(auto& q:s.tails)all.push_back(q);
 for(auto& q:s.cages)if(q.id)all.push_back({Prison,q.at,{},3,q.born,0});
 for(auto& q:s.army)if(q.id)all.push_back({Army,q.at,{},2,q.born,0});
 for(auto& q:s.spirits)if(q.id)all.push_back({Spirit,q.at,{},2,q.born,0});
 for(auto& q:s.pillars)all.push_back({Pillar,q.at,{},2.5f,q.born,0});
 for(auto& q:s.marks)all.push_back(q);
 if(s.hunger)all.push_back({Hunger,center,s.locked,s.radius(),s.hunger-75,s.hunger,0,true});
 if(s.fury&&s.channels)all.push_back({Fury,s.locked,{},s.radius(),s.channels-75,s.channels,0,true});
}
inline void closeTownPortals(){
 // The permanent red gate (60) needs its native destination to allow
 // re-entry from Harrogath. Only remove ordinary blue town portals (59).
 auto& s=state;
 if(s.n%25||!Barbarian::RoomDelete||!Barbarian::DeleteUnit)return;
 std::vector<void*> found;
 for(int bucket=0;bucket<128;++bucket){
  void* o=nullptr;
  std::memcpy(&o,static_cast<unsigned char*>(s.game)+0x2a30+8*bucket,8);
  for(unsigned links=0;o&&links<4096;++links){
   auto* raw=static_cast<unsigned*>(o);
   if(raw[0]==2&&raw[1]==59&&Arena::Level(o)==Area)found.push_back(o);
   std::memcpy(&o,static_cast<unsigned char*>(o)+0x158,8);
  }
 }
 for(auto* o:found){
  Barbarian::RoomDelete(SoulHarvest::Room(o),2,Barbarian::Id(o));
  Barbarian::DeleteUnit(s.game,o);
 }
}
inline void finish(void* p){
 auto& s=state;
 if(s.active){clearScene();s.pools.clear();s.petIce.clear();s.onIce=false;s.active=false;Arena::SealPortal::ThroneLocked=false;}
 if(s.dead||s.last-s.killedAt<12)return;
 auto* b=find(s.boss,King);
 if(!b)return;
 auto mode=static_cast<unsigned*>(b)[3];
 if(mode==12){s.dead=true;return;}
 if(mode==0||!Barbarian::ModeInfo||!Barbarian::ModeChange)return;
 alignas(8) unsigned char info[0x80]{};
 Barbarian::ModeInfo(b,0,info);std::memcpy(info+0x10,&p,8);s.killedAt=s.last;
 // A busy animation may reject death. Keep the kill committed and
 // retry on the next interval rather than reviving a one-HP boss.
 Barbarian::ModeChange(s.game,info,0);
}
// A2 packets do not carry the attack rate. Send it in the native slowed
// state before starting A2, so the client has the same 128-tick clock.
inline void prepareRise(void* actor){
 auto& s=state;
 if(!actor||!SC2League::Same(actor,Rising)||s.risePrepared)return;
 s.risePrepared=true;s.retryRise=s.last+introWarmup;
 constexpr int slowed=24;
 void* list=Ramp::OriginalList?Ramp::OriginalList(actor,slowed):nullptr;
 if(!list&&Curses::OriginalApply&&Barbarian::AncientExtra){
  // Same synchronous eligibility window as AncientBuffEligibility, only
  // on the private, unselectable stage actor, never the combat King.
  auto* row=static_cast<unsigned char*>(Barbarian::AncientExtra(Ramp::Version(s.game),Rising));
  if(row){
   auto saved=row[5];row[5]|=2;
   Curses::Curse request{actor,actor,0,1,16*int(second),68,-84,slowed,nullptr};
   list=Curses::OriginalApply(&request);
   row[5]=saved;
  }
 }
 if(list){
  Curses::Write(s.game,list,68,-84);
  SC2Ground::Refresh(actor,slowed);
 }
 int rate=Ramp::GetUnit(actor,68,0);
 if(!list||rate!=16){
  trace("rise rate fallback");
  Ramp::SetUnit(actor,68,list?100:16,0);
 }else trace("rise rate replicated");
}
// The same actor waits in NU and walks down in A2. A neutral clip can
// already be playing (or finished) when the player's client first sees it.
inline bool introduction(void* p,Scene& scene){
 auto& s=state;
 if(s.active&&!s.riseUntil)return false;
 if(!s.entered)s.entered=s.last;
 if(inside(pos(p),seat,approach))s.approached=true;
 auto* actor=alive(s.introActor.id,Rising);
 if(!actor){
  if(s.riseUntil)trace("rise actor lost");
  s.riseUntil=0;s.active=false;s.risePrepared=false;
  Arena::SealPortal::ThroneLocked=false;
  retire(s.introActor);Domain::reap();
  s.introActor=Throne::spawn(p,seat,Rising);
  s.introActor.born=s.last;
  if(s.approached)prepareRise(alive(s.introActor.id,Rising));
 }else if(s.riseUntil){
  if(s.last>=s.riseUntil){
   retire(s.introActor);Domain::reap();
   s.riseUntil=0;tail(Arrival,seat,{},8,20);
   return false;
  }
  auto left=s.riseUntil-s.last;
  if(static_cast<unsigned*>(actor)[3]==5){
   if(left==riseDuration-5||left==50)trace("rise A2 confirmed");
  }else if(left>3&&s.riseBreaks<2&&s.riseRetries<8){
   // A stray native neutral transition must not silently skip the walk.
   trace("rise A2 interrupted");++s.riseBreaks;
   s.active=false;s.riseUntil=0;s.retryRise=s.last+2;
  }
 }else if(s.approached&&!s.risePrepared){
  prepareRise(actor);
 }else if(s.approached&&s.last>=s.retryRise){
  // THA2HTH: 16 frames at 200 * 16% = 32/256 frames per tick.
  // Leave the final three ticks as a hold for the live actor handoff.
  if(Goblins::Move(s.game,actor,5,center.x,center.y)){
   s.active=true;s.riseUntil=s.last+riseDuration;trace("rise A2");openingCue();
   Arena::SealPortal::ThroneLocked=true;
  }else if(++s.riseRetries<8){
   if(s.riseRetries==1)trace("rise A2 retry");
   s.retryRise=s.last+4;
  }else{
   // A missing native mode must never lock a character out of the fight.
   trace("rise A2 unavailable");
   s.active=true;s.riseUntil=s.last+riseDuration;openingCue();
   Arena::SealPortal::ThroneLocked=true;
  }
 }
 scene.intro=true;scene.viewer=pos(p);scene.boss=seat;scene.welcome=s.last-s.entered;
 scene.riseLeft=s.riseUntil>s.last?s.riseUntil-s.last:0;
 return true;
}
inline void arenaFrame(void* p,Scene& scene){
 auto& s=state;
 if(s.lethal){finish(p);return;}
 if(introduction(p,scene))return;
 auto* b=find(s.boss,King);
 if(b&&!MonsterRuntime::Living(b)){
  // An external stat write must not stall the encounter clock or create a
  // second King. Recover a live actor, replace only an actual death mode.
  auto mode=static_cast<unsigned*>(b)[3];
  if(mode==0||mode==12)b=nullptr;
  else Domain::syncLife(b,fullLife,s.hp);
 }
 if(!b&&(!s.boss||++s.missing>=2*second)){
  auto replacement=Throne::spawn(p,s.lastBoss,King);
  if(replacement.id){
   s.boss=replacement.id;
   if(s.n)trace("restore actor");
   b=alive(s.boss,King);
  }
 }
 if(!b){
  // The encounter, timers and global health bar survive room streaming.
  if(s.n){scene.clock=s.n;scene.viewer=pos(p);describe(scene);}
  return;
 }
 s.missing=0;
 // Retry once at handoff only if the opening could not be started.
 if(!s.n){trace("combat");openingCue();}
 closeTownPortals();
 encounter(b,p);
 scene.clock=s.n;scene.viewer=pos(p);describe(scene);
}
inline void frame(void* g){
 if(!g||SC2League::Game!=g||SC2Ground::Game!=g||MonsterRuntime::Game!=g||
  !Arena::Level||!League::RoomAt||!League::RoomArea||!MonsterRuntime::Spawn)return;
 auto now=Ramp::Frame(g);auto& s=state;
 if(s.game==g&&now==s.last)return;
 for(auto* channel:{&openingVoice,&combatVoice})
  if(channel->device&&(s.game!=g||now-channel->start>=8*second))channel->close();
 reset(g,now);
 void* p=nullptr;bool confirmedExit=false;
 AuraFeatures::Units(g,0,[&](void* v){
  if(p)return;
  auto area=Arena::Level(v);
  if(area==Area&&MonsterRuntime::Living(v)){p=v;return;}
  if(s.entered&&Barbarian::Id(v)==s.playerId){
   auto mode=static_cast<unsigned*>(v)[3];
   confirmedExit=(area>0&&area!=Area)||mode==17||(area==Area&&Ramp::GetUnit(v,6,0)<=0);
  }
 });
 Scene scene{};scene.clock=now;
 if(p){
  s.playerId=Barbarian::Id(p);s.absent=0;
  arenaFrame(p,scene);
 }else if(s.lethal){
  finish(nullptr);
 }else if(s.active||s.introActor.id||s.entered){
  // A missing list entry or unloaded room is not a wipe. Retain the
  // encounter clock and actor IDs across transient lookup gaps.
  if(!confirmedExit&&++s.absent<=2*second)return;
  trace(confirmedExit?"wipe or exit":"lost player");stopVoice();
  if(s.openingPlayed&&s.n<45)Domain::stopSound();
  clearScene();
  if(s.boss)Domain::f.remnants.push_back({s.boss,King,s.last});
  s=Battle{};s.game=g;s.last=now;Arena::SealPortal::ThroneLocked=false;
  Domain::reap();
 }
 if(!Domain::f.remnants.empty()&&now%5==0)Domain::reap();
 if(!auras.empty())buffs(now,scene);
 present(std::move(scene));
}
