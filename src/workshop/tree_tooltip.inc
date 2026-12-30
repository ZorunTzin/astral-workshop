// Layered Astral stats have no native per-layer description. Read the hovered
// Sigil itself, including backpack Sigils, never the equipped player's totals.
std::string treeBonusLines(const std::array<int,7>& values,const std::array<int,4>& ailments={}){
    std::string text;
    const char* names[]={"Cooldown Recovery Rate","Trap Damage","Bleed Damage","Bleed Duration","","Melee Splash Damage","Melee Splash Radius"};
    auto append=[&](int amount,const char* label,bool yards=false,bool spells=false){
        if(amount<=0)return;
        char line[120];
        if(yards)std::snprintf(line,sizeof(line),"+%.1f yards %s",amount*0.5,label);
        else std::snprintf(line,sizeof(line),"+%d%% %s%s",amount,label,spells?" with Spells":"");
        if(!text.empty())text+='\n';
        text+="\xee\x81\xbe" "3";text+=line;
    };
    for(unsigned i=0;i<values.size();++i){
        if(i!=4)append(values[i],names[i],i==6);
    }
    for(unsigned i=0;i<std::size(AilmentStats::labels);++i)
        append(AilmentStats::value(i,ailments[i/2]),AilmentStats::labels[i],false,i<6);
    if(!text.empty())text+="\xee\x81\xbe" "0";
    return text;
}
void __cdecl treeTooltip(const PluginContext* ctx,SharedEvents::ItemTooltipEvent* event,void*) noexcept {
    if(!event||!event->text||!event->capacity||!items||!items->getItemInfo)return;
    Items::ItemInfo info{.structSize=Items::ItemInfoSize};
    if(items->getItemInfo(ctx,event->item,&info)!=Items::Result::Success||info.code!=Items::MakeItemCode("Wsig"))return;
    std::array<int,16> layers{};
    bool found=false;
    // ItemDetails contains individual list entries. The same layer can
    // appear more than once. Ignore allocation masks and unrelated stats.
    auto relevant=[](unsigned layer){
        if(layer<7)return layer!=4;
        for(int k:AilmentStats::layers)if(layer==unsigned(k))return true;
        return false;
    };
    if(HasItemServiceField(items,ItemServiceDetailsFieldEnd)&&items->getItemDetails){
        Items::ItemDetails details{.structSize=Items::ItemDetailsSize};
        std::array<Items::ItemStatValue,256> stats{};
        if(items->getItemDetails(ctx,event->item,&details,stats.data(),unsigned(stats.size()))==Items::Result::Success&&details.statCount<=stats.size()){
            for(unsigned i=0;i<details.statCount;++i){
                auto& s=stats[i];
                if(s.statId!=AilmentStats::stat||!relevant(s.layer)||s.value<=0||s.value>65535)continue;
                layers[s.layer]+=s.value;
                found=true;
            }
        }
    }
    if(!found){
        if(!WorkshopPlayer::Find||!readItemStat)return;
        auto unit=static_cast<unsigned*>(WorkshopPlayer::Find(info.runtimeId,4));
        if(!unit||unit[0]!=4||unit[1]!=info.classId||unit[2]!=info.runtimeId)return;
        for(unsigned i=0;i<layers.size();++i)if(relevant(i))layers[i]=readItemStat(unit,AilmentStats::stat,i);
    }
    std::array<int,7> values{};
    std::copy_n(layers.begin(),values.size(),values.begin());
    std::array<int,4> ailments{};
    for(unsigned i=0;i<ailments.size();++i)
        ailments[i]=layers[AilmentStats::layers[i]];
    auto text=treeBonusLines(values,ailments);if(text.empty()||text.size()>=event->capacity)return;
    std::memcpy(event->text,text.c_str(),text.size()+1);event->length=unsigned(text.size());
}
