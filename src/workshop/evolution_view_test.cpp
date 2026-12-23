// Standalone renderer test. Optional argument is a prefix for four 1080p traces.
#include <D2RLPlugin/api.h>
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
using namespace D2RL;
namespace {
const OverlayService* overlay=nullptr;
#ifdef EVOLUTION_VIEW_TEST_FIXTURE
namespace Evolution {
struct Skill { unsigned id,cls; const char *name,*title,*effect; unsigned damagePct=100; };
constexpr const char* classes[]={"Amazon","Sorceress","Necromancer","Paladin","Barbarian","Druid","Assassin","Warlock"};
constexpr const char* bosses[]={"Zeratul","Kerrigan","The Frozen Council","The Lich King","Thanos"};
constexpr auto skills=[]{
    std::array<Skill,45> result{};
    const char* names[]={"Blizzard","Chain Lightning","Charged Bolt","Fire Ball","Fire Bolt","Fire Wall",
        "Frost Nova","Frozen Orb","Glacial Spike","Hydra","Ice Blast","Ice Bolt","Inferno","Lightning","Meteor"};
    for(unsigned i=0;i<30;++i)
        result[i]=Skill{i,0,"Twenty-eight character skill","Maximum name test","An evolution with a very long description to make sure that every word is wrapped visibly."};
    for(unsigned i=0;i<15;++i)
        result[i+30]=Skill{i+30,1,names[i],i==7?"Frozen Galaxy":"Echoes","A frozen star fires eight bolts every half second for four seconds."};
    return result;
}();
}
#else
#include "evolution_catalog.h"
#endif
#include "evolution_view.inc"
FILE* trace=nullptr;
float width,height;
unsigned calls,labels;
bool testBadge=false,testCaption=false,zeroEssences=false;
unsigned councilLabels=0;
bool fullSet=false;
std::array<Overlay::Rect,96> textBounds{};
void validate(float x,float y){
    assert(x>=0&&x<width&&y>=0&&y<height);
}
void record(char kind,Overlay::Color c,float x,float y,float a,float b,float size,const char* s=""){
    ++calls;
    validate(x,y);
    if(kind!='T')validate(a,b);
    if(trace)std::fprintf(trace,"%c\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%s\n",kind,
        c.red,c.green,c.blue,c.alpha,x,y,a,b,size,s);
}
Overlay::Result __cdecl line(const PluginContext*,const Overlay::LineRequest* r)noexcept{
    record('L',r->color,r->start.x,r->start.y,r->end.x,r->end.y,r->thickness);return Overlay::Result::Success;
}
Overlay::Result __cdecl rect(const PluginContext*,const Overlay::FilledRectangleRequest* r)noexcept{
    auto b=r->rect;assert(b.left<=b.right&&b.top<=b.bottom);
    record('R',r->color,b.left,b.top,b.right,b.bottom,0);return Overlay::Result::Success;
}
Overlay::Result __cdecl label(const PluginContext*,const Overlay::TextRequest* r)noexcept{
    assert(r->textLength>0&&r->textSize>0);
    if(!std::strcmp(r->text,"30"))testBadge=true;
    if(!std::strcmp(r->text,"30 / 30 test points free"))testCaption=true;
    if(!std::strcmp(r->text,"Uberboss Essences    0 / 5"))zeroEssences=true;
    if(!std::strcmp(r->text,"Uberboss Essences    5 / 5"))fullSet=true;
    if(!std::strcmp(r->text,"The Frozen Council"))++councilLabels;
    Overlay::Rect box{r->position.x,r->position.y,r->position.x+r->textLength*r->textSize*.55f,r->position.y+r->textSize};
    validate(box.right,box.bottom);
    assert(labels<textBounds.size());
    for(unsigned i=0;i<labels;++i){
        const auto prior=textBounds[i];
        assert(box.left>=prior.right||box.right<=prior.left||box.top>=prior.bottom||box.bottom<=prior.top);
    }
    textBounds[labels]=box;
    record('T',r->color,r->position.x,r->position.y,0,0,r->textSize,r->text);
    labels++;return Overlay::Result::Success;
}
Overlay::Result __cdecl measure(const PluginContext*,const Overlay::MeasureTextRequest* m,Overlay::TextMetrics* t)noexcept{
    t->width=m->textLength*m->textSize*.55f;
    t->height=m->textSize;return Overlay::Result::Success;
}
int render(bool page,unsigned cls,float x,float y,bool press,unsigned earned=1,unsigned spent=0,const char* status=""){
    calls=labels=councilLabels=0;fullSet=false;
    Overlay::Frame f{.screenWidth=width,.screenHeight=height};
    const auto result=EvolutionView::draw(nullptr,&f,x,y,press,2765,page,cls,earned,spent,status);
    assert(calls<600&&labels>=2);
    return result;
}
}
int main(int argc,char** argv){
    OverlayService mock{.serviceSize=OverlayServiceSize,.serviceVersion=OverlayService::AbiVersion,
        .drawLine=line,.drawFilledRectangle=rect,.drawText=label,.measureText=measure};
    overlay=&mock;
    for(auto res:{std::pair{1280,720},std::pair{1280,960},std::pair{1920,1080},std::pair{3840,2160},std::pair{3440,1440}}){
        width=float(res.first);height=float(res.second);
        auto x=[](float logical){return 735+(logical-735)*std::min(1.f,width/(3620.f*height/2160));};
        assert(render(false,0,800,25,true)==0);
        assert(render(false,0,800,25,false)==-1&&render(false,0,520,25,true)==-1);
        assert(render(true,0,520,25,true)==0&&render(true,0,800,25,true)==-1);
        assert(render(true,~0u,x(1200),725,true)==-1);
        assert(render(true,~0u,x(1130),530,true)==-1);
        assert(render(true,0,x(1200),725,true)==31);
        assert(render(true,0,x(1200),725,true,127)==-1&&fullSet&&councilLabels==1);
        assert(render(true,0,x(1200),725,true,103)==-1&&fullSet&&councilLabels==1);
        assert(render(true,0,x(1200),725,true,31)==31&&!fullSet&&councilLabels==1);
        assert(render(true,0,x(1200),725,false)==-1);
        testBadge=testCaption=zeroEssences=false;
        assert(render(false,0,800,25,false,0)==-1);
        assert(render(true,0,x(1130),530,true,0)==(EvolutionView::testPoints?1:-1));
        assert(testBadge==bool(EvolutionView::testPoints)&&testCaption==testBadge&&zeroEssences);
        assert(render(true,0,x(1130),530,false)==-1);
        for(unsigned cls=0;cls<std::size(Evolution::classes);++cls){
            unsigned n=0;for(auto& sk:Evolution::skills)if(sk.cls==cls)++n;
            assert(n<=30);
            unsigned rows=n>15?(n+1)/2:n;
            for(unsigned i=0;i<n;++i){
                float px=x(100+396.f*(i/rows)),py=136+std::min(57.f,513.f/rows)*(i%rows);
                assert(render(true,cls,px,py,true)==-1);
                assert(render(true,cls,x(1130),530,true)==int(i+1));
                assert(render(true,cls,x(1130),530,true,1,1u<<i)==int(i+1));
                if(i)assert(render(true,cls,x(1130),530,true,1,1)==(EvolutionView::testPoints?int(i+1):-1));
            }
        }
    }
    if(argc==2){
        width=1920;height=1080;
        unsigned n=0,i=0;
        for(const auto& sk:Evolution::skills)if(sk.cls==1){
            if(!std::strcmp(sk.name,"Frozen Orb"))i=n;
            ++n;
        }
        assert(n>0&&n<=30);
        unsigned rows=n>15?(n+1)/2:n;
        render(true,1,100+396.f*(i/rows),136+std::min(57.f,513.f/rows)*(i%rows),true);
        auto capture=[&](const char* suffix,bool page,unsigned earned,unsigned spent,const char* message){
            std::string file=std::string(argv[1])+suffix+".tsv";
            trace=std::fopen(file.c_str(),"wb");assert(trace);
            render(page,1,0,0,false,earned,spent,message);
            std::fclose(trace);trace=nullptr;
        };
        capture("-tabs",false,3,0,"");capture("-locked",true,0,0,"");
        capture("-ready",true,3,0,"Claimed 2 Essences.");
        capture("-active",true,3,1u<<i,"");
        width=1280;height=960;
        capture("-narrow",true,3,1u<<i,"");
    }
    std::puts("PASS Evolution tab, all class rows, explicit spending/refunds, claim gating, five resolutions");
}
