// Player Infinity Snap. Filter twice, then resolve in a second pass so
// engine-owned monster chains may change freely during native loot rolls.
struct PlayerCast {unsigned ready=0,flash=0;Point origin{};int area=0;};
inline std::unordered_map<unsigned,PlayerCast> playerCasts;
inline void reset(void* g,unsigned now){
 auto& s=state;
 if(g!=s.game||now<s.last){
  s=Battle{};s.game=g;playerCasts.clear();Arena::SealPortal::TitanLocked=false;present();
 }
 s.last=now;
}
inline bool ordinary(void* g,void* u,Point pt,int area){
 if(!Curses::Monster(u))return false;
 unsigned cls=static_cast<unsigned*>(u)[1];
 if(cls/64>=std::size(normalClass)||!(normalClass[cls/64]&(1ULL<<(cls%64))))return false;
 auto& excluded=EliteResistance::BossClasses;
 if(std::find(std::begin(excluded),std::end(excluded),int(cls))!=std::end(excluded))return false;
 if(Arena::Level(u)!=area||!MonsterRuntime::Living(u)||!inside(pt,pos(u),37.5f)||
    (MonsterModifiersNative::Rank(u)&0x1e)||!GuardianCombat::Hostile(g,u))return false;
 if(SC2League::Immune(u)||Siege::Immune(g,u)||MonsterRuntime::Protected(u)||
    Swarm::block(g,u,nullptr)||Council::block(g,u,nullptr)||Throne::block(g,u,nullptr))return false;
 return !(Curses::Owner&&Curses::Player(Curses::Owner(g,u)));
}
inline int cast(void* g,void* player,int level){
 if(!g||level<1||!Curses::Player(player)||!MonsterRuntime::Living(player)||!Arena::Level||
    !Curses::Find||!Curses::OriginalDamage||!Curses::Owner||g!=MonsterRuntime::Game)return 0;
 auto now=Ramp::Frame(g);auto id=Barbarian::Id(player);
 if(state.game!=g||state.last>now)reset(g,now);
 auto& a=playerCasts[id];if(now<a.ready)return 0;
 int area=Arena::Level(player);if(area<=0)return 0;
 auto pt=pos(player);
 std::vector<unsigned> candidates;
 AuraFeatures::Units(g,1,[&](void* v){
  if(ordinary(g,v,pt,area))candidates.push_back(Barbarian::Id(v));
 });
 if(candidates.empty())return 0;
 // An odd last target has a fair coin flip, even in a one-monster pack.
 unsigned seed=(now*2654435761u^id^candidates.front())|1u;
 size_t count=(candidates.size()+(SC2League::Random(seed)&1))/2;
 a={now+60*second,now+23,pt,area};
 if(cue)cue(7);
 for(size_t i=0;i<count;++i){
  size_t pick=i+SC2League::Random(seed)%(candidates.size()-i);
  std::swap(candidates[i],candidates[pick]);
  auto* v=Curses::Find(g,1,candidates[i]);
  if(ordinary(g,v,pt,area))fatal(g,player,v,Ramp::GetUnit(v,6,0));
 }
 return 1;
}
inline void frame(void* g){
 if(!g||SC2League::Game!=g||SC2Ground::Game!=g||MonsterRuntime::Game!=g||
    !Arena::Level||!League::RoomAt||!League::RoomArea||!MonsterRuntime::Spawn||!Curses::Find)return;
 auto now=Ramp::Frame(g);auto& s=state;
 if(s.game==g&&now==s.last)return;
 reset(g,now);
 void* p=nullptr;bool exit=false,defeated=false;
 AuraFeatures::Units(g,0,[&](void* v){
  if(p)return;
  auto area=Arena::Level(v);
  if(area==Area&&MonsterRuntime::Living(v)){p=v;return;}
  if(s.phase&&Barbarian::Id(v)==s.player){
   defeated=static_cast<unsigned*>(v)[3]==17||(area==Area&&Ramp::GetUnit(v,6,0)<=0);
   exit=(area>0&&area!=Area)||defeated;
  }
 });
 Scene scene{};scene.clock=now;
 if(s.failed&&p){
  stop();retire(s.boss,Boss);s=Battle{};s.game=g;s.last=now;
 }
 if(s.victory)finish(p);
 else if(p){
  s.player=Barbarian::Id(p);s.absent=0;
  arena(p,scene);
 }else if(s.phase){
  if(defeated&&!s.failed&&cue)cue(6);
  if(s.failed&&now<s.start+duration+30){
   scene.viewer=s.anchor;describe(scene);
  }else if(exit||++s.absent>50){
   stop();retire(s.boss,Boss);s=Battle{};s.game=g;s.last=now;
  }else return;
 }
 for(auto it=playerCasts.begin();it!=playerCasts.end();){
  auto& a=it->second;
  if(now>=a.ready){it=playerCasts.erase(it);continue;}
  if(now<a.flash){
   auto* u=Curses::Find(g,0,it->first);
   if(u&&Arena::Level(u)==a.area&&MonsterRuntime::Living(u)){
    scene.viewer=pos(u);
    scene.shapes.push_back({Charm,a.origin,a.origin,37.5f,a.flash-23,a.flash});
   }
  }
  ++it;
 }
 present(std::move(scene));
}
