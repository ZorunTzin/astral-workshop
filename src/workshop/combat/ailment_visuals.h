#pragma once
#include <mutex>
#include <atomic>
#include "ailment_fx.h"
namespace Ailments::Visual {
namespace O=D2RL::Overlay;
using Point=Domain::Point;
struct Spark {
 int zone;Point from,to;int k;unsigned start,end;int radius;Reaction combo;
 unsigned target=~0u,cls=~0u;
};
struct Bar {unsigned id,cls;int k,stacks;float remaining;};
// A target can die on the triggering hit, before the next HUD snapshot.
// Keep short, pointer-free hit confirmations independent of the particle cap.
struct Notice {int zone;Point at;unsigned id;int k,stacks;unsigned start,end;Reaction combo;};
struct Scene {
 unsigned key=~0u,now=0;
 Point player{};
 std::vector<Spark> fx;
 std::vector<Bar> bars;
 std::vector<Notice> notices;
};
inline std::mutex guard;
inline Scene display;
inline std::vector<Spark> sparks;
inline std::vector<Notice> notices;
inline std::atomic<std::uint64_t> hovered{0};
inline std::atomic<ULONGLONG> seen{0};
inline constexpr O::Color palette[]={{1,.34f,.09f,1},{.29f,.72f,1,1},{.52f,.99f,1,1},{.84f,.47f,1,1},{.51f,.96f,.18f,1},{1,.76f,.47f,1}};
inline constexpr const char* names[]={"Ignited","Shocked","Frostbite","Destabilized","Decaying","Fractured"};
inline constexpr const char* reactions[]={"","Overload","Thermal Shock","Combustion","Superconduct","Arcane Discharge","Soul Rot","Shatter","Volcanic Rupture"};
inline void reset(){
 std::lock_guard<std::mutex> l(guard);display={};hovered=0;seen=0;sparks.clear();notices.clear();
}
inline void hover(unsigned id,unsigned cls) noexcept {
 hovered=(std::uint64_t(cls)<<32)|id;seen=GetTickCount64();
}
inline void add(int zone,Point from,Point to,int kind,unsigned now,unsigned frames,int radius,Reaction r=None,
                unsigned target=~0u,unsigned cls=~0u){
 if(sparks.size()>=128){
  if(r==None)return;
  auto old=std::find_if(sparks.begin(),sparks.end(),[&](const Spark& s){return s.end<=now||s.combo==None;});
  sparks.erase(old==sparks.end()?sparks.begin():old);
 }
 sparks.push_back({zone,from,to,kind,now,now+frames,radius,r,target,cls});
}
inline void announce(Notice hit){
 // Group synchronized area hits. A higher stack on the same monster
 // replaces its previous text; repeated ground ticks cannot prolong it.
 for(auto& n:notices){
  if(n.end<=hit.start||n.zone!=hit.zone||n.combo!=hit.combo||n.k!=hit.k)continue;
  if(n.id==hit.id&&hit.id!=~0u){
   if(hit.combo!=None||hit.stacks!=n.stacks)n=hit;
   return;
  }
  if(n.stacks==hit.stacks&&hit.start-n.start<4&&Domain::inside(n.at,hit.at,3))return;
 }
 if(notices.size()>=32){
  auto victim=std::find_if(notices.begin(),notices.end(),[&](const Notice& n){return n.end<=hit.start;});
  if(victim==notices.end())victim=std::find_if(notices.begin(),notices.end(),[](const Notice& n){return n.combo==None;});
  if(victim==notices.end()){
   if(hit.combo==None)return;
   victim=notices.begin();
  }
  notices.erase(victim);
 }
 notices.push_back(hit);
}
inline void applied(int zone,Point at,unsigned id,int k,int stacks,unsigned now){
 if(k<0||k>=Count||stacks<1)return;
 announce({zone,at,id,k,stacks,now,now+25,None});
}
inline void reaction(int zone,Point at,Reaction r,unsigned now,unsigned id=~0u,unsigned cls=~0u){
 constexpr int kind[]={0,Lightning,Cold,Fire,Lightning,Magic,Poison,Physical,Fire};
 if(r<=None||r>Rupture)return;
 if(id!=~0u)for(auto pair:pairs)if(pair.reaction==r){
  notices.erase(std::remove_if(notices.begin(),notices.end(),[&](const Notice& n){
   return n.zone==zone&&n.id==id&&n.combo==None&&(n.k==pair.a||n.k==pair.b);
  }),notices.end());
  break;
 }
 announce({zone,at,id,kind[r],0,now,now+32,r});
 // A moving curse follows the victim. Ground fractures stay at impact.
 bool follows=(r==SoulRot||r==Superconduct)&&id!=~0u&&cls!=~0u;
 if(follows)sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[&](const Spark& s){
  return s.combo==r&&s.target==id&&s.cls==cls;
 }),sparks.end());
 add(zone,at,at,kind[r],now,Fx::life(r),r==Overload?12:r==Shatter?9:r==Rupture?7:4,r,
     follows?id:~0u,cls);
}
template<class Map> inline void publish(void* g,unsigned session,unsigned now,const Map& targets){
 // Resolve tracked units only on the game thread. No unit pointers enter the UI.
 for(auto& s:sparks)if(s.target!=~0u&&s.end>now&&now>s.start){
  auto v=Curses::Find(g,1,s.target);
  if(!v||static_cast<unsigned*>(v)[1]!=s.cls||!AuraFeatures::Alive(v)||
     (Barbarian::AuraArea&&Barbarian::AuraArea(v)!=s.zone))s.end=now;
  else s.from=s.to=Domain::pos(v);
 }
 sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[&](auto& s){return s.end<=now;}),sparks.end());
 notices.erase(std::remove_if(notices.begin(),notices.end(),[&](const Notice& n){return n.end<=now;}),notices.end());
 if(sparks.empty()&&targets.empty()&&notices.empty()){
  std::lock_guard<std::mutex> l(guard);display.bars.clear();display.fx.clear();display.notices.clear();return;
 }
 Scene snap;snap.key=session;snap.now=now;
 auto local=WorkshopPlayer::Id.load();
 auto viewer=local!=~0u?Curses::Find(g,0,local):nullptr;
 if(!viewer)AuraFeatures::Units(g,0,[&](void* u){if(!viewer&&Curses::Player(u))viewer=u;});
 if(viewer){
  snap.player=Domain::pos(viewer);
  int zone=Barbarian::AuraArea?Barbarian::AuraArea(viewer):0;
  for(auto s:sparks)if(zone==s.zone&&Domain::inside(snap.player,s.from,40))snap.fx.push_back(s);
  for(auto n:notices)if(zone==n.zone&&Domain::inside(snap.player,n.at,40))snap.notices.push_back(n);
  for(auto& entry:targets){
   auto& t=entry.second;if(t.area!=zone||t.dead||!Domain::inside(snap.player,t.at,40))continue;
   for(int k=0;k<Count;k++){
    auto& e=t.effects[k];if(!e.active(now))continue;
    snap.bars.push_back({t.id,t.cls,k,e.stacks,float(e.end-now)/statusFrames});
   }
  }
 }
 std::lock_guard<std::mutex> l(guard);display=std::move(snap);
}
inline void draw(const D2RL::PluginContext* c,const O::Frame* f){
 auto api=Arena::OverlayApi;
 if(!f||!api||f->screenHeight<1||f->screenWidth<1)return;
 Scene snap;
 auto selected=hovered.load();bool fresh=GetTickCount64()-seen.load()<160;
 {
  std::lock_guard<std::mutex> l(guard);
  if(!WorkshopPlayer::Current(display.key))return;
  snap.key=display.key;snap.player=display.player;snap.now=display.now;snap.fx=display.fx;snap.notices=display.notices;
  if(fresh)for(auto b:display.bars)if(b.id==unsigned(selected)&&b.cls==unsigned(selected>>32))snap.bars.push_back(b);
 }
 float h=f->screenHeight,w=f->screenWidth,u=h*16.f/600.f,pen=std::max(1.05f,h/700);
 int budget=1150;
 auto line=[&](float x,float y,float a,float b,O::Color color,float width){
  if(!api->drawLine||--budget<0)return;
  O::LineRequest l{sizeof(l),0,f->canvas,{x,y},{a,b},color,width,0};api->drawLine(c,&l);
 };
 auto label=[&](float x,float y,float size,const char* s,O::Color color){
  if(!api->drawText)return;
  for(int shadow:{1,0}){
   O::TextRequest t{sizeof(t),0,f->canvas,{x+shadow*pen,y+shadow*pen},shadow?O::Color{0,0,0,color.alpha}:color,size,0,s,unsigned(std::strlen(s)),0};
   api->drawText(c,&t);
  }
 };
 auto sigil=[&](int k,float x,float mid,float r,O::Color col){
  auto seg=[&](float a,float d,float e,float j){line(x+a*r,mid+d*r,x+e*r,mid+j*r,col,pen);};
  switch(k){
   case Fire:seg(0,-1,-.7f,.4f);seg(-.7f,.4f,0,1);seg(0,1,.7f,.3f);seg(.7f,.3f,.4f,-.5f);seg(0,1,0,.1f);break;
   case Lightning:seg(.5f,-1,-.6f,.1f);seg(-.6f,.1f,.6f,-.1f);seg(.6f,-.1f,-.5f,1);break;
   case Cold:seg(0,-1,0,1);seg(-.9f,-.5f,.9f,.5f);seg(-.9f,.5f,.9f,-.5f);break;
   case Magic:for(int j:{-1,1}){seg(0,-1,.8f*j,0);seg(.8f*j,0,0,1);}seg(0,-.2f,0,.2f);break;
   case Poison:seg(-.7f,-.6f,.7f,.9f);seg(-.7f,.9f,.7f,-.6f);seg(-.3f,-.8f,.3f,-.8f);break;
   case Physical:seg(-.4f,-1,.1f,-.3f);seg(.1f,-.3f,-.2f,.2f);seg(-.2f,.2f,.4f,1);seg(-.2f,.2f,-1,.6f);break;
  }
 };
 // Compact elemental sigils, stack count and remaining-time bar.
 float slot=h*.137f;
 float left=(w-slot*snap.bars.size())*.5f,mid=h*.133f;
 for(auto b:snap.bars){
  auto col=palette[b.k];float x=left+h*.013f,r=h*.008f;
  line(left,mid,left+slot-h*.004f,mid,{.02f,.017f,.028f,.88f},h*.031f);
  line(left,mid+h*.014f,left+(slot-h*.004f)*b.remaining,mid+h*.014f,col,1.3f*pen);
  sigil(b.k,x,mid,r,col);
  char text[40];std::snprintf(text,sizeof text,"%s",names[b.k]);
  if(b.stacks>1)std::snprintf(text,sizeof text,"%s x%d",names[b.k],b.stacks);
  label(x+r*1.6f,mid-h*.0075f,h*.014f,text,col);left+=slot;
 }
 static thread_local Domain::Camera camera;
 static thread_local unsigned key=~0u;
 camera.follow(snap.player,key==snap.key?f->deltaTimeSeconds:0.f);key=snap.key;
 auto project=[&](Point p){
  float dx=p.x-camera.x,dy=p.y-camera.y;
  return O::Point{w*.5f+(dx-dy)*u,h*.5f+(dx+dy)*u*.5f};
 };
 // Reserve space for the actual discharge paths and the labels. Combining
 // synchronized hits here leaves the combat events on each victim intact.
 int reserve=snap.notices.empty()?0:100;
 std::array<O::Point,5> centers{};
 std::array<Reaction,5> types{};
 unsigned rendered=0,links=0;
 for(auto it=snap.fx.rbegin();it!=snap.fx.rend()&&links<4;++it){
  auto& s=*it;if(s.combo!=Discharge||s.radius||!api->drawLine)continue;
  auto p=project(s.from),q=project(s.to);
  const float pad=u*3;
  if(std::max(p.x,q.x)<-pad||std::min(p.x,q.x)>w+pad||
     std::max(p.y,q.y)<-pad||std::min(p.y,q.y)>h+pad)continue;
  Fx::Brush<decltype(line)> brush{line,p,u,float(s.end-snap.now)/(s.end-s.start),false};
  brush.bolt({0,-.7f},{(q.x-p.x)/u,(q.y-p.y)/u-.7f},Fx::violet,s.start+links*31+snap.now/2,.16f,1,.98f);
  ++links;
 }
 for(auto it=snap.fx.rbegin();it!=snap.fx.rend()&&api->drawLine&&rendered<centers.size();++it){
  auto& s=*it;if(s.combo==None||!s.radius)continue;
  auto p=project(s.from);
  const float margin=u*(s.radius*1.415f+6);
  if(p.x<-margin||p.x>w+margin||p.y<-margin||p.y>h+margin)continue;
  bool duplicate=false;
  for(unsigned i=0;i<rendered;++i){
   if(types[i]==s.combo&&std::abs(p.x-centers[i].x)<u*3&&std::abs(p.y-centers[i].y)<u*2)duplicate=true;
  }
  if(duplicate||budget-reserve<190)continue;
  centers[rendered]=p;types[rendered++]=s.combo;
  unsigned seed=s.start+unsigned(s.from.x)*41u+unsigned(s.from.y)*137u;
  if(s.target!=~0u)seed=s.start+s.target;
  Fx::paint(line,p,u,s.combo,float(snap.now-s.start),seed,rendered>1||budget-reserve<550);
 }
 for(auto& s:snap.fx){
  if(s.combo!=None)continue;
  if(!api->drawLine||budget<(snap.notices.empty()?20:110))break;
  auto p=project(s.from),q=project(s.to);
  float t=float(snap.now-s.start)/(s.end-s.start);
  auto col=palette[s.k];col.alpha=1.f-t*t;
  if(!s.radius){
   auto a=p;
   for(int i=1;i<=9;i++){
    float v=i/9.f,j=i==9?0:std::sin(float(snap.now%41+i*17))*u*.34f;
    O::Point b{p.x+(q.x-p.x)*v+j,p.y+(q.y-p.y)*v-j-std::sin(3.14159f*v)*u};
    line(a.x,a.y,b.x,b.y,col,pen*2.7f);line(a.x,a.y,b.x,b.y,{1,.98f,.95f,col.alpha},pen);a=b;
   }
   continue;
  }
  bool pool=s.end-s.start>30;
  float radius=u*s.radius*1.414214f;
  for(int i=0;i<22;i++){
   float b=i*2.399963f+t*.48f,dx=std::cos(b),dy=std::sin(b)*.5f;
   float z=std::fmod(t*3.f+i*.618f,1.f);
   float d=pool?.18f+.79f*std::sqrt((i+.5f)/22):s.k==Magic&&t<.3f?1-t*3:std::sqrt(std::max(0.f,s.k==Magic?(t-.3f)/.7f:t));
   float x=p.x+dx*d*radius,y=p.y+dy*d*radius;
   float up=pool?z*u*.95f:std::sin(3.14159f*t)*(.3f+i%4*.19f)*u;
   auto tint=col;if(pool)tint.alpha*=1-z;
   line(x,y-up,x+(pool?pen:dx*u*.5f),y-up+(pool?u*.32f:dy*u*.5f),tint,pen*(1.4f+(i%3)*.65f));
   if(!pool)line(x,y-up,x+dx*pen*2,y-up+dy*pen*2,{1,.96f,.86f,tint.alpha},pen);
  }
 }
 if(!api->drawText||snap.notices.empty())return;
 // New reactions get first choice of space. Use one label per type and at
 // most four labels in view. Keep the hover row and lower game HUD clear.
 std::array<O::Rect,4> occupied{};
 unsigned count=0,shown=0;
 for(bool combo:{true,false})for(auto it=snap.notices.rbegin();it!=snap.notices.rend()&&count<occupied.size();++it){
  const auto& n=*it;
  if((n.combo!=None)!=combo)continue;
  unsigned bit=1u<<(combo?int(Count)+int(n.combo):n.k);
  if(shown&bit)continue;
  auto p=project(n.at);
  if(p.x<0||p.x>w||p.y<0||p.y>h)continue;
  float t=float(snap.now-n.start)/(n.end-n.start);
  float alpha=std::clamp((1.f-t)*4.f,0.f,1.f);
  float size=std::max(12.f,h*(combo?.017f:.015f));
  char text[40];
  if(n.stacks>1)std::snprintf(text,sizeof text,"%s x%d",names[n.k],n.stacks);
  else std::snprintf(text,sizeof text,"%s",combo?reactions[n.combo]:names[n.k]);
  unsigned len=unsigned(std::strlen(text));
  float width=len*.65f*size;
  if(api->measureText){
   O::MeasureTextRequest req{sizeof(req),0,f->canvas,size,0,text,len,0};
   O::TextMetrics result{sizeof(result)};
   if(api->measureText(c,&req,&result)==O::Result::Success&&result.width>0&&std::isfinite(result.width))width=result.width;
  }
  float half=(width+(combo?3.2f:2.1f)*size)*.5f,margin=half+size*.3f;
  if(2*margin>w||h<5*size)continue;
  float x=std::clamp(p.x,margin,w-margin);
  float y=std::clamp(p.y-h*(.065f+.024f*t),h*.17f+size,h*.84f-size);
  for(int row:{0,-1,1,-2,2}){
   float cy=y+row*size*1.72f;
   if(cy<h*.17f||cy>h*.84f)continue;
   O::Rect rect{x-half,cy-size*.72f,x+half,cy+size*.72f};
   bool blocked=false;
   for(unsigned j=0;j<count;++j){
    auto b=occupied[j];float gap=.15f*size;
    if(rect.left<b.right+gap&&rect.right>b.left-gap&&rect.top<b.bottom+gap&&rect.bottom>b.top-gap){blocked=true;break;}
   }
   if(blocked)continue;
   occupied[count++]=rect;shown|=bit;
   O::Color bg{.022f,.018f,.035f,(combo?.86f:.7f)*alpha};
   if(api->drawFilledRectangle){
    O::FilledRectangleRequest box{sizeof(box),0,f->canvas,rect,bg,size*.27f,0};api->drawFilledRectangle(c,&box);
   }else line(rect.left,cy,rect.right,cy,bg,1.44f*size);
   float sx=rect.left+.81f*size;
   auto icon=[&](int k){auto col=palette[k];col.alpha=alpha;sigil(k,sx,cy,.48f*size,col);sx+=1.08f*size;};
   if(combo){for(auto pair:pairs)if(pair.reaction==n.combo){icon(pair.a);icon(pair.b);break;}}
   else icon(n.k);
   auto color=combo?O::Color{1,.88f,.58f,1}:palette[n.k];color.alpha=alpha;
   label(rect.right-width-.38f*size,cy-.5f*size,size,text,color);
   break;
  }
 }
}
}
