// Standalone progression for the second F9 tab. The combat plugin reads only
// published choices; neither item handles nor character names cross that ABI.
#include <type_traits>
#include "evolution_catalog.h"
#include "evolution_view.inc"
namespace SkillTree {
constexpr unsigned invalid=Lifecycle::InvalidUnitId;
struct Plan {unsigned earned=0,active=0,defeated=Evolution::requiredKills(earned);};
struct Record {
    unsigned magic=0x324f5645,cls=invalid,earned=0;
    unsigned ids[6]{}; // Stable native IDs, independent of sorting and locale.
    unsigned defeated=0; // A transferred Essence is insufficient without the kill.
};
static_assert(offsetof(Record,defeated)==36 && sizeof(Record)==40);
struct NewCharacter {unsigned player=invalid,cls=invalid;};
NewCharacter fresh;
// Keep the bytes as read, including the legacy file format. A delayed
// victory retry must not replace a save made since this character was loaded.
template<class T> struct FileState {T raw{};std::size_t bytes=0;};
using Snapshot=FileState<Record>;
// Only the opt-in local build persists a separate preset. Never put test
// choices in Record, even when a real boss victory/claim saves mid-test.
struct TestChoices {unsigned magic=0x31545645,cls=invalid,ids[30]{};};
static_assert(EvolutionView::testPoints<=std::size(TestChoices{}.ids));
struct Progress {
    unsigned player=invalid,cls=invalid;
    std::string key;
    Plan plan;
    bool valid=false;
    Snapshot disk{};
    FileState<TestChoices> testDisk{};
    unsigned testActive=0;
};
std::mutex guard;
Progress progress{};
std::atomic<unsigned> publishedClass{invalid},claimed{};
std::atomic<std::uint64_t> published{std::uint64_t(invalid)<<32};
std::atomic<const char*> notice{""};
std::atomic<bool> adjustedChoices{false};
std::atomic<int> action{-1};
std::atomic<bool> second{false},busy{false},unsavedWin{false};
std::uintptr_t claimSerial=0;
Panels::RegistrationHandle evolutionPanel{};
bool installed=false;
unsigned query(unsigned player,unsigned skill) noexcept {
    const auto value=published.load();
    if((value>>32)==invalid)return 0;
    if(player==invalid&&skill==~0u)return claimed.load();
    if((value>>32)!=player||!unsigned(value))return 0;
    return (unsigned(value)&Evolution::slot(publishedClass.load(),skill))!=0;
}
void publish(){
    if(!progress.valid){
        published=std::uint64_t(invalid)<<32;
        publishedClass=invalid;claimed=0;
        return;
    }
    publishedClass=progress.cls;
    claimed=progress.plan.earned;
    published=(std::uint64_t(progress.player)<<32)|
        (EvolutionView::testPoints?progress.testActive:progress.plan.active);
}
bool valid(unsigned cls,Plan p){
    if(cls>=std::size(Evolution::classes)||p.defeated>Evolution::allBosses||
       p.earned!=Evolution::points(p.earned)||(Evolution::requiredKills(p.earned)&~p.defeated)||
       std::popcount(p.active)>std::popcount(p.earned))return false;
    return !p.active || Evolution::at(cls,31u-std::countl_zero(p.active));
}
template<class T> bool decodeSkills(const T& r,unsigned cls,unsigned& active){
    if(r.magic!=T{}.magic||r.cls!=cls)return false;
    unsigned mask=0;
    for(auto id:r.ids)if(id){
        const unsigned bit=Evolution::slot(cls,id);
        if(!bit||(bit&mask))return false;
        mask|=bit;
    }
    active=mask;return true;
}
bool overBudget(const Record& r){
    return std::count_if(std::begin(r.ids),std::end(r.ids),[](unsigned id){return id!=0;})>
           std::popcount(Evolution::points(r.earned));
}
bool decode(const Record& r,unsigned cls,Plan& out){
    // Validate the entire old save, including IDs beyond the new budget.
    // A previous claim is honored even on a partial Council victory. New
    // claims still need all three kills, so keep incomplete kill masks intact.
    Plan p{Evolution::points(r.earned),0,r.defeated};
    if(cls>=std::size(Evolution::classes)||r.defeated>Evolution::allBosses||(r.earned&~r.defeated)||
       !decodeSkills(r,cls,p.active)||std::popcount(p.active)>std::popcount(r.earned))return false;
    p.defeated|=Evolution::requiredKills(p.earned);
    if(overBudget(r)){
        int left=std::popcount(p.earned);
        p.active=0;
        for(auto id:r.ids)if(id&&left>0){
            p.active|=Evolution::slot(cls,id);
            --left;
        }
    }
    if(!valid(cls,p))return false;
    out=p;return true;
}
template<class T> bool encodeSkills(unsigned cls,unsigned mask,T& out){
    unsigned n=0;
    for(;mask;mask&=mask-1){
        const auto* skill=Evolution::at(cls,std::countr_zero(mask));
        if(!skill||n>=std::size(out.ids))return false;
        out.ids[n++]=skill->id;
    }
    out.cls=cls;return true;
}
bool encode(unsigned cls,Plan p,Record& out){
    if(!valid(cls,p))return false;
    out={};out.earned=p.earned;out.defeated=p.defeated;
    return encodeSkills(cls,p.active,out);
}
auto path(){return ledger/("evolution-"+progress.key);}
auto testPath(){return ledger/("test-evolution-"+progress.key);}
template<class T> bool readSnapshot(const std::filesystem::path& file,FileState<T>& disk){
    disk={};
    std::error_code ec;
    if(!std::filesystem::exists(file,ec))return !ec;
    std::ifstream in(file,std::ios::binary|std::ios::ate);
    const auto bytes=in.tellg();
    const bool legacy=std::is_same_v<T,Record>&&bytes==std::streamoff(offsetof(Record,defeated));
    if(bytes!=std::streamoff(sizeof(T))&&!legacy)return false;
    disk.bytes=static_cast<std::size_t>(bytes);
    return in.seekg(0)&&in.read(reinterpret_cast<char*>(&disk.raw),disk.bytes)&&in.peek()==EOF;
}
template<class T> bool storeSnapshot(const std::filesystem::path& dest,FileState<T>& disk,const T& r){
    auto tmp=dest;tmp+=L".tmp";
    // Serialize the check and atomic replacement across local game instances.
    // The OS releases the per-character lock even if the game exits abruptly.
    auto lockPath=dest;lockPath+=L".lock";
    struct Lock {HANDLE h;~Lock(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}};
    Lock lock{CreateFileW(lockPath.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
        FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr)};
    if(lock.h==INVALID_HANDLE_VALUE)return false;
    FileState<T> current{};
    if(!readSnapshot(dest,current)||current.bytes!=disk.bytes||
       std::memcmp(&current.raw,&disk.raw,current.bytes))return false;
    std::ofstream output(tmp,std::ios::binary|std::ios::trunc);
    output.write(reinterpret_cast<const char*>(&r),sizeof(r));output.close();
    if(!output)return false;
    if constexpr(std::is_same_v<T,Record>){
        // No writes on load. Preserve the exact old file, including its
        // original size and allocation order, before the first replacement.
        if(disk.bytes&&overBudget(disk.raw)){
            auto backup=dest;
            backup+=L".before-council-"+std::to_wstring(GetTickCount64());
            if(!CopyFileW(dest.c_str(),backup.c_str(),TRUE))return false;
        }
    }
    if(!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return false;
    disk={r,sizeof(r)};return true;
}
bool save(Plan candidate){
    Record r{};
    if(!progress.valid||!encode(progress.cls,candidate,r)||!storeSnapshot(path(),progress.disk,r))return false;
    progress.plan=candidate;unsavedWin=false;publish();return true;
}
void clear(){
    progress={};publish();notice="";adjustedChoices=false;action=-1;
    ++claimSerial;busy=false;unsavedWin=false;
}
bool archivePrevious(const std::filesystem::path& file){
    std::error_code ec;
    if(!std::filesystem::exists(file,ec))return !ec;
    auto archive=file;
    archive+=L".previous-"+std::to_wstring(GetTickCount64());
    return MoveFileExW(file.c_str(),archive.c_str(),MOVEFILE_WRITE_THROUGH)!=0;
}
void load(unsigned player,unsigned cls,const std::string& key){
    if(progress.valid&&progress.player==player&&progress.cls==cls&&progress.key==key)return;
    clear();
    if(player==invalid||cls>=std::size(Evolution::classes)||key.empty())return;
    progress={player,cls,key};
    if(fresh.player==player&&fresh.cls==cls){
        // Creation precedes the first save. Wait for LocalPlayerReady to
        // resolve the actual name; never reset on an ordinary session change.
        if((EvolutionView::testPoints&&!archivePrevious(testPath()))||!archivePrevious(path())){
            notice="Cannot archive previous character. Progress protected.";return;
        }
        fresh={};
    }else if(!readSnapshot(path(),progress.disk)){
        notice="Could not read evolution data. File preserved.";return;
    }else if(progress.disk.bytes){
        Record r=progress.disk.raw;
        if(progress.disk.bytes==offsetof(Record,defeated)){
            if(r.magic!=0x314f5645){notice="Could not read evolution data. File preserved.";return;}
            r.magic=Record{}.magic;r.defeated=r.earned;
        }
        if(!decode(r,cls,progress.plan)){
            notice="Could not read evolution data. File preserved.";return;
        }
        adjustedChoices=overBudget(r);
    }
    if constexpr(EvolutionView::testPoints!=0){
        progress.testActive=progress.plan.active;
        if(!readSnapshot(testPath(),progress.testDisk)||
           (progress.testDisk.bytes&&!decodeSkills(progress.testDisk.raw,cls,progress.testActive))){
            progress.testDisk={}; // A later toggle must not overwrite an invalid file.
            notice="Could not read test choices. File preserved.";
        }
    }
    progress.valid=true;publish();
}
void __cdecl onCreated(const PluginContext*,const Lifecycle::CharacterCreatedEvent* e,void*) noexcept {
    if(!Lifecycle::HasCharacterCreatedEventField(e,Lifecycle::CharacterCreatedEventRequiredSize)||
       e->playerId==invalid||e->classId>=std::size(Evolution::classes))return;
    std::lock_guard lock(guard);
    fresh={e->playerId,e->classId};
}
void sync(){
    if(!installed)return;
    const auto key=characterKey();
    auto* player=static_cast<unsigned*>(localPlayerUnit());
    std::lock_guard lock(guard);
    load(WorkshopPlayer::Id.load(),player?player[1]:invalid,key);
}
void __cdecl onPlayer(const PluginContext*,const Lifecycle::GameplayEvent* e,void*) noexcept {
    if(!e)return;
    try{
        {
            std::lock_guard lock(guard);
            // Last chance after a temporary write failure. No player or
            // inventory access is valid here. Always clear stale callbacks.
            if(e->kind==Lifecycle::GameplayEventKind::GameLeft&&unsavedWin&&progress.valid){
                try{save(progress.plan);}catch(...){}
            }
            clear();
            if(e->kind==Lifecycle::GameplayEventKind::GameLeft||
               (e->kind==Lifecycle::GameplayEventKind::LocalPlayerReady&&fresh.player!=e->playerId))fresh={};
        }
        if(e->kind==Lifecycle::GameplayEventKind::LocalPlayerReady)sync();
        else {second=false;treeVisible=false;pendingNode=-1;}
    }catch(...){notice="Unable to load evolution data.";}
}
// Called once from the event's guarded victory drop, including mercenary kills.
// An unclaimed win survives an exit and still allows another pickup on a retry.
void victory(unsigned player,unsigned boss) noexcept {
    if(player==invalid||boss>=6)return;
    try{
        std::lock_guard lock(guard);
        if(!progress.valid||player!=progress.player||player!=WorkshopPlayer::Id.load())return;
        Plan p=progress.plan;
        const bool retry=unsavedWin.load();
        if((p.defeated&(1u<<boss))&&!retry)return;
        p.defeated|=1u<<boss;
        if(save(p)){
            if(retry)notice="Boss victory saved.";
        }else{
            // Keep the win for this session. A successful claim persists both.
            progress.plan=p;unsavedWin=true;
            notice="Win not saved. Claim your Essence before leaving.";
        }
    }catch(...){notice="Cannot save boss victory.";}
}
using Proofs=std::array<ItemHandle,6>;
constexpr unsigned proofCode(unsigned i){return Items::MakeItemCode('e','v',char('1'+i));}
Inventory::IterationAction inspectProof(const PluginContext*,const Items::ItemInfo* item,void* raw) noexcept {
    if(item&&item->container==Items::ItemContainer::Inventory){
        auto& found=*static_cast<Proofs*>(raw);
        for(unsigned i=0;i<found.size();++i)
            if(!found[i]&&item->code==proofCode(i))found[i]=item->handle;
    }
    return Inventory::IterationAction::Continue;
}
const char* redeem(const PluginContext* ctx,PlayerHandle player){
    if(!progress.valid||!player||!items->destroyItem||!items->getItemInfo)return "Character unavailable.";
    if(progress.plan.earned==Evolution::allPoints)return "All four points have already been claimed.";
    Inventory::ItemFilter filter{.structSize=Inventory::ItemFilterSize,
        .containerMask=Items::ContainerBit(Items::ItemContainer::Inventory)};
    Proofs found{};
    if(inventory->forEachInventoryItem(ctx,player,&filter,inspectProof,&found)!=Inventory::Result::Success)
        return "Cannot read your backpack.";
    unsigned count=0;
    bool missingWin=false;
    for(unsigned i=0;i<found.size();++i){
        const auto h=found[i];
        const unsigned point=Evolution::points(1u<<i);
        if(!h||(progress.plan.earned&point))continue;
        if(Evolution::requiredKills(point)&~progress.plan.defeated){missingWin=true;continue;}
        Items::ItemInfo info{.structSize=Items::ItemInfoSize};
        if(items->getItemInfo(ctx,h,&info)!=Items::Result::Success||info.handle!=h||
            info.code!=proofCode(i)||info.container!=Items::ItemContainer::Inventory||info.socketedItemCount)
            return "Inventory changed. Try Claim All again.";
        const Plan old=progress.plan;
        // Never destroy an Essence before the point is durably recorded.
        // Each encounter commits independently. Never consume a second Council Essence.
        if(!save({old.earned|point,old.active,old.defeated}))return "Save failed. Remaining Essences kept.";
        if(items->destroyItem(ctx,player,h,Items::SocketedItemPolicy::RejectIfNotEmpty)!=Items::Result::Success){
            if(!save(old))return "Point saved. Duplicate still in backpack.";
            return "Cannot consume this Essence. Try again.";
        }
        ++count;
    }
    if(missingWin)return count?"Points claimed. Complete the other encounters on this character first.":
        "Complete the matching encounter on this character first. Essence kept.";
    return !count?"No new Essences in your backpack.":count==1?"One evolution point claimed.":"Evolution points claimed.";
}
struct ClaimJob {PlayerHandle handle{};unsigned player=invalid;std::string key;};
ClaimJob claimJob;
void __cdecl claim(const PluginContext* ctx,void* serial) noexcept {
    std::lock_guard lock(guard);
    if(!busy||reinterpret_cast<std::uintptr_t>(serial)!=claimSerial)return;
    try{
        if(progress.valid&&claimJob.player==progress.player&&progress.player==WorkshopPlayer::Id.load()&&
           claimJob.key==progress.key&&claimJob.handle)
            notice=redeem(ctx,claimJob.handle);
    }catch(...){notice="Cannot save your progression.";}
    busy=false;
}
const char* toggle(unsigned index){
    if(!progress.valid||!Evolution::at(progress.cls,index))return "Invalid skill.";
    if constexpr(EvolutionView::testPoints!=0){
        const unsigned mask=progress.testActive^(1u<<index);
        if(std::popcount(mask)>EvolutionView::testPoints)return "No test points available.";
        TestChoices choices{};
        if(!encodeSkills(progress.cls,mask,choices)||!storeSnapshot(testPath(),progress.testDisk,choices))
            return "Could not save test choices. No changes made.";
        progress.testActive=mask;publish();
        return (mask&(1u<<index))?"Test evolution active.":"Test point refunded.";
    }
    Plan next=progress.plan;
    next.active^=1u<<index;
    if(!valid(progress.cls,next))return "Defeat an Uberboss and claim its Essence to earn a point.";
    if(!save(next))return "Save failed. No changes made.";
    return (next.active&(1u<<index))?"Evolution active.":"Evolution refunded.";
}
void transact(const PluginContext* ctx,int command) noexcept {
    if(command<1||command>31||busy)return;
    try{
        const auto who=characterKey();
        std::uintptr_t serial{};
        {
            std::lock_guard lock(guard);
            if(!progress.valid||progress.player!=WorkshopPlayer::Id.load()||progress.key!=who)return;
            if(command!=31){notice=toggle(unsigned(command-1));return;}
            PlayerHandle local{};
            if(inventory->getLocalPlayer(ctx,&local)!=Inventory::Result::Success||!local){notice="Character unavailable.";return;}
            claimJob={local,progress.player,who};serial=++claimSerial;busy=true;notice="Checking your backpack...";
        }
        if(threads->runOnGameThread(ctx,claim,reinterpret_cast<void*>(serial))!=Threads::Result::Success){busy=false;notice="Could not check your backpack.";}
    }catch(...){busy=false;notice="Evolution update failed.";}
}
}
