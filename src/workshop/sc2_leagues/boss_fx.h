#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <D2RLPlugin/overlay.h>

// Shared impact art. Coordinates are in screen pixels. Ground offsets are
// projected 2:1, elevation is in screen Y. No units, game RNG or wall clock.
namespace Domain::Art {
using Color=D2RL::Overlay::Color;
constexpr float turn=6.28318530718f;
struct V {
 float x,y;
 V operator+(V q)const{return {x+q.x,y+q.y};}
 V operator-(V q)const{return {x-q.x,y-q.y};}
 V operator*(float s)const{return {x*s,y*s};}
};
inline V up(float z){return {0,-z};}
inline V polar(float a,float r){return {std::cos(a)*r,std::sin(a)*r*.5f};}
inline float sat(float a){return std::clamp(a,0.f,1.f);}
inline float frac(float a){return a-std::floor(a);}
inline float ease(float a){a=sat(a);return a*(2-a);}
inline float noise(unsigned i){
 i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;
 return (i&65535u)/65536.f;
}
inline Color tint(Color c,float a){c.alpha=sat(a*c.alpha);return c;}
constexpr Color white{1,.98f,1,1},ice{.39f,.91f,1,1},azure{.08f,.36f,1,1};
constexpr Color violet{.58f,.12f,1,1},lilac{.91f,.64f,1,1},pink{1,.19f,.81f,1};
constexpr Color amber{1,.48f,.045f,1},fire{1,.12f,.008f,1},sun{1,.9f,.46f,1};
constexpr Color lime{.74f,1,.08f,1},acid{.95f,1,.51f,1},bone{1,.81f,.63f,1};

template<class Line> struct Layer {
 Line& submit;
 float W,H,pen;
 // Only decoration uses this allowance. Never suppress warning geometry or HUD.
 int left=2400;
 const V* holes=nullptr;
 float shelter=0;
 // Conservative segment/ellipse intersection in unprojected screen units.
 // Include half the stroke thickness along the compressed vertical axis.
 bool overlapsShelter(V p,V q,float width)const{
  V d=q-p;d.y*=2;
  float len2=std::max(.0001f,d.x*d.x+d.y*d.y);
  for(int i=0;i<3;++i){
   V v=holes[i]-p;v.y*=2;
   V delta=v-d*sat((v.x*d.x+v.y*d.y)/len2);
   if(delta.x*delta.x+delta.y*delta.y<(shelter+width)*(shelter+width))return true;
  }
  return false;
 }
 bool visible(V p,float w,float h)const{return p.x+w>=0&&p.x-w<=W&&p.y+h>=0&&p.y-h<=H;}
 void ink(V p,V q,Color c,float width){
  if(left<=0||width<=0||c.alpha<.012f||std::max(p.x,q.x)<-width||std::min(p.x,q.x)>W+width||
     std::max(p.y,q.y)<-width||std::min(p.y,q.y)>H+width)return;
  if(holes&&overlapsShelter(p,q,width))return;
  --left;submit(p.x,p.y,q.x,q.y,c,std::max(.75f,width));
 }
 void glow(V p,V q,Color halo,Color core,float a,float w){
  ink(p,q,tint(halo,a*.28f),w*4);ink(p,q,tint(core,a),w);
 }
 void star(V p,float r,Color c,float a){
  for(float f:{.24f,.55f,.86f}){
   V v{r*f,0};
   ink(p-v,p+v,tint(c,a*(1-f)*.54f),std::max(pen,r*.135f/f));
  }
  ink(p-V{r,0},p+V{r,0},tint(white,a),pen);
  ink(p-up(r*.77f),p+up(r*.77f),tint(white,a),pen*.72f);
 }
 void oval(V p,float r,Color c,int bands=14,float aspect=.5f){
  if(r<.5f||!visible(p,r,r*aspect))return;
  for(int j=0;j<bands;++j){
   float z=(2*j+1.f)/bands-1,span=r*std::sqrt(1-z*z);
   ink(p+V{-span,z*r*aspect},p+V{span,z*r*aspect},c,2*r*aspect/bands+.18f);
  }
 }
 void ring(V p,float r,Color c,float width,int n=24,float angle=0,float span=turn){
  if(r<1)return;
  V prev=p+polar(angle,r);
  for(int i=1;i<=n;++i){
   V q=p+polar(angle+span*i/n,r);ink(prev,q,c,width);prev=q;
  }
 }
 // The seeds are constant for an arc's lifetime. Only the leading tips drift.
 void arcs(V p,V q,float spread,Color outer,Color core,float a,unsigned seed,int n=9){
  V last=p;
  for(int i=1;i<=n;++i){
   V next=p+(q-p)*(float(i)/n);
   if(i<n)next=next+V{noise(seed+2*i)-.5f,noise(seed+2*i+1)-.5f}*spread;
   glow(last,next,outer,core,a,pen*1.14f);
   if(i==n/2){
    V tip=next+V{(noise(seed)-.5f)*spread*2,spread*.64f};
    ink(next,tip,tint(core,.73f*a),pen*.74f);
    ink(tip,tip+(q-p)*.18f,tint(outer,.8f*a),pen*.8f);
   }
   last=next;
  }
 }
 void spray(V p,float r,float t,int n,Color c,float a=1){
  for(int i=0;i<n;++i){
   float u=sat((t-noise(i*13+1)*.15f)*1.22f);
   if(u==0||u==1)continue;
   V velocity=polar(i*2.39996f,r*(.43f+.59f*noise(i+9)));
   float height=r*(.3f+noise(i*3+1)*.45f);
   auto at=[&](float v){return p+velocity*ease(v)+up(height*v*(1-v)*3);};
   ink(at(u),at(std::max(0.f,u-.049f)),tint(i%3?c:white,a*(1-u*u)),pen*(1.15f+.6f*(i%2)));
  }
 }
 void pearl(V p,float r,Color dark,Color mid,Color light,float a){
  if(r<.55f||!visible(p,r,r))return;
  // Graduated chords and an off-centre reflection on the swelling membrane.
  for(int i=0;i<14;++i){
   float z=(i+.5f)/7.f-1,dx=r*std::sqrt(1-z*z);
   float f=sat(z*z+.1f-z*.15f);
   Color shade{dark.red+(mid.red-dark.red)*f,dark.green+(mid.green-dark.green)*f,dark.blue+(mid.blue-dark.blue)*f,1};
   ink(p+V{-dx,r*z},p+V{dx,r*z},tint(shade,a),r/7.f+.25f);
  }
  ink(p+V{-.55f*r,-.34f*r},p+V{-.19f*r,-.54f*r},tint(light,a),r*.24f);
  ink(p+V{.17f*r,.56f*r},p+V{.6f*r,.33f*r},tint(mid,a),r*.25f);
 }
 // Turbulent, tapering tongues of fire. Each plume has its own rise and decay.
 void flame(V p,float size,float t,unsigned seed,float a){
  if(t<=0||t>=1||!visible(p,size,size*2))return;
  float life=a*std::min(1.f,(1-t)*2.1f),height=size*(.35f+ease(t*2)*.91f);
  V base=p+up(t*t*size*.57f);
  // Longitudinal strands keep the tapered silhouette even with square line caps.
  for(int j=0;j<5;++j){
   float side=(j-2)*.14f;
   float strength=1-std::abs(side)*1.57f;
   float z=height*strength*(.76f+.34f*noise(seed*29+j));
   float wave=seed*12.f+j*1.5f-9*t;
   V prev=base+V{size*side,-.13f*z*noise(seed+j)};
   for(int i=1;i<=3;++i){
    float f=i/3.f;
    float x=side*(1-.46f*f)+(.057f+.099f*f)*std::sin(wave+4*f);
    V q=base+V{x*size,-z*f};
    float w=(1.11f-f)*size*.166f;
    ink(prev,q,tint(fire,life*.32f),w*2.9f);
    ink(prev,q,tint(i==3?fire:(i==1&&j%2?sun:amber),life*(1.17f-.51f*f)*strength),w);
    if(i==1)ink(prev,q,tint(sun,life*.79f),w*.29f);
    prev=q;
   }
  }
  V tip=base+V{(noise(seed)-.5f)*size,height*(-.55f-.9f*t)};
  ink(tip,tip+up(.09f*size),tint(sun,life),pen*1.1f);
 }
 // Gletscherbruch. Cracks outrun the crystal fronts in the same 120 degree sector.
 void glacier(V p,float r,float angle,float t){
  float fade=sat((1-t)*2.1f),front=ease(t*2.9f+.12f);
  for(int j=0;j<13;++j){
   float a=angle+(j-6)*turn/36;
   V last=p;
   for(int k=1;k<=8;++k){
    float d=std::min(front,k*.125f);
    V next=p+polar(a+(noise(j*31+k)-.5f)*.099f,r*d);
    glow(last,next,azure,ice,fade*(1-.38f*d),pen*1.1f);
    if(k*.125f>=front)break;
    last=next;
   }
  }
  for(int row=0;row<3;++row){
   int n=7+row*5;
   for(int j=0;j<n;++j){
    unsigned seed=row*79+j;
    float a=angle+turn/3*((j+.17f+.66f*noise(seed+41))/n-.5f);
    float d=.18f+.278f*row+.24f*noise(seed+22);
    float u=sat((t-.29f*d-.08f*noise(seed))/.59f);
    if(!u||u==1)continue;
    float life=sat((1-u)*3),growth=ease(4.5f*u)*ease(3*(1-u));
    float size=r*(.19f+.27f*noise(seed+130))*(.5f+.57f*d);
    V base=p+polar(a,d*r),lean=polar(a,size*.3f)+up(size);
    V tip=base+lean*growth;
    if(!visible(base,size,size*1.5f))continue;
    V half{size*.069f*growth,0};
    V waist=base+lean*(growth*.57f),ridge=waist+half*.27f-up(size*.1f*growth);
    // Two translucent facets with a polished edge and a sharp white tip.
    ink(base,tip,tint(azure,.21f*life),size*.25f*growth);
    for(int k=0;k<8;++k){
     float f=k/8.f;
     float width=size*growth*(.143f-.09f*f-(k>4?.019f*(k-4):0));
     V b=base+(tip-base)*f,e=b+(tip-base)*.132f;
     ink(b,e,tint(k<4?azure:ice,.88f*life),width);
     ink(b+V{width*.26f,0},e+V{width*.21f,0},tint(k<4?ice:white,life),width*.36f);
    }
    for(float side:{-1.f,1.f}){
     V v=waist+half*side;
     ink(base,v,tint(ice,life),pen);ink(v,tip,tint(white,life),pen);
     ink(v,ridge,tint(white,life*.86f),pen*.8f);
    }
    ink(ridge,tip,tint(white,life),pen*1.42f);
    if(j%3==0)star(tip,size*.075f,ice,life*(1-u));
    if(j%2==0)spray(base,size*.51f,u,6,ice,life);
   }
  }
 }
 // Glutkern. Impact follows the prison countdown and its descending meteor.
 void furnace(V p,float r,float t){
  float a=sat((1-t)*1.6f),d=ease(4*t+.21f);
  oval(p,r*d,tint(fire,a*.29f));
  for(int i=0;i<14;++i){
   V v=p+polar(i*2.4f,r*d*(.68f+.32f*noise(i)));
   arcs(p,v,r*.13f,fire,sun,a*.81f,i*73,6);
  }
  ring(p,r*d,tint(amber,a),pen*1.7f,32);
  for(int i=0;i<32;++i){
   float depth=std::sqrt(noise(i+1));
   V v=p+polar(i*2.4f,r*.84f*depth);
   flame(v,r*(1.15f-.66f*depth+.33f*noise(i+71)),(t-.23f*depth+.13f*noise(i+28))*1.28f,i,a);
  }
  star(p,r*.68f,sun,sat(1-t*6));spray(p,r,t,64,sun);
 }
 // Sonnenstrahl. Every sampled plasma site has its own shaft and landing sigil.
 void pillar(V p,float r,float t){
  float a=sat((1-t)*1.7f),d=ease(.31f+3*t);
  float core=r*(.025f+.073f*(1-t)*(1-t));
  V top{p.x,-H*.2f};
  oval(p,r*d,tint(amber,.12f*a),20);
  oval(p,r*.31f*d,tint(sun,.3f*a),10);
  ring(p,r*d,tint(amber,a*.78f),pen*3);
  ring(p,r*d,tint(sun,a),pen);
  ring(p,r*.46f*d,tint(white,a),pen,13);
  ink(p,top,tint(amber,a*.093f),core*9);
  ink(p,top,tint(amber,a*.21f),core*6);
  glow(p,top,amber,white,a,core);
  for(float sign:{-1.f,1.f}){
   V v{sign*.114f*r*d,0};
   ink(p+v,top+v,tint(sun,a*.85f),pen*1.2f);
  }
  star(p,r*(.57f-.24f*t),amber,a);spray(p,r*.62f,t,10,sun);
 }
 // Gewitterkern. Forks are redrawn in short bursts around a suspended charge.
 void thunder(V p,float r,float t,unsigned frame){
  float a=sat((1-t)*2.4f);
  V top=p+up(r*(.98f+.27f*t));
  ring(p,r*ease(.24f+3*t),tint(lilac,.71f*a),pen);
  for(int i=0;i<5;++i){
   unsigned seed=67*i+(frame/3)*31;
   V q=p+polar(i*2.4f+.7f*t,r*(i==0?0:.18f+.64f*noise(seed)));
   arcs(top,q,r*.39f,violet,i?lilac:white,a,seed,11);
   arcs(q,p,r*.23f,violet,lilac,.67f*a,seed+20,5);
   star(q,.095f*r,lilac,a);
  }
  pearl(top,r*(.13f-.06f*t),violet,lilac,white,a);
  star(top,r*.27f,violet,a);star(p,r*.24f,pink,a);spray(p,r*.7f,t,25,lilac,a);
 }
 // Leerenwirbel. Three rotating, tapered edges fold back into the dark centre.
 void vortex(V p,float r,float t){
  float a=sat((1-t)*2.3f),d=r*(.6f+.4f*std::sin(turn*.55f*t+.48f));
  oval(p,d,tint({.05f,.008f,.14f,1},a*.61f),44);
  for(int i=0;i<3;++i){
   float phase=turn*(i/3.f+t*1.24f);
   auto at=[&](float f){return p+polar(phase-3.85f*f,d*(1-.69f*f))+up(d*(.15f+.13f*std::sin(turn*f)));};
   for(int k=0;k<30;++k){
    float f=k/30.f;
    V v=at(f),q=at((k+1)/30.f);
    float w=d*(.012f+.095f*std::sin(f*turn*.5f));
    V ext=(q-v)*.12f;
    ink(v-ext,q+ext,tint(violet,.28f*a),w*1.92f);
    ink(v-ext,q+ext,tint(violet,a),w);
    ink(v+up(w*.44f),q+up(w*.44f),tint(white,a),pen*1.28f);
    ink(v-up(w*.34f),q-up(w*.34f),tint(lilac,a),pen);
   }
   star(at(0),d*.124f,lilac,a);
  }
  spray(p,r*.73f,t,21,lilac);
 }
 // Sog. A quiet eye remains visible even where many persistent rifts overlap.
 void rift(V p,float r,float spin,bool compact){
  oval(p,r,{.085f,.006f,.17f,.68f},compact?12:24);
  ring(p,r,tint(lilac,.83f),pen,compact?16:28);
  float n=compact?8.f:15.f;
  for(int i=0;i<(compact?4:7);++i){
   float a=spin+turn*i/(compact?4:7);
   auto at=[&](float f){return p+polar(a+2.55f*f,r*(.98f-.72f*f));};
   for(int j=0;j<int(n);++j){
    V q=at(j/n),v=at((j+1)/n);
    if(!compact)ink(q,v,tint(violet,.31f),pen*3.3f);
    ink(q,v,tint(lilac,.52f+.45f*j/n),pen*.92f);
   }
   V dust=at(frac(spin*1.27f+i*.376f));ink(dust,dust+up(pen*1.6f),white,pen);
  }
  if(!compact)oval(p,r*.32f,{.025f,0,.058f,.97f},20);
 }
 // Dornenkrone and Nachtdornen share chitin, but not their silhouette.
 // The crown opens outward in three waves. The smaller dark spines close above the mark.
 void thorns(V p,float r,float t,bool crown){
  Color edge=crown?acid:lilac,light=crown?lime:pink;
  Color dark=crown?Color{.09f,.12f,.018f,1}:Color{.18f,.008f,.16f,1};
  float fade=sat((1-t)*2.5f);
  ring(p,r*ease(.24f+t*3),tint(light,fade*.88f),pen*2,36);
  for(int row=0;row<(crown?3:1);++row){
   int n=crown?10+row*6:12;
   float ringRadius=crown?.33f+.257f*row:.68f;
   for(int i=0;i<n;++i){
    unsigned seed=row*37+i;
    float u=sat((t-row*.13f-.05f*noise(seed))*(crown?1.39f:1.07f));
    if(u<=0||u>=1)continue;
    float a=turn*i/n+row*1.35f;
    float rise=ease(4.2f*u)*ease(3.3f*(1-u));
    float size=r*(crown?.38f:1.68f)*(.66f+.48f*noise(seed+32));
    V base=p+polar(a,r*ringRadius);
    if(!visible(base,size,size*1.58f))continue;
    auto at=[&](float f){
     float bend=crown?(.35f*f+.17f*std::sin(f*3.1f)):(.31f*f-1.17f*f*f);
     return base+(polar(a,r*bend*(crown?.39f:.68f))+up(size*f)+V{size*.13f*f*(1-f),0})*rise;
    };
    float alpha=fade*sat((1-u)*5);
    int parts=crown?6:10;
    for(int k=0;k<parts;++k){
     float f=float(k)/parts;
     V q=at(f),v=at((k+1.f)/parts);
     float wide=size*(crown?.049f:.066f)*(1.08f-f)*rise;
     ink(q,v,tint(light,.36f*alpha),wide+4*pen);
     ink(q,v,tint(dark,.84f*alpha),wide);
     ink(q+V{wide*.43f,0},v+V{wide*.35f,0},tint(f>.65f?white:edge,alpha),pen*(crown?2.36f:1.55f));
     ink(q-V{wide*.43f,0},v-V{wide*.35f,0},tint(light,alpha*.88f),pen*(crown?1.46f:1.f));
     if(k%2==1)ink(q-V{wide*.41f,0},q+V{wide*.41f,-pen},tint(edge,.67f*alpha),pen*.83f);
    }
    star(at(1),size*.044f,light,alpha);
    ink(base,base+up(pen*2),tint(edge,alpha),size*.052f);
   }
  }
  spray(p,r,t,32,light,fade);
 }
 // Phasenspur. The three ribbons follow the exact dash vector, including a short charge.
 void phase(V p,V q,float r,float t){
  V d=q-p;
  float len=std::max(1.f,std::hypot(d.x,2*d.y));
  V normal{-2*d.y/len,d.x/(2*len)};
  float a=sat((1-t)*1.6f);
  for(int i=0;i<3;++i){
   Color c=i==0?ice:i==1?lilac:pink;
   auto at=[&](float f){
    float z=turn*(3*f-1.5f*t+i/3.f);
    float wave=.84f*r*std::sin(f*3.141593f);
    return p+d*f+normal*(wave*std::sin(z))+up(wave*(.19f+.21f*std::cos(z)));
   };
   for(int k=0;k<58;++k){
    float f=k/58.f;
    V v=at(f),b=at((k+1)/58.f);
    ink(v,b,tint(violet,a*.32f),pen*8);
    glow(v,b,c,c,a,pen*1.67f);
    if((k+i)%8==0)star(v,pen*3,c,a);
   }
  }
  star(q,r*.57f,lilac,a);spray(q,r,t,26,lilac);
 }
 // Knochensplitter. One lane per spoke, no particles crossing the escape gaps.
 void splinters(V p,V q,float r,float t){
  V d=q-p;
  float len=std::max(1.f,std::hypot(d.x,2*d.y));
  V normal{-2*d.y/len,d.x/(2*len)};
  float a=sat((1-t)*2);
  ink(p,q,tint(bone,.44f*a),pen);
  for(int i=0;i<8;++i){
   float f=sat((t+.1f-i*.067f)*1.96f);
   if(f==0||f==1)continue;
   V tip=p+d*f,base=tip-d*(std::min(f,.073f));
   V side=normal*(r*.54f);
   glow(base-d*.036f,tip,amber,white,a,pen*2.3f);
   ink(tip,base+d*.026f,tint(bone,a*.91f),r*.32f);
   for(float sign:{-1.f,1.f}){
    V wing=base+side*sign;
    glow(tip,wing,amber,bone,a,pen*2.05f);
    ink(wing,base+d*.026f,tint(white,a),pen*1.4f);
   }
  }
 }
 // Feuersturm cells are anchored to the arena floor and culled to this viewport.
 // Clip the projected flames as well as their feet against all three shelters.
 void inferno(V p,float unit,float t,const V (&shelters)[3]){
  float a=sat((1-t)*1.65f);
  // Scale density on ultrawide displays rather than cutting off the last rows.
  float step=std::max(unit*5.7f,std::sqrt(W*H/24.f)),reach=unit*104.f;
  holes=shelters;shelter=6*unit;
  int i0=int(std::floor(-p.x/step))-1,i1=int(std::ceil((W-p.x)/step))+1;
  int j0=int(std::floor(-2*p.y/step))-1,j1=int(std::ceil(2*(H-p.y)/step))+4;
  for(int j=j0;j<=j1&&left>0;++j)for(int i=i0;i<=i1&&left>0;++i){
   unsigned seed=unsigned(i)*3137u+unsigned(j)*2017u;
   V offset{(i+.66f*noise(seed+29))*step,(j+.62f*noise(seed+17))*step*.5f};
   if(std::hypot(offset.x,offset.y*2)>reach)continue;
   V q=p+offset;
   float size=step*(.69f+.47f*noise(seed+77));
   float u=(t-.21f*noise(seed+2)+.18f*noise(seed+4))*1.18f;
   if(!visible(q,size,size*2)||u<0||u>=1)continue;
   flame(q,size,u,seed%1009,a);
  }
  holes=nullptr;
 }
 // Sturmzellen. Each storm has a rolling cloud throughout the ten seconds.
 void cell(V p,float r,unsigned age,unsigned seed){
  float pulse=1-(age%25)/25.f,drift=age*.084f;
  V top=p+up(r*(.8f+.05f*std::sin(drift)));
  for(int i=0;i<9;++i){
   V v=top+polar(i*2.4f+drift*.51f,r*(.19f+.27f*noise(seed+i)));
   float width=r*(.19f+.18f*noise(seed+8+i));
   oval(v,width,tint(violet,.17f),7,.87f);
   oval(v,width*.56f,tint(i%2?pink:lilac,.28f),6,.81f);
  }
  arcs(top,p,r*.29f,violet,white,.49f+.51f*pulse,seed+age/3,10);
  if(pulse>.66f)arcs(top,p+polar(drift,r*.6f),r*.24f,pink,lilac,pulse,seed+71+age/2,7);
  star(p,r*(.065f+.21f*pulse),lilac,.84f);
 }
 // Blutblasen. Fixed positions, independently swelling and bursting bubbles.
 void bubbles(V p,float r,unsigned age,unsigned seed,bool compact){
  for(int i=0;i<(compact?4:11);++i){
   unsigned id=seed+i*421;
   float f=frac(noise(id+3)+age*(.017f+.012f*noise(id+53)));
   V v=p+polar(i*2.4f,r*.82f*std::sqrt(noise(id+33)));
   float size=(.057f+.114f*noise(id+1))*r;
   if(f<.84f)pearl(v+up(.51f*size*f),size*ease(f*2),{.51f,.005f,.083f,1},{.96f,.065f,.21f,1},bone,.96f);
   else spray(v,size*1.6f,(f-.84f)*6.25f,4,amber);
  }
 }
 // Brutsack. Hatch only if the player failed to cleanse the infestation.
 void hatch(V p,float r,float t){
  float a=sat((1-t)*2.6f);
  ring(p,r*ease(t*5+.21f),tint(acid,a),pen*1.55f);
  if(t<.27f){
   float d=r*(.46f+.32f*ease(4*t));
   pearl(p+up(d*.72f),d,{.35f,.48f,.02f,1},lime,white,sat(2-7*t));
  }
  for(int i=0;i<15;++i){
   float f=sat((t-.05f-noise(i+1)*.14f)*1.32f);
   if(!f||f==1)continue;
   V v=p+polar(2.4f*i,r*(.64f+.33f*noise(i+2))*ease(f))+up(r*f*(1-f)*(2.1f+3*noise(i+91)));
   float d=r*(.074f+.11f*noise(i+8))*(1-f*f);
   pearl(v,d,lime,acid,white,a);star(v,.8f*d,lime,a*.7f);
  }
  spray(p,r,t,33,acid);
 }
 // Biomasse travels along the active consume links, followed by one central pulse.
 void biomass(V p,V q,float unit,float t,unsigned seed,bool compact){
  V d=q-p;
  float len=std::max(1.f,std::hypot(d.x,2*d.y));
  V normal{-2*d.y/len,d.x/(2*len)};
  auto at=[&](float f){
   float wave=std::sin(f*3.141593f)*unit;
   return p+d*f+normal*(wave*std::sin(15*f+seed%23-t*2))+up(wave*(.91f+.56f*std::sin(f*13-t*3)));
  };
  int n=compact?8:21;
  for(int i=0;i<n;++i)glow(at(float(i)/n),at((i+1.f)/n),lime,acid,.8f,pen);
  V v=at(t);
  pearl(v,unit*.31f,lime,acid,white,.93f);star(v,.44f*unit,sun,.93f);
 }
 void harvest(V p,float r,float t){
  float a=sat((1-t)*1.85f);
  ring(p,r*(1-ease(t)),tint(acid,a),pen*1.6f);
  V v=p+up(r*.33f);float d=r*(.27f-.17f*t);
  pearl(v,d,lime,acid,white,a);star(v,d*1.8f,sun,a);spray(v,r*.88f,t,30,lime);
 }
};
} // namespace Domain::Art
