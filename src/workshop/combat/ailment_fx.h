#pragma once
#include <cmath>
#include <algorithm>
#include <D2RLPlugin/overlay.h>
#include "ailment_rules.h"

// Local isometric coordinates. 1 unit = the projected width of a
// subtile along one axis. Positive height lifts off the ground.
namespace Ailments::Fx {
using P=D2RL::Overlay::Point;
using C=D2RL::Overlay::Color;
constexpr float tau=6.283185307f;
constexpr C frost{.16f,.86f,1,1},ice{.66f,1,1,1},blue{.18f,.42f,1,1},
 violet{.68f,.24f,1,1},lilac{.94f,.7f,1,1},ember{1,.19f,.025f,1},
 gold{1,.66f,.085f,1},hot{1,.97f,.72f,1},acid{.66f,1,.04f,1},
 venom{.04f,.78f,.36f,1},dark{.075f,.024f,.09f,1},white{1,1,1,1};
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float ease(float x){x=1-sat(x);return 1-x*x*x;}
inline float fract(float x){return x-std::floor(x);}
inline P polar(float a,float r,float z=0){return {std::cos(a)*r,std::sin(a)*.5f*r-z};}
inline P mix(P a,P b,float t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};}
inline float rand01(unsigned i){
 i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;
 return (i&65535u)/65536.f;
}
inline unsigned life(Reaction r){
 switch(r){
 case Superconduct:return conductFrames;
 case SoulRot:case Rupture:return pulseFrames;
 case Shatter:case Combustion:return 28;
 default:return 23;
 }
}
template<class Line> struct Brush {
 Line& line;P origin;float unit;float fade;bool reduced;
 void stroke(P p,P q,C c,float w,float a=1)const{
  c.alpha=sat(a*fade);if(c.alpha<.013f||w<=0)return;
  line(origin.x+p.x*unit,origin.y+p.y*unit,origin.x+q.x*unit,origin.y+q.y*unit,
       c,std::max(.82f,unit*w));
 }
 void glow(P p,P q,C c,float w,float a=1)const{
  if(!reduced)stroke(p,q,c,w*5,.14f*a);
  stroke(p,q,c,w*2.15f,.44f*a);
  stroke(p,q,c,w,a);
 }
 void flare(P p,C c,float size,float a)const{
  if(a<.03f)return;
  for(int j=reduced?2:4;j>0;--j){
   float d=j*size*.24f;
   stroke({p.x-d,p.y},{p.x+d,p.y},c,d*1.1f,a*(.34f/j));
  }
  stroke({p.x-size*.49f,p.y},{p.x+size*.49f,p.y},c,.13f*size,a);
  stroke({p.x,p.y-size*.33f},{p.x,p.y+size*.33f},white,.045f*size,a);
 }
 void ring(float r,C c,float w,float a,float z=0,float start=0,float sweep=tau)const{
  if(a<.035f||r<.04f)return;
  int n=std::max(6,int((reduced?18:32)*sweep/tau));
  P prev=polar(start,r,z);
  for(int i=1;i<=n;++i){
   P next=polar(start+sweep*i/n,r,z);
   stroke(prev,next,c,w,a);prev=next;
  }
 }
 // Jagged, tapered leaders. Branch origins stay attached to the main arc.
 void bolt(P p,P q,C c,unsigned seed,float w,float a,float offset)const{
  P b=p;
  int count=reduced?5:9;
  for(int i=1;i<=count;++i){
   float t=float(i)/count;
   auto v=mix(p,q,t);
   if(i<count){
    v.x+=offset*(rand01(seed+i)-.5f);
    v.y+=offset*(rand01(seed+42+i)-.5f);
   }
   float s=w*(1-.64f*t);
   glow(b,v,c,s*1.55f,a);
   if(!reduced){
    stroke(b,v,white,s*.65f,a);
    if(i==4||i==6)stroke(b,{v.x+offset*(rand01(seed+71+i)-.5f)*2,v.y-offset*.64f},c,s*.62f,a*.76f);
   }
   b=v;
  }
 }
 // The two lit facets taper to a common point and rotate in flight.
 void shard(P base,P tip,float w,C side,C edge,float a)const{
  auto mid=mix(base,tip,.29f);
  float x=tip.x-base.x,y=tip.y-base.y,scale=w/std::max(.01f,std::sqrt(x*x+y*y));
  P left{mid.x-y*scale,mid.y+x*scale},right{mid.x+y*scale*.72f,mid.y-x*scale*.72f};
  stroke(base,mid,side,1.55f*w,a*.87f);
  stroke(mid,mix(mid,tip,.59f),side,1.1f*w,a*.85f);
  stroke(left,tip,edge,.05f,a);stroke(right,tip,side,.063f,a);
  stroke(base,left,edge,.042f,a);stroke(mid,tip,white,.033f,a);
 }
};
template<class Line>
void paint(Line& line,P center,float unit,Reaction r,float frame,unsigned seed,bool reduced){
 float t=sat(frame/life(r)),end=sat((1-t)*4),front=ease(t*1.34f);
 float hit=1-ease(t*2.4f),phase=fract(frame/25),pulse=1-ease(phase*1.6f);
 Brush<Line> b{line,center,unit,end,reduced};
 auto noise=[&](int i){return rand01(seed+unsigned(i)*1259u);};
 const int count=reduced?6:14;
 const float spin=noise(1)*tau;
 const unsigned fork=seed+unsigned(frame/2)*311;
 P core{0,-.7f};
 if(r==Overload){
  // Outward copper shock front with forked electric spokes, eight yards.
  const float R=16.97056f,rad=R*(.08f+.92f*front);
  b.ring(rad,ember,.67f,1-t);b.ring(rad*.985f,gold,.115f,1-t);
  b.ring(rad*.97f,hot,.044f,.85f-t);
  for(int i=0;i<7;i+=reduced?2:1){
   float a=spin+tau*i/7+.2f*noise(i);
   P tip=polar(a,rad);
   b.bolt(polar(a-.13f,rad*.16f,.7f),tip,blue,fork+17*i,.135f,1-t*t,rad*.16f);
   b.flare(tip,gold,1.38f,1-t);
  }
  for(int i=0;i<count*2;++i){
   float a=spin+i*2.4f,r0=rad*(.3f+.7f*noise(i+2)),z=4*t*(1-t)*(1+noise(i)*3);
   b.glow(polar(a,.83f*r0,z),polar(a,r0,z),i%3?gold:frost,.09f,1-t);
  }
  b.flare(core,hot,3+6*hit,1-t);
 }else if(r==ThermalShock){
  // Two imploding streams collide, then a short-lived lance of ice.
  float close=1-ease(t*3.4f),burst=sat((t-.18f)*1.6f);
  for(int j:{-1,1}){
   const C c=j<0?ember:frost;
   P p{j*close*5.4f,-.8f};
   for(int i=1;i<=14;++i){
    float f=i/14.f;
    float a=f*3.75f+4*t;
    P q{j*(close*5.4f+f*3.45f)*std::cos(a),-.8f+j*1.92f*f*std::sin(a)};
    b.glow(p,q,c,.24f*(1-f*.86f),1-t);
    b.stroke(p,q,j<0?hot:ice,.065f,1-t);p=q;
   }
   b.flare({j*close*5.4f,-.8f},c,1.8f,1-t);
  }
  if(burst>0)for(int i=0;i<count;++i){
   float a=2.4f*i,x=std::cos(a)*(.5f+3*noise(i+2));
   float y=std::sin(a)*2.5f-3.1f*noise(i+3);
   auto v=P{x*ease(burst*2),y*ease(burst*2)+burst*burst*4-.7f};
   b.shard(mix(core,v,.16f+burst*.69f),v,.12f,i%3?blue:ember,i%3?ice:gold,1-burst*.85f);
  }
  b.flare(core,ice,1.75f+5*(1-sat(std::abs(t-.22f)*4.5f)),1-t);
 }else if(r==Combustion){
  // Poison droplets flash to gold at the base of a rising plume.
  for(int i=0;i<count;++i){
   float a=spin+2.4f*i,f=fract(t*1.58f+noise(i+14));
   float rad=(1-f)*2.2f+.2f;
   P p=polar(a,rad,.2f);
   b.glow(p,{p.x,p.y-.18f},i%2?acid:venom,.27f,(1-f)*(1-t));
   for(int j=1;j<=6;++j){
    float s=j/6.f,h=(f+.34f*s)*(3+noise(i+22)*3.2f)*(.45f+.55f*front);
    auto q=polar(a+s*1.7f+t*2,rad*(1-.64f*s),h);
    b.glow(p,q,s<.24f?acid:s<.65f?gold:ember,.31f*(1-.92f*s),(1-f*.65f)*(1-t*.75f));p=q;
   }
   float z=4*t*(1-t)*(1+5*noise(i));
   b.stroke(polar(a,front*3,z),polar(a,front*3,z+.37f),hot,.064f,1-t);
  }
  b.flare(core,gold,3.8f*(1-t),1-t);
 }else if(r==Superconduct){
  // Rotating ice cage with electric tethers. Six anchors, one per resistance.
  const float swell=.82f+hit*.72f;
  b.ring(2.4f*swell,blue,.32f,.57f);b.ring(2.4f*swell,ice,.055f,.82f);
  for(int i=0;i<6;++i){
   float a=tau*i/6+spin+t*4.25f,d=2.4f*swell,z=.49f+.24f*std::sin(a*2+9*t);
   auto p=polar(a,d,z);
   auto next=polar(a+tau/6,d,.49f+.24f*std::sin((a+tau/6)*2+9*t));
   b.shard(polar(a,d,z-.36f),polar(a,d,z+.79f),.2f,blue,ice,.94f);
   if((i+int(frame/4))%2==0)b.bolt(p,next,frost,fork+i*23,.073f,.88f,.58f);
   if(!reduced)b.ring(1.34f,ice,.056f,.67f,.14f,a+.2f,.6f);
  }
  b.flare(core,frost,3.8f,hit);
 }else if(r==Discharge){
  // A violet sky strike feeds the real target-to-target lightning links.
  for(int j:{-1,1}){
   P p{j*1.6f,-10.9f};
   b.bolt(p,core,j<0?blue:violet,fork+unsigned(17*j),.34f,1-t*t,2.1f);
   for(int i=0;i<3;i++)b.ring(1.25f+front*2.5f, j<0?lilac:violet,.135f-i*.03f,1-t,i*.74f,t*5+j*1.57f+i*.96f,2.4f);
  }
  for(int i=0;i<count;++i){
   float a=spin+2.4f*i,z=front*(1+7*noise(i+9));
   b.glow(polar(a,2.7f*(1-t),z),polar(a,2.7f*(1-t),z+.75f),lilac,.083f,1-t);
  }
  b.flare(core,lilac,2+hit*6,1-t);
 }else if(r==SoulRot){
  // Three spectral tails collapse into the host with each damage tick.
  b.ring(2+1.3f*phase,violet,.25f,1-phase);
  for(int j=0;j<3;++j){
   P p=core;
   for(int i=0;i<=17;++i){
    float f=i/17.f,d=.24f+.75f*phase+f;
    auto q=polar(spin+tau*j/3+9*t-f*3.5f,2.3f*d,1.2f+1.6f*f+.6f*std::sin(d*3+9*t));
    if(i){
     b.glow(p,q,i<7?venom:violet,.26f*(1-f*.88f),1-f*.87f);
     b.stroke(p,q,i<7?acid:lilac,.064f,1-f);
    }else b.flare(q,acid,1.12f,1);
    p=q;
   }
  }
  b.flare(core,venom,1.8f+3*pulse,.74f);
  for(int i=0;i<count;i++){
   float f=fract(noise(i)+t*2),a=2.4f*i+t*3;
   b.stroke(polar(a,f*3,2*f),polar(a,f*3,2*f+.22f),acid,.09f,1-f);
  }
 }else if(r==Shatter){
  // Cracks travel along the floor; fragments launch and fall under gravity.
  float rad=12.72792f*ease(t*2.15f);
  for(int i=0;i<9;i+=reduced?2:1){
   float a=spin+tau*i/9;
   b.bolt({0,0},polar(a,rad),frost,seed+57*i,.09f,1-t,1.55f);
  }
  for(int i=0;i<count*2;++i){
   float a=spin+i*2.4f,v=.42f+.58f*noise(13+i);
   float f=sat((t-.12f*noise(i+3))*1.28f);
   P tip=polar(a,v*12.7f*f,4*f*(1-f)*(.7f+noise(i)*6));
   float angle=a+f*(2+5*noise(i)),len=(.64f+1.33f*v)*(1-.55f*f);
   P base{tip.x-std::cos(angle)*len,tip.y-std::sin(angle)*len};
   b.shard(base,tip,.19f*v,i%4?blue:violet,ice,1-.6f*f);
  }
  b.ring(rad,ice,.093f,.79f-t);
  b.flare(core,ice,3+5*hit,1-t*1.2f);
 }else if(r==Rupture){
  // Stable fault lines stay on the ground for all three pulses.
  float R=9.89949f;
  b.ring(R,ember,.17f,.29f+pulse*.41f);
  for(int i=0;i<8;i+=reduced?2:1){
   float a=spin+tau*i/8;P p{};
   for(int j=1;j<=6;++j){
    float d=R*j/6;
    P q=polar(a+(noise(i*8+j)-.5f)*.38f,d);
    b.stroke(p,q,dark,.49f,.93f);b.glow(p,q,ember,.21f,.9f);
    b.stroke(p,q,gold,.068f,.46f+pulse*.53f);
    if(j==4)b.glow(p,polar(a-.33f,R*.87f),ember,.13f,.88f);
    p=q;
   }
  }
  for(int i=0;i<count*2;++i){
   float f=fract(phase+noise(i)*.45f),a=spin+2.4f*i;
   float r=R*(.16f+.79f*noise(i+17)),z=4*f*(1-f)*(1+3.4f*noise(i+50));
   b.glow(polar(a,r,z*.52f),polar(a+.05f,r,z),ember,.19f*(1-.68f*f),1-f);
   b.stroke(polar(a+.05f,r,z),polar(a+.05f,r,z+.21f),hot,.073f,1-f);
  }
  b.flare(core,gold,2+5*pulse,.8f);
 }
}
} // namespace Ailments::Fx
