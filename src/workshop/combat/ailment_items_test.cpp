#define NOMINMAX
#include <windows.h>
#include <D2RLPlugin/api.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

namespace PoeMythicals { const D2RL::ItemService* Items=nullptr; }
namespace WorkshopPlayer { void* (*Find)(unsigned,unsigned)=nullptr; }
namespace Ramp { int (*GetUnit)(void*,int,int)=nullptr; }
namespace SC2Items {
constexpr int FrostmourneLayer=14;
std::string GoldLines(const std::string& text){return text;}
}
#include "../sc2_leagues/throne_tooltip.h"

using namespace D2RL;
static Items::ItemInfo info{};
static std::array<Items::ItemStatValue,8> stats{};
static unsigned reads=0;
static std::string tooltip(unsigned capacity=1024){
    char text[1024]{};
    SharedEvents::ItemTooltipEvent e{};
    e.text=text;e.capacity=capacity;
    ThroneTooltip::Tooltip(nullptr,&e,nullptr);
    assert(e.length==std::strlen(text)&&e.length<capacity);
    return text;
}

int main(){
    ItemService service{};
    service.serviceSize=sizeof(service);
    service.serviceVersion=ItemService::AbiVersion;
    service.getItemInfo=[](const PluginContext*,ItemHandle,Items::ItemInfo* out) noexcept {
        *out=info;return Items::Result::Success;
    };
    service.getItemDetails=[](const PluginContext*,ItemHandle,Items::ItemDetails* out,
                              Items::ItemStatValue* dest,unsigned count) noexcept {
        ++reads;assert(count>=stats.size());
        std::copy(stats.begin(),stats.end(),dest);
        out->statCount=unsigned(stats.size());return Items::Result::Success;
    };
    PoeMythicals::Items=&service;
    info.stateFlags=Items::ItemStateIdentified;
    info.quality=Items::Quality::Unique;
    info.code=Items::MakeItemCode("bst");
    assert(tooltip().empty()); // Older roll, no synthetic bonus.
    stats[0]={251,7,4,0};
    stats[1]={251,7,3*256,0};
    stats[2]={251,8,2+256*7,0};
    stats[3]={251,11,3+256*4,0};
    stats[4]={251,12,12+256*10,0};
    stats[5]={251,9,4095,0};
    stats[6]={999,7,255,0};
    stats[7]={251,16,30,0};
    reads=0;
    const auto text=tooltip();
    assert(reads==1);
    const int expected[]={4,3,2,7,3,4,12,10};
    for(unsigned i=0;i<8;++i){
        const auto label="+"+std::to_string(expected[i])+"% "+AilmentStats::labels[i];
        assert(text.find(label+(i<6?" with Spells":""))!=std::string::npos);
    }
    assert(tooltip(unsigned(text.size())).empty());
    info.quality=Items::Quality::Set;
    assert(tooltip()==text);
    info.stateFlags=0;
    assert(tooltip().empty());
    info.stateFlags=Items::ItemStateIdentified;
    info.quality=Items::Quality::Unique;
    info.code=Items::MakeItemCode("Wsig");
    assert(tooltip().empty());
    info.code=Items::MakeItemCode("cm1");
    info.qualityRecordId=1584;
    stats[0]={251,15,9,0};
    assert(tooltip()=="Congratulations!\n9% Total Damage Reduction");
    service.getItemDetails=nullptr;
    static unsigned item[]{4,42,18};
    WorkshopPlayer::Find=[](unsigned,unsigned)->void*{return item;};
    Ramp::GetUnit=[](void*,int stat,int layer){return stat==251&&layer==11?4*256:0;};
    info.code=Items::MakeItemCode("fld");info.runtimeId=18;info.classId=42;
    assert(tooltip().find("+4% Chance to Fracture with Spells")!=std::string::npos);
    ++info.runtimeId;assert(tooltip().empty());
    puts("PASS spell ailment item tooltips, legacy items, shared layers, fallback, Crown and Sigil.");
}
