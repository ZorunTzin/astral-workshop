// Included inside Domain. Only coordinate snapshots cross the simulation/render boundary.
// Render-only camera. Smooth integer subtile steps and snap on teleports.
struct Camera{
 float x=0,y=0;
 void follow(Point p,float dt){
  float dx=p.x-x,dy=p.y-y;
  float t=dx*dx+dy*dy>25||dt<=0?1.f:1.f-std::exp(-dt*32.f);
  x+=dx*t;y+=dy*t;
 }
};
struct Glow{Point at;float radius;int style;unsigned start,end;Point dir{};};
struct Scene{Point player{};unsigned now=0;std::vector<Glow> shapes;int crystals=-1;};
inline std::mutex sceneLock;
inline Scene display;
inline std::vector<Glow> sparks;
inline void clearScene(){
 sparks.clear();std::lock_guard<std::mutex> lock(sceneLock);display=Scene{};
}
inline void flash(Point q,float r,int kind,unsigned frames=10,Point d={}){
 sparks.push_back({q,r,kind,f.last,f.last+frames,d});
}
inline void publish(Point viewer,unsigned now){
 Scene next{viewer,now};
 next.crystals=int(std::count_if(f.stones.begin(),f.stones.end(),[](auto& c){return !c.dead;}));
 sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[&](const Glow& g){return g.end<=now;}),sparks.end());
 auto add=[&](Glow s){if(inside(viewer,s.at,42))next.shapes.push_back(s);};
 for(const auto& q:f.rifts)add({q.at,q.radius(now),1,0,0});
 for(auto s:sparks)add(s);
 for(auto& m:f.marks)if(m.due>now)add({m.at,m.radius,m.meteor?4:m.kind==Wave?9:0,m.due-lead(m.kind,m.meteor),m.due,m.direction});
 std::lock_guard<std::mutex> lock(sceneLock);display=std::move(next);
}
inline void draw(const D2RL::PluginContext* c,const D2RL::Overlay::Frame* frame){
 namespace O=D2RL::Overlay;
 auto* api=Arena::OverlayApi;
 if(!frame||!api||!api->drawLine||frame->screenHeight<1)return;
 Scene snap;
 {std::lock_guard<std::mutex> lock(sceneLock);if(display.shapes.empty()&&display.crystals<0)return;snap=display;}
 // Isometric fallback for the normal HD camera. The native floor effect follows zoom.
 float h=frame->screenHeight,w=frame->screenWidth,unit=h*16.f/600.f;
 if(snap.crystals>=0&&api->drawText){
  char label[48]{};
  std::snprintf(label,sizeof label,"Void Crystals   %d",snap.crystals);
  O::Color col=snap.crystals?O::Color{.86f,.72f,1,1}:O::Color{.52f,1,.71f,1};
  for(int shadow:{1,0}){
   O::TextRequest text{sizeof(text),0,frame->canvas,{w*.026f+shadow*2,h*.155f+shadow*2},shadow?O::Color{0,0,0,.91f}:col,h*.021f,0,label,unsigned(std::strlen(label)),0};
   api->drawText(c,&text);
  }
 }
 auto line=[&](float x,float y,float a,float b,O::Color color,float width){
  O::LineRequest l{sizeof(l),0,frame->canvas,{x,y},{a,b},color,width,0};
  api->drawLine(c,&l);
 };
 static thread_local Camera view;view.follow(snap.player,frame->deltaTimeSeconds);
 for(auto& s:snap.shapes){
  float dx=s.at.x-view.x,dy=s.at.y-view.y;
  float x=w*.5f+(dx-dy)*unit,y=h*.5f+(dx+dy)*unit*.5f;
  float r=s.radius*unit*1.414214f;
  if(x+r<0||x-r>w||y+r*.5f<0||y-r*.5f>h)continue;
  float t=s.end?std::clamp(float(snap.now-s.start)/float(s.end-s.start),0.f,1.f):0.f;
  constexpr float pi=3.14159265f;
  float pen=std::max(1.35f,h/500.f);
  auto disc=[&](float size,O::Color color,int bands){
   if(size<1)return;
   for(int j=0;j<bands;++j){
    float z=(2.f*j+1)/bands-1,span=std::sqrt(1-z*z)*size,b=y+z*size*.5f;
    line(x-span,b,x+span,b,color,size/bands+.1f);
   }
  };
  auto arc=[&](float size,float start,float angle,O::Color color,float width,int count){
   for(int j=0;j<count;++j){
    float a=start+angle*j/count,b=start+angle*(j+1)/count;
    line(x+size*std::cos(a),y+size*.5f*std::sin(a),x+size*std::cos(b),y+size*.5f*std::sin(b),color,width);
   }
  };
  O::Color red{1,.045f,.018f,.98f},light{1,.06f,.012f,.28f},dark{.48f,.002f,.01f,.75f};
  if(s.style==9||s.style==5){
   constexpr float width=2*pi/3;
   float a=std::atan2(float(s.dir.y),float(s.dir.x))+pi/4-width/2;
   if(s.style==9){
    // In isometric projection the world axes rotate 45 degrees. Clip scanlines to the sector.
    auto sector=[&](float size,O::Color color){
     if(size<1)return;
     float ax=std::cos(a),ay=std::sin(a),bx=std::cos(a+width),by=std::sin(a+width);
     for(int j=0;j<84;j++){
      float z=(2.f*j+1)/84-1,hi=std::sqrt(1-z*z),lo=-hi;
      auto clip=[&](float u,float v){
       if(std::abs(v)<.00001f){if(u*z<0)lo=2;}
       else if(v>0)hi=std::min(hi,u*z/v);else lo=std::max(lo,u*z/v);
      };
      clip(ax,ay);clip(-bx,-by);
      if(hi>lo)line(x+size*lo,y+size*z*.5f,x+size*hi,y+size*z*.5f,color,size/84+.1f);
     }
    };
    sector(r,light);sector(r*t,dark);
    for(float q:{a,a+width})line(x,y,x+r*std::cos(q),y+r*.5f*std::sin(q),red,pen*1.6f);
    arc(r,a,width,red,pen*1.6f,28);
   }else for(float scale:{.65f,.85f,1.f}){
    arc(r*scale*(.15f+.85f*t),a,width,{1,.08f,.02f,(1-t)*.5f},pen*7,20);
    arc(r*scale*(.15f+.85f*t),a,width,{1,.68f,.36f,1-t},pen*1.5f,20);
   }
   continue;
  }
  if(s.style==1){
   float spin=(snap.now%150)*2*pi/150+(s.at.x%11);
   disc(r,{.095f,.01f,.19f,.5f},32);
   disc(.48f*r,{.036f,.003f,.082f,.7f},16);
   arc(.96f*r,0,2*pi,{.68f,.08f,1,.28f},pen*4,32);
   arc(.34f*r,-spin,4.7f,{.88f,.54f,1,.79f},pen,14);
   arc(r,0,2*pi,{.7f,.19f,1,.6f},pen,24);
   for(int k=0;k<3;++k){
    float a=spin+k*2*pi/3;
    arc(.83f*r,a-.65f,1.3f,{.59f,.16f,1,.21f},pen*6,7);
    for(int j=0;j<9;++j){
     float u=a+j*.27f,v=u+.27f,q=r*(.91f-.073f*j),p=q-.073f*r;
     line(x+q*std::cos(u),y+q*.5f*std::sin(u),x+p*std::cos(v),y+p*.5f*std::sin(v),
      {.55f+.04f*j,.18f+.036f*j,1,.44f+.045f*j},pen*(4-.33f*j));
    }
    float px=x+r*.73f*std::cos(a),py=y+r*.365f*std::sin(a);
    line(px,py,px,py-pen*4,{.96f,.75f,1,.9f},pen);
   }
   continue;
  }
  if(s.style==0||s.style==4){
   bool compact=s.radius<3;
   disc(r,light,compact?14:38);disc(r*t,dark,compact?14:38);
   arc(r,0,2*pi,red,pen*1.5f,compact?20:40);
  }else{
   float size=r*(.35f+.72f*t);
   arc(size,0,2*pi,{1,.12f,.04f,1-t},pen*2,22);
   if(s.style==7){
    disc(size,{1,.25f,.04f,.6f*(1-t)},30);
    for(int i=0;i<32;++i){
     float a=i*2*pi/32,q=r*(.6f+.8f*t)*(1+.22f*std::sin(17.f*i));
     float dx=q*std::cos(a),dy=q*.5f*std::sin(a)-r*.6f*std::sin(t*pi);
     line(x+.72f*dx,y+.72f*dy,x+dx,y+dy,{1,.72f,.28f,1-t},pen*(1+i%3));
    }
   }
  }

  if(s.style==6||s.style==8){
   for(int j=0;j<(s.style==8?1:3);j++){
    float ax=x+(s.style==8?0:j-1)*r*.35f,ay=y+(j%2)*r*.13f;
    for(int k=1;k<=7;++k){
     float jitter=std::sin(float((snap.now%43)*7+k*23+j*31));
     float bx=ax+((k%2)?1.f:-1.f)*h*(.012f+.01f*jitter)+(j-1)*h*.008f,by=ay-h*(.033f+.012f*jitter);
     if(k==3||k==5)line(ax,ay,ax+h*jitter*.036f,ay+h*.036f,{.88f,.58f,1,(1-t)*.78f},pen);
     line(ax,ay,bx,by,{.55f,.15f,1,(1-t)*.58f},pen*4);
     line(ax,ay,bx,by,{.94f,.87f,1,1-t},pen);
     ax=bx;ay=by;
    }
   }
  }
  if(s.style==4){
   char seconds[12]{};
   std::snprintf(seconds,sizeof(seconds),"%u",(s.end-snap.now+24)/25);
   if(api->drawText){
    O::TextRequest text{sizeof(text),0,frame->canvas,{x-h*.009f,y-r*.56f-h*.037f},{1,.8f,.3f,1},h*.031f,0,seconds,unsigned(std::strlen(seconds)),0};
    api->drawText(c,&text);
   }
   if(s.end-snap.now<=25){
    float fall=float(s.end-snap.now)/25.f;
    float a=x+.22f*h*fall,b=y-.65f*h*fall;
    // Stagger the embers along the flight path. Their phase follows game time.
    for(int k=0;k<26;++k){
     float u=std::fmod(k*.381966f+fall*.8f,1.f);
     float dx=h*(.12f*u+(.035f+.052f*u)*std::sin(k*37.f)),dy=-h*.31f*u;
     line(a+dx,b+dy,a+dx+h*.008f,b+dy-h*.022f,{1,.46f+.42f*u,.16f,1-u},pen*(1+k%3));
    }
    for(int k=0;k<32;k++){
     float u=k/31.f,d=h*(.36f-.23f*u),skew=h*.034f*std::sin(31.f*k+snap.now%37)*(1-u);
     line(a+skew,b,a+d*.34f+skew*2,b-d,{1,.13f+.74f*u,.04f,.22f},h*(.035f-.024f*u));
    }
    for(int k=0;k<40;k++){
     float z=(k-19.5f)/20.f,q=std::sqrt(1-z*z)*h*.039f;
     line(a-q,b+z*h*.039f,a+q,b+z*h*.039f,{1,.54f+.44f*(1-z*z),.16f+.64f*(1-z*z),1},h*.0022f);
    }
   }
  }
 }
}
