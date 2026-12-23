#pragma once
#include "boss_fx.h"
#include <mutex>
#include <vector>
#include <utility>
#include <cstdio>
#include <cstring>

namespace Titan {
using Domain::Point;
using Domain::inside;
using Council::polar;
using Domain::pos;
constexpr Point center{18457,10082};
constexpr int fullLife=170000*256;
constexpr unsigned second=25, phaseTicks=36*second, duration=5*phaseTicks;
constexpr float powerHalfAngle=Domain::Art::turn/10.f; // Three 72-degree cones, 48 degrees of clearance between them.
enum Effect { Crush,Shard,Power,Space,Reality,Soul,Time,Rift,Snap,Shatter,Disrupt,Ascend,Beacon,Charm };
// Shared by the combat simulation and overlay. Times are 25 Hz server frames,
// radii in world subtiles. Shatter and Rift are follow-up impacts.
struct Spell {unsigned cooldown,lead;float radius;};
constexpr Spell spells[]={
 {100,19,7.5f}, // Iron Crush
 {125,22,3},    // Star Shard
 {125,22,60},   // Power
 {100,20,15},   // Space: 0.8 seconds, 10 yards
 {225,18,0},    // Reality summons two mirrors, only Shatter deals damage
 {200,15,30},   // Soul
 {190,19,12},   // Time
};
constexpr Spell shatterHit{0,14,13.5f},riftHit{0,18,spells[Time].radius};
static_assert(std::size(spells)==Time+1);
static_assert(spells[Reality].cooldown>6*second&&spells[Soul].cooldown>5*second);
static_assert(spells[Time].cooldown>spells[Time].lead+4*second+riftHit.lead);
struct Shape {
 Effect kind;
 Point from,to;
 float r;
 unsigned start,end;
 float inner=0; // Time: saved boss life in fixed-point units.
 bool warning=false;
};
struct Scene {
 Point viewer{},boss{};
 unsigned clock=0;
 bool hud=false;
 int phase=1,hp=fullLife;
 unsigned elapsed=0,introLeft=0;
 std::vector<Shape> shapes;
};
// Only integers, world coordinates and timestamps pass to the render thread.
inline std::mutex sceneMutex;
inline Scene display;
inline unsigned sceneSerial=0;
inline void present(Scene next={}){
 std::lock_guard<std::mutex> guard(sceneMutex);
 if(next.clock<display.clock||(!next.hud&&next.shapes.empty()))++sceneSerial;
 display=std::move(next);
}
}
#include "titan_fx.h"

