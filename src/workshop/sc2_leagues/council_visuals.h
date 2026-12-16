#pragma once
#include "council_fx.h"
namespace Council {
inline std::mutex guard;
inline Scene display;
inline void present(Scene next={}){
 std::lock_guard<std::mutex> lock(guard);display=std::move(next);
}
inline int travel(const Shot& shot){
 return std::clamp(int(std::sqrt(squared(shot.start,shot.aim))*.69),9,31);
}
// Bind to the real, private Vampire missile (council_models.py). Do not
// infer the cast from an animation or store client-visible unit pointers.
constexpr int iceBoltId=1176;
inline bool isIceBolt(void* u){
 auto* raw=static_cast<unsigned*>(u);
 return raw&&raw[0]==3&&raw[1]==iceBoltId;
}
inline void iceCreated(void* g,void* raw,void* missile) noexcept{
 if(!g||g!=state.game||!state.active||!state.ready||!isIceBolt(missile))return;
 auto* p=static_cast<Pulse::Params*>(raw);
 if(!p||p->missile!=iceBoltId||indexOf(p->owner)!=2)return;
 auto id=Barbarian::Id(missile);
 for(const auto& f:state.iceFlights)if(f.active&&f.id==id)return;
 for(auto& f:state.iceFlights)if(!f.active){
  f={id,state.n,pos(p->owner),true};return;
 }
}
inline void comets(Scene& s){
 for(auto& f:state.iceFlights)if(f.active){
  if(!state.bosses[2].alive()||state.n-f.born>45||!Curses::Find){f.active=false;continue;}
  auto* m=Curses::Find(state.game,3,f.id);
  if(!isIceBolt(m)){f.active=false;continue;}
  s.shapes.push_back({Comet,pos(m),f.origin,1.3f,f.born,0});
 }
}
inline void snapshot(Point viewer){
 Scene s{};auto& h=state;
 s.viewer=viewer;s.clock=h.n;s.hud=h.active&&h.ready&&h.lost()<3;
 s.shapes=h.tails;
 if(s.hud){
  s.bond=h.lost();
  for(int i=0;i<3;i++){
   s.hp[i]=h.bosses[i].hp;
   if(auto* u=lord(i)){
    if(s.bond==2)s.shapes.push_back({LastLord,pos(u),{},5,0,0});
    if(i==2&&h.pulse>=second)s.shapes.push_back({Decay,pos(u),{},4,h.pulse-second,h.pulse});
   }
  }
  if(h.pact)if(auto* u=lord(0))for(auto& gh:h.adds)if(!gh.sacrificed)
   if(auto* v=living(gh.id,Guard))s.shapes.push_back({Pact,pos(v),pos(u),2,h.pact-100,h.pact});
  comets(s);
  for(auto& f:h.flies)if(f.hits){
   Point at{int(std::round(f.x)),int(std::round(f.y))};
   unsigned seed=unsigned(&f-h.flies.data());
   s.shapes.push_back({Swarm,at,f.goal,.56f,seed,0,f.x-at.x,f.y-at.y});
  }
 }
 for(const auto& b:h.shots){
  Shape trail{b.cls==Knight?Coil:Bolt,b.at,b.start,1.3f,b.born,0};
  if(b.cls==Knight){
   float t=Domain::Art::sat(float(h.n-b.born)/travel(b));
   trail.dx=float(b.start.x-b.at.x)+(b.aim.x-b.start.x)*t;
   trail.dy=float(b.start.y-b.at.y)+(b.aim.y-b.start.y)*t;
  }
  s.shapes.push_back(trail);
 }
 s.shapes.insert(s.shapes.end(),h.danger.begin(),h.danger.end());
 present(std::move(s));
}
inline void draw(const D2RL::PluginContext* ctx,const D2RL::Overlay::Frame* frame){
 namespace O=D2RL::Overlay;
 namespace Art=Domain::Art;
 using Art::V;using Art::up;
 auto* api=Arena::OverlayApi;
 if(!frame||!frame->screenHeight||!api||!api->drawLine)return;
 Scene snap;
 {std::lock_guard<std::mutex> lock(guard);if(!display.hud&&display.shapes.empty())return;snap=display;}
 float H=frame->screenHeight,W=frame->screenWidth,u=H*16.f/600.f,unit=u*1.414214f,pen=std::max(1.3f,H/550.f);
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
  return V{W*.5f+(dx-dy)*u,H*.5f+(dx+dy)*u*.5f};
 };
 constexpr O::Color red{1,.058f,.016f,1},jade{.14f,1,.48f,1},steel{.12f,.32f,.48f,1},gold{1,.82f,.47f,1};
 // Reserve the entire warning pass first, then share remaining strokes
 // between *visible* effects. Red always paints last and HUD is independent.
 Art::Layer<decltype(line)> fx{line,W,H,pen},warning{line,W,H,pen,3000};
 // The fractional rotations in mist and comet complete cycles at 10000 ticks.
 float spin=turn*(snap.clock%10000)/100;
 auto visible=[&](const Shape& m){
  if(m.kind==Shard||m.kind==Pact||m.kind==Offering)return true;
  float reach=std::max(3.f*m.r,12.f)*unit;
  return fx.visible(screen(m.from),reach,reach);
 };
 int required=0,budget=3000;
 for(auto& m:snap.shapes){
  if(Paint::telegraph(m.kind))budget-=Paint::cost(m.kind);
  else if(visible(m))required+=Paint::cost(m.kind);
 }
 for(auto& m:snap.shapes){
  if(Paint::telegraph(m.kind)||!visible(m))continue;
  const int weight=Paint::cost(m.kind);
  int share=std::max(0,std::min(weight,budget*weight/required));
  required-=weight;
  fx.left=share;
  Paint::Brush<decltype(fx),decltype(disc)> brush{fx,disc,unit,pen,spin,share*10<weight*9};
  V p=screen(m.from)+V{u*(m.dx-m.dy),.5f*u*(m.dx+m.dy)},q=screen(m.to);
  float r=m.r*unit;
  float t=m.end>m.start?Art::sat(float(snap.clock-m.start)/(m.end-m.start)):0.f;
  switch(m.kind){
  case Shard:brush.impale(p,q,r,t);break;
  case Eruption:brush.maw(p,r,t);break;
  case Spawn:brush.hand(p,r,t);break;
  case Pact:brush.soul(p,q,r,t);break;
  case Swarm:brush.beetle(p,q,r,spin*2+m.start*2.39f);break;
  case Coil:case Comet:brush.missile(p,q,r,m.kind==Comet);break;
  case IceWave:brush.crown(p,r,t);break;
  case IceBurst:brush.pillar(p,r,t);break;
  case Ice:brush.pool(p,r,t);break;
  case Decay:brush.plague(p,r,m.end?t:(snap.clock%25)*.04f);break;
  case Bolt:{
   p=p+up(unit*1.42f);q=q+up(unit*1.42f);
   auto v=p+(q-p)*.34f;
   fx.glow(v,p,Art::ice,Art::white,.81f,unit*.17f);
   fx.arcs(v,p,unit,Art::ice,Art::white,1,snap.clock/2,6);fx.star(p,r,Art::ice,1);
   break;
  }
  case LastLord:
   for(int i=0;i<3;i++){
    float phase=i*turn/3+spin;
    fx.ring(p,r,Art::ice,pen*1.6f,10,phase,1.57f);
    V a=p+Art::polar(phase,r);
    fx.glow(a,a+up(unit*2.f),Art::ice,Art::white,.73f,pen);
   }
   break;
  default:brush.impact(m.kind,p,q,r,t);break;
  }
  budget-=share-fx.left;
 }
 for(auto& m:snap.shapes)if(Paint::telegraph(m.kind)){
  V p=screen(m.from),q=screen(m.to);
  float r=m.r*unit;
  float t=m.end>m.start?Art::sat(float(snap.clock-m.start)/(m.end-m.start)):0.f;
  if(m.kind==Spike){
   // Capsule in world space with the same radius and endpoints as lineHit().
   V d=q-p;
   float len=std::max(1.f,std::hypot(d.x,2*d.y));
   V normal{-2*d.y/len,d.x/(2*len)},tangent=d*(1/len);
   if(len==1){normal={0,.5f};tangent={1,0};}
   for(int i=-8;i<=8;i++){
    float f=i/8.f;
    V cap=tangent*(r*std::sqrt(1-f*f)),a=p+normal*(r*f)-cap,b=q+normal*(r*f)+cap;
    warning.ink(a,b,std::abs(i)==8?red:O::Color{1,.025f,.02f,.27f},std::abs(i)==8?pen*1.7f:r*.123f);
    warning.ink(a,a+(b-a)*t,{.56f,.007f,.01f,.55f},r*.113f);
   }
   for(float sign:{-1.f,1.f}){
    V at=sign<0?p:q;
    auto edge=[&](float f){return at+normal*(r*std::cos(f))+tangent*(sign*r*std::sin(f));};
    for(int k=0;k<12;k++)warning.ink(edge(turn*k/24),edge(turn*(k+1)/24),red,pen*1.5f);
   }
  }else if(fx.visible(p,r,r*2)){
   warning.oval(p,r,{1,.02f,.01f,.24f},42);
   warning.oval(p,r*t,{.55f,.01f,.03f,.62f},38);
   warning.ring(p,r,red,pen*1.65f,44);warning.ring(p,r*t,Art::amber,pen,34);
   if(m.kind==Barrage){
    V from=p+up(H*.37f*(1-t));
    warning.glow(from,from+up(unit*2),Art::azure,Art::ice,t,unit*.24f);
   }
  }
 }
 if(!snap.hud||!api->drawText)return;
 float left=W*.025f,width=H*.246f;
 auto label=[&](float y,const char* msg,O::Color color,float size){
  for(int shadow:{1,0}){
   O::TextRequest text{sizeof(text),0,frame->canvas,{left+shadow*pen,H*y+shadow*pen},shadow?O::Color{0,0,0,1}:color,
    H*size,0,msg,unsigned(std::strlen(msg)),0};
   api->drawText(ctx,&text);
  }
 };
 label(.137f,"THE FROZEN COUNCIL",gold,.019f);
 const char* names[]={"Death Knight","Anub'Arak","Kel'Thuzad"};
 constexpr O::Color bars[]={jade,{.83f,.49f,1,1},Art::ice};
 char buf[64]{};
 for(int i=0;i<3;i++){
  float y=.17f+i*.041f,ratio=float(snap.hp[i])/maxHP[i];
  std::snprintf(buf,sizeof buf,"%-13s %3d%%",names[i],int(std::ceil(100.0*snap.hp[i]/maxHP[i])));
  label(y,buf,ratio?Art::white:steel,.016f);
  float z=H*(y+.023f);
  line(left,z,left+width,z,{.06f,.045f,.09f,.94f},H*.009f);
  if(ratio>0)line(left,z,left+width*ratio,z,bars[i],H*.005f);
 }
 std::snprintf(buf,sizeof buf,"Frozen Bond   %d/2",snap.bond);
 label(.298f,buf,Art::ice,.016f);
 if(snap.bond==2)label(.32f,"Last of the Damned",gold,.017f);
 for(auto& m:snap.shapes)if(m.kind==Pact){
  std::snprintf(buf,sizeof buf,"Death Pact   %us",(m.end-snap.clock+24)/25);
  label(.345f,buf,jade,.017f);break;
 }
}
}
