// Included in namespace Ailments. Secondary packets have no weapon events.
inline int defended(void* a,void* v,int k,int power){
 int resistance=std::clamp(Ramp::GetUnit(v,resist[k],0),-100,100);
 int damage=percent(power,100-resistance);
 if(!damage)return 0;
 alignas(8) unsigned char packet[0x180]{};
 packet[4]=1;
 std::memcpy(packet+offset[k],&damage,4);
 std::memcpy(packet+0x134,&damage,4);
 MonsterModifiersNative::Damage(game,a,v,packet);
 if(MonsterRuntime::Game==game&&MonsterRuntime::Protected(v))AuraFeatures::ScaleResolvedDamage(packet,1,10);
 return Barbarian::ReadDamage(packet,0x134);
}
// Called only after the ignore checks, amplification and encounter caps.
// Normal hits already went through ExecuteEvents. OnDamage alone finalizes
// reactions and death; it does not debit life for a synthetic hit.
inline void commitSecondary(void* v,void* packet){
 if(!secondary||packet!=secondary->packet||!Curses::Monster(v))return;
 int loss=Barbarian::ReadDamage(packet,0x134);
 int hp=Ramp::GetUnit(v,6,0);
 if(loss<=0||hp<=0)return;
 // Match native fixed-point rounding: a remainder below 1 HP is lethal.
 int left=hp-loss;
 if(left<256)left=0;
 Ramp::SetUnit(v,6,left,0);
 int actual=Ramp::GetUnit(v,6,0);
 if(actual<=0)static_cast<unsigned char*>(packet)[4]|=2;
 else {
  Domain::clearFatal(packet);
  if(SoulHarvest::Refresh)SoulHarvest::Refresh(v);
 }
 Audit::loss(secondary->reaction,v,hp,actual);
}
inline void deliver(void* a,void* v,int k,int power,bool resolved=false,Reaction reaction=None){
 if(power<=0||!Curses::OriginalDamage||!Ramp::SetUnit||!MonsterRuntime::Living(v)||
    !GuardianCombat::Hostile(game,v)||locked(v))return;
 if(resolved&&Ramp::GetUnit(v,resist[k],0)>=100)return;
 int damage=resolved?power:defended(a,v,k,power);
 if(!damage)return;
 alignas(8) unsigned char packet[0x180]{};
 packet[4]=1;
 std::memcpy(packet+offset[k],&damage,4);
 std::memcpy(packet+0x134,&damage,4);
 SecondaryHit hit{packet,reaction};
 auto previous=secondary;
 secondary=&hit;++Curses::ProcDepth;
 Curses::OnDamage(game,a,v,packet);
 --Curses::ProcDepth;secondary=previous;
}
inline void* match(unsigned id,unsigned cls,int zone){
 void* v=Curses::Find(game,1,id);
 return v&&static_cast<unsigned*>(v)[1]==cls&&area(v)==zone&&MonsterRuntime::Living(v)&&
        GuardianCombat::Hostile(game,v)&&!locked(v)?v:nullptr;
}
struct Nearby {unsigned id,cls;int distance;Domain::Point at;};
template<class F> inline void nearby(const Event& q,int radius,int limit,bool self,F fn){
 std::array<Nearby,128> pool{};int count=0;
 AuraFeatures::Units(game,1,[&](void* v){
  if(count>=int(pool.size())||(!self&&Barbarian::Id(v)==q.id)||!Curses::Monster(v)||area(v)!=q.area)return;
  auto p=Domain::pos(v);auto dx=std::int64_t(p.x)-q.at.x,dy=std::int64_t(p.y)-q.at.y;
  auto d=dx*dx+dy*dy;
  if(d<=radius*radius&&GuardianCombat::Hostile(game,v)&&!locked(v))
   pool[count++]={Barbarian::Id(v),static_cast<unsigned*>(v)[1],int(d),p};
 });
 if(limit<count)std::sort(pool.begin(),pool.begin()+count,[](auto x,auto y){
  return x.distance!=y.distance?x.distance<y.distance:x.id<y.id;
 });
 for(int i=0;i<count&&limit>0;++i){
  auto& p=pool[i];auto v=match(p.id,p.cls,q.area);
  if(v&&fn(v,p.at))--limit;
 }
}
inline void dispatch(Event q){
 auto a=Curses::Find(game,0,q.owner);
 if(!Curses::Player(a)||area(a)!=q.area)return;
 auto v=match(q.id,q.cls,q.area);
 auto send=[&](void* target,int kind,int value,bool resolved=false){
  deliver(a,target,kind,value,resolved,q.reaction);
 };
 auto splash=[&](int radius,int kind,int scale,bool self=true){
  nearby(q,radius,128,self,[&](void* victim,Domain::Point){send(victim,kind,percent(q.power,scale));return true;});
 };
 auto flash=[&](int k,int radius,unsigned frames=13){
  Visual::add(q.area,q.at,q.at,k,last,frames,radius);
 };
 auto arc=[&](int hits,int value){
  auto tail=q.at;
  nearby(q,12,hits,false,[&](void* victim,Domain::Point p){
   if(Ramp::GetUnit(victim,resist[Lightning],0)>=100)return false;
   Visual::add(q.area,tail,p,Lightning,last,9,0,q.reaction==Discharge?Discharge:None);
   send(victim,Lightning,value);tail=p;return true;
  });
 };
 switch(q.type){
 case Event::Burn:if(v)send(v,Fire,q.power,true);break;
 case Event::Arc:if(v)arc(1,q.power);break;
 case Event::Nova:flash(Magic,9);splash(9,Magic,100);break;
 case Event::Ice:flash(Cold,9);splash(9,Cold,100,false);break;
 case Event::Spread:
  flash(Fire,9);
  nearby(q,9,3,false,[&](void* victim,Domain::Point p){
   int power=defended(a,victim,Fire,q.power);
   if(!percent(power,15))return false;
   if(auto t=track(victim)){
    auto r=t->apply(Fire,last,q.owner,q.skill,power,q.bonus,t->boss,q.power);
    native(*t,a,victim,Fire,r,q.skill);
    if(r.changed)Visual::add(q.area,q.at,p,Fire,last,10,0);
    return r.changed;
   }
   return false;
  });
  break;
 case Event::Cloud:case Event::Pool:
  if(q.ticks==3&&q.type==Event::Cloud)flash(Poison,7,75);
  splash(7,q.type==Event::Cloud?Poison:Fire,100);break;
 case Event::Rot:if(v)send(v,Magic,q.power);break;
 case Event::Combo:{
  q.power=percent(q.power,100+q.bonus);
  Visual::reaction(q.area,q.at,q.reaction,last,q.id,q.cls);
  switch(q.reaction){
  case Overload:splash(12,Fire,90);splash(12,Lightning,90);break;
  case ThermalShock:if(v)send(v,Cold,percent(q.power,250));break;
  case Combustion:
   if(v){
    // The existing poison is already mitigated. Compare it to the new
    // burst after defenses, never add both or apply resistances twice.
    int burst=defended(a,v,Poison,percent(q.power,200));
    send(v,Poison,std::max(burst,percent(q.stored,100+q.bonus)),true);
   }
   break;
  case Superconduct:
   // The four-second debuff is already active. At neutral resistance
   // the two impacts therefore deal 2 * 80% * 1.15 = 184%.
   if(v)send(v,Cold,percent(q.power,80));
   if(auto other=match(q.id,q.cls,q.area))send(other,Lightning,percent(q.power,80));
   break;
  case Discharge:{
    int value=amount(std::int64_t(percent(q.stored,100+q.bonus))+percent(q.power,140));
    if(v)send(v,Lightning,value);
    arc(4,value);break;
   }
  case SoulRot:case Rupture:
   q.type=q.reaction==SoulRot?Event::Rot:Event::Pool;
   q.power=percent(q.power,q.type==Event::Rot?70:60);
   q.ticks=3;queue(q);return;
  case Shatter:splash(9,Physical,190);break;
  default:break;
  }break;
 }
 }
 if(--q.ticks>0){q.next=last+25;queue(q);}
}
