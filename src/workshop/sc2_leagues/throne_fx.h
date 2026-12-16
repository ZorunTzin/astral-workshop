#pragma once
#include "boss_fx.h"

// Frost Throne colours. The centre of a soul flame burns almost white.
// Blood magic uses a black core and a red rim, distinct from danger markings.
namespace Throne::Frost {
using Domain::Art::V;
using Domain::Art::Color;
using Domain::Art::sat;
using Domain::Art::frac;
using Domain::Art::noise;
using Domain::Art::ease;
using Domain::Art::tint;
using Domain::Art::up;
using Domain::Art::polar;
constexpr Color black{.024f,.008f,.034f,1},deep{.015f,.088f,.209f,1},blue{.026f,.42f,.83f,1};
constexpr Color aqua{.027f,.91f,.975f,1},frost{.58f,.986f,1,1},white{.93f,1,1,1};
constexpr Color blood{.51f,.003f,.039f,1},ember{1,.047f,.079f,1},scarlet{1,.27f,.25f,1};
constexpr Color red{1,.034f,.012f,1};
inline float axis(V d){return std::atan2(2*d.y,d.x);}
inline float length(V d){return std::hypot(d.x,2*d.y);}
inline float life(float t){return ease(t*8)*ease((1-t)*2.65f);}
inline int price(Effect k){
 switch(k){
 case Ring:case Winter:return 2070;
 case Fury:case Cleave:case Hunger:return 1840;
 case Nova:case Impale:return 1370;
 case Defile:return 1280;
 case Charm:return 980;
 case Pillar:case Prison:return 162;
 case Army:return 74;
 case Absorb:return 129;
 case Dash:return 620;
 case Drain:return 590;
 case Chains:return 110;
 case SoulFlight:return 450;
 case IceFlower:return 400;
 case Spirit:return 320;
 case CoilFlight:return 300;
 case SoulPool:return 1080;
 case Arrival:return 180;
 case Slash:return 261;
 default:return 385;
 }
}

template<class Layer,class Disc> struct Brush {
 Layer& f;
 Disc& disc;
 float u,pen,spin;
 bool sparse;
 void dot(V p,float r,Color c,float a){
  if(!f.left||r<.51f||a<.012f||!f.visible(p,r,r))return;
  if(disc(p,r,tint(c,a)))--f.left;
  else f.ink(p-V{r*.81f,0},p+V{r*.81f,0},tint(c,a),r*1.63f);
 }
 // Nested alpha shells approximate optical falloff. The loader only exposes
 // lines and round fills, with no additive material or texture channels.
 void bloom(V p,float r,Color c,float a,int n=7){
  if(!f.left||!f.visible(p,r,r))return;
  // Irregular overlapping puffs break up the falloff at low sample counts.
  for(int i=n;i>=1;--i){
   float t=i/float(n),w=r*(.08f+.63f*t);
   float j=spin*2+2.39996f*i;
   V mid=p+V{.44f*std::cos(j)*t*r,.36f*std::sin(j)*t*r};
   dot(mid,w,c,a*(.153f*(1-t)*(1-t)+.043f));
  }
 }
 void hot(V p,V q,float w,float a,bool dark=false){
  if(!f.left||a<.01f)return;
  V pad=(q-p)*.08f;
  f.ink(p-pad,q+pad,tint(dark?blood:blue,.123f*a),w*7.7f);
  f.ink(p-pad,q+pad,tint(dark?ember:aqua,.27f*a),w*3.22f);
  f.ink(p,q,tint(dark?scarlet:white,a),w);
 }
 // Embedded glints disperse along the same flow as the hot gas. A darker
 // trailing thread keeps a red tongue distinct even against snow and fog.
 void flame(V p,float h,float seed,float a,bool dark=false,int steps=6){
  if(h<1||a<.01f||!f.left||!f.visible(p,h,h*1.65f))return;
  float angle=seed+spin*5;
  float height=h*(.93f+.13f*std::sin(angle)+.09f*std::cos(angle+spin*3));
  Color lit=dark?ember:aqua,base=dark?blood:blue,core=dark?black:white;
  bloom(p+up(height*.28f),h*.75f,lit,a*.79f,steps>4?7:4);
  V prev=p;
  int n=steps>=6?10:steps;
  for(int i=1;i<=n;++i){
   float s=i/float(n),w=height*(1.12f-s)*(.196f+.042f*std::sin(angle-8*s));
   float x=h*s*(.17f*std::cos(angle-5*s)+.076f*std::sin(seed+spin*7-8*s));
   V v=p+V{x,-s*height},pad=(v-prev)*.22f;
   dot(v,w*1.32f,lit,(1-s*.79f)*a*.46f);
   f.ink(prev-pad,v+pad,tint(core,a*(1-.62f*s)),w);
   if(n>4){
    V edge{w*(.78f-.31f*std::sin(angle+s*7)),0};
    f.ink(prev-edge,v-edge*.89f+up(.09f*h),tint(lit,a*.83f),w*.48f);
    f.ink(prev+edge*2,v+edge*1.82f,tint(base,a*.46f),w*.94f);
   }
   prev=v;
  }
  for(int i=0;i<steps-1;i++){
   float t=frac(seed+i*.381966f+spin*4/turn);
   V v=p+V{h*(.09f+.29f*t)*std::sin(seed+i*14+t*3),-h*(.25f+1.12f*t)};
   float k=a*std::sin(turn*.5f*t);
   dot(v,pen*(2.45f-t),lit,k*.41f);
   f.ink(v,v+up(h*.086f*(1-t*.7f)),tint(dark?scarlet:frost,k),pen*.84f);
  }
 }
 // Ice grows with a broad, fractured foot and a knife edge. Each facet is a
 // separate tapered strip; the lit flank varies with the slope of the crystal.
 void spine(V p,float h,float tilt,float a){
  if(!f.left||h<2||a<.01f||!f.visible(p,h,h*1.41f))return;
  V d{h*tilt,-h},n{h*.152f,h*tilt*.152f},tip=p+d;
  bool detailedFacet=!sparse&&h>2.88f*u;
  dot(p,h*.184f,deep,.77f*a);
  if(detailedFacet)bloom(p+d*.42f,h*.63f,aqua,.54f*a,6);
  int steps=detailedFacet?8:4;
  for(int i=0;i<steps;i++){
   float t=i/float(steps),k=1-t,w=h*.348f*k;
   V base=p+d*t,head=base+d*(1.09f/steps),off=n*k;
   if(i==0){base=base-d*.043f;w*=.87f;}
   f.ink(base,head,tint(i?deep:black,.89f*a),w);
   f.ink(base-off*.44f,head-off*.44f,tint(t>.45f?aqua:blue,a*.92f),w*.49f);
   f.ink(base+off*.41f,head+off*.41f,tint(t>.71f?frost:blue,(.37f+.53f*t)*a),w*.34f);
  }
  f.ink(p-n,tip,tint(frost,.78f*a),pen);
  f.ink(p+n,tip,tint(aqua,.93f*a),pen*.9f);
  f.ink(p+d*.12f-n*.06f,tip,tint(white,.95f*a),pen*1.13f);
  if(detailedFacet){
   bloom(p,h*.45f,blue,.83f*a,6);
   f.ink(p-n*.81f+d*.19f,p+d*.39f,tint(frost,.87f*a),pen*.9f);
   f.ink(p+d*.07f+n*.89f,p+d*.39f,tint(aqua,.72f*a),pen*.68f);
   hot(p+d*.75f,tip,pen*.91f,a);
   bloom(tip,h*.17f,frost,.86f*a,4);
  }
 }
 // Ragged energy ridge. Local offsets are continuous around the seam.
 void ridge(V p,float r,float a,int n,bool dark,float start=0,float arc=turn,float rough=.05f){
  V last{};
  for(int i=0;i<=n;i++){
   float b=start+i*arc/n;
   float wobble=.53f*std::sin(17*b+spin*2)+.32f*std::cos(53*b+spin*3)+.15f*std::sin(77*b-spin*7);
   V v=p+polar(b,r*(1+rough*wobble));
   if(i)hot(last,v,pen*(1.68f+.84f*wobble),a*(.79f+.19f*std::sin(7*b-spin)),dark);
   last=v;
  }
 }
 // Inner and outer edges are true subtile radii. Use horizontal chords
 // instead of a large translucent disc when only an annulus is dangerous.
 void band(V p,float lo,float hi,Color col,int rows){
  if(hi<=lo||hi<1||!f.visible(p,hi,hi*.5f))return;
  if(lo<1){f.oval(p,hi,col,rows);return;}
  for(int j=0;j<rows;j++){
   float y=hi*((2*j+1.f)/rows-1),h=hi/rows+.16f;
   if(p.y+y*.5f< -h||p.y+y*.5f>f.H+h)continue;
   float x=std::sqrt(std::max(0.f,hi*hi-y*y)),z=std::sqrt(std::max(0.f,lo*lo-y*y));
   V v=p+V{0,y*.5f};
   if(z>0){
    f.ink(v-V{x,0},v-V{z,0},col,h);f.ink(v+V{z,0},v+V{x,0},col,h);
   }else f.ink(v-V{x,0},v+V{x,0},col,h);
  }
 }
 void circle(V p,float lo,float r,float t){
  band(p,lo,r,tint(red,.16f+.15f*t),lo>0?78:45);
  float sweep=lo+(r-lo)*t;
  f.ring(p,r,red,pen*1.72f,64);
  if(lo>0)f.ring(p,lo,red,pen*1.72f,64);
  f.ring(p,sweep,tint(scarlet,.73f),pen*1.22f,52);
  // Scorched tip and a faint tail point toward the advancing front.
  int n=lo>0?24:16;
  for(int i=0;i<n;++i){
   float b=turn*i/n,d=std::min((i%3?1.f:1.75f)*u,(r-lo)*.31f);
   float bend=std::min(.06f,.46f*u/std::max(r,1.f));
   V tip=p+polar(b,r-d);
   f.ink(p+polar(b-bend,r),tip,tint(ember,.64f),pen*2.83f);
   f.ink(p+polar(b+bend,r),tip,scarlet,pen*1.18f);
   dot(tip,pen*2.31f,red,.58f);
   if(i%2==0)f.ink(tip,tip+up(d*(.17f+.24f*std::sin(spin*4+i))),scarlet,pen*1.16f);
  }
 }
 void cone(V p,V q,float r,float t,bool warn){
  float a=axis(q-p),arc=cleaveAngle;
  if(warn){
   // Clip horizontal chords against both sides of the cone in world space.
   // Their spacing is invariant under rotation in the isometric view.
   V d=polar(a,1),side=polar(a+turn*.25f,1);
   float tangent=std::tan(arc*.5f);
   for(int i=0;i<118;i++){
    float y=r*((i+.5f)/59-1),hi=std::sqrt(std::max(0.f,r*r-y*y)),lo=-hi;
    for(float sideSign:{1.f,-1.f}){
     V normal=d*tangent+side*sideSign;
     float proj=2*y*normal.y;
     if(std::abs(normal.x)<.00001f){if(proj<0)lo=hi;}
     else if(normal.x>0)lo=std::max(lo,-proj/normal.x);
     else hi=std::min(hi,-proj/normal.x);
    }
    if(hi>lo)f.ink(p+V{lo,y*.5f},p+V{hi,y*.5f},tint(red,.22f+.081f*t),r/118+.11f);
   }
   for(float sign:{-1.f,1.f})f.ink(p,p+polar(a+arc*sign*.5f,r),red,pen*1.65f);
   f.ring(p,r,red,pen*1.8f,47,a-arc*.5f,arc);
   f.ring(p,r*t,scarlet,pen*1.45f,37,a-arc*.5f,arc);
   return;
  }
  // Frostfaecher. Light both radial edges on impact and open a fan of
  // fractures to an ordered row of ice teeth, all in the locked sector.
  float glow=life(t),s=ease(t*3.1f),edge=a-.5f*arc;
  for(float b:{edge,edge+arc})hot(p,p+polar(b,r),pen*1.63f,glow);
  f.ring(p,r*s,tint(blue,.22f*glow),u*1.56f,55,edge,arc);
  ridge(p,r*s,glow,sparse?30:59,false,edge,arc,.012f);
  int n=sparse?11:21;
  for(int j=0;j<n&&f.left>0;j++){
   // Draw alternate spokes first so the fan spans both sides under load.
   int i=(j*2)%n;
   float b=edge+arc*(i+.5f)/n,variation=noise(19+i*7);
   float reach=r*s*(.98f-.11f*variation);
   V root=p+polar(b,r*.07f*s),v=p+polar(b,reach);
   f.glow(root,v,blue,aqua,glow*.42f,u*(.19f+.32f*variation));
   f.arcs(root,v,u*(.33f+.64f*variation),blue,frost,glow*.89f,8+i*113,sparse?4:8);
   float h=u*(2.15f+3.09f*noise(i*3+9))*ease(t*4.3f-.16f*variation);
   spine(v,h,std::cos(b)*.58f,glow);
   if(i%3==0)f.spray(v,u*2.7f,t,10,frost,glow);
   if(!sparse&&i%4==1)flame(v,u*2.37f,i*2.35f,glow,false,4);
  }
  bloom(p,u*3.84f,blue,glow,10);
  f.star(p,u*1.63f,frost,glow);
 }
 void lane(V p,V q,float r,float t,bool warn){
  float a=axis(q-p);
  V d=polar(a,1),side=polar(a+turn*.25f,1);
  if(warn){
   for(int i=-12;i<=12;++i){
    float s=i/12.f;
    V cap=d*(std::sqrt(1-s*s)*r),x=p+side*(s*r)-cap,y=q+side*(s*r)+cap;
    f.ink(x,y,std::abs(i)==12?red:tint(red,.28f),std::abs(i)==12?pen*1.65f:r/12);
    f.ink(x,x+(y-x)*t,tint(blood,.33f),r/12);
   }
   f.ring(p,r,red,pen*1.65f,20,a+turn*.25f,turn*.5f);
   f.ring(q,r,red,pen*1.65f,20,a-turn*.25f,turn*.5f);
   return;
  }
  // Dornenwall. The first fault opens under the cast immediately; the
  // black-red barbs bend along its path, rather than all rising in sync.
  float flash=ease((1-t)*2.65f);
  f.glow(p,q,ember,scarlet,flash,pen*1.35f);
  f.glow(p,q,blood,black,flash,u*.41f);
  f.arcs(p,q,r*.83f,blood,scarlet,flash,93,26);
  int n=sparse?14:std::clamp(int(length(q-p)/(1.65f*u)),19,28);
  for(int j=0;j<n&&f.left>0;++j){
   float k=j/float(n-1),front=ease((t-k*.3f)*6.f);
   float vis=front*ease((1-t)*3.5f);
   if(vis<.01f)continue;
   V base=p+(q-p)*k+side*(r*.3f*std::sin(j*2.5f));
   float width=std::min(1.34f*u,r*.54f);
   V tip=base+d*(width*1.52f)+up(width*.28f);
   for(int m=0;m<5;++m){
    float z=m*.2f;
    V foot=base-d*width+side*((z-.4f)*width)+up(width*.56f*z);
    f.ink(foot,tip,tint(black,.85f*vis),width*(.32f-.12f*z));
   }
   hot(base-d*width,tip,pen*1.33f,vis,true);
   float height=u*(2.14f+3.33f*noise(j+18))*front;
   flame(base,height,7.f*j,vis,true,sparse?4:5);
   if(j%3==0)f.arcs(base,base+d*(u*1.87f)+up(u*4.29f),u*1.86f,blood,scarlet,vis*.92f,
                     unsigned(j+int(16*t)),9);
  }
 }
 // A single unbroken rim is the gameplay boundary even on a crowded
 // screen. The rest scales down from full spirits to a moving undertow.
 void soulPool(V p,float r,float time,float seed,int variant){
  float beat=turn*frac(time/4.f),a=beat+seed*.57f;
  int lod=f.left;
  constexpr Color ink{.009f,.041f,.12f,1},lagoon{.015f,.58f,.64f,1},
   glacier{.19f,.6f,1,1},mist{.39f,1,.9f,1};
  Color sea=variant==1?glacier:variant==2?mist:aqua;
  int detail=lod>=760?2:lod>=340?1:0;
  f.oval(p,r,tint(ink,.58f),lod>=160?36:14);
  f.ring(p,r,tint(sea,.84f),pen*1.24f,lod>=160?62:25);
  if(lod<160){
   f.ring(p,(.68f+.06f*std::sin(a))*r,tint(frost,.83f),pen*1.25f,8,a,turn*.49f);
   return;
  }
  f.ring(p,.955f*r,tint(sea,.21f),r*.053f,detail?52:21);
  float unit=r/9.f;
  auto flow=[&](float t,int i){
   float b=a+i*turn/3;
   return p+polar(b+t*5.2f,r*(.06f+.84f*t*t));
  };
  if(detail==2){
   for(int j=0;j<52;j++){
    float angle=turn*noise(81+j)+beat;
    float w=(.31f+.46f*noise(j+15));
    V v=p+polar(angle,r*w);
    dot(v,r*(.10f+.19f*noise(j+34)),j%3?blue:lagoon,.044f+.05f*std::sin(a+j));
   }
  }
  if(!detail||variant==0){
   int n=detail==2?28:detail?16:9;
   for(int i=0;i<3;i++){
    V last=flow(0,i);
    for(int j=1;j<=n;j++){
     float t=j/float(n); V next=flow(t,i);
     float b=.5f+.5f*std::cos(2*beat+12*t+i);
     V pad=(next-last)*.13f;
     f.ink(last-pad,next+pad,tint(i==1?sea:blue,.12f+b*.2f),unit*(.35f+.82f*b));
     if(detail)f.ink(last,next,tint(i==1?frost:sea,.3f+.55f*b),pen*(1+1.3f*b));
     last=next;
    }
   }
  }
  if(!detail)return;
  // A fissure flares from its outer tip to the sunken centre.
  if(variant==1){
   for(int j=0;j<(detail==2?15:8);j++){
    float angle=turn*j/(detail==2?15:8)+seed;
    V last=p+polar(angle,.93f*r);
    for(int k=1;k<=5;k++){
     float b=angle+.38f*(noise(j*29+k)-.5f);
     V v=p+polar(b,(.93f-k*.14f)*r);
     float pulse=.55f+.45f*std::sin(beat*2+angle+k*.7f);
     f.glow(last,v,blue,k==4?white:frost,.42f+.48f*pulse,pen*(.68f+.76f*pulse));
     if(detail==2&&k==2)f.ink(last,v+polar(b+1.6f,.13f*r),tint(frost,.72f),pen);
     last=v;
    }
   }
  }else if(variant==2){
   // Polar curtains, drawn behind the captive, fall back into the rift.
   for(int j=0;j<(detail==2?54:24);j++){
    float t=j/(detail==2?54.f:24.f),w=turn*t+seed;
    V root=p+polar(w,r*(.55f+.078f*std::sin(3*w+a)));
    float h=(.27f+.21f*std::sin(5*w+beat)+.12f*noise(j))*r;
    V high=root+up(h)+V{unit*.53f*std::cos(w*2+beat),0};
    dot(root+(high-root)*.44f,unit*.85f,lagoon,.13f);
    f.ink(root,high,tint(lagoon,.14f),unit*.23f);
    f.glow(root,root+(high-root)*.63f,sea,mist,.43f,pen);
   }
  }
  V sink=p+up(-unit*.29f);
  f.oval(sink,r*.29f,tint(ink,.84f),detail==2?18:9);
  f.ring(sink,r*.284f,tint(sea,.54f),pen*2,detail==2?24:12,-2*a,turn*.84f);
  if(detail==2)f.ring(sink,r*.16f,tint(frost,.83f),pen,20,-3*a,turn*.61f);
  // An articulated wraith. Its shoulder twists as the current catches
  // the spine. The two hands still reach outward after the body falls.
  auto soul=[&](V root,float k,float phase,float dir,float height,float alpha){
   if(alpha<.025f)return;
   float z=unit*k;
   float pull=ease((phase-.6f)/.38f);
   float lift=ease(phase*3.1f)*(1-pull);
   float drag=(.39f*std::sin(phase*turn)+.15f)*dir;
   V neck=root+up(z*height)+V{z*drag,0};
   V head=neck+up(z*.43f)+V{dir*z*.09f,0};
   int strands=detail==2?4:2;
   for(int j=0;j<strands;j++){
    V v=neck;
    for(int l=1;l<=(detail==2?10:6);l++){
     float t=l/(detail==2?10.f:6.f),s=1-t;
     V q=neck*(s*s)+root*(2*t*s)+sink*(t*t);
     q=q+V{z*s*((j-1.5f)*.21f+std::sin(t*8.f-2*beat+j*.5f)*.37f),z*s*t*.38f};
     f.ink(v,q,tint(j==1?frost:j==0?blue:sea,alpha*(.22f+.4f*s)),z*(.09f+.24f*s));
     if(j==2)f.ink(v,q,tint(white,alpha*.8f),pen*.8f);
     v=q;
    }
   }
   if(detail==2){
    // Curved fragments of the rib cage stretch with the current.
    for(int j=0;j<4;j++){
     float t=j*.09f+.07f;
     V vertebra=neck*((1-t)*(1-t))+root*(2*t*(1-t))+sink*(t*t);
     for(float side:{-1.f,1.f}){
      V bone=vertebra+V{side*(.46f-t*.53f)*z,-.055f*z};
      f.ink(vertebra,bone,tint(frost,alpha*.76f),z*.055f);
      f.ink(bone,bone+V{.07f*z*side,.129f*z},tint(sea,alpha),z*.039f);
     }
    }
   }
   for(float side:{-1.f,1.f}){
    float bend=std::sin(beat*2+side*2+dir);
    V shoulder=neck+V{side*.51f*z,.12f*z};
    V elbow=neck+V{side*z*(.87f+.22f*lift),z*(.24f-.36f*bend-.44f*lift)};
    V wrist=elbow+V{z*side*(.21f+.4f*lift+.23f*bend),-z*(.39f+.69f*lift+.33f*pull)};
    f.glow(neck,shoulder,sea,frost,.86f*alpha,z*.19f);
    f.glow(shoulder,elbow,sea,mist,.9f*alpha,z*.14f);
    f.glow(elbow,wrist,sea,frost,.96f*alpha,z*.084f);
    f.ink(elbow+V{side*.14f*z,0},wrist,tint(mist,alpha*.82f),z*.047f);
    dot(wrist,.127f*z,frost,.94f*alpha);
    for(int j=-2;j<=2;j++){
     V tip=wrist+V{(side*.13f+j*.124f)*z,-(.42f-.06f*std::abs(j))*z};
     f.ink(wrist,tip,tint(frost,alpha),z*.057f);
     if(detail==2)f.ink(tip,tip+V{-side*z*.032f,z*(-.115f+.105f*pull)},tint(white,alpha),z*.036f);
    }
   }
   dot(head,.61f*z,sea,.11f*alpha);dot(head,.47f*z,blue,.33f*alpha);
   dot(head,.39f*z,ink,.68f*alpha);
   dot(head+up(z*.035f),z*.316f,frost,.94f*alpha);
   dot(head+up(z*.114f),z*.22f,white,.7f*alpha);
   float stare=.06f*dir*z;
   V jaw=head+V{stare,.21f*z};
   for(float sign:{-1.f,1.f}){
    V eye=head+V{stare+sign*.118f*z,.048f*z};
    V cheek=eye+V{sign*.087f*z,.13f*z};
    f.ink(cheek,jaw+V{sign*.117f*z,.266f*z},tint(frost,alpha),z*.094f);
    dot(cheek,.072f*z,mist,.94f*alpha);
    f.ink(eye+V{sign*.094f*z,-.08f*z},eye+V{-sign*.056f*z,.05f*z},tint(ink,alpha),z*.127f);
    dot(eye,.029f*z,aqua,alpha*.9f);
    if(detail==2){
     V veil=head+V{sign*.29f*z,-.1f*z};
     f.ink(veil,neck+V{sign*.55f*z,.29f*z},tint(sea,.7f*alpha),z*.11f);
     f.ink(veil,neck+V{sign*.7f*z,.73f*z},tint(blue,.46f*alpha),z*.18f);
     f.ink(cheek,jaw,tint(white,.87f*alpha),z*.062f);
    }
   }
   f.ink(jaw,jaw-up(z*(.09f+.12f*lift)),tint(ink,alpha),z*.19f);
   dot(jaw+up(.064f*z),.046f*z,ink,alpha);
  };
  int count=variant==0?(detail==2?3:1):variant==1?(detail==2?2:1):1;
  for(int j=0;j<count;j++){
   float t=frac(time/4.f+j/float(count)+.27f);
   float lift=ease(t*3.f)*(1-ease((t-.68f)*3.125f));
   float vis=ease(t*7.f)*ease((1-t)*9.f);
   if(variant==0){
    V root=p+polar(a+j*turn/3+.9f*(1-lift),r*(.09f+.57f*lift));
    soul(root,1.08f,t,j==2?1.f:-1.f,.37f+1.66f*lift,vis);
   }else if(variant==1){
    float side=j?-1.f:1.f;
    V root=p+V{side*lift*r*.43f,.12f*r};
    soul(root,1.23f,t,side,2.4f*lift,vis);
   }else{
    float rise=ease(t*2.15f)*(1-ease((t-.63f)/.37f));
    soul(sink,1.46f,t,1.f,3.08f*rise,vis);
    // Opposed helical currents tear the apparition into the central eye.
    for(int h=0;h<2;h++){
     V last=sink;
     for(int i=1;i<=(detail==2?30:14);i++){
      float y=i/(detail==2?30.f:14.f);
      float b=y*10+beat*2+turn*.5f*h;
      V pt=sink+polar(b,r*(.07f+y*.34f))-V{0,y*r*(.1f+.49f*rise)};
      f.glow(last,pt,lagoon,h?sea:frost,.85f*(1-y*y),pen*(2-y));
      last=pt;
     }
    }
   }
  }
  if(detail==1)return;
  // Facets are rooted on the ice, not on the viewer. Keep the centre
  // open so the red telegraphs are legible over the moving spirits.
  int shards=variant==1?17:13;
  for(int j=0;j<shards&&f.left>8;j++){
   float w=turn*(j+.33f*noise(j+18))/shards+seed;
   float pulse=.55f+.45f*std::cos(w*3+beat*2);
   float h=unit*(variant==1?2.45f:variant==2?.91f:.46f)*(.45f+.55f*noise(j*9))*(.6f+.77f*pulse);
   V root=p+polar(w,r*(.85f+.058f*noise(j+6)));
   V rise=up(h)+polar(w,h*(.42f+.18f*noise(j+7)));
   float width=unit*(.22f+.19f*noise(j+9));
   V tip=root+rise;
   dot(root,width*1.72f,blue,.34f);
   for(int k=-3;k<=3;k++){
    float x=k/3.f;
    V foot=root+V{x*width,x*width*.21f};
    V point=tip+(foot-tip)*(.29f*std::abs(x));
    f.ink(foot,point,tint(k>0?blue:k==0?frost:deep,.92f),width*.36f);
   }
   f.ink(root-V{width,0},tip,tint(sea,.81f),pen);
   f.ink(root+V{width,0},tip,tint(glacier,.81f),pen);
   f.ink(root,tip,tint(white,.8f),pen*.82f);
   dot(tip,pen*(.51f+pulse),frost,.92f);
  }
  for(int j=0;j<52&&f.left>=2;j++){
   float t=frac(noise(j)+time*(j%2?.5f:.25f));
   float w=turn*noise(j+900)+t*3.f;
   V mote=p+polar(w,r*(.88f-.81f*t))+up(unit*(1+noise(j+780)*2)*std::sin(t*turn*.5f));
   float alpha=std::sin(t*turn*.5f);
   dot(mote,pen*(1.9f+noise(j+2)),sea,.24f*alpha);
   f.ink(mote,mote+V{pen,-pen*(1+3*noise(j+8))},tint(frost,alpha),pen);
  }
 }
 void ringIce(V p,float lo,float r,float t){
  // Gletscherkrone. Each cast already represents one of the three timed
  // annuli. Keep the faceted crown on its outer edge throughout that cast.
  // The hit is instantaneous: flash on contact, then dissolve the ice.
  float rise=(.72f+.28f*ease(8*t))*(1-t*t),a=1-t;
  if(!f.left||a<.01f)return;
  f.ring(p,r,tint(aqua,.83f*a),pen*1.53f,95);
  if(lo>0)f.ring(p,lo,tint(aqua,.79f*a),pen*1.35f,91);
  band(p,lo,r,tint(deep,.38f*a),47);
  unsigned bandNo=lo>0&&r>lo?unsigned(std::clamp(std::round(lo/(r-lo)),0.f,2.f)):0;
  float thickness=r-lo;
  float shift=.37f*bandNo;
  if(f.left>340)ridge(p,r-.035f*thickness,a,sparse?72:120,false,shift,turn,.015f);
  // Thirteen branches connect the safe inner boundary to the crown.
  int branches=sparse?8:13;
  for(int j=0;j<branches&&f.left>200;++j){
   float b=turn*j/branches+shift;
   V root=p+polar(b,lo+thickness*.16f),tip=p+polar(b+.03f,r-.015f*thickness);
   f.arcs(root,tip,u*2.15f,blue,frost,a*.72f,j+bandNo,sparse?6:11);
  }
  int n=17+7*int(bandNo);
  // Offset each alternate set of teeth by half a step. Ambience and
  // overlapping attacks may reduce the number of submitted teeth.
  for(int i=0;i<n&&f.left>0;++i){
   int m=(i*2)%n+((n%2==0&&i>=n/2)?1:0);
   float z=noise(m+147*bandNo),b=turn*m/n+shift+.035f*z;
   V v=p+polar(b,r-thickness*(.03f+.187f*z));
   float height=(2.97f+6.04f*z)*u*rise*(1-.4f*t);
   if(!f.visible(v,height*.62f,height*1.42f))continue;
   bloom(v,u*2.7f,blue,.56f*a,5);
   float lean=.33f*std::cos(b);
   spine(v,height,lean,a);
   if(z>.60f)f.star(v+V{lean*height,-height},u*.78f,aqua,a);
  }
 }
 void storm(V p,float r,float t,bool ally){
  // Schneeschweif winds close to the floor, with six icy accents. The
  // hostile White Vortex spirals up and inward to its central soul fire.
  float a=ally?.53f:.92f;
  f.ring(p,r,tint(ally?frost:aqua,a),pen*1.43f,92);
  if(!ally){
   f.oval(p,r,tint(deep,.23f),52);
   bloom(p+up(4.5f*u),6.4f*u,aqua,.67f,11);
   flame(p,u*8.15f,8,a,false,sparse?4:6);
   for(int m=0;m<(sparse?10:29);m++){
    float z=frac(spin*3/turn+noise(m)),theta=turn*noise(m+1)+2*z;
    V v=p+polar(theta,4.27f*u*(1-z))+up(u*9.32f*z);
    bloom(v,1.42f*u,blue,.74f*a*std::sin(z*turn*.5f),5);
   }
  }
  int arms=sparse?6:12;
  int seg=sparse?13:ally?20:34;
  // Alternate angular velocities remain continuous when spin wraps.
  for(int j=0;j<arms&&f.left;++j){
   float start=turn*j/arms+spin*(j%2?1.f:2.f);
   float drift=u*(.32f+1.35f*noise(j+93)),w=pen*(.71f+.76f*noise(j+27));
   V prev=p;
   for(int i=0;i<=seg&&f.left;++i){
    float k=i/float(seg),theta=start+k*2.7f;
    float radial=ally?.92f-.7f*k+.079f*std::sin(theta*5):.95f*(1-k*.84f);
    float height=ally?drift:u*(7.58f*k*k+.9f*std::cos(3*theta));
    V v=p+polar(theta,r*radial)+up(height);
    if(i){
     float vis=a*(.43f+.41f*std::sin(k*turn*.5f));
     if(ally)f.glow(prev,v,blue,frost,vis,w);
     else hot(prev,v,w,vis);
    }
    prev=v;
   }
   if(ally&&j%2==0)spine(p+polar(start,r*.79f),u*2.17f,.41f*std::cos(start),a);
  }
  for(int j=0;j<(sparse?80:155)&&f.left;++j){
   float b=turn*noise(j)+spin*(j%3?2.f:1.f),z=frac(spin*2/turn+noise(j+30));
   float d=r*(ally?std::sqrt(noise(j*2)):1-z);
   V v=p+polar(b,d)+up(u*7.68f*z);
   V end=p+polar(b+.073f,d)+up(u*(7.68f*z-.19f));
   float opacity=std::sin(z*turn*.5f)*a;
   f.ink(v,end,tint(white,opacity),pen*(.67f+noise(j+17)*1.51f));
   if(j%15==0)f.star(end,u*.65f,frost,opacity);
  }
 }
 void plague(V p,float r,float t){
  // Schwarze Glut. A stable soot bed hosts seventeen vents around the
  // perimeter. The embers circulate inside the real expanding footprint.
  f.oval(p,r,tint(black,.89f),58);
  f.ring(p,r,ember,pen*1.38f,67);
  int n=sparse?9:17;
  for(int j=0;j<n&&f.left;++j){
   float k=j*turn/n;
   V base=p+polar(k,r*(.83f+.14f*std::sin(k*7)));
   bloom(base,u*1.87f,ember,.73f,5);
   flame(base,u*(1.72f+1.98f*noise(j)),j*8.f,.95f,true,sparse?3:4);
  }
  for(int j=0;j<5&&f.left;++j){
   float start=j+spin*2;
   float radius=r*(.48f+j*.095f);
   ridge(p,radius,.72f,sparse?12:28,true,start,4,.083f);
  }
  for(int m=0;m<92&&f.left;++m){
   float z=frac(spin*3/turn+noise(m+3)),b=turn*noise(2*m+3);
   float d=r*z*(.39f+.59f*noise(m+3));
   V v=p+polar(b,d)+up(2.26f*u*4*z*(1-z)*noise(m+7));
   V end=v+polar(b,u*.23f)+up(u*(.5f-z)*.64f);
   float opacity=std::sin(z*turn*.5f);
   f.ink(v,end,tint(m%3?ember:scarlet,opacity),pen*(.76f+noise(m)));
  }
 }
 void lash(V p,V q,float t,bool soft,bool slash){
  float a=soft?.94f:life(t);
  V d=q-p,side=polar(axis(d)+turn*.25f,u);
  p=p+up(1.37f*u);q=q+up(1.37f*u);
  if(soft){
   float s=ease(t);
   V v=p+d*s+up(std::sin(t*turn*.5f)*u*2);
   f.arcs(p,v,u*.86f,blood,ember,a*.72f,13,12);
   hot(p,v,pen*1.31f,a*.82f,true);
   for(int i=1;i<=8;i++){
    float k=frac(.618034f*i+t);
    V w=p+(v-p)*k;
    bloom(w,u*(.71f+.33f*k),blood,.49f,4);
    dot(w+up(u*.34f*std::sin(i+spin*3)),pen*1.5f,ember,k);
   }
   bloom(v,u*1.68f,ember,.82f);
   flame(v,u*1.59f,2,.87f,true,4);
   dot(v,u*.34f,black,a);return;
  }
  if(slash){
   // A compact arcing strike, independent of the dash's trailing silk.
   for(int k=0;k<3;++k){
    V prev=p;
    for(int i=1;i<=12;++i){
     float v=float(i)/12,pos=v*ease(t*3);
     float arch=std::sin(pos*turn*.5f);
     V v1=p+d*pos+side*(arch*((k-1)*.52f+.48f*std::sin(7*pos+spin*2)))+up(u*arch*1.96f);
     f.glow(prev,v1,k?blue:aqua,k?frost:white,a*std::sqrt(v),pen*(1.08f+k*.61f));
     prev=v1;
    }
   }
   V end=p+d*ease(t*3);
   f.star(end,u*2.83f,aqua,a);
   bloom(end,u*3.89f,aqua,.83f*a,9);
   hot(p,end,u*.18f,a);
   f.arcs(p,end,u*2.11f,aqua,white,.84f*a,87,19);
   f.spray(end,u*4,t,22,frost,a);
   return;
  }
  // Seidenspur. All silk strands converge on the fast advancing spark.
  float z=1-sat(t*1.72f),travel=1-z*z*z;
  V end=p+d*travel;
  float amplitude=bossRange(std::min(u*1.65f,.098f*length(d)*travel));
  int count=sparse?6:11,steps=sparse?13:24;
  bloom(end,u*3.15f,blue,a,10);f.star(end,u*1.54f,aqua,a);
  f.spray(end,u*3.71f,t,sparse?19:50,frost,a);
  for(int m=0;m<count&&f.left;++m){
   float glow=a*(.34f+.5f*noise(m));
   V prev=p;
   for(int i=1;i<=steps&&f.left;++i){
    float k=i/float(steps);
    float wave=std::sin(3*turn*t+8*k+m*.94f)*std::sin(k*turn*.5f);
    V v=p+(end-p)*k+up(amplitude*wave);
    f.glow(prev,v,blue,m%3?frost:white,glow,pen*1.18f);
    prev=v;
   }
  }
 }
 void stream(V p,V q,float t){
  // Seelenstrom. The final phase is a sustained link. One bright soul
  // travels from the player to the throne on each one-second pulse.
  V d=q-p;
  p=p+up(1.37f*u);q=q+up(1.37f*u);
  V head=p+d*t;
  float a=std::sin(turn*.5f*t);
  bloom(head,u*2.43f,ember,a,11);
  f.star(head,u*.91f,scarlet,a);
  bloom(q,u*3.47f,blood,.86f,10);
  f.star(q,u*1.08f,scarlet,.89f);
  float amp=std::min(1.56f*u,.11f*length(d));
  int count=sparse?6:11,steps=sparse?12:21;
  for(int m=0;m<count&&f.left;++m){
   V prev=p;
   float energy=.34f+.5f*noise(m);
   for(int i=1;i<=steps&&f.left;++i){
    float k=i/float(steps);
    float wave=std::sin(spin*3+8*k+m*.94f)+.74f*std::sin(1.8f*m+10*k+spin*3);
    V v=p+d*k+up(amp*wave*std::sin(k*turn*.5f));
    float glow=energy+(.94f-energy)*sat(1-std::abs(t-k)*10)*a;
    f.glow(prev,v,blood,m%4?ember:scarlet,glow,pen*1.14f);
    prev=v;
   }
  }
  for(int i=0;i<50&&f.left;++i){
   float z=frac(spin*4/turn+noise(i)),b=turn*noise(i*2);
   V v=q+polar(b,3.8f*u*z)+up(u*2.6f*4*z*(1-z)*noise(i+7));
   f.ink(v,v+polar(b,u*.23f),tint(scarlet,.83f*std::sin(z*turn*.5f)),pen);
  }
 }
 void lantern(V p,float r,float seed,bool pillar){
  float z=1+.09f*std::sin(spin*3+seed);
  // Let the actual mesh carry the silhouette. Lift motes from the cage
  // bars and graze the lit side of the solid ice cover.
  f.ring(p,r,tint(aqua,.48f),pen,23);
  V h=p+up(u*(pillar?3.26f:2.08f)*z);
  bloom(h,u*2.69f,blue,.59f,8);
  bloom(h,u*1.43f,aqua,.81f);
  if(pillar){
   for(int i:{-1,1}){
    V b=p+V{i*u*.79f,0};float height=i==1?u*3.56f:u*4.15f;
    hot(b,b+up(height),pen*.83f,.77f);
    f.star(b+up(height*.83f),u*1.22f,aqua,.92f);
   }
  }else{
   flame(h,u*1.76f,seed,.86f,false,sparse?4:6);
   f.star(h,u*1.49f,aqua,.94f);
  }
  for(int j=0;j<28&&f.left;j++){
   float t=frac(j*.381966f+spin*2/turn),b=seed+j*2.39996f+t*3;
   V base=p+polar(b,u*(1.64f-.35f*t))+up(u*4.95f*t);
   float a=std::sin(t*turn*.5f);
   f.glow(base,base+up(u*.17f),blue,frost,a,pen*(.76f+noise(j)));
  }
 }
 void army(V p,float seed){
  // Keep a cool footlight on every member of the army, even in crowds.
  V k=p+up(1.11f*u);
  bloom(k,u*1.98f,blue,.54f,4);
  bloom(k,u*1.32f,aqua,.49f,5);
  for(int i:{-1,1})
   flame(p+V{i*u*.71f,0},u*(1.63f+.48f*noise(unsigned(seed*23))),seed+i,.74f,false,4);
  f.star(k+up(.78f*u),u*.58f,frost,.83f);
  for(int i=0;i<13&&f.left;i++){
   float t=frac(seed+i*.381966f+spin*2/turn);
   V v=p+polar(seed+i*2.4f+t*3,u*1.21f)+up(u*3.72f*t);
   f.glow(v,v+up(u*.24f),aqua,white,std::sin(turn*.5f*t),pen);
  }
 }
 // Kettenriss. Each soldier tears six branching tethers out of its seal.
 void chains(V p,float t,float seed){
  float a=life(t),lift=ease(t*1.65f),snap=ease((t-.38f)*2.3f);
  V head=p+up(u*(.32f+2.35f*lift+.54f*snap));
  float radius=u*(.4f+1.02f*lift+.86f*snap);
  f.ring(p,radius,tint(aqua,.78f*a),pen*1.42f,sparse?10:18,seed);
  bloom(head,u*1.21f,aqua,a,4);
  dot(head,u*.21f,white,a);
  f.star(head,u*.72f,frost,a);
  int count=sparse?3:6;
  for(int j=0;j<count;++j){
   float b=seed+j*turn/count+.16f*lift;
   V foot=p+polar(b,radius);
   dot(foot,pen*2.35f,frost,a);
   f.arcs(head,foot,u*(.35f+.62f*snap),blue,frost,a*(1-.83f*snap),j*27+13,sparse?3:4);
  }
  flame(head,u*(.5f+.93f*lift),seed,a,false,3);
 }
 // Seelenflug. The five threads converge on the escaping soul.
 void soulFlight(V p,float t){
  float a=life(t),h=u*(.35f+t*(4.4f+2.8f*t));
  V head=p+up(h);
  bloom(p,2.4f*u,blue,a);
  bloom(head,1.53f*u,aqua,a);
  flame(head,1.51f*u,1.24f,a,false,sparse?4:6);
  dot(head,.19f*u,white,a);
  f.star(head,u*.87f,frost,a);
  int count=sparse?3:5,n=sparse?11:22;
  for(int j=0;j<count;++j){
   V last{};
   for(int i=0;i<=n;++i){
    float s=i/float(n),b=spin*2+turn*(j/float(count)+.5f*s);
    V v=p+up(h*s)+polar(b,2*u*(1-s)*ease(t*3));
    if(i)hot(last,v,pen*(.71f+.62f*s),a*(.36f+.57f*s));
    last=v;
   }
  }
  hot(p,head,pen*1.12f,.62f*a);
  f.spray(p,u*3.47f,t,sparse?12:32,aqua,a);
 }
 // Spuklichter. A single hovering black flame belongs to each spirit.
 void wisps(V p,float t,bool impact){
  float a=impact?ease(1-t):1,fall=impact?ease(t*2.3f):0;
  float h=u*(1.71f+.31f*std::sin(spin*3))*(1-fall);
  V head=p+up(h);
  bloom(head,u*1.42f,ember,a);
  flame(head,u*(2.18f+.36f*fall),3.1f,a,true,impact&&!sparse?6:4);
  dot(head,.29f*u,blood,a);
  dot(head,.19f*u,black,a);
  dot(head,.087f*u,scarlet,a);
  int count=sparse?3:5,n=sparse?5:9;
  if(h>pen)for(int j=0;j<count;++j){
   V last{};
   for(int i=0;i<=n;++i){
    float s=i/float(n),b=spin*3+j*turn/count+s*3.8f;
    V v=p+up(h*s)+polar(b,(1-s)*u*(.65f+.22f*std::sin(spin*4+b)));
    if(i)f.glow(last,v,blood,j%2?scarlet:ember,a*(.18f+.74f*s),pen*(.66f+.56f*s));
    last=v;
   }
  }
  if(!impact)return;
  float flash=life(t);
  bloom(p,u*(1.4f+2.5f*fall),blood,flash);
  f.star(p,u*1.47f,scarlet,flash);
  ridge(p,u*(.55f+3.46f*ease(t)),flash,sparse?14:35,true,0,turn,.19f);
  f.spray(p,5.17f*u,t,sparse?12:36,scarlet,flash);
 }
 // Eisbluete. Stagger the facets in depth order around the rising pillar.
 void iceFlower(V p,float t){
  float a=life(t);
  bloom(p,3.35f*u,aqua,a);
  int count=sparse?6:10;
  for(int j=0;j<count;++j){
   float b=turn*(.5f+(j+.5f)/count);
   float open=ease((t-.13f*noise(j+24))*2.41f);
   float h=u*open*(1.82f+.91f*noise(j+73));
   V foot=p+polar(b,u*(.45f+1.16f*open));
   spine(foot,h,.73f*std::cos(b)*open,a);
   flame(foot,1.18f*u*open,b,.87f*a,false,sparse?3:4);
  }
  f.star(p,u*1.88f,frost,a);
  f.spray(p,u*3.85f,t,sparse?14:38,aqua,a);
 }
 // Sicheln. The projectile and the burst have independent clocks.
 void coilFlight(V p,V q,float t){
  float a=ease(t*7),arch=u*1.43f;
  V head=p+(q-p)*t+up(arch*std::sin(.5f*turn*t));
  bloom(head,1.48f*u,ember,a);
  flame(head,1.92f*u,1.3f,a,true,sparse?4:6);
  dot(head,.26f*u,black,a);
  dot(head,.13f*u,scarlet,a);
  int count=sparse?4:6,n=sparse?9:17;
  for(int j=0;j<count;++j){
   V last=head;
   for(int i=1;i<=n;++i){
    float s=i/float(n),v=t*(1-s);
    float wave=.58f*u*std::sin(.5f*turn*s)*std::sin(3*t+8*s+.94f*j);
    V pt=p+(q-p)*v+up(arch*std::sin(.5f*turn*v)+wave*a);
    f.glow(last,pt,blood,j%2?ember:scarlet,.81f*a*(1-s*s),pen*(1.5f-s));
    last=pt;
   }
  }
  f.spray(head,1.43f*u,t,sparse?6:16,scarlet,a);
 }
 void sickles(V p,float r,float t){
  float a=life(t),reach=ease(t*1.23f);
  bloom(p,r*.69f,blood,a);
  flame(p,r*.61f,.72f,a,true,sparse?4:6);
  f.star(p,r*.38f,scarlet,a);
  int count=sparse?3:5,n=sparse?8:14;
  for(int j=0;j<count;++j){
   V last{};
   for(int i=0;i<=n;++i){
    float s=i/float(n),b=turn*j/count+2.26f*reach-1.42f*s;
    V v=p+polar(b,r*reach*(1-.65f*s*s));
    if(i){
     float w=pen*(.52f+1.64f*std::sin(s*turn*.5f));
     hot(last,v,w,a*(1-.64f*s),true);
     f.ink(last,v,tint(black,.88f*a*(1-s*s)),w*.68f);
    }else dot(v,pen*2.33f,scarlet,a);
    last=v;
   }
  }
  f.spray(p,r,t,sparse?10:22,scarlet,a);
 }
 void burst(V p,float r,float t,bool arrival){
  if(arrival){
   float a=life(t);
   f.ring(p,r*ease(t*1.72f),tint(aqua,.53f*a),pen*2,31);
   f.spray(p,r,t,22,aqua,a);
   bloom(p,u*2.55f,aqua,a);
   flame(p,u*4.34f,2,a);
   return;
  }
  // Kristallstern. An expanding flash, thirteen spokes and a crown of
  // ice teeth. Keep the summon flash and spirit burst out of this branch.
  float a=life(t),z=1-sat(t*1.28f*1.6f);
  float wave=r*(1-z*z*z);
  bloom(p,u*3.86f,blue,a,10);
  f.star(p,u*1.72f,frost,a);
  ridge(p,wave,a,sparse?39:73,false,0,turn,.024f);
  int spokes=sparse?7:13;
  for(int j=0;j<spokes&&f.left>130;++j){
   float b=turn*j/spokes;
   f.arcs(p+polar(b,.16f*wave),p+polar(b+.03f,wave),u*.91f,blue,white,a*.8f,j+23,sparse?5:9);
  }
  int n=sparse?15:30;
  for(int m=0;m<n&&f.left;++m){
   int i=(m*7)%n;
   float h=noise(i+147),b=turn*i/n+.035f*h;
   V base=p+polar(b,wave*(1-.073f*h));
   float height=u*(1.37f+3.31f*h)*ease(6*t)*(1-.4f*t);
   spine(base,height,.33f*std::cos(b),a);
  }
 }
 // Himmelssturz and Abgrund. Lock the eight secondary strikes to the
 // platform. A player near the edge can be well over a screen from the king.
 void shock(V p,V home,float r,float t,bool dark){
  Color c=dark?ember:aqua,base=dark?blood:blue,light=dark?scarlet:white;
  float a=life(t),wave=r*ease(t*1.72f);
  f.oval(home,r,tint(dark?black:blue,(dark?.55f:.19f)*a),88);
  f.ring(home,wave,tint(c,.35f*a),u*1.1f,96);
  auto fork=[&](V foot,unsigned seed,float w,float strength){
   if(!f.visible(foot,u*8,f.H*1.6f))return;
   float h=std::max(f.H,foot.y+u),lean=u*(noise(seed+47)-.5f)*9;
   V prev=foot;
   int n=sparse?10:17;
   for(int j=1;j<=n&&f.left;j++){
    float s=j/float(n);
    float jitter=std::sin(spin*4+j*2.76f+seed)*.39f+noise(j+seed*37)-.5f;
    V v=foot+V{lean*s+u*(1.9f+s)*jitter,-s*h};
    hot(prev,v,w*(1-.46f*s),strength,dark);
    if(dark)f.ink(prev,v,tint(black,.93f*strength),w*.63f);
    if(j%5==2&&!sparse)f.arcs(v,v+V{(noise(j+seed)-.5f)*6*u,-3.3f*u},u*1.5f,base,light,.61f*strength,seed+j,4);
    prev=v;
   }
  };
  if(dark){
   float pit=u*(1.2f+5.73f*ease(t*3));
   f.oval(p,pit,tint(black,.96f*a),40);
   ridge(p,pit,a,sparse?19:44,true,0,turn,.13f);
  }
  bloom(p,u*(4.84f+6*t),c,a,15);
  f.star(p,u*4.37f,light,a);
  // Central forks and a staggered crown of sky impacts.
  for(int k=0;k<8&&f.left;k++){
   float b=k*turn/8+.18f;
   V v=home+polar(b,r*.64f);
   float flash=life(sat((t-.085f*noise(k+8))*1.12f));
   if(f.visible(v,u*6,f.H*1.5f)){
    fork(v,k+13,pen*2.36f,flash);
    bloom(v,u*3.3f,c,flash,7);
    if(dark)flame(v,u*(3+3*noise(k)),k,flash,true,sparse?3:6);
    else spine(v,u*5.2f*ease(t*5),.44f*std::cos(b),flash);
    f.spray(v,u*5.6f,t,sparse?8:21,light,flash);
   }
   if(!sparse||k%2==0)fork(p+polar(b,u*(dark?3.8f:1.75f)*ease(t*4)),k+1,pen*(k?1.54f:3.37f),a);
  }
  // Veins open all the way to the playable boundary. Scattered vents
  // keep the impact visible between the eight large strikes.
  int threads=f.left;
  for(int i=0;i<34&&f.left>threads*.31f;i++){
   float b=i*2.39996f;
   V prev=home+polar(b,r*.06f);
   for(int j=1;j<=13;j++){
    float k=j/13.f,d=r*(.06f+.94f*k);
    float theta=b+.16f*std::sin(k*5+.42f*i+t*3)+.075f*(noise(i*37+j)-.5f);
    V v=home+polar(theta,d);
    float w=pen*(.59f+1.53f*noise(7*j+3*i));
    hot(prev,v,w,a*(.35f+.6f*sat(1-std::abs(wave-d)/(.47f*r))),dark);
    if(j%5==2)f.arcs(v,v+polar(theta-.64f,u*3.23f),u*1.41f,base,c,a,i*41+j,4);
    prev=v;
   }
  }
  for(int i=0;i<156&&f.left;++i){
   float b=i*2.39996f,d=r*std::sqrt(noise(i+93));
   V v=home+polar(b,d);
   if(!f.visible(v,4*u,6*u))continue;
   if(i%3==0)flame(v,u*(1.6f+3.38f*noise(i+9)),b,a,dark,4);
   else f.spray(v,u*3.7f,t,9,light,a);
  }
 }
 void channel(V p,float t,bool hunger){
  Color c=hunger?ember:aqua;
  V high=p+up(u*(3.52f+t*1.71f));
  bloom(high,u*3.88f,c,.81f);
  flame(high,u*3,1,.88f,hunger);
  f.star(high,u*(1+t),c,.86f);
  f.glow(p,high,hunger?blood:blue,c,.68f,u*.39f);
  for(int k=0;k<7;k++){
   V v=p+polar(k*turn/7+spin*2,u*(6-4*t));
   flame(v,u*(.8f+1.51f*t),k,.76f,hunger,3);
  }
  for(int j=0;j<(sparse?6:15);j++){
   float s=frac(j*.61f+spin*3/turn),b=turn*j/15+spin*1.86f;
   auto at=[&](float v){return p+(high-p)*v+polar(b+v,u*(1-v)*(4+3*t));};
   f.glow(at(s),at(s+.17f),hunger?blood:blue,c,.85f,pen*2.33f);
  }
 }
 void realm(){
  // Edge fog and captive souls float upward, leaving the central play area clear.
  for(int k=0;k<2;k++)for(int i=0;i<13;i++){
   float y=f.H*(k?1-i*.012f:i*.012f);
   f.ink({0,y},{f.W,y},tint(black,.34f*(1.f-i/13.f)),f.H*.013f);
  }
  for(int i=1;i<=28;i++){
   float t=frac(noise(i*13)+spin*.5f/turn);
   float x=(i%2?.014f:.984f)+(i%2?1.f:-1.f)*noise(i)*.163f;
   V p{f.W*x+u*.44f*std::sin(spin*2+i),f.H*(1.04f-t*1.11f)};
   f.glow(p,p+up(u*(.23f+.82f*noise(2*i))),blood,ember,.53f*std::sin(turn*.5f*t),pen);
   if(i%3==0)flame(p,u*1.43f,float(i),.48f,true,4);
  }
 }
};
}
