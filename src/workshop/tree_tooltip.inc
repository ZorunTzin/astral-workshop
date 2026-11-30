// Layered Astral stats have no native per-layer description. Read the hovered
// Sigil itself, including backpack Sigils, never the equipped player's totals.
std::string treeBonusLines(const std::array<int,7>& values){
    std::string text;
    const char* names[]={"Cooldown Recovery Rate","Trap Damage","Bleed Damage","Bleed Duration","","Melee Splash Damage","Melee Splash Radius"};
    for(unsigned i=0;i<values.size();++i){
        if(i==4||values[i]<=0)continue;
        char line[120];
        if(i==6)std::snprintf(line,sizeof(line),"+%.1f yards %s",values[i]*0.5,names[i]);
        else std::snprintf(line,sizeof(line),"+%d%% %s",values[i],names[i]);
        if(!text.empty())text+='\n';
        text+="\xee\x81\xbe" "3";text+=line;
    }
    if(!text.empty())text+="\xee\x81\xbe" "0";
    return text;
}
void __cdecl treeTooltip(const PluginContext* ctx,SharedEvents::ItemTooltipEvent* event,void*) noexcept {
    if(!event||!event->text||!event->capacity||!items||!readItemStat)return;
    Items::ItemInfo info{.structSize=Items::ItemInfoSize};
    if(items->getItemInfo(ctx,event->item,&info)!=Items::Result::Success||info.code!=Items::MakeItemCode("Wsig"))return;
    auto core=reinterpret_cast<unsigned char*>(GetModuleHandleW(L"D2RCore.dll"));if(!core)return;
    const unsigned char guard[]={0x44,0x89,0xf9,0x31,0xd2,0xff,0x15,0x94,0x34,0x2e,0x00};
    if(std::memcmp(core+0x41d309,guard,sizeof(guard)))return;
    auto lookup=*reinterpret_cast<void*(__fastcall**)(unsigned,unsigned)>(core+0x7007a8);if(!lookup)return;
    auto unit=static_cast<unsigned*>(lookup(info.runtimeId,4));
    if(!unit||unit[0]!=4||unit[1]!=info.classId||unit[2]!=info.runtimeId)return;
    std::array<int,7> values{};for(unsigned i=0;i<values.size();++i)values[i]=readItemStat(unit,251,i);
    auto text=treeBonusLines(values);if(text.empty()||text.size()>=event->capacity)return;
    std::memcpy(event->text,text.c_str(),text.size()+1);event->length=unsigned(text.size());
}
