#pragma once
#include "boss_fx.h"

// Projection, brushes and animation curves for The Shattered Orbit. Project
// the floor once. Only elevations are in screen units. Particles use fixed
// seeds and simulation time, never game RNG, native pointers or wall time.
namespace Titan::Orbit {
namespace A=Domain::Art;
using A::V;
using A::Color;
using A::turn;
using A::up;
using A::frac;
using A::ease;
using A::noise;
using A::sat;
using A::tint;
using A::polar;
constexpr Color dark{.014f,.011f,.033f,1},iron{.16f,.16f,.23f,1},brass{.63f,.41f,.19f,1};
constexpr Color gold{1,.79f,.42f,1},snow{1,.99f,.94f,1},teal{.24f,.97f,1,1};
constexpr Color alert{1,.034f,.009f,1},hot{1,.53f,.25f,1},redGlass{.31f,.001f,.027f,1};
constexpr Color stones[]={{.72f,.24f,1,1},{.12f,.55f,1,1},{1,.1f,.26f,1},
                          {1,.42f,.035f,1},{.15f,1,.62f,1},{1,.85f,.18f,1}};
inline Color mix(Color a,Color b,float t){
 t=sat(t);
 return {a.red+(b.red-a.red)*t,a.green+(b.green-a.green)*t,a.blue+(b.blue-a.blue)*t,1};
}
inline V circle(float a,float r){return V{r*std::cos(a),r*std::sin(a)};}
inline float wave(float angle){return .5f+.5f*std::cos(angle);}
inline float axis(V d){return d.x==0&&d.y==0?turn*.125f:std::atan2(d.y*2,d.x);}
inline float distance(V d){return std::hypot(d.x,d.y*2);}
inline float arcLife(float t){return sat(t*7.f)*sat((1-t)*4);}
inline float flight(float t){t=sat(t);return t*t*(3-2*t);}
inline int price(Effect k){
 switch(k){
 case Power:return 2240;
 case Charm:case Snap:return 2130;
 case Space:return 1530;
 case Soul:case Ascend:return 1100;
 case Beacon:return 158;
 case Disrupt:return 420;
 default:return 1210;
 }
}

template<class Layer,class Disc> struct Brush {
 Layer& f;
 Disc& disc;
 float u,pen,spin;
 int phase;
 void dot(V p,float r,Color color,float a=1){
  if(f.left<=0||r<.4f||a<.012f||!f.visible(p,r,r))return;
  if(disc(p,r,tint(color,a)))--f.left;
  else f.ink(p-V{r*.84f,0},p+V{r*.84f,0},tint(color,a),1.68f*r);
 }
 void bloom(V p,float size,Color color,float a){
  if(size<1||a<.01f||!f.left||!f.visible(p,size,size))return;
  const int count=size>u*1.1f?17:6;
  for(int j=count;j>0;j--){
   float k=j/float(count),v=.057f+.943f*k*k;
   dot(p,size*v,color,a*(.014f+(.15f+(count<10?.1f:0))*(1-v)*(1-v)));
  }
 }
 void ray(V a,V b,Color c,float fade,float width){
  f.ink(a,b,tint(c,.105f*fade),width*7);
  f.ink(a,b,tint(c,.44f*fade),width*2.7f);
  f.ink(a,b,tint(mix(c,snow,.73f),fade),width);
 }
 void gem(V p,float r,Color c,float a,bool lit){
  // Cut rhombus; opposite facets have deliberately different values.
  const V dx{r*.82f,0},dy{0,r};
  if(lit)bloom(p,r*2.6f,c,a*.69f);
  for(float side:{-1.f,1.f}){
   f.ink(p+dy*side,p+dx,tint(side>0?brass:gold,a),pen*.99f);
   f.ink(p+dy*side,p-dx,tint(side>0?brass:gold,a),pen*.99f);
  }
  for(int j=-4;j<=4;++j){
   float v=j*.17f;
   V mid=p+dy*v,d=dx*(.80f-std::abs(v));
   f.ink(mid-d,mid,tint(lit?mix(c,snow,.26f-v*.52f):iron,a),r*.19f);
   f.ink(mid,mid+d,tint(lit?mix(dark,c,.60f-v*.5f):dark,a),r*.19f);
  }
  if(lit){
   f.ink(p-dx*.53f,p-dy*.61f,tint(snow,a),pen);
   f.ink(p-dx*.55f,p+dx*.33f,tint(snow,a*.55f),pen*.61f);
  }
 }
 // The outer red boundary is the full hitbox, from the first warning tick.
 // The inner amber sweep is a clock, never a second hazard.
 void circleWarning(V p,float r,float t){
  f.oval(p,r,tint(alert,.18f+.13f*t),68);
  f.ring(p,r,tint(redGlass,.73f),pen*3.4f,72);
  f.ring(p,r,alert,pen*1.6f,72);
  f.ring(p,r*t,tint(hot,.43f+.54f*t),pen*1.3f,56);
  for(int i=0;i<8;i++){
   float b=turn*i/8.f;
   f.ink(p+polar(b,r*.87f),p+polar(b,r),hot,pen*1.26f);
  }
 }
 void laneWarning(V p,V q,float r,float t){
  V d=q-p;
  if(distance(d)<1){circleWarning(p,r,t);return;}
  float b=axis(d);
  V base=polar(b+turn*.25f,r);
  // Fill the constant-width strip using chords along its length. Cap the
  // ends with semicircles to agree with the clamped point-to-line test.
  const float bandwidth=2*r/std::sqrt(1+3*std::cos(b)*std::cos(b));
  for(int i=0;i<52;i++){
   V off=base*((i+.5f)/26.f-1.f);
   f.ink(p+off,q+off,tint(alert,.22f+.12f*t),bandwidth/52.f+.12f);
  }
  for(int i:{0,1}){
   V v=i?q:p;
   for(int j=0;j<28;j++){
    float a=(j+.5f)/14.f-1;
    V n=base*a,tip=polar(b,(i?1:-1)*r*std::sqrt(1-a*a));
    f.ink(v+n,v+n+tip,tint(alert,.22f+.12f*t),bandwidth/28.f+.12f);
   }
   f.ring(v,r,alert,pen*1.7f,25,b+(i?-.25f:.25f)*turn,turn*.5f);
   V n=base*(i?1.f:-1.f);
   f.ink(p+n,q+n,alert,pen*1.7f);
   f.ink(p+d*t+n*.88f,p+d*t+polar(b,r*.4f),hot,pen*1.84f);
  }
 }
 void coneWarning(V p,V q,float r,float t){
  // For each projected scanline intersect a disc and both half-planes of
  // each cone. Fan rays alone would leave gaps near the outside corners.
  const float tangent=std::tan(powerHalfAngle);
  for(int i=0;i<3;i++){
   float b=axis(q-p)+turn*i/3;
   V unit=polar(b,1),n=polar(b+turn*.25f,1);
   const V normals[]{unit*tangent+n,unit*tangent-n};
   for(int j=0;j<156;++j){
    float y=r*((j+.5f)/78-1);
    float hi=std::sqrt(std::max(0.f,r*r-y*y)),lo=-hi;
    for(V k:normals){
     float v=-2*y*k.y;
     if(std::abs(k.x)<.00001f){if(v>0)lo=hi;}
     else if(k.x>0)lo=std::max(lo,v/k.x);
     else hi=std::min(hi,v/k.x);
    }
    if(hi>lo)f.ink(p+V{lo,y*.5f},p+V{hi,y*.5f},tint(alert,.20f+.15f*t),r/156+.13f);
   }
   for(float k:{-1.f,1.f}){
    auto d=polar(b+k*powerHalfAngle,r);
    f.ink(p,p+d,alert,pen*1.67f);
    f.ink(p,p+d*t,tint(hot,.88f),pen*1.02f);
   }
   f.ring(p,r,alert,pen*1.89f,44,b-powerHalfAngle,powerHalfAngle*2);
   f.ring(p,t*r,hot,pen*1.51f,34,b-powerHalfAngle,powerHalfAngle*2);
  }
 }
 // Fractures split into branches at fixed world positions; the violet
 // shock front moves independently of the dislodged stone fragments.
 void overload(V p,V q,float r,float t){
  const float life=sat(1.42f-1.42f*t),front=ease(t*3+.07f);
  Color c=stones[0],violetLight=mix(c,snow,.57f);
  bloom(p,u*(3.f+2.f*front),c,life);
  for(int i=0;i<3;i++){
   // Keep all three fronts visible even if a portal or a soul tether
   // has claimed most of this frame's particle budget.
   const int spare=f.left-f.left/(3-i);
   f.left-=spare;
   const bool sparse=f.left<740;
   float b=axis(q-p)+turn*i/3;
   const float low=b-powerHalfAngle,span=powerHalfAngle*2;
   f.ring(p,r*front,tint(c,.19f*life),u*.93f,40,low,span);
   f.ring(p,r*front,tint(violetLight,life),pen*1.66f,40,low,span);
   // Scattered forks ignite violet embers in the fissure itself.
   for(int m=0;m<13;m+=sparse?4:2){
    unsigned seed=unsigned(i*71+m);
    auto a=low+(m+.4f)*span/13.f;
    auto d=front*r*(.1f+.7f*noise(seed+311));
    V land=p+polar(a,d);
    bloom(land,u*(1+noise(seed+20)*1.8f),c,life*.69f);
    for(int k=0;k<6;k++){
     auto z=frac(t*1.65f+noise(seed*6+k));
     V v=land+polar(a,z*u*1.5f)+up(u*z*(1.f+noise(k)*2));
     f.glow(v,v+up(u*.15f),c,violetLight,arcLife(z)*life,pen);
    }
   }
   for(int j=0;j<9;j+=sparse?2:1){
    int seed=i*97+19*j;
    float a=low+(j+.5f)*span/9;
    V last=p;
    for(int k=1;k<=10;k++){
     float d=std::min(front,k*.1f);
     V v=p+polar(a+(noise(seed+k)-.5f)*.1f,r*d);
     f.ink(last,v,tint(c,life*.094f),u*(1-d*.45f));
     ray(last,v,c,life*(1.f-.53f*d),pen*(2.3f-d));
     if(k==3||k==6||k==8){
      V branch=v+polar(a+(j%2?-.74f:.74f),u*2);
      f.ink(v,branch,tint(violetLight,life),pen);
      f.ink(branch,branch+polar(a,u*2.33f),tint(c,life),pen);
     }
     if(k*.1f>=front)break;
     last=v;
    }
    V base=p+polar(a,r*(.14f+noise(seed+43)*.74f));
    float z=sat((t-noise(seed+43)*.17f)*1.21f);
    float h=(.42f+noise(seed+18))*u*5*4*z*(1-z);
    if(!f.visible(base,u,h+u)||z<=0||z>=1)continue;
    V tip=base+up(h)+polar(a,h*.4f);
    if(!sparse)bloom(base,u*1.42f,c,life*.67f);
    f.arcs(base,tip,u*.61f,c,violetLight,life,seed,4);
    f.star(tip,u*.34f,c,life);
    f.spray(base,u*1.7f,z,5,violetLight,life);
   }
   f.left+=spare;
  }
 }
 // Thin, curved metal shards travel on short ballistic arcs.
 void glass(V p,float r,float t,Color c,float a,int n){
  for(int i=0;i<n;++i){
   float k=sat((t-.074f*noise(i+46))*1.16f);
   if(k<=0||k>=1)continue;
   float fade=a*arcLife(k);
   V v=polar(i*2.399963f,r*(.31f+.71f*noise(i*23+1)));
   V apex=up(r*(.35f+.66f*noise(i*11+19)));
   auto sample=[&](float x){return p+v*ease(x)+apex*(x*(1-x)*3.2f);};
   V pos=sample(k),tail=sample(sat(k-.086f));
   V tip=circle(i+k*(i%2?9:-9),u*(.12f+.21f*noise(i+16))*arcLife(k));
   V side{tip.y*.32f,-tip.x*.32f};
   f.ink(tail,pos,tint(c,.38f*fade),pen);
   f.ink(pos-tip,pos+tip,tint(c,fade),pen*2.9f);
   f.ink(pos-tip,pos+side,tint(snow,fade),pen*.83f);
   f.ink(pos+side,pos+tip,tint(mix(snow,c,.53f),fade),pen);
  }
 }
 void hammer(V p,V q,float r,float t,bool warning){
  if(warning){
   V mark=p+up(u*3.95f);
   V k=mark+(q-mark)*t+up(4*t*(1-t)*u*3.f);
   ray(k,k+up(u*.77f),gold,.86f,pen*2.3f);
   bloom(k,u*1.4f,gold,.78f);
   f.star(k,u*.71f,snow,.97f);
   return;
  }
  float a=sat((1-t)*1.84f);
  f.oval(q,r*ease(t*2+.1f),tint(dark,.54f*a),36);
  for(int i=0;i<2;++i){
   float d=ease(t*(i?2.16f:3.74f)+.05f);
   f.ring(q,r*d,tint(i?teal:brass,.28f*a),u*.63f,62);
   f.ring(q,r*d,tint(i?snow:gold,.77f*a),pen*1.42f,62);
  }
  for(int i=0;i<14;i++){
   float ang=turn*i/14.f;
   V v=q+polar(ang,r*ease(t*3+.17f));
   ray(q+polar(ang,r*ease(t*1.2f)),v,gold,.57f*a,pen);
  }
  bloom(q,u*3,teal,a);
  f.spray(q,r,t,42,gold,a);glass(q,r,t,teal,a,24);
 }
 void lance(V p,V q,float r,float t){
  float lead=ease(t*2.5f+.2f),fade=sat((1-t)*1.34f);
  V d=q-p,mid=p+d*lead,side=polar(axis(d)+turn*.25f,r);
  ray(p,mid,teal,fade,pen*2);
  for(int j:{-1,1}){
   V last=p;
   for(int i=1;i<=26;i++){
    float k=(i/26.f)*lead;
    V v=p+d*k+side*(std::sin(18*k-11*t)*j);
    f.glow(last,v,teal,j==1?gold:snow,fade*.8f,pen);
    if(i%5==1)f.star(v,u*.28f,gold,fade);
    last=v;
   }
  }
  for(int i=0;i<24;i++){
   float z=frac(i*.381966f+2*t);
   V base=p+d*(z*lead)+side*(noise(i*17)*2-1);
   f.ink(base,base-d*.053f,tint(teal,fade*z),pen*1.54f);
  }
  bloom(mid,u*2.57f,teal,fade);f.star(mid,u*1.93f,snow,fade);
  if(t>.26f)glass(q,r*1.59f,(t-.26f)/.74f,teal,fade,24);
 }
 // A tilted orbit is used only for portals and mirror refractions.
 // Damage radii always stay on the floor plane underneath.
 void gate(V p,float size,float t,float a,float sign){
  Color c=stones[1],edge=mix(c,snow,.73f);
  V top=up(size*1.14f);
  auto at=[&](float b,float k){
   return p+top+V{.74f*std::cos(b)+.19f*sign*std::sin(b),1.14f*std::sin(b)}*(k*size);
  };
  bloom(p+top,size*1.26f,c,a*.63f);
  for(int j=0;j<33;j++){
   float z=(j+.5f)/16.5f-1,span=.74f*std::sqrt(1-z*z);
   V mid=p+top+V{.19f*sign*z,1.14f*z}*size;
   f.ink(mid-V{size*span,0},mid+V{size*span,0},tint(dark,a*.76f),2.28f*size/33+.3f);
  }
  V last=at(0,1);
  for(int j=1;j<=44;++j){
   float b=turn*j/44;
   V end=at(b,1);
   const float brighten=.65f+.35f*wave(b*6+spin*9);
   ray(last,end,c,a*brighten,pen*1.75f);
   f.ink(at(b,1.16f),at(b+.15f,1.16f),tint(teal,a*.43f*brighten),pen);
   if(j%4==0)bloom(end,size*.52f,c,a*.56f);
   last=end;
  }
  for(int i=0;i<34;i++){
   float z=frac(i*.381966f+t*1.45f);
   float b=2.399963f*i+z*sign*turn*.67f;
   V v=at(b,1.34f-z),q=at(b+.22f*sign,1.26f-z);
   f.glow(v,q,c,i%3?teal:edge,a*arcLife(z),pen*1.2f);
   if(i%2==0){
    V knot=at(b+sign*.44f,1.15f-z);
    f.ink(q,knot,tint(c,.6f*a*arcLife(z)),pen);
    bloom(knot,size*.33f,c,.67f*a*arcLife(z));
   }
   if(i%4==0)f.star(q,u*.27f,teal,a*arcLife(z));
  }
 }
 void fold(V p,V q,float r,float t,bool warning){
  float k=warning?.34f+.66f*ease(t):1-ease(t),a=warning?.83f:sat((1-t)*1.47f);
  if(k>.01f){
   // Share the portal allowance; the exit is the one the player needs.
   int exitReserve=f.left/2;
   f.left-=exitReserve;
   gate(p,u*(.56f+2.56f*k),t,a,-1);
   f.left+=exitReserve;
   gate(q,u*(.62f+2.94f*k),t,a,1);
  }
  if(!warning){
   float d=ease(t*2.7f+.07f);
   f.ring(q,d*r,tint(stones[1],.19f*a),u*.66f,68);
   f.ring(q,d*r,tint(teal,a),pen*1.4f,68);
   f.spray(q,r,t,46,teal,a);
   for(int i=0;i<16;++i){
    float angle=i*turn/16.f;
    auto b=q+polar(angle,d*r);
    ray(b-up(d*u*.31f),b+up((.6f+.9f*noise(i))*u*(1-d*.5f)),stones[1],a,pen*1.65f);
   }
  }
 }
 void mirror(V p,float t,bool warning){
  float k=warning?1-t:t;
  Color c=stones[2];
  float a=warning?.83f:1-t;
  for(int i=0;i<7;i++){
   float b=turn*i/7.f+spin*(warning?-1:2);
   V base=p+polar(b,u*(1.9f+k*2.1f));
   V tip=base+up(u*(1.3f+2.5f*wave(4*b+spin)));
   V side=polar(b+turn*.25f,u*.59f);
   V lo=base+(tip-base)*.28f-side,hi=tip+side;
   V mid=(base+tip)*.5f;
   bloom(mid,u*1.43f,c,a*.86f);
   for(int j=0;j<11;j++){
    float d=j*.1f;
    f.ink(base+(lo-base)*d,hi+(tip-hi)*d,tint(c,.22f*a),u*.14f);
   }
   V last=base;
   for(V v:{lo,tip,hi,base}){f.glow(last,v,c,mix(c,snow,.72f),a,pen);last=v;}
   f.ink(mid,hi,tint(snow,.82f*a),pen);
   f.star(hi,u*.33f,c,a);
  }
  if(!warning)glass(p,u*5,t,c,a,24);
 }
 void shatter(V p,float r,float t){
  float a=sat((1-t)*1.66f),d=ease(4*t+.07f);
  f.ring(p,d*r,tint(stones[2],.24f*a),u*.71f,60);
  f.ring(p,d*r,tint(stones[2],a),pen*1.7f,60);
  for(int i=0;i<11;i++){
   float b=i*turn/11.f;
   V v=p+polar(b,d*r);
   f.arcs(p,v,u*.96f,stones[2],gold,a,i*37,6);
  }
  glass(p,r,t,stones[2],a,42);bloom(p,u*3,stones[2],a);
 }
 // Soul extraction moves luminous motes *from* the player and *into* the
 // titan. The safe direction is outward, away from the caster.
 void siphon(V p,V q,float r,float t,bool warning){
  V root=p+up(u*4.5f),body=q+up(u*1.39f);
  V side=polar(axis(q-p)+turn*.25f,1);
  const Color c=stones[3],safe=teal;
  f.ring(p,r,tint(safe,.89f),pen*1.54f,136);
  for(int i=0;i<20;i++){
   float b=i*turn/20;
   V tip=p+polar(b,r+(.24f+.73f*frac(spin/turn*4))*u);
   for(int j:{-1,1})
    f.ink(p+polar(b+j*.024f,r-.31f*u),tip,tint(safe,.84f),pen*1.4f);
  }
  if(warning){
   for(int i=0;i<12;++i){
    float z=frac(i/12.f+t*.4f);
    f.glow(body+(root-body)*z,body+(root-body)*(z+.037f),c,gold,.92f,pen);
   }
   bloom(body,u*(.2f+t),c,.87f);
   return;
  }
  float a=sat((1-t)*14.f);
  auto knot=[&](float z,float offset){
   float envelope=4*z*(1-z);
   float curl=std::sin(19*z-7*spin+offset)*.43f;
   return body+(root-body)*z+up(u*envelope*(1.12f+.45f*std::sin(spin*4+z*8+offset)))+side*(envelope*u*curl);
  };
  for(int i=0;i<3;i++){
   V last=body;
   for(int j=1;j<=34;j++){
    V end=knot(j/34.f,turn*i/3);
    f.glow(last,end,c,i==0?snow:gold,(i==0?.97f:.52f)*a,pen*(i==0?1.8f:.91f));
    last=end;
   }
  }
  for(int i=0;i<6;i++){
   float z=frac(i*.618034f+t*4.47f);
   V head=knot(z,0),tail=knot(sat(z-.095f),0);
   float life=arcLife(z)*a;
   ray(tail,head,c,life,pen*1.11f);
   bloom(head,u*.74f,c,life);
   dot(head,u*.144f,snow,life);
  }
  bloom(body,u*.91f,c,a);bloom(root,u*1.53f,c,a);
  // A local escape arrow remains visible when the outer ring is off screen.
  float b=axis(q-p);
  for(int i=0;i<3;i++){
   float d=(2.7f+i+frac(spin*4/turn))*u;
   for(int j:{-1,1})f.glow(q+polar(b,d),q+polar(b,d-u*.65f)+side*(j*u*.68f),c,safe,a,pen*1.44f);
  }
 }
 void windClock(V p,float t){
  V hub=p+up(u*3.1f);
  float r=u*(1.9f+.95f*t);
  for(int i=0;i<24;i++){
   float b=turn*(i/24.f-ease(t));
   auto edge=hub+circle(b,r);
   f.glow(edge,hub+circle(b,r*(i%3==0?.79f:.9f)),stones[4],i%3?teal:gold,.95f,pen);
   f.ink(edge,hub+circle(b+.14f,r),tint(stones[4],.65f),pen);
  }
  ray(hub,hub+circle(-t*turn,r*.86f),stones[4],1,pen*1.27f);
  ray(hub,hub+circle(-t*turn*.3f,r*.65f),gold,1,pen*1.49f);
  bloom(hub,r,stones[4],.56f);
 }
 void dial(V p,V q,float r,float t,bool warning){
  Color c=stones[4],light=mix(snow,c,.54f);
  float a=warning?1.f:sat((1-t)*1.2f);
  float size=r*(warning?1.f:1.f+.42f*ease(t));
  f.oval(p,size,tint(c,.067f*a),40);
  f.ring(p,size,tint(c,a),pen*1.24f,78);
  f.ring(p,size*.792f,tint(brass,a),pen*.85f,60);
  f.ring(p,size*.91f,tint(c,.32f*a),pen*1.8f,60);
  f.ring(p,size*.91f,tint(light,a),pen*1.8f,64,-turn*.25f,-turn*(1.f-t));
  for(int i=0;i<60;i++){
   float b=turn*i/60;
   bool hr=i%5==0;
   f.ink(p+polar(b,size*(hr?.80f:.90f)),p+polar(b,size*.98f),
         tint(hr?gold:c,(hr?1.f:.61f)*a),pen*(hr?1.54f:.8f));
   if(i%15==0)f.star(p+polar(b,size),u*.34f,light,a);
  }
  for(int i:{1,4}){
   V v=p+polar(-turn*(i*t+.25f),size*(i==1?.64f:.81f));
   ray(p,v,c,a,pen*(i==1?1.94f:.87f));
   f.star(v,u*.34f,light,a);
  }
  // An hourglass sits at the saved origin. It drains into the lower half.
  V mid=p+up(u*1.67f),dx{u*.49f,0},dy{0,u*.68f};
  for(int i:{-1,1}){
   f.glow(mid-dx+dy*i,mid+dx+dy*i,c,gold,.92f*a,pen);
   f.glow(mid-dx+dy*i,mid+dx-dy*i,c,light,.92f*a,pen);
  }
  for(int i=1;i<=16;i++){
   float k=i*.057f;
   V m=mid+dy*(k>1-t?k:-k);
   f.ink(m-dx*(.79f*k),m+dx*(.79f*k),tint(c,.79f*a),u*.043f);
  }
  if(warning&&distance(q-p)>u*2){
   for(int i=0;i<14;i++){
    float z=frac(i/14.f+t*2);
    V v=q+(p-q)*z;
    f.ink(v,v+(p-q)*.032f,tint(c,arcLife(z)*a),pen*1.19f);
   }
  }
  if(!warning){glass(p,r,t,c,a,31);bloom(p,u*3.f,c,a);}
 }
 void eclipse(V p,float radius,float t,bool global){
  float a=sat((1-t)*1.51f),front=ease(t*1.65f+.04f);
  V core=p+up(u*(global?4.5f:1.55f));
  if(global){
   // A dim veil instead of an opaque full-screen flash.
   f.ink({0,f.H*.5f},{f.W,f.H*.5f},tint(dark,.69f*arcLife(t)),f.H);
   float k=ease(t*4+.08f);
   for(int i=0;i<56;++i){
    V start{f.W*noise(i+117),f.H*noise(i+146)};
    V end=start+V{f.W*.072f*std::sin(i+spin),-f.H*.3f}*k;
    f.ink(end,end+up(u*(.23f+.29f*noise(i))),tint(gold,a),pen*(i%3+1));
   }
  }
  const int count=f.left>1100?112:52;
  f.ring(p,radius*front,tint(gold,.20f*a),.93f*u,count);
  f.ring(p,radius*front,tint(snow,a),pen*1.8f,count);
  f.ring(p,radius*front*.95f,tint(gold,.47f*a),pen*.92f,count);
  bloom(core,u*4.f,gold,a);dot(core,u*.8f,dark,a);f.star(core,u*2.2f,gold,a);
  for(int i=0;i<28;i++){
   float z=turn*i/28.f;
   V base=core+circle(z,u*.86f),to=core+circle(z+.23f,u*(1.f+noise(i)*.67f));
   f.glow(base,to,gold,snow,a*.87f,pen);
  }
  for(int i=0;i<6;i++){
   // Always draw every colour. Thin out the sparks before reducing
   // the six twisting arms, even on a crowded arena frame.
   int spare=f.left-f.left/(6-i);
   f.left-=spare;
   int steps=f.left>=200?28:f.left>=97?18:10;
   float b=turn*(i/6.f+ease(t)*.23f);
   V head=p+polar(b,radius*front);

   V last=core;
   const Color light=mix(stones[i],snow,.52f);
   for(int j=1;j<=steps;j++){
    float d=float(j)/steps;
    float z=b+.91f*(d-1);
    V v=core+(p-core)*d+polar(z,radius*d*front);
    float width=pen*(3.28f-2.63f*d);
    ray(last,v,stones[i],a*(1-d*.33f),width);
    auto drift=polar(z+turn*.25f,u*(.08f+.76f*noise(i*29+j))*d);
    f.ink(v+drift,last+drift*.88f,tint(light,.57f*a),pen);
    if(steps>=28&&j%5==0){
     bloom(v,u*.99f,stones[i],a*.53f);
     f.star(v+drift,u*.21f,stones[i],a);
    }
    last=v;
   }
   bloom(head,u*1.4f,stones[i],a);f.star(head,u*.8f,stones[i],a);
   for(int j=0;j<12;j++){
    V at=p+polar(b+(noise(i*19+j)-.5f)*turn/6,front*radius*(.37f+.62f*noise(i*7+j)));
    float h=(1.03f+noise(j+44))*u*4*t*(1-t);
    V head=at+up(h*1.61f)+polar(b+turn*.25f,h*.31f);
    f.glow(at+up(h),head,stones[i],light,a*(.37f+.53f*noise(i+j)),pen*1.32f);
    dot(head,1.9f*pen,light,a);
    if(j%3==0)f.star(head,u*.27f,stones[i],a);
   }
   f.left+=spare;
  }
 }
 void interrupt(V p,float t){
  V mid=p+up(u*4.5f);
  float fade=1-t;
  float r=u*(.44f+3.1f*ease(t));
  bloom(mid,u*3.f,gold,fade);
  f.star(mid,r,gold,fade);
  for(int i=0;i<12;++i){
   float b=turn*i/12.f;
   auto v=mid+circle(b,r);
   ray(mid+circle(b,r*.59f),v,gold,fade,pen*1.06f);
   f.star(v,u*.22f,gold,fade);
  }
  glass(mid,u*3.1f,t,gold,fade,24);
 }
 void ascend(V p,V q,float t){
  V socket=p+up(u*5),heart=q+up(u*4.5f);
  Color c=stones[phase-1];
  float life=sat((1.f-t)*5.f);
  float z=flight(t*1.22f);
  auto point=[&](float k){
   return socket+(heart-socket)*k+up(k*(1-k)*u*24);
  };
  bloom(socket,u*2.8f,c,(1-t)*life);
  if(t<.42f)ray(socket,socket+up(u*10),c,1.f-t/.42f,pen*2.3f);
  for(int i=-1;i<=1;i++){
   V last=point(z);
   for(int j=1;j<=24;j++){
    float v=j/24.f;
    float d=std::max(0.f,z-.41f*v);
    V end=point(d)+circle(d*turn*5,u*(i*v));
    f.glow(last,end,c,i==0?snow:c,life*(1-v),pen*(i?1.12f:2.34f));
    last=end;
   }
  }
  V now=point(z);
  gem(now,u*.55f,c,life,true);
  f.star(now,u*1.38f,c,life);
  if(t>.73f){
   float k=(t-.73f)/.27f;
   bloom(heart,u*3.42f,c,life);
   f.spray(heart,u*4,k,33,c,life);
  }
 }
 void beacon(V p){
  // The authentic body has a constellation of acquired gems above his
  // head. Echoes intentionally have no equivalent marker.
  V top=p+up(u*7.9f);
  for(int i=0;i<phase;i++){
   float x=i-.5f*(phase-1);
   V v=top+V{x*u*.47f,u*(.057f*x*x-.047f*std::sin(spin*3+i))};
   bloom(v,u*.39f,stones[i],.93f);
   dot(v,u*.105f,stones[i]);
   f.star(v,u*(.112f+.097f*wave(spin*4+i)),stones[i],.95f);
  }
 }
};
} // Titan::Orbit
