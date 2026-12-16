#pragma once
#include "boss_fx.h"

// Council-only spell art. All positions are projected before painting. The
// overlay supplies strokes, so a curved spine is a set of tapered facets.
namespace Council::Paint {
using namespace Domain::Art;
using Domain::Art::polar;
constexpr Color dark{.035f,.026f,.069f,1},jade{.14f,1,.62f,1},mint{.81f,1,.83f,1};
constexpr Color teal{.008f,.42f,.29f,1},ochre{.55f,.19f,.036f,1},honey{1,.66f,.14f,1};
constexpr Color cobalt{.13f,.26f,.76f,1},snow{.85f,.97f,1,1},blue{.43f,.68f,1,1};
constexpr float pi=turn*.5f;
inline V direction(V v){return v*(1.f/std::max(.01f,std::hypot(v.x,v.y)));}
inline V normal(V v){return {-v.y,v.x};}
inline float life(float t,float rise,float fall){return ease(t/rise)*ease((1-t)/fall);}
inline bool telegraph(Effect k){return k==Spike||k==Emergence||k==Nova||k==Barrage;}

// Per-shape reservations let later waves, beetles and missiles retain a
// silhouette even if eight hands and five pillars arrive on the same tick.
inline int cost(Effect k){
 switch(k){
 case Spike:return 58;
 case Nova:case Emergence:return 158;
 case Barrage:return 160;
 case Spawn:return 115;
 case Pact:return 125;
 case Swarm:return 48;
 case Decay:return 262;
 case IceWave:case Shard:return 690;
 case Eruption:return 704;
 case IceBurst:return 204;
 case Coil:case Comet:return 224;
 case Ice:return 60;
 case LastLord:return 36;
 default:return 42;
 }
}

template<class Layer,class Disc> struct Brush {
 Layer& f;Disc& disc;
 float unit,pen,spin;
 bool light;
 // Concentric round fills give soft edges. Older stroke-only clients still
 // share the same per-frame budget.
 void dot(V p,float r,Color c,float a){
  if(f.left<=0||r<.51f||a<.012f||!f.visible(p,r,r))return;
  if(disc(p,r,tint(c,a)))--f.left;
  else f.ink(p-V{r*.81f,0},p+V{r*.81f,0},tint(c,a),r*1.63f);
 }
 void haze(V p,float r,Color c,float a,int n=7){
  for(int k=n;k>0;k--){
   float t=float(k)/n;
   dot(p,r*t,c,a*(.04f+.32f*(1-t)*(1-t)));
  }
 }
 void skull(V p,float r,float a,Color face=jade,Color glint=mint){
  auto at=[&](float x,float y){return p+V{x*r,y*r};};
  haze(p,r*2.15f,face,.73f*a);
  dot(at(0,-.17f),r*.86f,dark,a);dot(at(0,-.2f),r*.8f,face,a);
  dot(at(-.08f,-.25f),r*.71f,glint,.33f*a);
  dot(at(-.18f,-.35f),r*.56f,glint,.44f*a);
  dot(at(-.29f,-.54f),r*.29f,white,.28f*a);
  f.ink(at(-.54f,-.57f),at(-.18f,-.78f),tint(white,a*.8f),r*.1f);
  f.ink(at(-.44f,.47f),at(.44f,.47f),tint(glint,a),r*.32f);
  for(int j=-2;j<=2;j++)f.ink(at(j*.159f,.52f),at(j*.159f,.95f-.06f*std::abs(j)),tint(glint,a),r*.118f);
  for(float s:{-1.f,1.f}){
   dot(at(.46f*s,.28f),r*.26f,face,a);
   dot(at(.39f*s,.054f),r*.26f,dark,a);
   f.ink(at(.13f*s,.093f),at(.67f*s,-.13f),tint(dark,a),r*.38f);
   f.ink(at(.39f*s,-.04f),at(.39f*s,.095f),tint(white,a),r*.096f);
   f.ink(at(0,.23f),at(.1f*s,.46f),tint(dark,a),r*.088f);
  }
 }
 // Death Coil A / Ice Bolt B. A short braided wake at the real projectile,
 // not a second projectile, follows the caster-to-missile axis.
 void missile(V p,V origin,float r,bool iceBolt){
  p=p+up(1.42f*unit);origin=origin+up(1.42f*unit);
  V d=direction(p-origin),side=normal(d);
  float span=std::min(10.f*unit,std::hypot(p.x-origin.x,p.y-origin.y));
  Color hot=iceBolt?blue:jade;
  int clouds=light?3:12;
  for(int i=1;i<=clouds;i++){
   float t=float(i)/clouds;
   V v=p-d*(t*span)+side*(std::sin(spin*4+t*7)*t*r*.49f);
   haze(v,r*(1.15f-.46f*t),hot,.53f*(1-t),3);
  }
  haze(p,2.1f*r,hot,.64f);
  if(iceBolt){
   for(int j=0;j<9;j++){
    float angle=turn*j/9+spin*2.7f;
    V ray{std::cos(angle),std::sin(angle)},tip=p+ray*(r*(.94f+.68f*noise(j)));
    f.ink(p,tip,azure,r*.22f);f.ink(p+normal(ray)*(.12f*r),tip,snow,pen);
   }
   for(int i=7;i>0;i--)dot(p,r*(.1f+i*.108f),i>4?blue:snow,.66f);
   haze(p,r,white,.86f);
   f.star(p,r*.76f,ice,1);
  }else skull(p,r*.88f,1);
  int n=light?6:16;
  for(int j=0;j<(light?2:4);j++){
   V prev=p-d*(.73f*r);
   for(int i=1;i<=n;i++){
    float u=float(i)/n,a=1-u*.97f;
    float wave=std::sin(12*u+spin*6+j*turn*.25f);
    V v=p-d*(r*.73f+std::max(0.f,span-r*.73f)*u)+side*(std::min(span,r)*wave*(.25f+u*.88f));
    if(span>r)f.glow(prev,v,hot,j%2?hot:white,a,pen*(.8f+1.1f*a));
    prev=v;
   }
  }
 }
 // Raise Dead A: palm and two bones break through the soil, fingers uncurl.
 void hand(V p,float r,float t){
  float a=life(t,.21f,.54f),z=r*a;
  auto at=[&](float x,float y){return p+V{z*(x-.19f*y),-z*y};};
  f.oval(p,r*.85f,tint(dark,a*.52f),18,.31f);
  haze(p,r,jade,.73f*a);
  f.ring(p,r*.89f,tint(jade,a),pen*1.35f,light?10:17);
  for(float s:{-1.f,1.f})f.glow(at(.18f*s,0),at(.082f*s,.78f),teal,bone,a,z*.083f);
  dot(at(0,.96f),z*.224f,teal,a);
  for(int j=-2;j<=2;j++)f.ink(at(j*.044f,.77f),at(j*.115f,1.07f),tint(bone,a),z*.069f);
  for(int j=-2;j<=2;j++){
   float b=j*.119f,h=1.69f-.085f*j*j,bend=.24f+.19f*std::sin(t*turn);
   V root=at(b,1.02f),joint=at(1.65f*b,h-.23f),tip=at(1.43f*b-bend*.41f,h);
   dot(joint,z*.054f,bone,a);dot(root,z*.042f,white,a);
   f.ink(root,joint,tint(mint,a),z*.061f);
   f.ink(joint,tip,tint(bone,a),z*.053f);
   f.ink(tip,at(1.32f*b-bend,h-.031f),tint(white,a),z*.038f);
  }
  if(light)return;
  f.spray(p,r*1.25f,t,15,jade);
  for(int i=0;i<7;i++){
   V a0=p+polar(turn*i/7,r*.56f);
   f.glow(a0,a0+polar(turn*i/7,r*(.48f+noise(i)*.45f)),teal,jade,a,pen);
  }
 }
 // Death Pact B: apparitions travel from each surviving ghoul to the knight.
 void soul(V p,V q,float r,float t){
  V d=direction(q-p);
  auto at=[&](float u){
   return p+(q-p)*u+up(unit*(.47f+2.25f*u+2.18f*std::sin(pi*u)))+
    normal(d)*(std::sin(turn*u+spin)*std::sin(pi*u)*unit);
  };
  float u=frac(4*t),a=life(u,.18f,.18f);
  f.ring(p,r*.88f,tint(jade,.68f),pen,light?8:14);
  haze(q+up(2.72f*unit),r*1.47f,jade,.3f);
  dot(q+up(2.72f*unit),r*.49f,mint,.14f);
  if(!light){
   float b=spin*.5f;
   for(int j=0;j<3;j++)f.ring(p,r*1.27f,tint(mint,.51f),pen,5,b+j*turn/3,1.43f);
  }
  V last=at(0);
  for(int i=1;i<=14;i++){
   V v=at(i/14.f);
   f.glow(last,v,teal,jade,.63f,pen);last=v;
  }
  if(!light)skull(at(u),r*.36f,a);
  else f.star(at(u),r*.51f,jade,a);
  V start=at(u);
  for(int i=1;i<=8;i++){
   V v=at(std::max(0.f,u-.043f*i));
   f.glow(start,v,teal,mint,(1-i*.11f)*a,pen*(4-.4f*i));start=v;
  }
 }
 // Curved ridged chitin with a dark outer face and an amber cutting edge.
 void hook(V p,V tip,V bend,float radius,float a,int n){
  V last=p;
  haze(p,radius*2.3f,amber,a*.46f,3);
  for(int k=1;k<=n;k++){
   float u=float(k)/n,w=radius*(1-(k-.5f)/n);
   V v=p+(tip-p)*u+bend*(4*u*(1-u)),along=direction(v-last);
   V edge=normal(along)*(w*.64f),extra=along*(.25f*w);
   f.ink(last-extra,v+extra,tint(dark,a),2.03f*w);
   f.ink(last-extra*.46f,v+extra,tint(ochre,a),1.56f*w);
   f.ink(last+edge*.38f-extra*.4f,v+edge*.38f,tint(honey,a*(.34f+.58f*u)),.92f*w);
   f.ink(last+edge,v+edge,tint(k==n?white:sun,a),w*.17f+pen*.46f);
   last=v;
  }
 }
 void impale(V p,V q,float r,float t){
  V dir=direction(q-p);
  float sign=dir.x<0?-1.f:1.f;
  int n=std::clamp(int(std::hypot(q.x-p.x,(q.y-p.y)*2)/(unit*1.93f)),3,light?9:17);
  f.glow(p,q,ochre,honey,1-t,unit*.18f);
  for(int i=0;i<n;i++){
   // Back-to-front compositing is independent of the order of eruption.
   int j=p.y>q.y?n-1-i:i;
   float u=float(j)/(n-1),age=sat((t-.21f*u)/.79f),a=life(age,.18f,.59f);
   V base=p+(q-p)*u;
   if(a<=.01f||!f.visible(base,r*2,r*3))continue;
   float size=r*a;
   hook(base,base+up(size*(1.56f+noise(j)*.82f))+V{sign*.79f*size,0},
     V{-sign*.54f*size,0},size*.27f,a,light?4:7);
   if(!light)f.spray(base,r*.93f,age,4,honey);
  }
 }
 void maw(V p,float r,float t){
  float a=life(t,.2f,.58f);
  f.oval(p,r*.74f*a,tint(dark,a*.66f),29);
  haze(p,r*.64f,ochre,a);
  f.ring(p,r*ease(t*1.6f),tint(honey,1-t),pen*2,24);
  int count=std::clamp(f.left/(light?19:46),4,12);
  count-=count%2;
  for(int j=0;j<count;j++){
   float angle=turn*((j%2?1.f:-1.f)*(.5f+j/2)/count-.25f);
   V v=polar(angle,r*.69f),base=p+v;
   float h=r*(.33f+.28f*noise(j+18))*a;
   hook(base,base-v*(a*.51f)+up(h),v*(a*.39f),a*r*.113f,a,light?4:7);
   if(!light)hook(base+v*.17f,base+v*.06f+up(h*.53f),v*(a*.19f),a*r*.052f,a,3);
  }
  // Clods follow parabolic paths as the jaws close.
  for(int j=0;j<34;j++){
   float b=j*2.39996f,s=sat(t*(1+noise(j)*.56f)),h=r*(.21f+noise(j+51)*.48f);
   V v=p+polar(b,r*ease(s)*(.43f+.59f*noise(j+23)))+up(4*h*s*(1-s));
   V end=v+polar(b+s*10,unit*.48f);
   f.ink(v,end,tint(dark,1-s*s),unit*.47f);
   f.ink(v+up(unit*.16f),end+up(unit*.16f),tint(honey,1-s*s),pen);
  }
 }
 // Gold scarabs face the next destination, including the return flight.
 void beetle(V p,V target,float r,float phase){
  V d=direction(target-p);if(std::hypot(d.x,d.y)<.5f)d={1,0};
  V side=normal(d);p=p+up(unit*(1.47f+.25f*std::sin(phase)));
  V last=p;
  for(int i=1;i<=6;i++){
   V v=p-d*(r*.79f*i)+side*(r*.106f*i*std::sin(phase-.61f*i));
   f.glow(last,v,amber,sun,.87f-.123f*i,pen*1.13f);last=v;
  }
  for(float s:{-1.f,1.f}){
   V wing=p-d*(r*.69f)+side*(s*r*(.61f+.86f*std::abs(std::sin(phase*4))));
   f.ink(p,wing,tint(honey,.49f),r*.49f);
   f.ink(p+side*(s*r*.22f),wing,sun,r*.15f);
   dot(wing,r*.15f,sun,.66f);
   f.ink(p-d*r,wing,tint(bone,.8f),pen);
   f.ink(p+d*(r*.51f),p+d*r+side*(s*r*.36f),honey,pen);
  }
  haze(p,r*1.72f,amber,.56f,4);
  dot(p+d*(r*.56f),r*.36f,dark,1);dot(p-d*(r*.21f),r*.62f,dark,1);
  dot(p-d*(r*.23f),r*.5f,ochre,1);dot(p-d*(r*.18f),r*.41f,honey,1);
  f.ink(p-d*(r*.72f),p+d*(r*.26f),dark,pen*.61f);
  f.ink(p-d*(r*.64f)+side*(r*.18f),p+d*(r*.18f)+side*(r*.18f),white,pen);
 }
 // Frost Nova A: a jagged circular crown, with alternating heights,
 // dark facets and a thin rim of light on the advancing side.
 void crown(V p,float r,float t){
  float front=ease(t*2.75f+.06f),a=life(t,.16f,.64f);
  f.ring(p,r*front,tint(azure,.4f*(1-t)),pen*8,32);
  f.ring(p,r*front,tint(ice,1-t),pen*1.7f,32);
  // The outside face is a tapered fan. The inside face splits in two
  // at an offset shoulder so the silhouette stays angular even edge on.
  int n=std::clamp((f.left-20)/22,4,26);
  n-=n%2;
  for(int i=0;i<n;i++){
   float b=turn*((i%2?1.f:-1.f)*(.5f+i/2)/n-.25f);
   float h=r*(.19f+.27f*noise(i+4))*a,w=r*(.044f+.038f*noise(i+77))*a;
   V base=p+polar(b,r*front*(.57f+.23f*noise(i+13)));
   V tip=base+up(h)+polar(b,r*.19f*a)+V{w*(noise(i+15)-.5f)*3,0};
   V side=normal(direction(tip-base))*w;
   V shoulder=base*.51f+tip*.49f-side*.46f;
   haze(base,w*3.4f,ice,.61f*a,4);
   haze(tip,w*1.83f,ice,.61f*a,3);
   for(int k=-3;k<=3;k++){
    V edge=base+side*(k*.24f);
    f.ink(edge,tip,tint(k<0?azure:cobalt,a*.92f),w*.28f);
   }
   for(int k=-1;k<=1;k++)f.ink(shoulder+side*(.29f*k),tip,tint(ice,a),w*.3f);
   f.ink(shoulder-side*.26f,tip,tint(snow,a),pen*1.18f);
   f.ink(base+side*.72f,tip,tint(blue,a),pen);
   f.ink(base-side*.71f,shoulder-side*.26f,tint(snow,a),pen*.82f);
   f.ink(base+side*.32f,shoulder,tint(ice,a),pen);
   f.ink(shoulder,tip,tint(white,a),pen*1.6f);
  }
  f.spray(p,r,t,46,ice);
 }
 // Frost Barrage B: three upward helices fade independently of the
 // six-second icy floor. Every pillar is centered on its warning.
 void pillar(V p,float r,float t){
  float a=life(t,.085f,.73f),h=r*(.41f+1.94f*ease(3*t));
  f.ring(p,r*ease(t*2.7f),tint(ice,1-t),pen*2,20);
  haze(p,r*1.18f,ice,.86f*a);
  for(int j=0;j<13;j++){
   float k=j/13.f;
   V v=p+up(k*h)+V{r*.08f*std::sin(t*12+k*7),0};
   dot(v,r*(.62f-.4f*k),azure,.09f*a);
   dot(v,r*(.34f-.25f*k),ice,.16f*a);
  }
  int n=light?10:19;
  for(int j=0;j<3;j++){
   V last=p+polar(turn*j/3+t*9,r*.65f);
   for(int k=1;k<=n;k++){
    float u=float(k)/n,b=turn*(j/3.f+1.24f*u)+t*9;
    V v=p+polar(b,r*(.65f-.44f*u))+up(u*h);
    f.glow(last,v,azure,j?ice:white,a*(1-u*.48f),pen*(2.08f-u));
    last=v;
   }
  }
  f.star(p+up(r*.13f),r*.62f,ice,a);
  f.spray(p,r,t,27,ice);
 }
 void pool(V p,float r,float t){
  float a=sat((1-t)*14);
  f.oval(p,r,tint(azure,.26f*a),16);
  f.ring(p,r,tint(ice,.77f*a),pen,24);
  for(int i=0;i<6;i++){
   float b=i*turn/6;
   V end=p+polar(b,r*.87f),bend=p+polar(b+.19f,r*.48f);
   f.ink(p,bend,tint(ice,.65f*a),pen);f.ink(bend,end,tint(snow,.66f*a),pen);
   f.ink(bend,bend+polar(b+1,r*.26f),tint(ice,.76f*a),pen);
  }
 }
 // Death and Decay A: the damage is arena-wide. A low translucent haze,
 // not a hard circle suggesting an escapable radius. One beat per tick.
 void plague(V p,float r,float t){
  int n=light?7:15;
  for(int i=0;i<n;i++){
   float b=i*2.39996f+spin*.27f;
   float u=frac(spin*2/turn+noise(i+73));
   float a=std::sin(pi*u);
   V v=p+polar(b,r*(.54f+1.83f*noise(i+34)))+up(r*u*.63f);
   V drift=V{.38f*std::sin(b+u*5),-.18f}*r;
   haze(v+drift,r*.92f,lime,.55f*a,6);
   haze(v-drift,r*.6f,lime,.43f*a,4);
   f.ink(v,v+up(.25f*r),tint(acid,a*.42f),pen);
   if(i%3==0)f.ring(v+up(.26f*r),r*u*.14f,tint(acid,a*.82f),pen,8);
  }
  float a=1-t;
  for(int j=0;j<6;j++){
   float b=turn*j/6+spin*.28f;
   f.ring(p,r*(.5f+3.4f*ease(t)),tint(lime,.45f*a),pen*1.56f,6,b,.67f);
  }
  if(!light){
   V v=p+up(r*(.7f+.46f*t));
   skull(v,r*.32f,a*.69f,lime,acid);
  }
 }
 void impact(Effect kind,V p,V q,float r,float t){
  Color c=kind==Blast?ice:kind==Burrow?bone:jade;
  f.ring(p,r*ease(t),tint(c,1-t),pen*2,18);
  f.spray(p,r,t,12,c);
  if(kind==Offering){
   V center=p+(q-p)*ease(t)+up(unit*(1.9f*std::sin(t*pi)+2.4f*t));
   f.star(center,r*.31f,jade,1-t*t);
  }
 }
};
}
