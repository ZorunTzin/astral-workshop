void __cdecl trialSealTooltip(const PluginContext* ctx,SharedEvents::ItemTooltipEvent* e,void*) noexcept {
 if(!e||!e->text||!e->capacity||!items||!readItemStat)return;
 Items::ItemInfo info{.structSize=Items::ItemInfoSize};if(items->getItemInfo(ctx,e->item,&info)!=Items::Result::Success)return;
 int stage=0;for(int i=1;i<=5;++i){char code[4]={'W','a',char('0'+i),0};if(info.code==Items::MakeItemCode(code))stage=i;}if(!stage)return;
 auto lookup=WorkshopPlayer::Find;if(!lookup)return;
 auto* u=static_cast<unsigned*>(lookup(info.runtimeId,4));if(!u||u[0]!=4||u[1]!=info.classId||u[2]!=info.runtimeId)return;
 TrialCraft::Seal seal;for(int i=0;i<TrialCraft::FieldCount;++i)seal.fields[i]=readItemStat(u,TrialCraft::FirstStat+i,0);if(!seal.valid())return;
 std::string text=TrialCraft::tooltip(seal,stage,(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0);
 if(text.size()>=e->capacity)return;std::memcpy(e->text,text.c_str(),text.size()+1);e->length=unsigned(text.size());
}