namespace Titan {
namespace Orbit {
inline bool active(const Shape& s,unsigned now){
 return s.start<=now&&(!s.end||now<s.end);
}
inline float progress(const Shape& s,unsigned now){
 return s.end>s.start&&now>s.start?sat(float(now-s.start)/(s.end-s.start)):0.f;
}
constexpr const char* stoneNames[]={"Power","Space","Reality","Soul","Time","Mind"};
inline const char* spell(Effect k){
 switch(k){
 case Crush:return "Iron Crush";
 case Shard:return "Star Shard";
 case Power:return "Power Overload";
 case Space:return "Spatial Collapse";
 case Reality:return "False Reality";
 case Soul:return "Soul Extraction";
 case Time:return "Time Reversal";
 case Rift:return "Time Rift";
 case Shatter:return "Mirror Shatter";
 default:return "";
 }
}
template<class Painter,class Caption>
inline void hud(const Scene& scene,Painter& b,Caption& label){
 auto& f=b.f;
 const float scale=std::min(f.H,.75f*f.W);
 const float mid=f.W*.5f,half=scale*.292f,L=mid-half,R=mid+half;
 const float top=f.H*.085f,bar=top+.035f*scale,bottom=bar+.053f*scale;
 const float pen=b.pen;
 const int phase=b.phase;
 const int hp=std::clamp(scene.hp,0,fullLife);
 const unsigned remaining=duration-std::min(duration,scene.elapsed);
 const unsigned next=remaining?(remaining-1)%phaseTicks+1:0;
 const bool urgent=remaining<=10*second&&!scene.introLeft;
 const Color current=stones[phase-1];
 const float pulse=wave(b.spin*4);
 // Failures and successful interrupts use different colours; a pending
 // rewind and its delayed blast intentionally carry different guidance.
 const Shape *cast=nullptr,*rewind=nullptr;
 bool broken=false,siphon=false;
 for(auto& m:scene.shapes)if(active(m,scene.clock)){
  if(m.warning&&*spell(m.kind)&&(!cast||m.end<cast->end))cast=&m;
  if(m.kind==Time&&!m.warning)rewind=&m;
  if(m.kind==Disrupt)broken=true;
  if(m.kind==Soul&&!m.warning)siphon=true;
 }
 // The blackened brass bezel is open on both ends. The 17 cuts match a
 // full unbroken Purge burn rather than the phase counter (which is timed).
 auto row=[&](float x,float z,float y,Color c,float width){
  if(x<z)f.ink({x,y},{z,y},c,width);
 };
 row(L,R,(top+bottom)*.5f,tint(dark,.84f),bottom-top);
 row(L,R,top,brass,pen*.8f);
 row(L,R,bottom,brass,pen*.8f);
 row(L,R,bar,dark,scale*.021f);
 row(L,R,bar,brass,scale*.018f);
 row(L,R,bar,dark,scale*.0155f);
 float edge=L+2*half*(float(hp)/fullLife);
 row(L,edge,bar,scene.introLeft?iron:redGlass,scale*.012f);
 row(L,edge,bar-.001f*scale,scene.introLeft?teal:Color{.79f,.083f,.147f,1},scale*.007f);
 row(L,edge,bar-.004f*scale,scene.introLeft?snow:hot,pen*.75f);
 // The green ghost is a forecast in the same fixed-point units as
 // the life bar. It vanishes on the tick the stored life is restored.
 const float restored=rewind?std::clamp(rewind->inner,float(hp),float(fullLife)):float(hp);
 const float ghost=L+2*half*(restored/fullLife);
 if(ghost>edge){
  row(edge,ghost,bar,tint(stones[4],.37f+.13f*pulse),scale*.012f);
  row(edge,ghost,bar-.004f*scale,stones[4],pen*.84f);
  f.ink({ghost,bar-.009f*scale},{ghost,bar+.009f*scale},snow,pen);
 }
 for(int i=1;i<17;i++){
  float x=L+2*half*i/17.f;
  f.ink({x,bar-.006f*scale},{x,bar+.006f*scale},tint(dark,.93f),pen);
 }
 for(int side:{-1,1}){
  float x=mid+side*half,w=scale*side;
  for(float z:{-1.f,1.f}){
   V a{x,bar+z*scale*.016f},d{x+w*.023f,bar};
   f.ink(a,d,dark,pen*3);
   f.ink(a,d,brass,pen*1.38f);
   f.ink(a,{x-.007f*w,bar},gold,pen);
  }
  f.ink({x,bar},{x+w*.041f,bar},brass,pen);
  f.star({x+w*.025f,bar},scale*.0076f,current,.89f);
 }
 const float title=top+.002f*scale,textY=bar+.021f*scale,gemY=bar+.031f*scale;
 char buf[86]{};
 label(L+.008f*scale,title,0,"THANOS",gold,scale*.019f,scale*.158f);
 int life=(hp+255)/256;
 std::snprintf(buf,sizeof buf,"%d / %d",life,fullLife/256);
 label(R-.008f*scale,title,1,buf,snow,scale*.018f,scale*.186f);
 if(scene.introLeft){
  unsigned tenths=(10*scene.introLeft+second-1)/second;
  std::snprintf(buf,sizeof buf,"Immune   %u.%u s",tenths/10,tenths%10);
 }
 else std::snprintf(buf,sizeof buf,"%s",remaining?"Purge only":"The Snap");
 label(mid,title,.5f,buf,scene.introLeft?teal:remaining?gold:alert,scale*.017f,scale*.174f);

 // Each socket is individually lit. A pre-flash telegraphs the next stone
 // even on displays where its hue is hard to distinguish from its neighbour.
 const float step=.038f*scale,slot=.0137f*scale;
 row(mid-step*2.7f,mid+step*2.7f,gemY,tint(brass,.77f),pen);
 for(int i=0;i<6;i++){
  V p{mid+step*(i-2.5f),gemY};
  bool arriving=i==phase&&next<=5*second&&!scene.introLeft;
  if(arriving)b.bloom(p,slot*2.8f,stones[i],.42f+.57f*pulse);
  b.gem(p,slot*((i+1==phase)?1.21f:1.f),stones[i],i<phase?1.f:arriving?.49f+.51f*pulse:.56f,
        i<phase||(arriving&&pulse>.5f));
 }
 if(phase<6&&remaining)std::snprintf(buf,sizeof buf,"%s in %u s",stoneNames[phase],(next+second-1)/second);
 else std::snprintf(buf,sizeof buf,"All stones");
 label(L+.008f*scale,textY,0,buf,phase<6?mix(stones[phase],snow,.52f):gold,
       scale*.0166f,scale*.165f);
 unsigned time=(remaining+second-1)/second;
 std::snprintf(buf,sizeof buf,"Snap  %u:%02u",time/60,time%60);
 label(R-.008f*scale,textY,1,buf,urgent?mix(alert,hot,pulse*.68f):snow,
       scale*.018f,scale*.157f);
 row(L,L+(R-L)*float(next)/phaseTicks,bottom,urgent?alert:current,pen*1.5f);

 auto notice=[&](float y,const char* s,Color c){
  float w=.22f*scale;
  row(mid-w,mid+w,y+.010f*scale,tint(dark,.76f),.024f*scale);
  label(mid,y,.5f,s,c,scale*.016f,2*w-.012f*scale);
 };
 float y=bottom+.0055f*scale;
 if(remaining&&!scene.introLeft){
  if(cast){
   const char* hint=(cast->kind==Rift||cast->kind==Shatter)?"Move clear":
                    cast->kind==Time?"Purge to stop the rewind":"Purge to interrupt";
   unsigned frames=cast->end>scene.clock?cast->end-scene.clock:0;
   unsigned tenths=(10*frames+second-1)/second;
   std::snprintf(buf,sizeof buf,"%s   %u.%u s    %s",spell(cast->kind),tenths/10,tenths%10,hint);
   notice(y,buf,cast->kind==Time?stones[4]:hot);
   y+=.025f*scale;
  }else if(broken){
   notice(y,"Cast interrupted",gold);
   y+=.025f*scale;
  }
  if(rewind){
   unsigned frames=rewind->end>scene.clock?rewind->end-scene.clock:0;
   unsigned tenths=(10*frames+second-1)/second;
   std::snprintf(buf,sizeof buf,"Rewind in %u.%u s    Your position + boss life",tenths/10,tenths%10);
   notice(y,buf,stones[4]);
   y+=.025f*scale;
  }
  if(siphon)notice(y,"Soul Extraction    Escape beyond the blue ring",teal);
 }
}
} // Titan::Orbit

inline void draw(const D2RL::PluginContext* ctx,const D2RL::Overlay::Frame* frame){
 namespace O=D2RL::Overlay;
 using namespace Orbit;
 auto* api=Arena::OverlayApi;
 if(!frame||!api||!api->drawLine||!(frame->screenWidth>=1&&frame->screenHeight>=1))return;
 Scene scene;
 unsigned serial;
 {
  std::lock_guard<std::mutex> guard(sceneMutex);
  if(!display.hud&&display.shapes.empty())return;
  scene=display;serial=sceneSerial;
 }
 const float W=frame->screenWidth,H=frame->screenHeight,pen=std::max(1.16f,H/573.f);
 const float scale=H*16.f/600.f,u=scale*1.41421356f;
 const int phase=std::clamp(scene.phase,1,6);
 const float spin=turn*(scene.clock%10000)/100;
 auto line=[&](float x,float y,float a,float b,O::Color color,float width){
  O::LineRequest req{sizeof(req),0,frame->canvas,{x,y},{a,b},color,width,0};
  api->drawLine(ctx,&req);
 };
 auto disc=[&](V p,float r,O::Color color){
  if(!api->drawFilledRectangle)return false;
  O::FilledRectangleRequest req{sizeof(req),0,frame->canvas,{p.x-r,p.y-r,p.x+r,p.y+r},color,r,0};
  return api->drawFilledRectangle(ctx,&req)==O::Result::Success;
 };
 auto caption=[&](float x,float y,float align,const char* msg,Color color,float size,float maxWidth){
  if(!api->drawText)return;
  unsigned n=unsigned(std::strlen(msg));
  float span=size*.59f*n;
  if(api->measureText){
   O::MeasureTextRequest req{sizeof(req),0,frame->canvas,size,0,msg,n,0};
   O::TextMetrics m{sizeof(m),0,0,0};
   if(api->measureText(ctx,&req,&m)==O::Result::Success&&m.width>0&&std::isfinite(m.width))span=m.width;
  }
  if(span>maxWidth){size*=maxWidth/span;span=maxWidth;}
  for(int shadow:{1,0}){
   O::TextRequest text{sizeof(text),0,frame->canvas,{x-align*span+pen*shadow,y+pen*shadow},shadow?dark:color,size,0,msg,n,0};
   api->drawText(ctx,&text);
  }
 };
 static thread_local Domain::Camera camera;
 static thread_local unsigned previous=0;
 camera.follow(scene.viewer,previous==serial?frame->deltaTimeSeconds:0.f);
 previous=serial;
 auto screen=[&](Point p){
  float dx=p.x-camera.x,dy=p.y-camera.y;
  return V{W*.5f+(dx-dy)*scale,H*.5f+(dx+dy)*scale*.5f};
 };
 A::Layer<decltype(line)> fx{line,W,H,pen};
 Brush<decltype(fx),decltype(disc)> paint{fx,disc,u,pen,spin,phase};
 // Reserve a complete strip of text, all six facets and the threat edges.
 // These allocations are disjoint, including when a phase changes during
 // an impact. Offscreen particles never consume drawing commands.
 const int hudCost=scene.hud?348:0;
 int budget=2960-hudCost;
 int reserve=0,total=0;
 for(auto& m:scene.shapes)if(active(m,scene.clock)){
  if(m.kind==Beacon){reserve+=96;continue;}
  if(m.warning)reserve+=m.kind==Power?740:m.kind==Shard?280:
                       (m.kind==Crush||m.kind==Space||m.kind==Rift||m.kind==Shatter)?305:0;
  if(!m.warning||(m.kind!=Power&&m.kind!=Shard&&m.kind!=Rift&&m.kind!=Shatter))
   total+=price(m.kind);
 }
 reserve=std::min(budget,reserve);
 budget-=reserve;
 for(auto& m:scene.shapes)if(active(m,scene.clock)){
  if(m.kind==Beacon||(m.warning&&(m.kind==Power||m.kind==Shard||m.kind==Rift||m.kind==Shatter)))continue;
  const int cost=price(m.kind),share=std::min(cost,budget*cost/std::max(1,total));
  total-=cost;
  if(share<1)continue;
  fx.left=share;
  auto p=screen(m.from),q=screen(m.to);
  float r=m.r*u,t=progress(m,scene.clock);
  switch(m.kind){
   case Crush:paint.hammer(p,q,r,t,m.warning);break;
   case Shard:paint.lance(p,q,r,t);break;
   case Power:paint.overload(p,q,r,t);break;
   case Space:paint.fold(p,q,r,t,m.warning);break;
   case Reality:paint.mirror(p,t,m.warning);break;
   case Soul:paint.siphon(p,q,r,t,m.warning);break;
   case Time:
    // The short wind-up is cancellable and marks the targeted player.
    // Once committed, mark the saved player position until the rewind.
    if(m.warning)paint.windClock(p,t);
    else paint.dial(p,q,r>0?r:u*riftHit.radius,t,true);
    break;
   case Rift:paint.dial(q,q,r,t,false);break;
   case Snap:paint.eclipse(p,std::max(r,float(std::hypot(W,H)*1.24f)),t,true);break;
   case Shatter:paint.shatter(q,r,t);break;
   case Disrupt:paint.interrupt(p,t);break;
   case Ascend:paint.ascend(p,scene.hud?screen(scene.boss):q,t);break;
   case Beacon:break;
   case Charm:paint.eclipse(p,r,t,false);break;
  }
  budget-=share-fx.left;
 }
 fx.left=budget+reserve;
 for(auto& m:scene.shapes)if(m.warning&&active(m,scene.clock)){
  auto p=screen(m.from),q=screen(m.to);
  float r=m.r*u,t=progress(m,scene.clock);
  switch(m.kind){
   case Shard:paint.laneWarning(p,q,r,t);break;
   case Power:paint.coneWarning(p,q,r,t);break;
   case Crush:case Rift:case Space:case Shatter:paint.circleWarning(q,r,t);break;
   default:break;
  }
 }
 // Echoes must never obscure the real titan's distinguishing stones.
 for(auto& m:scene.shapes)if(m.kind==Beacon&&active(m,scene.clock))paint.beacon(screen(m.from));
 if(scene.hud){
  fx.left=hudCost;
  hud(scene,paint,caption);
 }
}
} // Titan
