// The six native victory bits remain stable across releases. ev3 represents
// the whole Council. ev4 and ev5 are legacy alternatives for that same point.
namespace Evolution {
constexpr unsigned council=0b011100, allBosses=0b1111111;
constexpr unsigned pointBits[]={1,2,4,32,64};
static_assert(std::size(pointBits)==std::size(bosses));
constexpr unsigned points(unsigned bits){
    return (bits&(allBosses^council))|((bits&council)?4u:0u);
}
constexpr unsigned requiredKills(unsigned bits){
    return (bits&council)?bits|council:bits;
}
constexpr unsigned allPoints=points(allBosses);
static_assert(std::popcount(allPoints)==std::size(pointBits));
}
// Included by passives.cpp. Only this render callback owns the inspected row.
// The UI thread validates and commits the returned action for the live player.
namespace EvolutionView {
#ifdef WORKSHOP_EVOLUTION_TEST
constexpr unsigned testPoints=30;
#else
constexpr unsigned testPoints=0;
#endif
constexpr unsigned freePoints(unsigned earned,unsigned spent){
    const unsigned budget=testPoints?testPoints:earned;
    return spent<budget?budget-spent:0;
}
using Ink=Overlay::Color;
constexpr Ink ink{.036f,.029f,.062f,1}, panel{.062f,.052f,.092f,1},
    rule{.24f,.2f,.25f,1}, brass{.52f,.39f,.23f,1}, gold{.93f,.74f,.43f,1},
    ivory{.96f,.91f,.8f,1}, silver{.79f,.79f,.86f,1}, faded{.65f,.63f,.71f,1},
    cyan{.49f,.87f,1,1}, deep{.047f,.113f,.184f,1};
constexpr Ink tint(Ink c,float alpha){c.alpha=alpha;return c;}
constexpr float tau=6.283185307f;
struct Box {
    float x,y,w,h;
    bool contains(float u,float v) const {return u>=x&&u<x+w&&v>=y&&v<y+h;}
};
constexpr Box tabs[]={{459,10,268,39},{743,10,268,39}};
constexpr Box choose{952,513,380,54}, claim{1116,702,294,55};
struct Canvas {
    const PluginContext* ctx;
    const Overlay::Frame* f;
    float sx,sy,mx,my;
    bool hit(Box b) const {return b.contains(mx,my);}
    Overlay::Point at(float x,float y) const {
        return {f->screenWidth*.5f+(x-735)*sx, f->screenHeight*.5f+(y-435)*sy};
    }
    void fill(Box b,Ink c) const {
        auto a=at(b.x,b.y),z=at(b.x+b.w,b.y+b.h);
        Overlay::FilledRectangleRequest r{.structSize=Overlay::FilledRectangleRequestSize,.canvas=f->canvas,
            .rect={a.x,a.y,z.x,z.y},.color=c};
        overlay->drawFilledRectangle(ctx,&r);
    }
    void border(Box b,Ink edge,Ink interior) const {
        fill(b,edge);fill({b.x+1,b.y+1,b.w-2,b.h-2},interior);
    }
    void line(float x,float y,float u,float v,Ink c,float weight=1) const {
        Overlay::LineRequest r{.structSize=Overlay::LineRequestSize,.canvas=f->canvas,
            .start=at(x,y),.end=at(u,v),.color=c,.thickness=std::max(1.f,weight*sy)};
        overlay->drawLine(ctx,&r);
    }
    float width(const char* text,float font) const {
        unsigned n=unsigned(std::strlen(text));
        if(HasOverlayServiceField(overlay,offsetof(OverlayService,measureText)+sizeof(overlay->measureText))&&overlay->measureText){
            Overlay::MeasureTextRequest m{.structSize=Overlay::MeasureTextRequestSize,.canvas=f->canvas,
                .textSize=font,.text=text,.textLength=n};
            Overlay::TextMetrics size{.structSize=Overlay::TextMetricsSize};
            if(overlay->measureText(ctx,&m,&size)==Overlay::Result::Success&&size.width>0)return size.width;
        }
        return n*font*.57f;
    }
    // y is the vertical centre of the text. Align 0/0.5/1 within the given span.
    void label(float x,float y,float w,float size,const char* text,Ink c,float align=0) const {
        if(!text||!*text)return;
        float font=size*sy,span=width(text,font);
        if(span>w*sx){font*=w*sx/span;span=w*sx;}
        auto p=at(x,y);p.x+=(w*sx-span)*align;p.y-=font*.5f;
        Overlay::TextRequest r{.structSize=Overlay::TextRequestSize,.canvas=f->canvas,.position=p,
            .color=c,.textSize=font,.text=text,.textLength=unsigned(std::strlen(text))};
        overlay->drawText(ctx,&r);
    }
    void diamond(float x,float y,float r,Ink c,float weight=1) const {
        line(x-r,y,x,y-r,c,weight);line(x,y-r,x+r,y,c,weight);
        line(x+r,y,x,y+r,c,weight);line(x,y+r,x-r,y,c,weight);
    }
    void star(float x,float y,float r,Ink c) const {
        line(x-r,y,x+r,y,c,1.3f);line(x,y-r*1.35f,x,y+r*1.35f,c,1.3f);
        fill({x-2,y-2,4,4},ivory);
    }
    void button(Box b,const char* caption,bool enabled,Ink accent) const {
        const bool over=enabled&&hit(b);
        border(b,enabled?accent:rule,enabled?deep:panel);
        if(enabled){
            fill({b.x+2,b.y+2,b.w-4,b.h-4},tint(accent,over?.22f:.06f));
            line(b.x+6,b.y+4,b.x+b.w-6,b.y+4,tint(accent,.48f));
            for(float x:{b.x+22,b.x+b.w-22})diamond(x,b.y+b.h*.5f,5,accent);
        }
        label(b.x+32,b.y+b.h*.5f,b.w-64,21,caption,enabled?ivory:faded,.5f);
    }
    void header(bool second,unsigned free) const {
        for(int i=0;i<2;++i){
            const Box b=tabs[i];
            const bool active=int(second)==i;
            Ink accent=active?cyan:hit(b)?ivory:gold;
            border(b,active?cyan:hit(b)?gold:brass,active?deep:ink);
            diamond(b.x+24,29,8,accent);
            if(active){
                star(b.x+24,29,4,cyan);
                fill({b.x+4,46,b.w-8,2},cyan);
            }
            label(b.x+40,29,b.w-72,19,i?"Skill Evolution":"Passive Tree",accent,.5f);
            if(i&&free&&!second){
                char count[12]{};
                std::snprintf(count,sizeof(count),"%u",free);
                border({b.x+b.w-32,16,24,26},brass,deep);
                label(b.x+b.w-31,29,21,19,count,cyan,.5f);
            }
        }
    }
    // A rotating astrolabe, not a depiction of the skill's hit area.
    void seal(unsigned id,bool active,ULONGLONG ms) const {
        constexpr float x=1142,y=232;
        const float phase=tau*float(ms%18000)/18000.f;
        const Ink accent=active?gold:cyan;
        const float ratio=std::min(sx,sy)/sx;
        auto point=[&](float a,float r){return Overlay::Point{x+std::sin(a)*r*ratio,y-std::cos(a)*r};};
        auto spoke=[&](float a,float r,float b,float s,Ink c,float width=1){
            auto p=point(a,r),q=point(b,s);line(p.x,p.y,q.x,q.y,c,width);
        };
        for(int j=0;j<36;++j)spoke(j*tau/36,86,(j+1)*tau/36,86,brass);
        for(int j=0;j<24;++j){
            float a=j*tau/24-phase;
            spoke(a,77,a,j%3?80:85,j%3?brass:gold,1.3f);
        }
        for(int j=0;j<4;++j){
            auto p=point(j*tau/4,86);diamond(p.x,p.y,7,gold,1.5f);
            auto q=point(phase+j*tau/4,69);star(q.x,q.y,4,accent);
        }
        for(float sign:{-1.f,1.f}){
            float start=x+sign*99*ratio;
            line(start,y,x+sign*177,y,brass);
            diamond(x+sign*186,y,6,accent);
            line(x+sign*195,y,x+sign*248,y,rule);
        }
        const int facets=5+int(id%4);
        const float step=tau/facets;
        for(int j=0;j<facets;++j){
            const float a=j*step+(id%23)*.2f;
            spoke(a,61,a+2*step,61,tint(accent,.37f),1.2f);
            spoke(a,61,a+step*.5f,28,accent,1.5f);
            spoke(a,61,a-step*.5f,28,accent,1.5f);
            spoke(a,42,a,59,tint(accent,.7f),1.4f);
        }
        diamond(x,y,18+std::sin(phase*6)*2,accent,1.7f);
        star(x,y,9,ivory);
    }
    void effect(const char* text) const {
        // Wrap at a word boundary. Keep long, unbroken skill names intact.
        char lines[4][160]{};
        unsigned count=0;
        while(text&&*text&&count<4){
            while(*text==' ')++text;
            if(!*text)break;
            size_t n=std::min<size_t>(std::strlen(text),159);
            if(n>45&&count<3){
                size_t split=45;
                while(split&&text[split]!=' ')--split;
                if(split)n=split;
            }
            std::memcpy(lines[count++],text,n);text+=n;
        }
        for(unsigned i=0;i<count;++i)
            label(880,438+(float(i)-.5f*(count-1))*24,524,19,lines[i],ivory,.5f);
    }
};

int draw(const PluginContext* ctx,const Overlay::Frame* f,float mx,float my,bool pressed,ULONGLONG ms,
         bool onEvolutions,unsigned cls,unsigned earnedMask,unsigned allocatedMask,const char* status) noexcept {
    if(!f||f->screenWidth<=0||f->screenHeight<=0||!overlay||
       !overlay->drawLine||!overlay->drawText||!overlay->drawFilledRectangle)return -1;
    const float scale=f->screenHeight/2160.f, sx=3620*scale/1470,sy=2020*scale/870;
    // The Atlas is height-scaled. Fit this page on narrower screens and
    // invert the same transform for input. The tabs never shift between pages.
    Canvas header{ctx,f,sx,sy,mx,my};
    const float fit=std::min(sx,f->screenWidth/1470);
    Canvas p{ctx,f,fit,sy,735+(mx-735)*sx/fit,my};
    const bool ready=cls<std::size(Evolution::classes);
    unsigned first=0,n=0;
    if(ready){
        while(first<std::size(Evolution::skills)&&Evolution::skills[first].cls!=cls)++first;
        while(first+n<std::size(Evolution::skills)&&Evolution::skills[first+n].cls==cls&&n<30)++n;
    }
    earnedMask=Evolution::points(earnedMask);
    allocatedMask&=(1u<<n)-1;
    const unsigned earned=std::popcount(earnedMask),spent=std::popcount(allocatedMask);
    const unsigned free=ready?freePoints(earned,spent):0;
    const bool switchTab=pressed&&header.hit(tabs[onEvolutions?0:1]);
    if(!onEvolutions){header.header(false,free);return switchTab?0:-1;}
    static unsigned lastClass=~0u,index=0;
    if(lastClass!=cls||index>=n){
        lastClass=cls;index=allocatedMask?unsigned(std::countr_zero(allocatedMask)):0;
    }
    char text[96]{};
    p.border({4,4,1462,862},brass,ink);
    p.line(24,62,1446,62,brass);
    p.label(36,31,340,23,"ASTRAL WORKSHOP",ivory);
    if(ready){
        if constexpr(testPoints!=0)
            std::snprintf(text,sizeof(text),"%u / %u test points free",free,testPoints);
        else
            std::snprintf(text,sizeof(text),"%u %s free / %u earned",free,free==1?"point":"points",earned);
        p.label(1100,31,330,20,text,free?cyan:gold,1);
    }
    header.header(true,free);
    p.label(40,96,358,27,ready?Evolution::classes[cls]:"Skill Evolution",gold);
    if(n){
        std::snprintf(text,sizeof(text),"%u skills   /   %u evolved",n,spent);
        p.label(422,96,386,18,text,silver,1);
    }
    const unsigned rows=n>15?(n+1)/2:n;
    const float row=rows?std::min(57.f,513.f/rows):0;
    auto bounds=[&](unsigned i){return Box{38+396.f*(i/rows),125+row*(i%rows),n>15?380.f:776.f,row-3};};
    if(pressed)for(unsigned i=0;i<n;++i)if(p.hit(bounds(i))){index=i;break;}
    for(unsigned i=0;i<n;++i){
        const auto& skill=Evolution::skills[first+i];
        const Box b=bounds(i);
        const float x=b.x,y=b.y,w=b.w;
        const float mid=y+b.h*.5f;
        const bool over=p.hit(b),active=(allocatedMask&(1u<<i))!=0;
        const bool inspected=i==index;
        p.fill(b,inspected?deep:over?rule:panel);
        if(inspected)p.fill({x,y,3,b.h},cyan);
        p.diamond(x+22,mid,7,active?gold:inspected?cyan:brass,1.3f);
        if(active)p.star(x+22,mid,5,gold);
        p.label(x+42,mid,310,18,skill.name,active?gold:inspected?cyan:ivory);
        if(n<=15)p.label(x+380,mid,360,17,skill.title,active?gold:silver,1);
        if(inspected){
            p.line(x+w-21,mid-6,x+w-15,mid,cyan,1.6f);
            p.line(x+w-21,mid+6,x+w-15,mid,cyan,1.6f);
        }
    }
    int action=switchTab?0:-1;
    p.border({844,85,596,550},brass,panel);
    if(n){
        const auto& skill=Evolution::skills[first+index];
        const bool active=(allocatedMask&(1u<<index))!=0;
        p.label(874,113,536,21,skill.name,silver,.5f);
        p.seal(skill.id,active,ms);
        p.label(872,360,540,28,skill.title,active?gold:cyan,.5f);
        p.effect(skill.effect);
        if(skill.damagePct!=100){
            std::snprintf(text,sizeof(text),"Extra shots deal %u%% of normal damage.",skill.damagePct);
            p.label(880,490,524,17,text,gold,.5f);
        }
        p.button(choose,active?"Refund 1 point":free?"Evolve for 1 point":"No points available",active||free,active?gold:cyan);
        p.label(874,599,536,17,active?"Evolved   /   Refund any time":"This does not teach the base skill.",silver,.5f);
        if(pressed&&p.hit(choose)&&(active||free))action=int(index)+1;
    }else{
        p.label(877,353,530,21,ready?"No eligible skills":"Waiting for your character",silver,.5f);
    }
    p.line(32,657,1438,657,brass);
    constexpr unsigned sources=std::size(Evolution::pointBits);
    std::snprintf(text,sizeof(text),"Uberboss Essences    %u / %u",earned,sources);
    p.label(40,686,450,22,text,gold);
    p.label(40,716,1006,18,"Defeat all three Council members for one shared Essence. Claim it from your backpack.",silver);
    p.line(132,753,996,753,brass);
    for(unsigned i=0;i<sources;++i){
        const bool owned=(earnedMask&Evolution::pointBits[i])!=0;
        const float x=132+216.f*i;
        p.fill({x-13,743,26,20},ink);
        p.diamond(x,753,10,owned?gold:brass,1.7f);
        if(owned)p.star(x,753,6,gold);
        p.label(x-108,785,216,18,Evolution::bosses[i],owned?gold:silver,.5f);
    }
    const bool canClaim=ready&&earned<sources;
    p.button(claim,earned==sources?"All claimed":"Claim All",canClaim,gold);
    if(pressed&&canClaim&&p.hit(claim))action=31;
    p.label(1106,786,314,16,testPoints?"Saved to normal progress":"Once per encounter per character",faded,.5f);
    p.line(32,809,1438,809,rule);
    const bool feedback=status&&*status;
    p.label(38,836,1394,18,feedback?status:"Skill upgrades use the original skill. Bonus shots use 1/3 of character level, rounded up. Frozen Galaxy uses Frozen Orb level.",
            feedback?gold:faded,.5f);
    return action;
}
}
