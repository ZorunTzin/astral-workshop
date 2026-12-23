// Run the actual D2RL renderer with a recording overlay service.
// --shots emits selected frames and labels. --dump emits whole animations.
#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main
#include "titan_visuals.h"
#include <string>
#include <array>
#include <cassert>
namespace {
namespace O=D2RL::Overlay;
using namespace Titan;
using Stroke=std::array<float,9>;
std::vector<Stroke> strokes;
std::vector<std::string> labels;
O::Frame view{};
bool dump=false;
unsigned peak=0;
void capture(Stroke s){
 for(float f:s)assert(std::isfinite(f));
 for(int i=5;i<=8;i++)assert(s[i]>=0&&s[i]<=1);
 assert(s[4]!=0);
 strokes.push_back(s);
 if(dump)std::printf("%.2f %.2f %.2f %.2f %.2f %d %d %d %.3f\n",s[0],s[1],s[2],s[3],s[4],
  int(255*s[5]),int(255*s[6]),int(255*s[7]),s[8]);
}
O::Result __cdecl line(const D2RL::PluginContext*,const O::LineRequest* x)noexcept{
 auto c=x->color;
 assert(x->thickness>0);
 capture({x->start.x,x->start.y,x->end.x,x->end.y,x->thickness,c.red,c.green,c.blue,c.alpha});
 return O::Result::Success;
}
O::Result __cdecl fill(const D2RL::PluginContext*,const O::FilledRectangleRequest* x)noexcept{
 auto c=x->color;
 auto r=x->rect;
 assert(r.left<r.right&&r.top<r.bottom&&x->rounding>0);
 capture({r.left,r.top,r.right,r.bottom,-x->rounding,c.red,c.green,c.blue,c.alpha});
 return O::Result::Success;
}
O::Result __cdecl measure(const D2RL::PluginContext*,const O::MeasureTextRequest* req,O::TextMetrics* m)noexcept{
 assert(req->structSize==sizeof(*req)&&m->structSize==sizeof(*m)&&req->textSize>0);
 m->width=req->textSize*.58f*req->textLength;m->height=req->textSize;
 return O::Result::Success;
}
O::Result __cdecl caption(const D2RL::PluginContext*,const O::TextRequest* label)noexcept{
 assert(label->text&&label->textLength&&label->textLength<=O::MaxTextBytes);
 auto p=label->position;auto c=label->color;
 float size=label->textSize;
 assert(size>0&&p.x>=0&&p.y>=0&&p.x+size*.58f*label->textLength<=view.screenWidth&&p.y+size<=view.screenHeight);
 labels.emplace_back(label->text,label->textLength);
 if(dump)std::printf("$ %.2f %.2f %.2f %d %d %d %s\n",p.x,p.y,size,int(255*c.red),int(255*c.green),int(255*c.blue),label->text);
 return O::Result::Success;
}
bool has(const char* label){
 return std::any_of(labels.begin(),labels.end(),[&](const std::string& str){return str.find(label)!=std::string::npos;});
}
void show(Scene s={}){
 strokes.clear();labels.clear();
 present(std::move(s));
 draw(nullptr,&view);
 unsigned count=unsigned(strokes.size()+labels.size());
 assert(count<=3000);peak=std::max(peak,count);
}
Point offset(int x,int y){return {center.x+x,center.y+y};}
Shape spell(Effect k,bool warning=false){
 Point p=offset(-5,3),q=offset(5,-3);
 float r=k<=Time?Titan::spells[k].radius:7.5f;
 switch(k){
  case Rift:r=riftHit.radius;break;
  case Shatter:r=shatterHit.radius;break;
  case Charm:r=37.5f;p=center;break;
  case Ascend:p=offset(-37,-37);break;
  case Snap:r=60;break;
 }
 return {k,p,q,r,0,45,0,warning};
}
void hudTest(){
 Scene s{};s.hud=true;s.viewer=center;s.boss=offset(4,4);
 s.introLeft=75;show(s);
 assert(has("THANOS")&&has("170000 / 170000")&&has("Immune   3.0 s")&&has("Snap  3:00"));
 assert(!has("Purge only"));
 s.introLeft=0;
 for(unsigned i=0;i<5;i++){
  s.phase=i+1;s.elapsed=i*phaseTicks;show(s);
  std::string needle=std::string(Orbit::stoneNames[i+1])+" in 36 s";
  assert(has(needle.c_str())&&has("Purge only"));
  s.elapsed+=phaseTicks-1;show(s);assert(has(" in 1 s"));
 }
 s.hp=1;show(s);assert(has("1 / 170000")&&has("Snap  0:01"));
 s.phase=6;s.elapsed=duration;show(s);assert(has("The Snap")&&has("Snap  0:00")&&!has("Purge only"));
 s.elapsed=100;s.phase=1;s.clock=44;
 s.shapes={spell(Time,true)};show(s);assert(has("Purge to stop the rewind")&&has("0.1 s"));
 s.shapes={spell(Time)};show(s);assert(has("Rewind in 0.1 s")&&has("Your position + boss life")&&!has("Purge to"));
 s.hp=50000*256;s.shapes[0].inner=60000.f*256;show(s);
 auto forecast=[](){
  return std::any_of(strokes.begin(),strokes.end(),[](auto& row){
   return row[5]==Orbit::stones[4].red&&row[8]==1.f&&
          std::abs(row[2]-row[0]-.584f*view.screenHeight/17)<.002f;
  });
 };
 assert(forecast());s.hp=60000*256;show(s);assert(!forecast());
 s.shapes={spell(Snap,true)};show(s);assert(!has("Purge to interrupt"));
 s.shapes={spell(Rift,true)};show(s);assert(has("Move clear")&&!has("Purge to interrupt"));
 s.shapes={spell(Soul)};show(s);assert(has("Escape beyond"));
 s.shapes={spell(Disrupt)};show(s);assert(has("Cast interrupted"));
 // Reset a sub-tile camera step across two games that put the player
 // one integer apart. No previous pose should leak into the next fight.
 view.deltaTimeSeconds=.001f;
 show();s.viewer=center;show(s);auto reference=strokes;
 s.viewer=offset(-1,1);show(s);assert(strokes!=reference);
 show();s.viewer=center;show(s);assert(strokes==reference);
 view.deltaTimeSeconds=0;
 s.hud=false;s.clock=45;show(s);assert(strokes.empty()&&labels.empty());
 s.shapes={spell(Power,true)};s.shapes[0].start=60;show(s);assert(strokes.empty());
 show();assert(strokes.empty()&&labels.empty());
}
std::vector<Stroke> danger(){
 std::vector<Stroke> result;
 for(auto& x:strokes)if(x[5]==Orbit::alert.red&&x[6]==Orbit::alert.green&&x[7]==Orbit::alert.blue)result.push_back(x);
 return result;
}
void cones(){
 // Check all clipped chords and edge points against the world angles.
 for(int i=0;i<=36;i++){
  Point target=i==36?center:polar(center,18,Orbit::turn*i/36);
  Scene s{};s.viewer=center;s.clock=16;
  s.shapes={{Power,center,target,16,0,32,0,true}};
  show(s);
  float unit=view.screenHeight*16.f/600.f;
  auto red=danger();assert(red.size()>100);
  double aim=i==36?0.:std::atan2(double(target.y-center.y),double(target.x-center.x));
  for(auto& row:red)for(int j:{0,2}){
   float dx=(row[j]-view.screenWidth*.5f)/(2*unit),dy=(row[j+1]-view.screenHeight*.5f)/unit;
   float x=dx+dy,y=dy-dx;
   float r=std::hypot(x,y);
   assert(r<16.001f);
   if(r<.001f)continue;
   double delta=std::abs(std::remainder(std::atan2(y,x)-aim,Orbit::turn/3.));
   assert(delta<=powerHalfAngle+.0006);
  }
 }
}
void lanes(){
 for(int i=0;i<=36;i++){
  Point target=i==36?center:polar(center,13,Orbit::turn*i/36);
  Scene s{};s.viewer=center;s.clock=10;
  s.shapes={{Shard,center,target,3,0,20,0,true}};
  show(s);
  float unit=view.screenHeight*16.f/600.f;
  auto red=danger();assert(red.size()>80);
  float a=float(target.x-center.x),b=float(target.y-center.y);
  for(auto& row:red)for(int j:{0,2}){
   float dx=(row[j]-view.screenWidth*.5f)/(2*unit),dy=(row[j+1]-view.screenHeight*.5f)/unit;
   float x=dx+dy,y=dy-dx;
   float s=std::clamp((x*a+y*b)/std::max(1.f,a*a+b*b),0.f,1.f);
   assert(std::hypot(x-s*a,y-s*b)<3.001f);
  }
 }
}
void stress(){
 Scene s{};s.hud=true;s.viewer=center;s.clock=15;s.elapsed=duration-91;s.phase=5;
 s.shapes={spell(Power,true),spell(Shatter,true),spell(Rift,true),spell(Shard,true)};
 show(s);auto red=danger();assert(red.size()>120);
 for(int i=0;i<5;i++)for(int k=Crush;k<=Charm;k++)s.shapes.push_back(spell(Effect(k)));
 show(s);assert(danger()==red&&has("THANOS")&&has("Snap  0:04"));
}
void exercise(bool shots,bool allFrames){
 Scene s{};s.viewer=center;s.phase=5;s.boss=offset(-5,3);s.elapsed=duration-400;
 for(int k=Crush;k<=Charm;k++)for(int w=0;w<=int(k<=Rift||k==Shatter);w++){
  s.shapes={spell(Effect(k),w!=0)};
  s.hp=84000*256;
  if(k==Time&&!w)s.shapes[0].inner=94000.f*256;
  std::vector<Stroke> old;
  unsigned changes=0,commands=0;
  for(unsigned n=0;n<45;n++){
   dump=allFrames||(shots&&n==16);
   s.hud=dump;
   s.clock=n;
   if(dump)std::printf("@ %d %u\n",k+32*w,n);
   show(s);
   if(strokes!=old)++changes;
   commands=std::max(commands,unsigned(strokes.size()));
   old=strokes;
  }
  dump=false;
  if(commands<10||changes<4)std::fprintf(stderr,"Effect %d/%d commands %u changes %u\n",k,w,commands,changes);
  assert(commands>=10&&changes>=4);
 }
}
}
int main(int argc,char** argv){
 D2RL::OverlayService api{};api.drawLine=line;api.drawText=caption;
 Arena::OverlayApi=&api;
 view.screenWidth=1280;view.screenHeight=720;
 for(int i=0;i<=1;i++){
  api.drawFilledRectangle=i?fill:nullptr;
  api.measureText=i?measure:nullptr;
  for(auto resolution:{std::pair{1280,720},std::pair{1024,768},std::pair{800,600},std::pair{2560,1080},std::pair{3840,2160}}){
   view.screenWidth=float(resolution.first);view.screenHeight=float(resolution.second);
   bool request=i&&resolution.first==1280&&argc>1;
   exercise(request&&std::strcmp(argv[1],"--shots")==0,request&&std::strcmp(argv[1],"--dump")==0);
   hudTest();cones();lanes();stress();
  }
 }
 std::fprintf(stderr,"PASS Thanos: 14 effects, 9 warnings, HP, 180s clock, 36s stones, 37 cone and lane axes, reset, overlap, 5 resolutions with/without optional APIs. Peak %u commands.\n",peak);
}
