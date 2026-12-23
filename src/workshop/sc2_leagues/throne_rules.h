#pragma once
// Shared server and overlay geometry. World distances are subtiles (1.5 / yard).
namespace Throne {
using Domain::Point;
using Council::polar;
using Council::squared;
using Council::towards;
using Domain::inside;
constexpr float turn=6.28318530718f;
enum Effect {Cleave,Winter,Defile,Ring,Dash,Prison,Army,Absorb,Coil,Impale,Nova,Spirit,Pillar,Fury,Hunger,Charm,Drain,Arrival,Slash,Chains,SoulFlight,IceFlower,CoilFlight,SoulPool};
struct Shape {Effect kind;Point from,to;float r;unsigned start,end;float inner=0;bool warning=false;};
constexpr int fullLife=100000*256,finalPercent=10;
constexpr int phasePercent[]={0,66,33,finalPercent,0};
constexpr int purgeLife=10000;
struct Scene {
 Point viewer{},boss{};unsigned clock=0;bool hud=false,onIce=false,finalEntry=false;
 int phase=1,souls=0,army=0,hp=fullLife;
 unsigned furyLeft=0,finalLeft=0,hungerLeft=0;
 float radius=52;bool intro=false;unsigned welcome=0,riseLeft=0;
 std::vector<Shape> shapes;
};
using Domain::pos;
constexpr Point center{18082,10082},seat{18051,10051}; // HD (103,103), at the foot of the stairs
constexpr int Area=174,King=1867,Cage=1868,Ice=1869,Wisp=1870,Shade=1871,Soldier=1874;
constexpr int Seated=1878,Rising=1879;
inline bool introClass(int cls){return cls==Seated||cls==Rising;}
constexpr int WinterSkill=731,WinterState=393,WinterMissile=1177;
constexpr unsigned second=25,riseDuration=5*second,extraCooldown=2*second;
static_assert(riseDuration>=Domain::openingTicks);
constexpr unsigned ringWarning=30,ringRecovery=30,ringEnd=3*ringWarning+ringRecovery;
// At 25 Hz a 1.5 s warning falls between two frames. Round up for dodging.
constexpr unsigned winterWarning=38,winterLife=150,impactLife=16;
constexpr unsigned dashDelay=60,finalDuration=20*second;
constexpr float approach=6.f,soulPoolRadius=9.f;
constexpr unsigned introWarmup=8,poolInterval=10*second;
constexpr float bossRange(float original){return 1.25f*original;}
inline float length(Point a,Point b){return std::sqrt(float(squared(a,b)));}
inline bool covered(Point source,Point pillar,Point player,float r){
 int sx=pillar.x-source.x,sy=pillar.y-source.y,px=player.x-source.x,py=player.y-source.y;
 int d=sx*sx+sy*sy,cross=sx*py-sy*px;
 return d>0&&px*sx+py*sy>=d&&float(cross)*cross<=r*r*(px*px+py*py);
}
constexpr float cleaveAngle=turn*140.f/360.f,cleaveReach=bossRange(21.f);
inline Point cleaveAim(Point from,Point to){
 // Keep the original +X fallback on a point-blank cast, including in the overlay.
 if(!squared(from,to))++to.x;
 return to;
}
inline bool cone(Point from,Point to,Point v,float r){
 if(!inside(from,v,r))return false;
 if(!squared(from,v))return true;
 to=cleaveAim(from,to);
 int dx=to.x-from.x,dy=to.y-from.y;
 return dx*(v.x-from.x)+dy*(v.y-from.y)>=std::cos(.5f*cleaveAngle)*length(from,to)*length(from,v);
}
inline bool ringHit(Point p,Point source,float inner,float outer){
 return inside(p,source,outer)&&(!inner||!inside(p,source,inner));
}
struct Actor{unsigned id;int cls;Point at;unsigned born;};
struct Hazard{Shape shape;unsigned tick=0;bool struck=false;};
struct IceContact {unsigned id,next,last;};
struct Battle {
 void* game=nullptr;unsigned last=0,n=0,entered=0,boss=0,missing=0;
 bool active=false,lethal=false,dead=false,paid=false,finalEntry=false,failed=false;
 unsigned playerId=0,absent=0;
 Actor introActor{};unsigned riseUntil=0,retryRise=0,riseRetries=0,riseBreaks=0;
 bool approached=false,risePrepared=false,openingPlayed=false;
 int hp=fullLife,phase=1,souls=0;
 unsigned killedAt=0,passive=75,nextPrison=1,nextDash=55,nextCleave=45,nextWinter=0,nextDefile=175;
 unsigned nextArmy=0,nextRings=300,nextFury=750,nextEcho[3]{},nextSpirit=0;
 unsigned hunger=0,finish=0,drain=0,idle=0,lock=0,nextCast=0;
 unsigned fury=0,rupture=0,armyAt=0,channels=0;
 unsigned echoHold[3]{},fastCasts=0,echoSlot=0;
 unsigned nextPool=poolInterval,iceTick=0;
 bool onIce=false;
 bool dashed=false;
 int placed=0,blasts=0,ring=0;
 Point locked{},lastBoss=seat;
 std::vector<Actor> cages,army,pillars,spirits;
 std::array<Actor,3> echoes{};
 std::vector<Shape> marks,tails,pools;
 std::vector<Hazard> hazards;
 std::vector<IceContact> petIce;
 float radius()const{return phase>=3?42.f:52.f;}
 unsigned interval(unsigned frames)const{return phase==4?frames/2:phase==3?frames*4/5:frames;}
 // Add two real seconds after the phase bonus, even in the final phase.
 unsigned cooldown(unsigned frames)const{return interval(frames)+extraCooldown;}
 // Stat 67 is an integer rate. Apply the multiplier to the previous native
 // movement rate, including its 25% floor, then round to the nearest point.
 int moveRate()const{return (std::max(25,souls/2)*125+50)/100;}
 bool channel()const{return fury||rupture||hunger;}
 // One slot covers wind-up, active cast and recovery. Ground left by
 // Defile and troops already summoned are independent of later casts.
 bool busy()const{return channel()||n<idle||n<lock||!marks.empty();}
 // Leave a short melee window after long sequences even if several
 // spells are already overdue. Native hits still create their own recovery.
 void recover(unsigned until){idle=until;nextCast=until+second;}
 bool shield()const{return !active||riseUntil||dead||lethal||finalEntry||failed||std::any_of(army.begin(),army.end(),[](auto& a){return a.id!=0;});}
 void gain(int amount){
  if(phase==4)return;
  souls=std::clamp(souls+(amount>0?3*amount:amount),0,100);
  if(souls<100)hunger=0;
 }
 void heal(int pct){
  if(phase<4&&!lethal)hp=int(std::min<int64_t>(fullLife,int64_t(hp)+int64_t(fullLife)*pct/100));
 }
 // Only Purge changes the encounter's life pool. The incoming tick is in
 // whole HP, independent of weapon damage, resistance and difficulty.
 int purge(int life){
  if(shield()||life<=0)return 0;
  // Fury and Rupture can delay the first two transitions. Leave room for
  // one full burn below the gate, but never let it reach the following gate.
  // Entry into Frostmourne remains a hard stop at exactly 10%.
  int floor=(fullLife/100)*phasePercent[phase];
  if(phase<=2)floor-=purgeLife*256;
  int amount=int(std::min<int64_t>(int64_t(life)*256,std::max(0,hp-floor)));
  // D2 treats a remainder below one whole life point as dead.
  if(phase==4&&amount&&hp-amount<256)amount=hp;
  hp-=amount;
  if(amount&&!hp){lethal=true;killedAt=last;}
  return amount;
 }
 Point safe(Point p,float margin=3)const{
  float radiusNow=radius()-margin;
  return inside(p,center,radiusNow)?p:towards(center,p,radiusNow);
 }
 float scale(float pct)const{return std::min(99.f,pct*(100+souls)/100.f);}
 int flat(int damage)const{return damage*(100+souls)/100;}
};
inline Battle state;
}
