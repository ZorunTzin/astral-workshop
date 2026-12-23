// The new page uses a separate surface: no Atlas buttons, node hover
// tooltips or point allocations are hit underneath the custom overlay.
#include "evolution_state.inc"
namespace SkillTree {
bool install(const PluginContext* ctx,const ResourceService* resources){
    constexpr static char content[]=R"json({"type":"Panel","name":"astral-workshop/Evolution","fields":{"anchor":{"x":0.5,"y":0.5},"priority":8500},"children":[{"type":"ButtonWidget","name":"Surface","fields":{"rect":{"x":-1810,"y":-1010},"filename":"Workshop\\unified","pressedFrame":0,"hoveredFrame":0,"disabledFrame":0,"onClickMessage":"PanelManager:ClosePanel:WorkshopSurface"}}]})json";
    Resources::ResourceRegistration res{.structSize=Resources::ResourceRegistrationSize,
        .path="data/global/ui/layouts/astral-workshop/Evolutionhd.json",.bytes=content,.byteCount=sizeof(content)-1};
    Resources::RegistrationHandle resource{};
    Panels::PanelRegistration reg{.structSize=Panels::PanelRegistrationSize,.flags=Panels::PanelFlags::CloseOnEscape,.localId="Evolution"};
    if(resources->registerResource(ctx,&res,&resource)!=Resources::Result::Success||
       panels->registerPanel(ctx,&reg,&evolutionPanel)!=Panels::Result::Success)return false;
    const LifecycleService* life{};
    if(ctx->QueryService(&life)!=ServiceQueryResult::Success)return false;
    using K=Lifecycle::GameplayEventKind;
    for(auto kind:{K::GameJoined,K::GameLeft,K::LocalPlayerReady}){
        Lifecycle::GameplayEventListener event{.structSize=Lifecycle::GameplayEventListenerSize,.kind=kind,.callback=onPlayer};
        Lifecycle::ListenerHandle handle{};
        if(life->registerGameplayEventListener(ctx,&event,&handle)!=Lifecycle::Result::Success)return false;
    }
    if(HasLifecycleServiceField(life,LifecycleServiceCharacterCreatedFieldEnd)&&life->registerCharacterCreatedListener){
        Lifecycle::CharacterCreatedListener creation{.structSize=Lifecycle::CharacterCreatedListenerSize,.callback=onCreated};
        Lifecycle::ListenerHandle handle{};
        if(life->registerCharacterCreatedListener(ctx,&creation,&handle)!=Lifecycle::Result::Success)
            ctx->LogWarn("Skill Evolution: character creation notification unavailable.");
    }else ctx->LogWarn("Skill Evolution: this loader cannot detect reused character names.");
    installed=true;
    return true;
}
auto current(){return second.load()?evolutionPanel:panel;}
void switchTab(const PluginContext* ctx){
    const bool toEvolution=!second;
    if(!installed||panels->closePanel(ctx,current())!=Panels::Result::Success)return;
    pendingNode=-1;action=-1;second=toEvolution;
    if(panels->openPanel(ctx,current())!=Panels::Result::Success){
        second=!toEvolution;
        treeVisible=panels->openPanel(ctx,current())==Panels::Result::Success;
    }
    if(second&&!busy&&publishedClass!=invalid)notice=unsavedWin?"Win not saved. Claim your Essence before leaving.":
        adjustedChoices.exchange(false)?"The Council now grants one point. Extra choices were disabled in reverse save order. Reassign points for free.":"";
    if(!second){visualReady=false;initialRefreshes=4;}
}
void render(const PluginContext* ctx,const Overlay::Frame* f,float x,float y,bool click,bool page){
    if(!installed)return;
    const int selected=EvolutionView::draw(ctx,f,x,y,click,GetTickCount64(),page,
        publishedClass.load(),claimed.load(),unsigned(published.load()),notice.load());
    if(selected>=0)action=selected;
}
}
