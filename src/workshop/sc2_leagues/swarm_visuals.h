#pragma once
namespace Swarm {
inline std::mutex guard;
inline Scene display;
inline void present(Scene next={}){
 std::lock_guard<std::mutex> lock(guard);
 display=std::move(next);
}
inline Point stormPoint(const Shape& s,unsigned now){
 auto elapsed=std::min(now-s.start,250u);
 return {s.from.x+(s.to.x-s.from.x)*int(elapsed)/250,s.from.y+(s.to.y-s.from.y)*int(elapsed)/250};
}
inline void snapshot(Point viewer){
 Scene s{};s.viewer=viewer;s.clock=h.n;
 for(auto& site:h.sites)if(!h.apoc&&site.dead&&site.cls==Tumor&&inside(viewer,site.at,50))
  s.shapes.push_back({Cleanse,site.at,{},8,0,0});
 if(h.arena&&!h.done&&!h.lethal){
  s.evo=h.evo.points;s.mutations=h.evo.mutations();s.adds=h.count(true);
  s.chambers=h.totalPods();s.infection=h.infect;s.consume=h.absorb;s.incubate=h.incubate;
  h.impacts.erase(std::remove_if(h.impacts.begin(),h.impacts.end(),[](auto& q){return q.end<=h.n;}),h.impacts.end());
  s.impacts=h.impacts;s.shelters=h.shelters;
  for(auto q:h.marks){
   if(q.kind==Storm)q.from=stormPoint(q,h.n);
   s.shapes.push_back(q);
  }
  if(h.infect){
   for(int i=0;i<3;i++)s.shapes.push_back({Cleanse,offset(center,17,tau*i/3),{},4,0,0});
   s.shapes.push_back({Infection,viewer,{},3,h.infect-125,h.infect});
  }
  if(h.apoc){
   s.apocalypse=h.apoc;
   s.shapes.push_back({Apocalypse,center,{},104,h.apoc-88,h.apoc});
   for(auto q:h.shelters)s.shapes.push_back({SafeZone,q,{},6,0,0});
  }
 }
 present(std::move(s));
}
inline void draw(const D2RL::PluginContext* ctx,const D2RL::Overlay::Frame* frame){
 namespace O=D2RL::Overlay;
 auto* api=Arena::OverlayApi;
 if(!frame||!api||!api->drawLine||frame->screenHeight<1)return;
 Scene snap;
 {std::lock_guard<std::mutex> lock(guard);if(display.shapes.empty()&&display.impacts.empty()&&display.evo<0)return;snap=display;}
 float H=frame->screenHeight,W=frame->screenWidth,u=H*16.f/600.f,pen=std::max(1.4f,H/550.f);
 using Color=O::Color;
 constexpr Color gold{1,.84f,.55f,1},lime{.64f,1,.29f,1},purple{.91f,.64f,1,1},red{1,.07f,.04f,1};
 auto line=[&](float x,float y,float a,float b,Color col,float width){
  O::LineRequest req{sizeof(req),0,frame->canvas,{x,y},{a,b},col,width,0};api->drawLine(ctx,&req);
 };
 static thread_local Domain::Camera view;view.follow(snap.viewer,frame->deltaTimeSeconds);
 using Domain::Art::V;
 Domain::Art::Layer<decltype(line)> fx{line,W,H,pen};
 const float scale=u*1.414214f;
 auto screen=[&](Point q){
  float dx=q.x-view.x,dy=q.y-view.y;
  return V{W*.5f+(dx-dy)*u,H*.5f+(dx+dy)*u*.5f};
 };
 for(auto& m:snap.impacts){
  float t=float(snap.clock-m.start)/(m.end-m.start);
  V p=screen(m.from);
  float r=m.radius*scale;
  switch(m.kind){
   case Spike:case Nova:fx.thorns(p,r,t,m.kind==Nova);break;
   case Charge:fx.phase(p,screen(m.to),r,t);break;
   case Barrage:fx.splinters(p,screen(m.to),r,t);break;
   case Infection:fx.hatch(p,r,t);break;
   case Absorb:fx.harvest(p,r,t);break;
   case Apocalypse:{
    V safe[]={screen(snap.shelters[0]),screen(snap.shelters[1]),screen(snap.shelters[2])};
    fx.inferno(p,scale,t,safe);break;
   }
   default:break;
  }
 }
 // Persistent fields first, fresh warnings above the effects, counters last.
 bool crowded=snap.shapes.size()>12;
 for(int pass=0;pass<2;++pass)for(auto& m:snap.shapes){
  bool hazard=m.kind==Storm||m.kind==Blood||m.kind==Absorb;
  if(hazard!=(pass==0))continue;
  V p=m.kind==Infection?V{W*.5f,H*.5f}:screen(m.from);
  float x=p.x,y=p.y,r=m.radius*scale;
  unsigned seed=unsigned(m.from.x)*199u+unsigned(m.from.y);
  float t=m.end>m.start?std::clamp(float(snap.clock-m.start)/(m.end-m.start),0.f,1.f):0.f;
  if(m.kind==Absorb){
   V q=screen(m.to);
   line(x,y,q.x,q.y,{1,.57f,.04f,.46f},pen);
   fx.biomass(p,q,scale,t,seed,crowded);continue;
  }
  if(m.kind==Charge||m.kind==Barrage){
   int a=m.to.x-m.from.x,b=m.to.y-m.from.y;
   float vx=(a-b)*u,vy=(a+b)*u,len=std::max(1.f,float(std::hypot(vx,vy)));
   // In unprojected coordinates a line attack is a capsule, including its end caps.
   float tx=vx/len,ty=vy/len;
   if(vx==0&&vy==0)tx=1;
   float nx=-ty*r,ny=tx*r*.5f;
   for(int i=-5;i<=5;++i){
    float cap=r*std::sqrt(std::max(0.f,1.f-i*i/25.f));
    float px=x+nx*i/5-cap*tx,py=y+ny*i/5-cap*ty*.5f;
    float wx=vx+2*cap*tx,wy=vy*.5f+cap*ty;
    float width=std::max(pen,r*.2f);
    line(px,py,px+wx,py+wy,abs(i)==5?red:Color{1,.04f,.06f,.19f},abs(i)==5?pen:width);
    if(t>0)line(px,py,px+wx*t,py+wy*t,{.54f,0,.03f,.52f},width);
   }
   for(float sign:{-1.f,1.f}){
    float cx=x+(sign>0?vx:0),cy=y+(sign>0?vy*.5f:0);
    float ax=cx-nx,ay=cy-ny;
    for(int i=1;i<=12;++i){
     float a=float(tau)*i/24;
     float bx=cx-nx*std::cos(a)+sign*r*tx*std::sin(a);
     float by=cy-ny*std::cos(a)+sign*r*ty*.5f*std::sin(a);
     line(ax,ay,bx,by,red,pen);ax=bx;ay=by;
    }
   }
   continue;
  }
  if(x+r<0||x-r>W||y+r*.5f<0||y-r*.5f>H)continue;
  auto disc=[&](float size,Color col){
   if(size<1)return;
   int count=m.kind==Apocalypse?128:m.kind==Cleanse?64:36;
   for(int i=0;i<count;++i){
    float f=(2.f*i+1)/count-1,span=size*std::sqrt(1-f*f),py=y+size*f*.5f;
    if(py>=-size/count&&py<H+size/count&&x+span>0&&x-span<W)
     line(std::max(0.f,x-span),py,std::min(W,x+span),py,col,size/count+.18f);
   }
  };
  auto ring=[&](float size,Color col,float drift){
   for(int i=0;i<40;++i){
    double p=tau*i/40+drift,q=p+tau/40;
    line(x+size*float(std::cos(p)),y+size*.5f*float(std::sin(p)),x+size*float(std::cos(q)),y+size*.5f*float(std::sin(q)),col,pen);
   }
  };
  float spin=float(GetTickCount64()%4000)*.0015707963f;
  switch(m.kind){
   case Nova:
    disc(r,{1,.035f,.04f,.16f});ring(r,red,0);
    if(t>0){disc(t*r,{.65f,.015f,.02f,.57f});ring(t*r,{1,.32f,.11f,1},0);}
    break;
   case Spike:case Apocalypse:
    disc(r,{1,.04f,.05f,.24f});disc(t*r,{.51f,.01f,.02f,.58f});ring(r,red,0);break;
   case Cleanse:{
    disc(r,{.015f,.58f,.39f,.17f});
    ring(r,{.25f,1,.67f,.83f},0);
    for(int k=0;k<8;++k){
     float a=spin*.5f+k*.78539816f;
     for(int j=0;j<7;++j){
      float p=a+j*.07f,q=p+.07f;
      float r1=r*(.91f-.012f*j*j),r2=r*(.91f-.012f*(j+1)*(j+1));
      line(x+r1*std::cos(p),y+.5f*r1*std::sin(p),x+r2*std::cos(q),y+.5f*r2*std::sin(q),{.36f,1,.74f,.79f-.09f*j},pen*(2.5f-.25f*j));
     }
     float px=x+r*.78f*std::cos(a),py=y+r*.39f*std::sin(a);
     line(px,py,px,py-pen*4,{.85f,1,.6f,.87f},pen);
    }break;
   }
   case SafeZone:
    disc(r,{.06f,.71f,.34f,m.kind==SafeZone?.86f:.22f});ring(r,lime,0);ring(r*(.8f+.1f*std::sin(spin)),lime,0);break;
   case Blood:
    disc(r,{.36f,.005f,.06f,.54f});ring(r,{1,.33f,.21f,.96f},0);
    fx.bubbles(p,r,snap.clock-m.start,seed,crowded);break;
   case Infection:
    ring(r,{1,.62f,.03f,1},0);
    for(int k=0;k<12;++k){
     float a=k*.52359878f+spin;
     line(x+r*std::cos(a),y+.5f*r*std::sin(a),x+.72f*r*std::cos(a),y+.36f*r*std::sin(a),{1,.72f,.1f,1},pen*2);
    }break;
   case Storm:
    disc(r,{.49f,.07f,.8f,.3f});ring(r,purple,0);
    fx.cell(p,r,snap.clock-m.start,unsigned(m.to.x)*193u+unsigned(m.to.y));break;
   case Blast:ring(r*t,{1,.87f,.52f,1-t},0);break;
   default:break;
  }
 }
 if(snap.evo>=0&&api->drawText){
  auto text=[&](float y,const char* msg,Color color){
   for(int k:{1,0}){
    O::TextRequest req{sizeof(req),0,frame->canvas,{W*.025f+k*pen,H*y+k*pen},k?Color{0,0,0,1}:color,H*.017f,0,msg,unsigned(std::strlen(msg)),0};
    api->drawText(ctx,&req);
   }
  };
  char buf[128];
  std::snprintf(buf,sizeof buf,"Evolution  %d     Zerg  %d",snap.evo,snap.adds);text(.142f,buf,gold);
  float l=W*.025f,b=H*.17f;
  line(l,b,l+.23f*H,b,{.09f,.04f,.12f,.9f},pen*5);
  if(snap.evo)line(l,b,l+.0023f*H*std::min(100,snap.evo),b,purple,pen*3);
  const char* names[]={"Toxic Blood","Brood Mother","Regenerative Tissue"};
  std::snprintf(buf,sizeof buf,"Mutations  %d",snap.mutations);text(.18f,buf,purple);
  for(int i=0;i<snap.mutations;++i)text(.202f+.022f*i,names[i],lime);
  auto remaining=[&](unsigned due){return due>snap.clock?(due-snap.clock+24)/25:0u;};
  if(snap.incubate){std::snprintf(buf,sizeof buf,"Brood chambers  %d     %us",snap.chambers,remaining(snap.incubate));text(.278f,buf,gold);}
  if(snap.infection){std::snprintf(buf,sizeof buf,"Infestation!  Enter a green pool  %us",remaining(snap.infection));text(.278f,buf,lime);}
  if(snap.apocalypse){std::snprintf(buf,sizeof buf,"Apocalypse!  Reach shelter  %us",remaining(snap.apocalypse));text(snap.incubate?.303f:.278f,buf,lime);}
  if(snap.consume){std::snprintf(buf,sizeof buf,"Consume  %us",remaining(snap.consume));text(.303f,buf,gold);}
 }
}
}
