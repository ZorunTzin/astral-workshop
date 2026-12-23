#include "passives.cpp"
#include <cassert>
namespace {
Panels::RegistrationHandle shown{};
bool reject=false;
Panels::Result __cdecl show(const PluginContext*,Panels::RegistrationHandle h) noexcept {
    if(reject&&h==2)return Panels::Result::InvalidArgument;
    assert(!shown);shown=h;return Panels::Result::Success;
}
Panels::Result __cdecl hide(const PluginContext*,Panels::RegistrationHandle h) noexcept {
    assert(shown==h);shown=0;return Panels::Result::Success;
}
}
int main(){
    using namespace SkillTree;
    PanelService mock{};mock.openPanel=show;mock.closePanel=hide;
    panels=&mock;
    shown=panel=1;evolutionPanel=2;installed=true;treeVisible=true;
    pendingNode=10;
    switchTab(nullptr);
    assert(shown==2&&second&&pendingNode==-1);
    switchTab(nullptr);
    assert(shown==1&&!second&&initialRefreshes==4);
    reject=true;switchTab(nullptr);assert(shown==1&&!second&&treeVisible);
    for(auto n:visualNodes)if(n.r>0)for(auto tab:EvolutionView::tabs)
        assert(n.y-n.r>tab.y+tab.h||n.x+n.r<tab.x||n.x-n.r>tab.x+tab.w);
    for(auto& row:Evolution::skills){
        auto slot=Evolution::slot(row.cls,row.id);
        assert(slot&&std::has_single_bit(slot));
        assert(Evolution::at(row.cls,std::countr_zero(slot))==&row);
        for(unsigned cls=0;cls<8;++cls)
            if(cls!=row.cls)assert(!Evolution::slot(cls,row.id));
        progress={40,row.cls,"mock",{1u,slot},true};publish();
        assert(WorkshopEvolutionV1(40,row.id)==1&&WorkshopEvolutionV1(41,row.id)==0);
        assert(WorkshopEvolutionV1(~0u,~0u)==1);
    }
    clear();assert(WorkshopEvolutionV1(~0u,~0u)==0);
    successPanel=3;failurePanel=4;reject=false;
    mock.getPanelInfo=[](const PluginContext*,Panels::RegistrationHandle h,Panels::PanelInfo* s)noexcept{
        s->presentationState=shown==h?Panels::PresentationState::Open:Panels::PresentationState::Closed;
        return Panels::Result::Success;
    };
    for(bool ok:{false,true}){
        shown=panel;treeVisible=true;
        switchTab(nullptr);assert(shown==2&&second);
        action=31;pendingNode=2;
        (ok?showSuccess:showFailure)(nullptr,nullptr);
        assert(!treeVisible&&!second&&pendingNode==-1&&action==-1&&shown==(ok?3:4));
        tickTree(nullptr,nullptr);assert(!treeVisible);
    }
    puts("PASS Evolution tab page switching, failed open, node layout and all class filters");
}
