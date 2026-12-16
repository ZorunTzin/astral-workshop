// Exercise the actual Frozen Throne renderer. --dump uses boss_fx_test's 720p line format.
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
std::string labels;
float announcementSize=0;
Result __cdecl measure(const D2RL::PluginContext*,const MeasureTextRequest* req,TextMetrics* m)noexcept{
 assert(req->structSize==sizeof(*req)&&m->structSize==sizeof(*m)&&req->textSize>0);
 m->width=req->textSize*.54f*req->textLength;m->height=req->textSize;
 return Result::Success;
}
Result __cdecl text(const D2RL::PluginContext*,const TextRequest* req)noexcept{
 assert(req->text && req->textLength>0 && req->textLength<=MaxTextBytes);
 float x=req->position.x,y=req->position.y,size=req->textSize;
 assert(std::isfinite(x)&&std::isfinite(y)&&size>0);
 assert(x>=0&&y>=0&&x+size*.54f*req->textLength<=screen.screenWidth&&y+size<=screen.screenHeight);
 if(std::strcmp(req->text,"V   Inside Frostmourne")==0){
  announcementSize=size;
  assert(std::abs(x+size*.27f*req->textLength-screen.screenWidth*.5f)<screen.screenHeight*.005f);
 }
 labels.append(req->text,req->textLength);
 return Result::Success;
}
void paint(){
 lines.clear();labels.clear();announcementSize=0;
 Throne::draw(nullptr,&screen);
 assert(lines.size()<=3000);
}
using Throne::center;
Point offset(int x,int y){return {center.x+x,center.y+y};}
void testSpell(Throne::Effect k,bool warning,unsigned n){
 using namespace Throne;
 Scene scene{};
 scene.viewer=center;scene.clock=n;
 Point p=offset(-5,3),q=offset(7,-3);
 float r=7;
 switch(k){
  case Dash:case Impale:case Slash:r=3;break;
  case Charm:case Winter:r=33;break;
  case Pillar:case Prison:r=2.5f;break;
  case Ring:r=34;p=offset(-16,10);break;
  case Cleave:r=cleaveReach;break;
  case Fury:r=52;break;
  case Hunger:p=center;r=52;break;
  case Drain:p=center;scene.boss=q;break;
  case SoulPool:p=center;r=9;break;
  default:break;
 }
 scene.shapes.push_back({k,p,q,r,0,45,k==Ring?17.f:0.f,warning});
 present(std::move(scene));paint();
}
void testDamageCones(){
 using namespace Throne;
 for(int d=0;d<=32;++d){
  Point end=d==32?center:Council::polar(center,19,turn*d/32);
  Scene s{};s.clock=8;s.viewer=center;
  s.shapes={{Cleave,center,end,21,0,20,0,true}};
  present(s);paint();
  // Chords must remain in the marked sector at every camera angle.
  float px=float(screen.screenHeight)*16/600;
  float cx=screen.screenWidth*.5f,cy=screen.screenHeight*.5f;
  double x=d==32?1:end.x-center.x,y=end.y-center.y;
  int count=0;
  for(auto& row:lines)if(row[8]>.20f&&row[8]<.32f){
   ++count;
   for(int i:{0,2}){
    float a=(row[i]-cx)/(2*px),b=(row[i+1]-cy)/px;
    float dx=a+b,dy=b-a;
    assert(std::hypot(dx,dy)<21.001f);
    assert(dx*x+dy*y+.016>=.342*std::hypot(dx,dy)*std::hypot(x,y));
   }
  }
  assert(count>15);
 }
}
void testBands(){
 using namespace Throne;
 Scene s{};s.viewer=center;s.hud=true;
 for(int i=0;i<3;i++){
  s.shapes={{Ring,center,{},(i+1)*52.f/3,0,impactLife,i*52.f/3}};
  if(i<2)s.shapes.push_back({Ring,center,{},(i+2)*52.f/3,0,ringWarning,(i+1)*52.f/3,true});
  for(auto n:{0u,impactLife-1}){
   s.clock=n;present(s);paint();
   assert(labels.find("Active ice")==std::string::npos);
   assert((labels.find("Glacial Rupture")!=std::string::npos)==(i<2));
   // The fading crown stays visible without advertising a live hazard.
   auto ice=s;ice.hud=false;ice.shapes.resize(1);
   ice.viewer=offset(8+17*i,0);present(ice);paint();
   assert(lines.size()>30);
  }
 }
}
void testIntro(){
 using namespace Throne;
 Scene s{};s.viewer=center;s.intro=true;s.welcome=220;
 present(s);paint();assert(labels.find("throne to the north")!=std::string::npos);
 assert(labels.find("THE LICH KING")==std::string::npos);
 s.viewer=seat;s.riseLeft=riseDuration;present(s);paint();assert(labels.find("Immune    5.0 s")!=std::string::npos);
}
void testBossHud(){
 using namespace Throne;
 Scene s{};s.viewer=center;s.boss=offset(37,34);s.hud=true;s.hp=fullLife;
 auto show=[&](){present(s);paint();};
 auto has=[](const char* value){return labels.find(value)!=std::string::npos;};
 auto lifeWidth=[](){
  for(auto& row:lines)if(row[5]==.82f&&row[6]==.066f&&row[7]==.108f)return row[2]-row[0];
  return 0.f;
 };
 show();assert(has("THE LICH KING")&&has("100.0%")&&!has("Inside Frostmourne"));
 float full=lifeWidth();assert(full>screen.screenHeight*.55f&&full<screen.screenWidth*.46f);
 auto notch=[&](float cut){
  float x=screen.screenWidth*.5f+full*(cut-.5f);
  return std::any_of(lines.begin(),lines.end(),[&](const Stroke& row){
   return row[6]==.84f&&row[7]==.57f&&row[0]==row[2]&&std::abs(row[0]-x)<.01f;
  });
 };
 assert(notch(.10f)&&notch(.33f)&&notch(.66f)&&!notch(.05f));
 s.hp=fullLife/100*33;show();assert(has("33.0%")&&std::abs(lifeWidth()-full*.33f)<.01f);
 s.hp=1;show();assert(has("0.1%"));
 s.hp=0;show();assert(has("0.0%")&&lifeWidth()==0);
 s.hp=fullLife/10;s.phase=4;s.finalLeft=20*second;show();
 assert(has("10.0%")&&has("V   Inside Frostmourne")&&!has("IV  Inside Frostmourne"));
 assert(has("Soul lost in 20.0 s")&&!has("Fury of Frostmourne"));
 float opening=announcementSize;
 s.finalLeft=5*second;show();
 assert(has("Soul lost in 5.0 s")&&opening>announcementSize&&announcementSize>0);
 s.finalLeft=1;show();assert(has("Soul lost in 0.1 s"));
 s.finalLeft=0;show();assert(has("Soul lost in 0.0 s"));
}
void testSoulIce(){
 using namespace Throne;
 Scene s{};s.viewer=center;s.clock=2*second;
 auto show=[&](){present(s);paint();};
 auto has=[](const char* value){return labels.find(value)!=std::string::npos;};
 s.shapes={{SoulPool,center,{},9,1,0}};
 show();assert(lines.size()>20);
 s.clock+=60*second;show();assert(lines.size()>20);
 auto first=lines;
 s.clock+=7;show();assert(lines.size()>20&&first!=lines);
 auto visible=lines;
 // Neither the age of a permanent pool nor a large offscreen backlog
 // should consume the next cast's allowance or change the visible pool.
 for(int i=0;i<256;++i)s.shapes.push_back({SoulPool,offset(i+130,-110),{},9,0,0});
 s.shapes.push_back({SoulPool,offset(1,1),{},9,s.clock+1,0});
 s.shapes.push_back({SoulPool,offset(-1,-1),{},9,1,s.clock});
 show();assert(lines==visible);
 s.shapes.erase(s.shapes.begin());show();assert(lines.empty());
 s.shapes.clear();s.hud=true;s.phase=3;
 for(int i=0;i<200;++i)s.shapes.push_back({SoulPool,offset(i%20-10,i/20-6),{},9,unsigned(i),0});
 show();assert(!has("Soul Ice"));
 auto many=lines;
 std::reverse(s.shapes.begin(),s.shapes.end());show();assert(lines==many);
 s.onIce=true;show();assert(has("Soul Ice")&&has("-10% Max Life/s")&&has("+15 Souls/s"));
 s.phase=4;s.finalLeft=8*second;show();
 assert(has("Soul Ice")&&has("-10% Max Life/s")&&!has("+15 Souls/s"));
 s.onIce=false;show();assert(!has("Soul Ice"));
 // Even with a roomful of ice the full Winter must keep exactly the same
 // geometry on top of the pools. The attack gets first claim on the budget.
 auto pools=std::move(s.shapes);s=Scene{};s.viewer=center;s.clock=250;
 s.shapes={{Winter,center,{},33,222,372}};show();
 auto storm=lines;assert(!storm.empty());
 s.shapes.insert(s.shapes.end(),pools.begin(),pools.end());show();
 assert(lines.size()>storm.size()&&std::equal(storm.rbegin(),storm.rend(),lines.rbegin()));
}
void testHunger(){
 using namespace Throne;
 for(float radius:{42.f,52.f}){
  Scene s{};s.clock=31;s.viewer=center;s.radius=radius;
  s.shapes={{Hunger,center,offset(-30,0),radius,0,75,0,true}};
  present(s);paint();
  // Off-axis caster, but the red ground plane spans the arena diameter.
  float span=0;
  for(auto& row:lines)if(row[8]>.31f&&row[8]<.34f)span=std::max(span,row[2]-row[0]);
  assert(span>1.99f*radius*screen.screenHeight*16.f/600.f*1.414214f);
  s.viewer=offset(int(radius)-1,0);
  s.shapes[0].warning=false;present(s);paint();
  assert(lines.size()>80);
 }
}
void testFury(){
 using namespace Throne;
 Scene s{};s.hud=true;s.phase=3;s.souls=100;s.hungerLeft=60;s.furyLeft=15;s.viewer=offset(16,0);
 s.shapes={{Fury,center,{},52,0,75,0,true},{Pillar,offset(8,0),{},2.5f,0,0}};
 present(s);paint();
 assert(labels.find("IN COVER")!=std::string::npos);
 assert(labels.find("Frostmourne Hungers")!=std::string::npos);
 s.viewer=offset(4,0);present(s);paint();
 assert(labels.find("SEEK COVER")!=std::string::npos);
 s.phase=4;s.finalLeft=499;s.shapes.clear();present(s);paint();
 assert(labels.find("Soul lost")!=std::string::npos);
}
void testOverlap(){
 using namespace Throne;
 Scene s{};s.hud=true;s.clock=9;s.viewer=center;s.phase=3;s.army=16;s.souls=88;
 s.shapes={{Cleave,center,offset(0,-12),21,0,20,0,true},
           {Ring,offset(-17,10),{},34,0,25,17,true},
           {Impale,offset(-7,1),offset(9,8),3,0,30,0,true},
           {Nova,offset(8,10),{},10,0,20,0,true}};
 present(s);paint();
 auto red=[](){std::vector<Stroke> v;for(auto& x:lines)if(x[5]>.9f&&x[6]<.09f&&x[7]<.04f)v.push_back(x);return v;};
 auto indicators=red();assert(indicators.size()>70);
 for(int i=0;i<16;++i){
  auto p=Council::polar(center,13,i*turn/16);
  s.shapes.push_back({Army,p,{},2,0,0});s.shapes.push_back({Chains,p,{},4,0,23});
 }
 s.shapes.push_back({Charm,center,{},33,0,250});
 s.shapes.push_back({Winter,offset(5,2),{},33,0,150});
 for(int i=0;i<6;i++)s.shapes.push_back({Prison,Council::polar(center,9,i*turn/6),{},2,0,0});
 for(int i=0;i<3;i++)s.shapes.push_back({Defile,Council::polar(center,5,i*turn/3),{},7,0,225});
 present(s);paint();
 assert(red()==indicators);
 for(int i=0;i<256;++i)s.shapes.push_back({SoulPool,offset(i%16-8,i/16-8),{},9,0,0});
 present(std::move(s));paint();
 assert(red()==indicators);
}
}
int main(int argc,char** argv){
 D2RL::OverlayService api{};api.drawLine=record;api.drawFilledRectangle=roundFill;api.drawText=text;
 Arena::OverlayApi=&api;
 using namespace Throne;
 for(unsigned width:{1280,1920,3840}){
  screen.screenWidth=width;screen.screenHeight=width==1920?800:width*9/16;
  dumpLines=width==1280&&argc>1&&std::strcmp(argv[1],"--dump")==0;
  auto exercise=[&](Effect k,bool warning){
   std::vector<Stroke> previous;
   int changes=0,peak=0;
   for(unsigned n=0;n<45;n++){
    if(dumpLines)printf("@ %d %u\n",int(k)+(warning?32:0),n);
    testSpell(k,warning,n);
    if(previous!=lines)++changes;
    peak=std::max(peak,int(lines.size()));previous=lines;
   }
   if(!dumpLines&&width==1280)printf("Throne effect %d%s peak %d lines, %d changes\n",int(k),warning?" warning":"",peak,changes);
   assert(peak>10&&changes>3);
  };
  for(int id=Cleave;id<=SoulPool;id++)exercise(Effect(id),false);
  for(auto id:{Cleave,Winter,Defile,Ring,Impale,Nova,Spirit,Pillar,Fury,Hunger})exercise(id,true);
  dumpLines=false;
  testDamageCones();testHunger();testIntro();testBands();testFury();testOverlap();
  api.measureText=measure;testBossHud();testSoulIce();
  api.measureText=nullptr;api.drawFilledRectangle=nullptr;testBossHud();testFury();testOverlap();testSoulIce();api.drawFilledRectangle=roundFill;
  present();paint();assert(lines.empty()&&labels.empty());
 }
 screen.screenWidth=1024;screen.screenHeight=768;testBossHud();
 puts("PASS Frozen Throne: 24 effects, 10 warnings, cover geometry, overlap, Soul Ice, boss HP, phase V timer, 4 resolutions, finiteness, RGBA and frame budget");
}
