// Run the actual client paint callbacks against a line recorder. Optional --dump
// emits compact per-frame geometry for an offline preview; no game process needed.
#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main
namespace {
using Domain::Point;
using namespace D2RL::Overlay;
D2RL::Overlay::Frame screen{};
int lines=0;
bool dumpLines=false,checkShelter=false;
Result __cdecl record(const D2RL::PluginContext*,const LineRequest* l)noexcept{
 auto c=l->color;
 for(float f:{c.red,c.green,c.blue,c.alpha})assert(f>=0&&f<=1);
 for(float f:{l->start.x,l->start.y,l->end.x,l->end.y,l->thickness})assert(std::isfinite(f));
 assert(l->thickness>0);
 if(checkShelter){
  float scale=screen.screenHeight*16.f/600.f*1.414214f;
  for(auto q:Swarm::display.shelters){
   float px=screen.screenWidth*.5f+(q.x-q.y)*screen.screenHeight*16.f/600.f;
   float py=screen.screenHeight*.5f+(q.x+q.y)*screen.screenHeight*8.f/600.f;
   for(int i=0;i<=6;++i){
    float x=l->start.x+(l->end.x-l->start.x)*i/6;
    float y=l->start.y+(l->end.y-l->start.y)*i/6;
    assert(std::hypot(px-x,2*(py-y))>=6*scale);
   }
  }
 }
 ++lines;
 if(dumpLines)printf("%.2f %.2f %.2f %.2f %.2f %d %d %d %.3f\n",
  l->start.x,l->start.y,l->end.x,l->end.y,l->thickness,
  int(255*c.red),int(255*c.green),int(255*c.blue),c.alpha);
 return Result::Success;
}
void domain(int index,unsigned n){
 using namespace Domain;
 display={};display.now=n;
 auto add=[](int style,float r,Point at={}){display.shapes.push_back({at,r,style,0,25,{-1,-1}});};
 switch(index){
  case 0:add(Glacier,waveRadius,{6,6});break;
  case 1:add(Furnace,4);break;
  case 2:for(Point p:{Point{0,0},{-15,4},{15,-4},{0,-16},{0,16}})add(Pillar,plasmaRadius,p);break;
  case 3:add(Thunder,6.5f);break;
  case 4:add(Vortex,4);break;
  case 5:add(Rift,3.75f);break;
 }
 draw(nullptr,&screen);
}
void swarm(int index,unsigned n){
 using namespace Swarm;
 display={};display.clock=n;
 auto mark=[](Type kind,float r,Point p={},Point to={}){
  display.impacts.push_back({kind,p,to,r,0,25});
 };
 switch(index){
  case 6:mark(Nova,novaRadius);break;
  case 7:mark(Spike,6.25f);break;
  case 8:mark(Charge,5,{-3,15},{3,-15});break;
  case 9:for(int i=0;i<8;i++)mark(Barrage,2.25f,{},offset({},38,tau*i/8));break;
  case 10:mark(Apocalypse,104);display.shelters={Point{0,0},{-15,3},{14,-5}};break;
  case 11:for(Point p:{Point{-8,4},{4,6},{7,-6}})display.shapes.push_back({Swarm::Storm,p,p,5,0,250});break;
  case 12:display.shapes.push_back({Blood,{},{},5,0,250});break;
  case 13:mark(Infection,3);break;
  case 14:
   if(n<15){
    for(int i=0;i<7;i++)display.shapes.push_back({Absorb,offset({},16,tau*i/7),{},0,0,15});
   }else display.impacts.push_back({Absorb,{},{},9,15,25});
   break;
 }
 draw(nullptr,&screen);
}
}
int main(int argc,char** argv){
 D2RL::OverlayService api{};api.drawLine=record;Arena::OverlayApi=&api;
 for(unsigned width:{1280,1920,3840}){
  screen.screenWidth=width;screen.screenHeight=width==1920?800:width*9/16;
  dumpLines=width==1280&&argc>1&&std::strcmp(argv[1],"--dump")==0;
  for(int index=0;index<15;++index){
   int peak=0;
   for(unsigned n=0;n<25;++n){
    if(dumpLines)printf("@ %d %u\n",index,n);
    lines=0;checkShelter=index==10;
    if(index<6)domain(index,n);else swarm(index,n);
    assert(lines<=2400);
    peak=std::max(lines,peak);
   }
   assert(peak>25);
   if(!dumpLines&&width==1280)printf("Effect %d peak %d lines\n",index,peak);
  }
 }
 Domain::display={};Swarm::display={};lines=0;
 Domain::draw(nullptr,&screen);Swarm::draw(nullptr,&screen);assert(lines==0);
 puts("PASS boss overlay, 15 effects at 3 resolutions, finite coordinates, RGBA and per-frame limits");
}
