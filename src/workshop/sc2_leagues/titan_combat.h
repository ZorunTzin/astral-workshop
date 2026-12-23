// Inside Titan. Time is measured in server frames, even if a room streams out.
inline bool coneHit(Point a,Point aim,Point q,float r){
 if(!inside(a,q,r))return false;
 if(!squared(q,a))return true;
 const float axis=squared(aim,a)?std::atan2(float(aim.y-a.y),float(aim.x-a.x)):0.f;
 const float angle=std::atan2(float(q.y-a.y),float(q.x-a.x));
 return std::abs(std::remainder(angle-axis,turn/3.f))<=powerHalfAngle+1e-6f;
}
inline bool contains(const Shape& m,Point q){
 if(m.kind==Power)return coneHit(m.from,m.to,q,m.r);
 if(m.kind==Shard)return Council::lineHit(m.from,m.to,q,m.r);
 return inside(q,m.to,m.r);
}
inline void damage(void* b,void* p,Shape mark,float pct,int flat,Domain::Kind type){
 Domain::forTargets(state.game,p,Area,[&](void* v){
  auto q=pos(v);
  if(!contains(mark,q))return;
  Domain::Mark hit{q,state.last,1,pct,flat,false,false,type};
  Domain::hurt(b,MonsterRuntime::Key(v),hit,false,Area);
 });
}
inline void shatterWorld(void* b,void* p){
 auto& s=state;
 // Take the clock out of play before any synchronous death or loot callback.
 if(!s.failed){
  s.failed=true;s.anchor=pos(p);stop();stone(6);
  tail(Snap,center,center,52,30);
 }
 // A scripted wipe includes even allies that normally ignore aggro.
 std::vector<Domain::Id> followers;
 auto ally=[&](void* v){
  return Arena::Level(v)==Area&&MonsterRuntime::Living(v)&&
   (MonsterRuntime::Opponent(v)||(Curses::Owner&&Curses::Owner(s.game,v)==p));
 };
 AuraFeatures::Units(s.game,1,[&](void* v){
  if(ally(v))followers.push_back(MonsterRuntime::Key(v));
 });
 for(auto key:followers){
  auto* v=MonsterRuntime::Find(key);
  if(v&&ally(v))fatal(s.game,b,v,Ramp::GetUnit(v,6,0));
 }
 if(MonsterRuntime::Living(p))fatal(s.game,b,p,Ramp::GetUnit(p,6,0));
}
inline void resolve(void* b,void* p,Shape m){
 auto& s=state;
 if(m.kind!=Time&&m.kind!=Soul)tail(m.kind,m.from,m.to,m.r,16);
 switch(m.kind){
  case Crush:damage(b,p,m,12,2400,Domain::Physical);break;
  // Star Shard is pure max-life damage. Only Power adds a resistible magic hit.
  case Shard:damage(b,p,m,100,0,Domain::Burn);break;
  case Power:damage(b,p,m,75,1000,Domain::Blade);break;
  case Space:{
   // A blocked landing must not shift the displayed damage circle.
   bool landed=move(b,m.to);
   for(int i=0;!landed&&i<4;++i)landed=move(b,polar(m.to,3,i*turn/4));
   if(!landed)s.next[Space]=s.last+second;
   damage(b,p,m,60,5000,Domain::Wave);break;
  }
  case Reality:{
   retireMirrors();
   for(int i=0;i<2;++i){
    Point pt=polar(pos(b),11,std::atan2(float(pos(p).y-pos(b).y),float(pos(p).x-pos(b).x))+(i?1:-1)*.84f);
    if(auto* u=spawn(p,Echo,pt))s.echoes[i]={Barbarian::Id(u),s.last+6*second};
   }
   break;
  }
  case Shatter:damage(b,p,m,50,5000,Domain::Burn);break;
  case Soul:s.drain=s.last+second;s.drainEnd=s.last+5*second;break;
  case Time:
   s.anchor=pos(p);s.saved=s.hp;s.rewind=s.last+4*second;
   break;
  case Rift:damage(b,p,m,80,5000,Domain::Blade);break;
  default:break;
 }
}
inline void advance(void* b,void* p){
 auto& s=state;
 for(auto& m:s.echoes)if(m.id){
  auto* u=find(m.id,Echo);
  if(!u||!MonsterRuntime::Living(u)||s.last>=m.expires){retire(m.id,Echo);m={};continue;}
  if((m.expires-s.last)%5==0){
   auto pt=pos(p);
   if(!inside(pos(u),pt,3))Goblins::Move(s.game,u,2,pt.x,pt.y);
  }
 }
 if(s.rewind&&s.last>=s.rewind){
  s.rewind=0;s.hp=s.saved;Domain::syncLife(b,fullLife,s.hp);
  if(SoulHarvest::Refresh)SoulHarvest::Refresh(b);

  move(p,s.anchor);
  extra(Rift,s.anchor,riftHit.radius,riftHit.lead);
  s.freeAt=std::max(s.freeAt,s.last+riftHit.lead);
 }
 if(s.drain){
  if(!inside(pos(b),pos(p),spells[Soul].radius))s.drain=0;
  while(s.drain&&s.last>=s.drain&&MonsterRuntime::Living(p)){
   Domain::Mark hit{pos(p),s.last,1,10,0,false,false,Domain::Burn};
   Domain::hurt(b,MonsterRuntime::Key(p),hit,false,Area);
   s.drain=s.drain>=s.drainEnd?0:s.drain+second;
  }
 }
 for(size_t i=0;i<s.pending.size()&&MonsterRuntime::Living(p);){
  auto m=s.pending[i];if(s.last<m.end){++i;continue;}
  s.pending.erase(s.pending.begin()+i);resolve(b,p,m);
 }
 if(s.cast.warning&&s.last>=s.cast.end&&MonsterRuntime::Living(p)){
  auto m=s.cast;s.cast={};resolve(b,p,m);
  s.freeAt=s.last+(m.kind>=Power?8:12);
 }
}
inline void windup(void* b,void* p,Effect kind){
 auto& s=state;
 const auto& spec=spells[kind];
 auto a=pos(b),q=pos(p);
 if(kind==Shard){
  if(!squared(a,q))++q.x;
  q=towards(a,q,46);
 }
 if(kind==Space)q=safe(polar(q,5,s.last*1.73f),46);
 if(kind==Reality)q=a;
 if(kind==Time)a=q;
 s.next[kind]=s.last+spec.cooldown;
 s.cast={kind,a,q,spec.radius,s.last,s.last+spec.lead,0,true};
 Goblins::Move(s.game,b,kind==Crush?4:5,q.x,q.y);
 if(kind!=Reality&&kind!=Soul)Throne::warn();
}
// Prefer a standoff of 10–16 yards. Close long gaps, back away from
// melee, and strafe between casts. At the rim, try both tangents before
// turning inward. Never issue a walk order through a wall or during a cast.
inline void casterStep(void* b,Point at,Point target){
 auto& s=state;
 if(s.last<s.stepAt||static_cast<unsigned*>(b)[3]!=1)return;
 const bool close=inside(at,target,15),tooFar=!inside(at,target,24);
 const float side=((s.last-s.start)/(2*second))%2?1.f:-1.f;
 const float axis=std::atan2(float(at.y-target.y),float(at.x-target.x));
 const float dir=close?axis:tooFar?axis+turn*.5f:axis+side*turn*.25f;
 const float distance=close?10.f:tooFar?12.f:7.f;
 for(float offset:{0.f,.125f,-.125f,.25f,-.25f,.333f,-.333f}){
  auto goal=polar(at,distance,dir+side*offset*turn);
  if(!inside(goal,center,49))continue;
  if(close&&squared(goal,target)<=squared(at,target))continue;
  if(tooFar&&squared(goal,target)>=squared(at,target))continue;
  if(!close&&!tooFar&&inside(goal,target,12))continue;
  if(Goblins::Move(s.game,b,2,goal.x,goal.y)){
   s.stepAt=s.last+(close||tooFar?10:17);return;
  }
 }
 s.stepAt=s.last+5;
}
inline void actions(void* b,void* p){
 auto& s=state;
 if(s.cast.warning||s.rewind)return;
 auto a=pos(b),q=pos(p);
 if(Assassin::SetTarget&&s.last>=s.targetAt){s.targetAt=s.last+10;Assassin::SetTarget(b,p);}
 if(s.last>=s.freeAt){
  // A fresh stone (ready time zero) goes first. Space takes the next
  // available slot when due. All remaining spells rotate by ready time.
  int choice=-1;
  for(int k=Power+s.phase-1;k>=Crush;--k){
   if(s.last<s.next[k]||(k==Crush&&!inside(a,q,12))||
      ((k==Soul||k==Power)&&!inside(a,q,spells[k].radius))||
      (k==Shard&&!inside(a,q,46)))continue;
   if(!s.next[k]){choice=k;break;}
   if(choice<0||k==Space||(choice!=Space&&s.next[k]<s.next[choice]))choice=k;
  }
  if(choice>=0){windup(b,p,Effect(choice));return;}
  if(inside(a,q,4)&&s.last>=s.meleeAt){
   s.meleeAt=s.last+65;s.freeAt=s.last+17;
   Goblins::Move(s.game,b,4,q.x,q.y);
   Domain::Mark hit{q,s.last,1,0,6000,false,false,Domain::Physical};
   Domain::hurt(b,MonsterRuntime::Key(p),hit,false,Area);
   return;
  }
 }
 casterStep(b,a,q);
}
inline void describe(Scene& scene){
 auto& s=state;
 scene.hud=true;scene.boss=s.place;scene.phase=s.phase;scene.hp=s.hp;
 scene.introLeft=s.start>s.last?s.start-s.last:0;
 scene.elapsed=scene.introLeft?0:std::min(duration,s.last-s.start);
 auto& out=scene.shapes;
 out.insert(out.end(),s.tails.begin(),s.tails.end());
 if(s.failed)return;
 out.push_back({Beacon,s.place,s.place,4,s.last,0});
 if(s.cast.warning){
  auto m=s.cast;
  if(m.kind==Soul){m.from=s.place;m.to=scene.viewer;}
  if(m.kind==Reality)m.from=s.place;
  out.push_back(m);
 }
 if(s.drain)out.push_back({Soul,s.place,scene.viewer,spells[Soul].radius,s.drainEnd-5*second,s.drainEnd});
 if(s.rewind)out.push_back({Time,s.anchor,scene.viewer,riftHit.radius,s.rewind-4*second,s.rewind,float(s.saved)});
 out.insert(out.end(),s.pending.begin(),s.pending.end());
}
inline void arena(void* p,Scene& scene){
 auto& s=state;
 scene.viewer=pos(p);
 if(!inside(scene.viewer,center,51)){move(p,safe(scene.viewer));scene.viewer=pos(p);}
 auto* b=find(s.boss,Boss);
 if(b&&!MonsterRuntime::Living(b)){
  auto mode=static_cast<unsigned*>(b)[3];
  if(!mode||mode==12)b=nullptr;
  else Domain::syncLife(b,fullLife,s.hp);
 }
 if(!b&&(!s.boss||++s.missing>=50)){
  b=spawn(p,Boss,s.place);
  if(b)s.boss=Barbarian::Id(b);
 }
 if(!s.phase){
  if(!b)return;
  s.start=s.last+intro;s.place=pos(b);
  s.next[Crush]=s.start+35;s.next[Shard]=s.start+58;s.next[Power]=s.start+12;
  s.freeAt=s.start+10;Arena::SealPortal::TitanLocked=true;
  stone(1);
 }
 std::erase_if(s.tails,[&](auto& m){return s.last>=m.end;});
 if(s.last>=s.start+duration){
  // A missing actor may delay the visual hit, never the deadline or defeat.
  shatterWorld(b?b:p,p);
 }else if(s.last>=s.start){
  int phase=1+int((s.last-s.start)/phaseTicks);
  if(phase>s.phase){
   stone(phase);
   s.next[Power+phase-1]=0;
  }
  if(b){
   if(!inside(pos(b),center,51))move(b,safe(pos(b)));
   advance(b,p);
   if(MonsterRuntime::Living(p))actions(b,p);
  }
 }
 if(b){s.missing=0;Domain::syncLife(b,fullLife,s.hp);s.place=pos(b);}
 scene.viewer=pos(p);describe(scene);
}
