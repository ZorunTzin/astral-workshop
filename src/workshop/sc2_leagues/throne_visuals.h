#pragma once
#include "throne_fx.h"
#include <array>
#include <mutex>
#include <cstdio>
#include <cstring>

namespace Throne {
inline std::mutex sceneMutex;
inline Scene display;
inline void present(Scene next={}){
 std::lock_guard<std::mutex> lock(sceneMutex);
 display=std::move(next);
}

inline void draw(const D2RL::PluginContext* ctx,const D2RL::Overlay::Frame* frame){
 namespace O=D2RL::Overlay;
 namespace Art=Domain::Art;
 using namespace Frost;
 auto* api=Arena::OverlayApi;
 if(!frame||!api||!api->drawLine||frame->screenWidth<1||frame->screenHeight<1)return;
 Scene snap;
 {std::lock_guard<std::mutex> lock(sceneMutex);if(!display.intro&&!display.hud&&display.shapes.empty())return;snap=display;}
 float H=frame->screenHeight,W=frame->screenWidth,s=H*16.f/600.f,u=s*1.414214f,pen=std::max(1.25f,H/550.f);
 auto line=[&](float x,float y,float a,float b,O::Color col,float width){
  O::LineRequest req{sizeof(req),0,frame->canvas,{x,y},{a,b},col,width,0};api->drawLine(ctx,&req);
 };
 auto disc=[&](V v,float radius,O::Color color){
  if(!api->drawFilledRectangle)return false;
  O::FilledRectangleRequest req{sizeof(req),0,frame->canvas,
   {v.x-radius,v.y-radius,v.x+radius,v.y+radius},color,radius,0};
  return api->drawFilledRectangle(ctx,&req)==O::Result::Success;
 };
 static thread_local Domain::Camera camera;camera.follow(snap.viewer,frame->deltaTimeSeconds);
 auto screen=[&](Point point){
  float dx=point.x-camera.x,dy=point.y-camera.y;
  return V{W*.5f+(dx-dy)*s,H*.5f+(dx+dy)*s*.5f};
 };
 // Reserve the HUD separately. Its visibility must never depend on the
 // number of particles, warning outlines or actors in the camera frustum.
 const int limit=snap.hud?2930:2984;
 Art::Layer<decltype(line)> fx{line,W,H,pen,limit};
 using Painter=Brush<decltype(fx),decltype(disc)>;
 float spin=turn*(snap.clock%10000)/100;
 auto progress=[&](const Shape& m){
  if(m.end<=m.start||snap.clock<=m.start)return 0.f;
  return sat(float(snap.clock-m.start)/(m.end-m.start));
 };
 auto visible=[&](const Shape& m){
  switch(m.kind){
   case Dash:case Absorb:case CoilFlight:case Impale:case Slash:case Drain:case Fury:case Hunger:return true;
   default:return fx.visible(screen(m.from),(m.r+4)*u,(m.r*.5f+8)*u);
  }
 };
 V home=screen(center);
 if(snap.hud){
  // Raised ice on the platform edge. Blood-red fins face the lost outer ring.
  float r=snap.radius*u;
  fx.ring(home,r,tint(snap.phase>=3?ember:aqua,.88f),pen*1.75f,156);
  if(snap.phase>=3){
   fx.ring(home,r+u*.58f,tint(black,.48f),u*.66f,156);
   for(int i=0;i<80;i++){
    float a=turn*i/80;
    V v=home+Art::polar(a,r);
    fx.glow(v,v+up(u*(.69f+.33f*std::cos(spin*4+i))),blood,ember,.8f,pen);
   }
  }
 }
 // Permanent ice can accumulate for the entire encounter. Cull the actual
 // projected ellipse, then keep a bounded heap of the nearest visible pools.
 std::array<const Shape*,16> pools{};
 int poolCount=0;
 auto nearer=[&](const Shape* a,const Shape* b){
  auto x=squared(a->from,snap.viewer),y=squared(b->from,snap.viewer);
  if(x!=y)return x<y;
  if(a->start!=b->start)return a->start>b->start;
  if(a->from.x!=b->from.x)return a->from.x<b->from.x;
  return a->from.y<b->from.y;
 };
 const Shape* fury=nullptr;
 int needed=0,reserve=0;
 for(auto& m:snap.shapes){
  if(m.kind==SoulPool&&!m.warning){
   if(m.start>snap.clock||(m.end&&snap.clock>=m.end)||m.r<=0)continue;
   V p=screen(m.from);
   float dx=p.x-std::clamp(p.x,0.f,W),dy=2*(p.y-std::clamp(p.y,0.f,H));
   if(dx*dx+dy*dy>m.r*m.r*u*u)continue;
   if(poolCount==int(pools.size())){
    if(!nearer(&m,pools.front()))continue;
    std::pop_heap(pools.begin(),pools.end(),nearer);--poolCount;
   }
   pools[poolCount++]=&m;
   std::push_heap(pools.begin(),pools.begin()+poolCount,nearer);
   continue;
  }
  if(m.kind==Fury&&m.warning)fury=&m;
  if(!visible(m))continue;
  if(m.warning)reserve+=m.kind==Ring?435:m.kind==Fury?720:m.kind==Hunger?545:m.kind==Spirit?360:246;
  else needed+=price(m.kind);
 }
 // Preserve every visible hazard rim before spending the snow or fog allowance.
 // Keep every cast and warning ahead of decorative ice in the budget.
 reserve=std::min(reserve,fx.left);
 int budget=fx.left-reserve;
 int iceFloor=poolCount&&snap.hud?std::min(48*poolCount,budget):0;
 int sky=poolCount?std::max(0,budget-needed-iceFloor):budget;
 fx.left=sky;
 if(snap.hud&&snap.phase==4){
  Painter brush{fx,disc,u,pen,spin,false};brush.realm();
 }else if(snap.hud||snap.intro){
  // Sparse drifting snow, behind the warnings. Brief arcs occur only at the rim.
  for(int i=0;i<48&&fx.left;++i){
   float t=(snap.clock%2000)/2000.f;
   float x=W*frac(.618034f*i-3*t+.025f*std::sin(spin+i)),y=H*frac(.732051f*i+t*(8+i%6));
   fx.ink({x,y},{x-pen*1.1f,y+pen*(1.8f+i%4)},tint(white,.16f+.065f*(i%4)),pen*.8f);
  }
  if(snap.clock%413<4){
   V p=home+Art::polar(turn*frac(.381966f*(snap.clock/413)),snap.radius*u);
   for(int i=0;i<10;i++){
    auto q=p+V{u*std::cos(i*4.65f)*.9f,-u*.9f};
    fx.glow(p,q,aqua,white,.7f,pen);p=q;
   }
  }
 }
 budget-=sky-fx.left;
 if(poolCount){
  std::sort_heap(pools.begin(),pools.begin()+poolCount,nearer);
  int spare=std::max(iceFloor,budget-needed),cost=price(SoulPool);
  int count=std::min(poolCount,std::max(1,spare/48));
  int focus=std::min(cost,spare-48*(count-1));
  // Draw the closest, most detailed soul last so nearby ice cannot hide it.
  for(int i=count-1;i>=0&&spare>0;--i){
   const auto& m=*pools[i];
   int share=std::min(cost,i?(spare-focus)/i:spare);
   fx.left=share;
   Painter brush{fx,disc,u,pen,spin,share*10<cost*9};
   V p=screen(m.from);
   float r=m.r*u,seed=float((m.from.x*7+m.from.y*13)&127);
   brush.soulPool(p,r,float(snap.clock-m.start)/25.f,seed,0);
   spare-=share-fx.left;budget-=share-fx.left;
  }
 }
 // Assign fair shares to the active attacks and draw warnings last.
 for(auto& m:snap.shapes){
  if(m.warning||m.kind==SoulPool||!visible(m))continue;
  int cost=price(m.kind),share=std::min(cost,budget*cost/needed);
  needed-=cost;
  if(!share)continue;
  fx.left=share;
  Painter brush{fx,disc,u,pen,spin,share*10<cost*9};
  V p=screen(m.from),q=screen(m.to);
  float r=m.r*u,t=progress(m),seed=float((m.from.x*7+m.from.y*13)&127);
  switch(m.kind){
  case Cleave:brush.cone(p,screen(cleaveAim(m.from,m.to)),r,t,false);break;
  case Ring:brush.ringIce(p,m.inner*u,r,t);break;
  case Charm:case Winter:brush.storm(p,r,t,m.kind==Charm);break;
  case Defile:brush.plague(p,r,t);break;
  case Dash:case Slash:case Absorb:brush.lash(p,q,t,m.kind==Absorb,m.kind==Slash);break;
  case Prison:case Pillar:brush.lantern(p,std::max(r,u),seed,m.kind==Pillar);break;
  case Army:brush.army(p,seed);break;
  case Impale:brush.lane(p,q,r,t,false);break;
  case Chains:brush.chains(p,t,seed);break;
  case SoulFlight:brush.soulFlight(p,t);break;
  case IceFlower:brush.iceFlower(p,t);break;
  case Spirit:brush.wisps(p,t,m.end!=0);break;
  case CoilFlight:brush.coilFlight(p,q,t);break;
  case Coil:brush.sickles(p,r,t);break;
  case Arrival:case Nova:brush.burst(p,std::max(r,u),t,m.kind==Arrival);break;
  case Fury:case Hunger:brush.shock(p,home,r,t,m.kind==Hunger);break;
  case Drain:
   if(snap.phase!=4)brush.realm();
   brush.stream(screen(snap.viewer),screen(snap.boss),frac(snap.clock/25.f));break;
  }
  budget-=share-fx.left;
 }
 fx.left=budget+reserve;
 Painter warning{fx,disc,u,pen,spin,false};
 for(auto& m:snap.shapes)if(m.warning&&visible(m)){
  auto p=screen(m.from),q=screen(m.to);
  float r=m.r*u,t=progress(m);
  switch(m.kind){
   case Cleave:warning.cone(p,screen(cleaveAim(m.from,m.to)),r,t,true);break;
   case Impale:warning.lane(p,q,r,t,true);break;
   case Hunger:
    // The fixed arena edge is dangerous from the first frame of the cast.
    fx.oval(home,r,tint(blood,.22f+.26f*t),112);
    fx.ring(home,r,red,pen*2.7f,156);
    warning.channel(q,t,true);
    break;
   case Fury:
    // The safe shadows are added last so that they remain readable through the flash.
    fx.oval(home,snap.radius*u,tint(blood,.12f+.21f*t),96);
    warning.channel(p,t,false);
    break;
   case Spirit:warning.circle(p,0,r,t);warning.wisps(p,0,false);break;
   default:warning.circle(p,m.inner*u,r,t);break;
  }
 }
 bool inCover=false;
 if(fury){
  V source=screen(fury->from);
  for(auto& m:snap.shapes)if(m.kind==Pillar&&!m.warning){
   if(covered(fury->from,m.from,snap.viewer,m.r))inCover=true;
   // Same half-plane and tangent condition as covered(). Project each ray
   // only as far as the boundary of the current playable arena.
   V b=screen(m.from);
   float d=Frost::length(b-source),a=axis(b-source);
   if(d<.1f*u)continue;
   float arc=std::asin(std::min(.99999f,m.r*u/d));
   for(int i=-24;i<=24;i++){
    float angle=arc*i/24;
    V v=Art::polar(a+angle,1),offset=home-source;
    float along=v.x*offset.x+4*v.y*offset.y;
    float maxRange=snap.radius*u,dsq=offset.x*offset.x+4*offset.y*offset.y;
    float last=along+std::sqrt(std::max(0.f,maxRange*maxRange+along*along-dsq));
    float first=d/std::max(.0001f,std::cos(angle));
    if(last<=first)continue;
    V start=source+v*first,end=source+v*last;
    float mid=(first+last)*.5f;
    if(std::abs(i)==24)fx.glow(start,end,aqua,white,.94f,pen*1.4f);
    else{
     float w=arc/24*std::max(.75f,1.f-std::abs(v.x)*.5f);
     fx.ink(start,source+v*mid,tint(aqua,.26f),std::max(pen,mid*w));
     fx.ink(source+v*mid,end,tint(aqua,.32f),std::max(pen,last*w));
    }
   }
  }
 }
 if(!snap.hud&&!snap.intro)return;
 float left=W*.025f,width=H*.243f;
 auto label=[&](float x,float y,const char* msg,O::Color color,float size){
  if(!api->drawText)return;
  for(int shadow:{1,0}){
   O::TextRequest text{sizeof(text),0,frame->canvas,{x+shadow*pen,H*y+shadow*pen},shadow?black:color,
    H*size,0,msg,unsigned(std::strlen(msg)),0};
   api->drawText(ctx,&text);
  }
 };
 if(snap.intro){
  const char* text=snap.welcome<75?"You have slain my most faithful servants, Nephalem.":
     snap.welcome<150?"And now you have brought their souls back to me.":
     snap.welcome<205?"How thoughtful.":"Approach the throne to the north";
  char banner[80]{};
  if(snap.riseLeft){
   std::snprintf(banner,sizeof banner,"The Lich King rises    Immune    %.1f s",snap.riseLeft*.04);
   text=banner;
  }
  // Leave the upper half of the screen clear for the seat and the rise.
  label(W*.5f-H*.005f*float(std::strlen(text)),.705f,text,frost,.019f);
  if(!snap.riseLeft){
   float yards=Throne::length(snap.viewer,seat)/1.5f;
   std::snprintf(banner,sizeof banner,"Frozen Throne    %.0f yards",yards);
   label(W*.5f-H*.0045f*float(std::strlen(banner)),.743f,banner,white,.016f);
  }
  return;
 }
 char buf[76]{};
 // Use the authoritative encounter life even when the King leaves the
 // screen. Keep a clear strip above the frame for native target labels.
 const float scale=std::min(H,W*.75f),mid=W*.5f,half=scale*.292f;
 const float x0=mid-half,x1=mid+half,barY=H*.085f+scale*.035f;
 auto caption=[&](float anchor,float y,float align,const char* msg,Color color,float size){
  float pixels=size*scale;
  unsigned count=unsigned(std::strlen(msg));
  float span=pixels*.54f*count;
  if(align>0&&api->measureText){
   O::MeasureTextRequest request{sizeof(request),0,frame->canvas,pixels,0,msg,count,0};
   O::TextMetrics result{sizeof(result),0,0,0};
   if(api->measureText(ctx,&request,&result)==O::Result::Success&&result.width>0&&std::isfinite(result.width))
    span=result.width;
  }
  label(anchor-align*span,y/H,msg,color,pixels/H);
 };
 // A tarnished silver bezel, a ruby core and three gold phase cuts.
 constexpr Color silver{.46f,.68f,.78f,1},gold{1,.84f,.57f,1},ruby{.82f,.066f,.108f,1};
 const int hp=std::clamp(snap.hp,0,fullLife);
 const float fraction=float(hp)/float(fullLife);
 const float edge=x0+(x1-x0)*fraction;
 line(x0,barY-.016f*scale,x1,barY-.016f*scale,tint(black,.72f),.048f*scale);
 line(x0,barY,x1,barY,black,.023f*scale);
 line(x0,barY,x1,barY,silver,.018f*scale);
 line(x0,barY,x1,barY,black,.015f*scale);
 if(edge>x0){
  const bool shield=snap.army>0||(snap.phase==4&&snap.finalLeft>finalDuration-second);
  line(x0,barY,edge,barY,shield?deep:blood,.012f*scale);
  line(x0,barY-.001f*scale,edge,barY-.001f*scale,shield?blue:ruby,.008f*scale);
  line(x0,barY-.004f*scale,edge,barY-.004f*scale,shield?frost:scarlet,.002f*scale);
 }
 for(float cut:{finalPercent*.01f,.33f,.66f}){
  float x=x0+(x1-x0)*cut;
  line(x,barY-.008f*scale,x,barY+.008f*scale,black,pen*1.65f);
  line(x,barY+.004f*scale,x,barY+.011f*scale,gold,pen);
 }
 for(float side:{-1.f,1.f}){
  float x=mid+side*half;
  line(x,barY,x+side*scale*.036f,barY,tint(blue,.46f),pen*4);
  line(x,barY,x+side*scale*.037f,barY,silver,pen);
  for(float d:{-1.f,1.f}){
   float y=barY+scale*.014f*d;
   line(x+side*scale*.025f,barY,x,y,black,pen*3);
   line(x+side*scale*.025f,barY,x,y,silver,pen);
   line(x,y,x-side*scale*.008f,barY,frost,pen);
  }
  line(x,barY-.009f*scale,x,barY+.009f*scale,blue,pen*3.1f);
  line(x,barY-.007f*scale,x,barY+.007f*scale,white,pen);
 }
 // Round up to a tenth so a living boss is never labelled 0%.
 unsigned tenths=hp?1u+unsigned(hp-1)/(fullLife/1000):0u;
 std::snprintf(buf,sizeof buf,"%u.%u%%",tenths/10,tenths%10);
 caption(x0+.006f*scale,barY-.036f*scale,0,"THE LICH KING",gold,.021f);
 caption(x1-.006f*scale,barY-.036f*scale,1,buf,white,.021f);
 if(snap.phase==4){
  // The encounter skips phase IV. The title settles over two seconds,
  // then the draining blue thread turns red for the last five seconds.
  constexpr unsigned duration=finalDuration;
  unsigned remaining=std::min(snap.finalLeft,duration);
  float reveal=1.f-ease(float(duration-remaining)/(2*second));
  bool urgent=remaining<=5*second;
  float pulse=.80f+.20f*std::cos(turn*(remaining%second)/second);
  float titleY=barY+.017f*scale,timerY=titleY+(.029f+.012f*reveal)*scale;
  float bottom=timerY+.031f*scale,spread=scale*(.176f+.060f*reveal);
  line(mid-spread,(bottom+titleY)*.5f,mid+spread,(bottom+titleY)*.5f,
       tint(black,.8f),bottom-titleY+.008f*scale);
  caption(mid,titleY,.5f,"V   Inside Frostmourne",frost,.023f+.010f*reveal);
  unsigned time10=(remaining*10+second-1)/second;
  std::snprintf(buf,sizeof buf,"Soul lost in %u.%u s",time10/10,time10%10);
  caption(mid,timerY,.5f,buf,urgent?scarlet:white,.023f);
  caption(mid,bottom+.006f*scale,.5f,snap.finalEntry?"Immune until first drain":"-5% Max Life per second",frost,.016f);
  float span=.167f*scale;
  line(mid-span,bottom,mid+span,bottom,black,pen*3);
  if(remaining)line(mid-span,bottom,mid-span+2*span*remaining/duration,bottom,
                    urgent?tint(ember,pulse):aqua,pen*1.6f);
 }else{
  int souls=std::clamp(snap.souls,0,100);
  Color gauge=souls<50?aqua:souls<80?frost:ember;
  if(souls>=80)gauge=tint(gauge,.81f+.19f*std::sin(spin*4));
  std::snprintf(buf,sizeof buf,"FROSTMOURNE   %3d / 100",souls);
  label(left,.137f,buf,souls<80?white:gauge,.018f);
  float y=H*.165f;
  line(left,y,left+width,y,black,H*.013f);
  if(souls)line(left,y,left+width*(souls*.01f),y,gauge,H*.007f);
  for(int i=1;i<10;i++){
   float x=left+width*(i*.1f);
   line(x,y-H*.005f,x,y+H*.005f,black,pen);
  }
  constexpr const char* names[]={"I   The Frozen Throne","II  Rise, My Champions","III The Frozen Prison"};
  label(left,.18f,names[std::clamp(snap.phase,1,3)-1],frost,.016f);
  if(fury)std::snprintf(buf,sizeof buf,"%s   %.1f s",inCover?"IN COVER":"SEEK COVER",fury->end>snap.clock?(fury->end-snap.clock)*.04:0.);
  else std::snprintf(buf,sizeof buf,"Fury of Frostmourne  %us",(snap.furyLeft+24)/25);
  label(left,.207f,buf,fury?(inCover?aqua:scarlet):white,.016f);
 }
 // Only pending casts have a countdown. Rupture's blue trail is harmless.
 for(auto& m:snap.shapes)if(m.warning&&(m.kind==Coil||m.kind==Impale||m.kind==Nova||m.kind==Winter)){
  auto name=m.kind==Coil?"Death Coil":m.kind==Impale?"Impale":m.kind==Nova?"Frost Nova":"Remorseless Winter";
  std::snprintf(buf,sizeof buf,"%s    %.1fs",name,(m.end-snap.clock)*.04);
  label(left,.287f,buf,white,.017f);break;
 }
 for(auto& m:snap.shapes)if(m.warning&&(m.kind==Ring||m.kind==Pillar)){
  if(m.kind==Ring){
   int band=1+int(std::round(3*m.inner/snap.radius));
   std::snprintf(buf,sizeof buf,"Glacial Rupture  %d/3 in %.1fs",band,(m.end-snap.clock)*.04);
  }else std::snprintf(buf,sizeof buf,"Place an ice pillar    %.1fs",(m.end-snap.clock)*.04);
  label(left,.287f,buf,white,.017f);break;
 }
 if(snap.army>0){
  std::snprintf(buf,sizeof buf,"Purge blocked    %d undead",snap.army);
  label(left,.234f,buf,aqua,.016f);
 }else if(!snap.finalEntry){
  label(left,.234f,"Purge only",aqua,.016f);
 }
 if(snap.hungerLeft){
  std::snprintf(buf,sizeof buf,"Frostmourne Hungers  %.1fs   Arena  99%% Max Life",snap.hungerLeft*.04);
  label(left,.26f,buf,scarlet,.017f);
 }
 if(snap.onIce){
  label(left,.317f,"Soul Ice    -10% Max Life/s",frost,.018f);
  if(snap.phase!=4)label(left,.340f,"+15 Souls/s",scarlet,.017f);
 }
}
}
