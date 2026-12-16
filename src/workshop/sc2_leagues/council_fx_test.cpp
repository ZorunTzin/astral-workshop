// Exercise the actual Council renderer. --dump uses boss_fx_test's 720p line format.
#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main
namespace {
using Domain::Point;
using namespace D2RL::Overlay;
using Stroke=std::array<float,9>;
std::vector<Stroke> lines;
D2RL::Overlay::Frame screen{};
bool dumpLines=false;
Result __cdecl record(const D2RL::PluginContext*,const LineRequest* l)noexcept{
 auto c=l->color;
 for(float f:{c.red,c.green,c.blue,c.alpha})assert(f>=0&&f<=1);
 for(float f:{l->start.x,l->start.y,l->end.x,l->end.y,l->thickness})assert(std::isfinite(f));
 assert(l->thickness>0);
 lines.push_back({l->start.x,l->start.y,l->end.x,l->end.y,l->thickness,c.red,c.green,c.blue,c.alpha});
 if(dumpLines)printf("%.2f %.2f %.2f %.2f %.2f %d %d %d %.3f\n",
  l->start.x,l->start.y,l->end.x,l->end.y,l->thickness,
  int(255*c.red),int(255*c.green),int(255*c.blue),c.alpha);
 return Result::Success;
}
Result __cdecl roundFill(const D2RL::PluginContext*,const FilledRectangleRequest* r)noexcept{
 auto b=r->rect;auto c=r->color;
 for(float f:{c.red,c.green,c.blue,c.alpha})assert(f>=0&&f<=1);
 for(float f:{b.left,b.top,b.right,b.bottom,r->rounding})assert(std::isfinite(f));
 assert(r->rounding>0&&b.right>b.left&&b.bottom>b.top);
 lines.push_back({b.left,b.top,b.right,b.bottom,-r->rounding,c.red,c.green,c.blue,c.alpha});
 if(dumpLines)printf("%.2f %.2f %.2f %.2f %.2f %d %d %d %.3f\n",
   b.left,b.top,b.right,b.bottom,-r->rounding,int(255*c.red),int(255*c.green),int(255*c.blue),c.alpha);
 return Result::Success;
}
void paint(){
 lines.clear();
 Council::draw(nullptr,&screen);
 assert(lines.size()<=3000);
}
constexpr Point zones[]={{0,0},{-12,0},{0,-12},{12,0},{0,12}};
void spell(int index,unsigned n){
 using namespace Council;
 auto& shapes=display.shapes;
 switch(index){
  case 0:case 9:
   shapes.push_back({index==0?Coil:Comet,{-12+int(n),4},{-12,4},1.3f,0,0});break;
  case 1:case 2:
   for(int i=0;i<8;i++){
    Point p=polar({},8,turn*i/8);
    if(index==1)shapes.push_back({Spawn,p,{},3,0,30});
    else shapes.push_back({Pact,p,{},2,0,100});
   }
   break;
  case 3:shapes.push_back({Shard,{-4,13},{4,-13},3,0,18});break;
  case 4:shapes.push_back({Eruption,{},{},15,0,28});break;
  case 5:
   for(int i=0;i<12;i++)
    shapes.push_back({Council::Swarm,polar({},9,turn*i/12+n*.13f),{},.52f,0,0});
   break;
  case 6:shapes.push_back({IceWave,{},{},18,0,21});break;
  case 7:
   for(Point p:zones){
    shapes.push_back({Ice,p,{},5,0,150});
    if(n<22)shapes.push_back({IceBurst,p,{},5,0,22});
   }
   break;
  case 8:shapes.push_back({Decay,{},{},4,0,0});break;
 }
}
void checkWarnings(){
 using namespace Council;
 // Capture each circle separately, then require every red stroke even when
 // more than a frame's worth of decoration precedes the five telegraphs.
 display={};display.clock=9;
 std::vector<Stroke> red;
 for(Point p:zones){
  display.shapes={{Barrage,p,{},5,0,25}};
  paint();
  auto before=red.size();
  for(auto& line:lines)if(line[5]>.9f&&line[6]<.15f&&line[7]<.15f)red.push_back(line);
  assert(red.size()>before+12);
 }
 display.shapes.clear();
 for(int i=0;i<10;i++)spell(i,display.clock);
 for(Point p:zones)display.shapes.push_back({Barrage,p,{},5,0,25});
 paint();
 std::sort(lines.begin(),lines.end());
 std::sort(red.begin(),red.end());
 assert(std::includes(lines.begin(),lines.end(),red.begin(),red.end()));
}
}
int main(int argc,char** argv){
 D2RL::OverlayService api{};api.drawLine=record;api.drawFilledRectangle=roundFill;Arena::OverlayApi=&api;
 constexpr unsigned duration[]={25,30,100,18,28,50,21,150,50,25};
 for(unsigned width:{1280,1920,3840}){
  screen.screenWidth=width;screen.screenHeight=width==1920?800:width*9/16;
  dumpLines=width==1280&&argc>1&&std::strcmp(argv[1],"--dump")==0;
  for(int index=0;index<10;index++){
   std::vector<Stroke> previous;
   int changes=0,peak=0;
   for(unsigned n=0;n<duration[index];n++){
    if(dumpLines)printf("@ %d %u\n",index,n);
    Council::display={};Council::display.clock=n;spell(index,n);
    paint();
    if(previous!=lines)++changes;
    peak=std::max(peak,int(lines.size()));
    previous=lines;
    if(index==7&&n>=22)assert(!lines.empty()); // six-second slowing pools
   }
   if(!dumpLines&&width==1280)printf("Council effect %d peak %d lines\n",index,peak);
   assert(peak>20&&changes>3);
  }
  dumpLines=false;
  checkWarnings();api.drawFilledRectangle=nullptr;checkWarnings();api.drawFilledRectangle=roundFill;
  Council::present();paint();assert(lines.empty());
 }
 puts("PASS Council overlay, 10 spells at 3 resolutions, animated strokes, RGBA, frame budget, five simultaneous warnings and reset");
}
