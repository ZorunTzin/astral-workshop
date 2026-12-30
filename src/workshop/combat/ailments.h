#pragma once
#include "ailment_source.h"
#include "ailment_visuals.h"
#include <unordered_map>
namespace Ailments {
constexpr int FirstState=396,ConductState=402,RotState=403;
struct Target : Status {
 unsigned id=~0u,cls=~0u;
 int area=0;
 Domain::Point at{};
 bool boss,dead=false,ownFreeze=false;
 unsigned poisonRoll=~0u,poisonOwner=~0u;
 int poisonSkill=0;
 // Fire Wall and Burning Shroud share many overlapping ground segments.
 // Count failed rolls too. The two spells have independent windows.
 struct Window {unsigned owner=~0u,next=0;} walls[2];
};
struct Event {
 unsigned owner,id,cls;
 int area;
 Domain::Point at;
 int power,skill;
 enum Type {Burn,Arc,Nova,Spread,Ice,Cloud,Combo,Pool,Rot} type;
 Reaction reaction=None;
 int bonus=0,stored=0;
 unsigned next=0;
 int ticks=1;
};
inline std::unordered_map<unsigned,Target> targets;
inline std::vector<Event> pending;
inline unsigned nextFrame=0;
// Bounded diagnostics for live play. At most one sample, one roll and
// one successful application per spell, plus the first of each reaction.
namespace Audit {
 struct Trace {bool packet=false,roll=false,applied=false;};
 inline std::array<Trace,std::size(Spells)> traces{};
 inline std::array<bool,std::size(Visual::reactions)> combos{};
 inline std::array<unsigned,std::size(Visual::reactions)> samples{};
 inline void loss(Reaction r,void* v,int before,int after){
  if(!Ramp::Log||r==None||samples[r]>=3)return;
  ++samples[r];
  char text[190];
  std::snprintf(text,sizeof text,"Spell combo: %s target=%u frame=%u HP=%.2f -> %.2f loss=%.2f",
    Visual::reactions[r],Barbarian::Id(v),last,before/256.,after/256.,(before-after)/256.);
  Ramp::Log(text);
 }
 inline void packet(const Spell* s,void* p,unsigned flags){
  if(!Ramp::Log||!s)return;
  auto& t=traces[s-Spells];if(t.packet)return;
  t.packet=true;
  char line[180];
  std::snprintf(line,sizeof line,"Spell status: skill=%d %s flags=%x component=%d total=%d",
    s->id,Visual::names[s->kind],flags,Barbarian::ReadDamage(p,offset[s->kind]),Barbarian::ReadDamage(p,0x134));
  Ramp::Log(line);
 }
 inline void result(const Spell& s,int odds,bool applied,Reaction r=None){
  if(!Ramp::Log)return;
  auto def=spell(s.id);if(!def)return;
  auto& t=traces[def-Spells];
  bool& sent=r!=None?combos[r]:(applied?t.applied:t.roll);
  if(sent)return;
  sent=true;char line[160];
  std::snprintf(line,sizeof line,"Spell status: skill=%d %s base=%d bonus=%d chance=%d%% %s",
    s.id,Visual::names[s.kind],s.chance,odds-s.chance,odds,r!=None?Visual::reactions[r]:(applied?"applied":"roll"));
  Ramp::Log(line);
 }
}
inline bool ready(void* g){
 auto key=WorkshopPlayer::SessionKey.load();
 if(!g||!WorkshopPlayer::Current(key))return false;
 unsigned n=Ramp::Frame(g);
 if(session!=key||g!=game||n<last){
  targets.clear();pending.clear();probeCount=0;tickDepth=0;nextFrame=0;
  manual=custom={};for(auto& f:flights)f={};
  session=key;game=g;Visual::reset();Audit::traces={};Audit::combos={};Audit::samples={};
 }
 last=n;return true;
}
inline bool boss(int cls){
 auto& classes=EliteResistance::BossClasses;
 return EliteResistance::Uberboss(cls)||std::find(std::begin(classes),std::end(classes),cls)!=std::end(classes);
}
inline int area(void* v){return Barbarian::AuraArea?Barbarian::AuraArea(v):0;}
inline Target* find(void* v){
 if(!Curses::Monster(v))return nullptr;
 auto it=targets.find(Barbarian::Id(v));
 return it!=targets.end()&&it->second.cls==static_cast<unsigned*>(v)[1]?&it->second:nullptr;
}
inline bool locked(void* v){
 return Titan::actor(v)||static_cast<int*>(v)[1]==Throne::King||
  Throne::block(game,v,nullptr)||Domain::immune(game,v)||Council::block(game,v,nullptr)||
  Swarm::block(game,v,nullptr)||Siege::Immune(game,v)||SC2League::Immune(v);
}
inline Target* track(void* v){
 auto id=Barbarian::Id(v);
 if(targets.size()>=1024&&!targets.count(id))return nullptr;
 auto& t=targets[id];
 unsigned cls=static_cast<unsigned*>(v)[1];
 if(t.cls!=cls||t.id!=id){
  t=Target{};
  t.id=id;t.cls=cls;t.boss=boss(cls);t.area=area(v);
 }
 t.at=Domain::pos(v);
 return &t;
}
inline void queue(const Event& e){
 if(e.power>0&&pending.size()<2048)pending.push_back(e);
}
inline Event event(const Target& t,const Effect& e,Event::Type type,int value){
 return {e.owner,t.id,t.cls,t.area,t.at,percent(value,100+e.bonus),e.skill,type};
}
// Timed, ungrouped native lists keep stat changes independent of curses,
// equipment and other modifiers. Never overwrite the monster's base stats.
inline void expires(void* u,void* list,unsigned end){
 Ramp::SetExpiry(list,int(end));Ramp::Schedule(game,u,12,int(end),0,0,0);
}
inline void* timed(void* owner,void* v,int skill,int state,int frames){
 if(!Ramp::OriginalList||!Curses::OriginalApply)return nullptr;
 void* list=Ramp::OriginalList(v,state);
 if(!list){
  Curses::Curse req{owner,v,skill,1,frames,-1,0,state,nullptr};
  list=Curses::OriginalApply(&req);
 }
 if(list){
  expires(v,list,last+frames);
  if(SoulHarvest::MarkGfxDirty)SoulHarvest::MarkGfxDirty(v,state,1);
 }
 return list;
}
inline void clear(void* v,int state){
 auto list=Ramp::OriginalList(v,state);if(!list)return;
 auto zero=[&](int stat){Curses::Write(game,list,stat,0);};
 switch(state){
 case FirstState+Cold:for(int s:{67,68,105})zero(s);break;
 case FirstState+Poison:zero(45);zero(74);break;
 case FirstState+Physical:zero(36);zero(171);break;
 }
 expires(v,list,last+1);
 if(SoulHarvest::MarkGfxDirty)SoulHarvest::MarkGfxDirty(v,state,0);
}
inline void native(Target& t,void* a,void* v,int k,const Result& r,int skill){
 if(!r.changed)return;
 if(r.reaction!=None){
  clear(v,FirstState+k);clear(v,FirstState+r.partner);
  if(t.ownFreeze&&(k==Cold||r.partner==Cold)){clear(v,1);t.ownFreeze=false;}
  if(r.reaction==Superconduct){
   if(auto l=timed(a,v,skill,ConductState,conductFrames))
    for(int s:resist)Curses::Write(game,l,s,t.boss?-7:-15);
  }
  if(r.reaction==SoulRot)timed(a,v,skill,RotState,pulseFrames);
  queue({Barbarian::Id(a),t.id,t.cls,t.area,t.at,r.power,skill,Event::Combo,r.reaction,bonus(a,7),r.stored});
  return;
 }
 const int divisor=t.boss?2:1;
 if(auto l=timed(a,v,skill,FirstState+k,statusFrames)){
  if(k==Cold)for(int s:{67,68,105})Curses::Write(game,l,s,-t.slow(last,t.boss));
  if(k==Poison){
   Curses::Write(game,l,45,-25/divisor);
   // Suppress positive regeneration without blocking the native poison,
   // burn or Open Wounds event chain.
   int regen=Curses::BaseGet?Curses::BaseGet(v,74,0):0;
   Curses::Write(game,l,74,-std::max(0,regen));
  }
  if(k==Physical){Curses::Write(game,l,36,-20/divisor);Curses::Write(game,l,171,-50/divisor);}
 }
 if(r.freeze&&!Ramp::OriginalList(v,1))t.ownFreeze=timed(a,v,skill,1,38)!=nullptr;
}
inline void advance(Target& t,bool dead);
inline bool ownPoison(void* list,unsigned owner){
 if(!list)return false;
 int type=Curses::ListOwnerType?Curses::ListOwnerType(list):0;
 if(!Curses::ListOwnerId)return type==0;
 auto id=unsigned(Curses::ListOwnerId(list));
 if(type==0)return id==owner;
 if(type!=3)return false;
 // A native poison may identify the missile. Only accept a verified
 // player spell from the current session, even after the missile expired.
 auto& f=flights[id%flights.size()];
 auto s=spell(f.tag.skill);
 return f.id==id&&f.tag.owner==owner&&s&&s->kind==Poison;
}
inline void proc(void* a,void* v,const Spell& s,int power){
 if(power<=0||!Curses::Player(a)||!GuardianCombat::Hostile(game,v)||locked(v))return;
 const auto owner=Barbarian::Id(a);
 if(s.id==51||s.id==482){
  auto t=track(v);if(!t)return;
  auto& gate=t->walls[s.id==482];
  if(gate.owner==owner&&last<gate.next)return;
  gate={owner,last+13};
 }
 if(s.kind==Poison){
  // Deduplicate a resolved packet and its native poison-list notification.
  auto t=track(v);if(!t)return;
  if(t->poisonRoll==last&&t->poisonOwner==Barbarian::Id(a)&&t->poisonSkill==s.id)return;
  t->poisonRoll=last;t->poisonOwner=Barbarian::Id(a);t->poisonSkill=s.id;
 }
 int odds=chance(s.chance,bonus(a,s.kind));
 Audit::result(s,odds,false);
 if(int(SetSelectors::Draw(100))>=odds)return;
 auto t=track(v);if(!t)return;
 // Resolve an expired nova or final tick even if this hit arrived
 // on the boundary before the server frame pump.
 if(t->effects[s.kind].end&&t->effects[s.kind].end<=last)advance(*t,false);
 // Decaying lasts longer than the ordinary poison. Only a live payload
 // can complete Combustion. Snapshot it here so a new poison applied
 // before dispatch cannot be accidentally removed or detonated instead.
 void* dot=nullptr;
 int remaining=0;
 if((s.kind==Fire&&t->effects[Poison].active(last))||
    (s.kind==Poison&&t->effects[Fire].active(last))){
  dot=Ramp::OriginalList(v,2);
  unsigned end=Ramp::ExpireFrame(dot);
  if(end>last&&ownPoison(dot,s.kind==Poison?owner:t->effects[Poison].owner))
   remaining=amount(std::int64_t(rate(dot))*(end-last));
 }
 auto r=t->apply(s.kind,last,owner,s.id,power,bonus(a,6),t->boss,0,remaining>0);
 if(r.reaction==Combustion){
  // Keep the two-spell mean for the burst and snapshot the resolved poison
  // separately. Converting a long poison should never lose its remaining HP.
  r.stored=remaining;
  Curses::Write(game,dot,74,0);expires(v,dot,last+1);
 }
 native(*t,a,v,s.kind,r,s.id);
 if(r.changed){
  Audit::result(s,odds,true,r.reaction);
  if(r.reaction==None)Visual::applied(t->area,t->at,t->id,s.kind,t->effects[s.kind].stacks,last);
 }
}
inline void amplify(void* g,void* v,void* p){
 if(!p||targets.empty()||!ready(g))return;
 if(auto t=find(v))if(auto n=t->shock(last,t->boss)){
  AuraFeatures::ScaleResolvedDamage(p,100+n,100);
  if(Barbarian::ReadDamage(p,0x134)>=Ramp::GetUnit(v,6,0))static_cast<unsigned char*>(p)[4]|=2;
 }
}
inline void hit(void* g,void* a,void* v,void* p){
 if(!p||!a||a==v||!Curses::Monster(v)||!ready(g))return;
 unsigned short flags=0;std::memcpy(&flags,static_cast<unsigned char*>(p)+4,2);
 auto tag=current(a);
 auto s=tag.skill?spell(tag.skill):nullptr;
 if(s){
  if(*static_cast<unsigned*>(a)==3)a=Curses::Find?Curses::Find(g,0,tag.owner):nullptr;
  if(!Curses::Player(a)||Barbarian::Id(a)!=tag.owner)s=nullptr;
 }
 Audit::packet(s,p,flags);
 // Ignore block, dodge and reflected packets. Only Miasma Chain uses
 // SoftHit. Some verified missiles have ResultFlags 4 (6 on a kill).
 if(flags&0x83b0)return;
 unsigned result=flags&~2u;
 if(flags&0x4000){
  if(!s||s->id!=399)return;
  result&=~0x4000u;
  if(result!=1&&result!=4&&result!=5)return;
 }
 if(!(flags&1)&&(!s||result!=4))return;
 int total=Barbarian::ReadDamage(p,0x134);
 if(auto t=find(v);t&&total>0){
  if(!secondary)t->absorb(last,total);
  if(!secondary&&!t->boss&&t->effects[Physical].active(last)&&t->stagger<=last&&
     SetSelectors::Draw(100)<15&&!Ramp::OriginalList(v,21)){
   t->stagger=last+25;timed(a,v,t->effects[Physical].skill,21,6);
  }
 }
 if(!s)return;
 int part=Barbarian::ReadDamage(p,offset[s->kind]);
 if(s->kind==Poison){
  if(part>0){
   // The engine can install poison after this callback. With fire on
   // the target, wait for that list before selecting the reaction.
   if(auto t=find(v);t&&t->effects[Fire].active(last))
    recordPoison(v,Ramp::OriginalList(v,2),tag,part);
   else proc(a,v,*s,amount(25LL*part));
  }
 }else if(total>0&&part>0)proc(a,v,*s,std::min(part,total));
}
inline void death(void* g,unsigned id,int cls){
 if(g!=game)return;
 auto it=targets.find(id);if(it!=targets.end()&&it->second.cls==unsigned(cls))it->second.dead=true;
}
inline void poisonChecks(){
 auto count=probeCount;probeCount=0;
 for(unsigned i=0;i<count;++i){
  auto& p=probes[i];
  void* v=Curses::Find(game,1,p.id);
  if(!v||static_cast<unsigned*>(v)[1]!=p.cls||!GuardianCombat::Hostile(game,v))continue;
  if(auto t=find(v);t&&t->poisonRoll==p.frame&&t->poisonOwner==p.tag.owner&&t->poisonSkill==p.tag.skill)continue;
  auto list=Ramp::OriginalList(v,2);int dot=rate(list);
  auto end=Ramp::ExpireFrame(list);
  if(!dot||end<=last||(dot==p.rate&&end==p.end&&p.packetFirst!=dot))continue;
  if(!ownPoison(list,p.tag.owner))continue;
  auto a=Curses::Find(game,0,p.tag.owner);
  if(a&&Barbarian::SameAuraArea(a,v))proc(a,v,*spell(p.tag.skill),amount(25LL*dot));
 }
}
inline void advance(Target& t,bool dead){
 for(int i=0;i<Count;++i){
  auto& e=t.effects[i];if(!e.end)continue;
  if(i==Magic&&(dead||e.end<=last)) {
   queue(event(t,e,Event::Nova,t.store));t.store=0;
  }
  if(dead){
   if(e.active(last)){
    if(i==Fire){
     auto spread=event(t,e,Event::Spread,e.power);spread.power=e.seed?e.seed:e.power;spread.bonus=e.bonus;queue(spread);
    }
    if(i==Cold&&t.frozen>last)queue(event(t,e,Event::Ice,percent(e.power,75)));
    if(i==Poison){auto q=event(t,e,Event::Cloud,percent(e.power,50));q.ticks=3;queue(q);}
   }
   continue;
  }
  if(i==Fire&&e.next<=last&&e.next<=e.end){queue(event(t,e,Event::Burn,percent(e.power,15)));e.next+=25;}
  if(i==Lightning&&e.next&&e.next<=last&&e.next<=e.end){
   queue(event(t,e,Event::Arc,percent(e.power,35)));e.next+=((e.end-e.next)%25==12?12:13);
  }
  if(e.end<=last)e={};
 }
 if(t.frozen<=last)t.ownFreeze=false;
}
#include "ailment_damage.inc"
inline void frame(void* g){
 if(!ready(g)||!Curses::Find||last<nextFrame)return;
 nextFrame=last+1;
 poisonChecks();
 for(auto it=targets.begin();it!=targets.end();){
  Target& t=it->second;
  void* v=Curses::Find(game,1,t.id);
  bool valid=v&&static_cast<unsigned*>(v)[1]==t.cls&&area(v)==t.area;
  if(t.dead||(valid&&!AuraFeatures::Alive(v))){
   advance(t,true);it=targets.erase(it);continue;
  }
  if(!valid){it=targets.erase(it);continue;}
  t.at=Domain::pos(v);advance(t,false);
  bool keep=t.recovery>last||t.poisonRoll==last||t.walls[0].next>last||t.walls[1].next>last;
  for(auto& e:t.effects)if(e.end)keep=true;
  if(!keep)it=targets.erase(it);else ++it;
 }
 // Resolve outside the native hit callback and outside the target iterator.
 // Death spreads can add new targets, never damage recursively.
 for(size_t i=0;i<pending.size()&&WorkshopPlayer::Current(session);){
  auto q=pending[i];
  if(q.next>last){++i;continue;}
  pending[i]=pending.back();pending.pop_back();
  dispatch(q);
 }
 Visual::publish(g,session,last,targets);
}
}
