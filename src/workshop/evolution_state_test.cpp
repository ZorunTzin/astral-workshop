// Real Atlas persistence, game-thread claim callback and published combat ABI.
// The mock owns copied ItemInfo records only. No engine or save file is opened.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "passives.cpp"
#include <cassert>
#include <iterator>

namespace EvolutionTests {
namespace S=SkillTree;
namespace fs=std::filesystem;
using Container=Items::ItemContainer;
constexpr PlayerHandle owner=0x100000037ull;
constexpr unsigned player=41, sorc=1, orb=64;
constexpr char ada[]="1-416461", ben[]="1-42656e", amazon[]="0-416461";
constexpr unsigned orbBit=Evolution::slot(sorc,orb);
constexpr unsigned firstOther=orbBit==1?2u:1u;
static_assert(orbBit&&S::proofCode(0)==Items::MakeItemCode("ev1")&&S::proofCode(5)==Items::MakeItemCode("ev6"));
enum class Failure { None, Scan, Missing, OtherItem, OtherCode, Moved, Socketed, Destroy, Rollback };
struct Mock {
    std::vector<Items::ItemInfo> bag;
    Failure fail=Failure::None;
    ItemHandle problem=0;
    unsigned scans=0,attempts=0,destroyed=0;
    ItemHandle put(unsigned boss,Container where=Container::Inventory){
        Items::ItemInfo i{.structSize=Items::ItemInfoSize};
        i.handle=0x110000000ull+bag.size();i.code=boss<7?S::proofCode(boss):Items::MakeItemCode("r01");
        i.container=where;bag.push_back(i);return i.handle;
    }
    Items::ItemInfo* find(ItemHandle h){
        for(auto& i:bag)if(h&&i.handle==h)return &i;
        return nullptr;
    }
} mock;
fs::path pendingPath(){auto p=S::path();p+=L".tmp";return p;}
S::Plan persisted(){
    S::Record record{};S::Plan decoded{};
    std::ifstream in(S::path(),std::ios::binary);
    assert(in.read(reinterpret_cast<char*>(&record),sizeof(record))&&in.peek()==EOF);
    assert(S::decode(record,S::progress.cls,decoded));
    return decoded;
}
Inventory::Result __cdecl scanBag(const PluginContext* c,PlayerHandle p,const Inventory::ItemFilter* filter,
                                    Inventory::ItemCallback cb,void* context) noexcept {
    ++mock.scans;
    assert(filter&&filter->containerMask==Items::ContainerBit(Container::Inventory));
    if(p!=owner)return Inventory::Result::StaleHandle;
    if(mock.fail==Failure::Scan)return Inventory::Result::Unavailable;
    // Include non-inventory records deliberately to exercise inspectProof's own guard.
    for(auto i:mock.bag)if(i.handle)assert(cb(c,&i,context)==Inventory::IterationAction::Continue);
    return Inventory::Result::Success;
}
Items::Result __cdecl inspect(const PluginContext*,ItemHandle h,Items::ItemInfo* out) noexcept {
    assert(out&&out->structSize==Items::ItemInfoSize);
    const auto* i=mock.find(h);if(!i)return Items::Result::StaleHandle;
    *out=*i;
    if(h==mock.problem)switch(mock.fail){
        case Failure::Missing:return Items::Result::StaleHandle;
        case Failure::OtherItem:++out->handle;break;
        case Failure::OtherCode:out->code=Items::MakeItemCode("r01");break;
        case Failure::Moved:out->container=Container::Cube;break;
        case Failure::Socketed:out->socketedItemCount=1;break;
        default:break;
    }
    return Items::Result::Success;
}
Items::Result __cdecl consume(const PluginContext*,PlayerHandle p,ItemHandle h,Items::SocketedItemPolicy policy) noexcept {
    assert(p==owner&&policy==Items::SocketedItemPolicy::RejectIfNotEmpty);
    auto* item=mock.find(h);assert(item&&item->container==Container::Inventory);
    unsigned bit=0;
    for(unsigned i=0;i<7;++i)if(item->code==S::proofCode(i))bit=1u<<i;
    assert(bit&&(persisted().earned&Evolution::points(bit))); // Persistence must precede consumption.
    ++mock.attempts;
    if(h==mock.problem&&(mock.fail==Failure::Destroy||mock.fail==Failure::Rollback)){
        if(mock.fail==Failure::Rollback)assert(fs::create_directory(pendingPath()));
        return Items::Result::PolicyRejected;
    }
    item->handle=0;++mock.destroyed;
    return Items::Result::Success;
}
void check(unsigned earned,unsigned active=0){
    assert(S::progress.valid&&S::progress.plan.earned==earned&&S::progress.plan.active==active);
    assert(WorkshopEvolutionV1(S::invalid,~0u)==earned);
    for(auto& skill:Evolution::skills){
        bool expected=(Evolution::slot(S::progress.cls,skill.id)&active)!=0;
        assert(WorkshopEvolutionV1(S::progress.player,skill.id)==unsigned(expected));
        assert(!WorkshopEvolutionV1(S::progress.player+1,skill.id));
    }
}
void catalog(){
    namespace Org=WorkshopStash::Organizer;
    for(unsigned i=0;i<7;++i){
        unsigned n=0;
        for(auto& row:Org::BaseNames)if(Org::normalizedCode(row.key)==Org::normalizedCode(S::proofCode(i))){
            assert(row.width==1&&row.height==1&&row.sortGroup==3);
            assert(std::string(row.name).starts_with("Essence of "));++n;
        }
        assert(n==1);
    }
}
void records(){
    S::Plan p{};S::Record r{};
    for(unsigned cls=0;cls<std::size(Evolution::classes);++cls){
        unsigned n=0;
        while(const auto* skill=Evolution::at(cls,n)){
            assert(n<30&&skill->id&&Evolution::slot(cls,skill->id)==(1u<<n));
            assert(S::encode(cls,{32,1u<<n},r)&&r.ids[0]==skill->id);
            assert(S::decode(r,cls,p)&&p.active==(1u<<n)&&p.earned==32);
            ++n;
        }
        assert(n>=6&&S::valid(cls,{39,15})&&!S::valid(cls,{39,31})&&!S::valid(cls,{63,63}));
        assert(!S::encode(cls,{39,1u<<n},r)&&!S::encode(cls,{128,0},r));
    }
    assert(!S::valid(8,{0,0})&&!S::valid(sorc,{0,orbBit}));
    S::Record good{};assert(S::encode(sorc,{3,orbBit|firstOther},good));
    std::swap(good.ids[0],good.ids[1]);
    assert(S::decode(good,sorc,p)&&p.active==(orbBit|firstOther)); // ID order does not matter.
    assert(!S::decode(good,0,p));
    r=good;r.magic=0;assert(!S::decode(r,sorc,p));
    r=good;r.ids[1]=r.ids[0];assert(!S::decode(r,sorc,p));
    r=good;r.ids[0]=Evolution::at(0,0)->id;assert(!S::decode(r,sorc,p));
    r=good;r.ids[0]=0xffffffffu;assert(!S::decode(r,sorc,p));
    r=good;r.earned=1;assert(!S::decode(r,sorc,p));
}
void invalidFiles(){
    constexpr char key[]="1-436f72";
    const auto file=ledger/("evolution-"+std::string(key));
    S::Record r{};assert(S::encode(sorc,{1,orbBit},r));
    const std::string bytes(reinterpret_cast<const char*>(&r),sizeof(r));
    auto bad=bytes;bad[0]^=1;
    for(const auto& data:{std::string{},bytes.substr(0,bytes.size()-1),bytes.substr(0,36),bytes+"!",bad}){
        std::ofstream out(file,std::ios::binary|std::ios::trunc);
        out.write(data.data(),data.size());out.close();assert(out);
        S::clear();S::load(player,sorc,key);
        assert(!S::progress.valid&&!S::save({1,orbBit})&&!WorkshopEvolutionV1(player,orb));
        assert(!WorkshopEvolutionV1(S::invalid,~0u));
        S::redeem(nullptr,owner);assert(!mock.scans);
        std::ifstream in(file,std::ios::binary);
        const std::string readback((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data==readback);
    }
    S::load(player,sorc,"");assert(!S::progress.valid);
    S::load(S::invalid,sorc,key);assert(!S::progress.valid);
    S::load(player,8,key);assert(!S::progress.valid);
}
void progression(){
    S::load(player,sorc,ada);check(0);
    const auto idx=unsigned(std::countr_zero(orbBit));
    std::array<unsigned,6> others{};
    for(unsigned i=0;i<others.size();++i){
        others[i]=i+(i>=idx);
        assert(Evolution::at(sorc,others[i]));
    }
    S::toggle(idx);check(0);assert(!fs::exists(S::path()));
    mock={};
    for(auto where:{Container::Equipment,Container::Cursor,Container::Cube,Container::Belt,Container::Trade,
                    Container::PersonalStash,Container::SharedStash,Container::Ground,Container::CustomPage})mock.put(2,where);
    const auto unrelated=mock.put(7);
    S::redeem(nullptr,owner);check(0);assert(!mock.attempts);
    auto first=mock.put(0),duplicate=mock.put(0),second=mock.put(1);
    // Hand-me-down rewards from another character cannot grant points.
    S::redeem(nullptr,owner);check(0);assert(!mock.destroyed&&mock.find(first)&&mock.find(second));
    WorkshopPlayer::Id=player;
    WorkshopEvolutionVictoryV1(player+1,0);WorkshopEvolutionVictoryV1(player,7);
    assert(!S::progress.plan.defeated);
    WorkshopEvolutionVictoryV1(player,0);WorkshopEvolutionVictoryV1(player,0);
    S::clear();S::load(player,sorc,ada);check(0);assert(persisted().defeated==1);
    S::redeem(nullptr,owner);check(1);assert(mock.destroyed==1&&mock.find(second));
    WorkshopEvolutionVictoryV1(player,1);
    S::redeem(nullptr,owner);check(3);
    assert(mock.destroyed==2&&!mock.find(first)&&!mock.find(second)&&mock.find(duplicate)&&mock.find(unrelated));
    S::redeem(nullptr,owner);check(3);assert(mock.attempts==2);
    S::toggle(idx);check(3,orbBit);assert(WorkshopEvolutionV1(player,orb));
    S::toggle(others[0]);check(3,orbBit|firstOther);
    S::toggle(others[1]);S::toggle(31);check(3,orbBit|firstOther);
    S::toggle(others[0]);check(3,orbBit);
    S::clear();S::load(player+3,sorc,ada);check(3,orbBit);
    assert(!WorkshopEvolutionV1(player,orb)&&!fs::exists(pendingPath()));
    S::load(player+3,sorc,ben);check(0);
    S::load(player+3,0,amazon);check(0);
    assert(S::save({1,1}));check(1,1);
    assert(!WorkshopEvolutionV1(player+3,orb));
    S::load(player,sorc,ada);check(3,orbBit);
    auto shared=mock.put(2),retired1=mock.put(3),retired2=mock.put(4);
    for(unsigned i=2;i<4;++i){
        WorkshopEvolutionVictoryV1(player,i);S::redeem(nullptr,owner);
        check(3,orbBit);assert(mock.destroyed==2);
    }
    WorkshopEvolutionVictoryV1(player,4);WorkshopEvolutionVictoryV1(player,5);mock.put(5);
    S::redeem(nullptr,owner);check(39,orbBit);assert(mock.destroyed==4);
    assert(!mock.find(shared)&&mock.find(retired1)&&mock.find(retired2));
    unsigned extra=0;
    for(unsigned i=0;i<3;++i){S::toggle(others[i]);extra|=1u<<others[i];}
    check(39,orbBit|extra);S::toggle(others[5]);check(39,orbBit|extra);
    S::toggle(idx);S::toggle(others[5]);extra|=1u<<others[5];check(39,extra);
    S::clear();S::load(player,sorc,ada);check(39,extra);
    mock.put(1);S::redeem(nullptr,owner);check(39,extra);assert(mock.attempts==4&&mock.find(duplicate));
    const auto proof=mock.put(6);
    S::redeem(nullptr,owner);check(39,extra);assert(mock.find(proof));
    WorkshopEvolutionVictoryV1(player,6);
    S::redeem(nullptr,owner);check(103,extra);
    assert(!mock.find(proof)&&mock.destroyed==5);
    auto again=mock.put(6);
    S::clear();S::load(player,sorc,ada);S::redeem(nullptr,owner);
    check(103,extra);assert(mock.find(again)&&mock.destroyed==5);
}
void failures(){
    S::load(player,sorc,ben);check(0);
    mock={};mock.problem=mock.put(0);
    assert(fs::create_directory(pendingPath()));
    WorkshopEvolutionVictoryV1(player,0);WorkshopEvolutionVictoryV1(player,1);
    assert(S::progress.plan.defeated==3&&S::unsavedWin);
    assert(fs::remove(pendingPath()));
    for(auto f:{Failure::Scan,Failure::Missing,Failure::OtherItem,Failure::OtherCode,Failure::Moved,Failure::Socketed}){
        mock.fail=f;S::redeem(nullptr,owner);check(0);
        assert(!mock.attempts&&mock.find(mock.problem)&&!fs::exists(S::path()));
    }
    mock.fail=Failure::None;
    assert(fs::create_directory(pendingPath())); // Force a write failure before deletion.
    S::redeem(nullptr,owner);check(0);assert(!mock.attempts&&mock.find(mock.problem));
    assert(fs::remove(pendingPath()));
    mock.problem=mock.put(1);mock.fail=Failure::Destroy;
    S::redeem(nullptr,owner);check(1);
    assert(mock.destroyed==1&&mock.find(mock.problem)&&persisted().earned==1&&!S::unsavedWin);
    S::toggle(0);check(1,1);
    assert(fs::create_directory(pendingPath()));S::toggle(0);check(1,1);
    assert(persisted().active==1&&fs::remove(pendingPath()));
    // Both destroy and rollback fail. The retained duplicate cannot earn a second point.
    mock.fail=Failure::Rollback;
    S::redeem(nullptr,owner);check(3,1);
    assert(mock.find(mock.problem)&&persisted().earned==3&&fs::remove(pendingPath()));
    mock.fail=Failure::None;
    S::clear();S::load(player,sorc,ben);check(3,1);
    S::redeem(nullptr,owner);check(3,1);assert(mock.destroyed==1&&mock.find(mock.problem));
}
void retryWins(){
    constexpr char key[]="1-5265747279";
    WorkshopPlayer::Id=player;
    S::clear();S::load(player,sorc,key);
    const auto file=S::path();
    const auto block=[](unsigned boss){
        assert(fs::create_directory(pendingPath()));
        WorkshopEvolutionVictoryV1(player,boss);
        assert(S::unsavedWin&&(S::progress.plan.defeated&(1u<<boss)));
        assert(fs::remove(pendingPath()));
    };
    const auto leave=[]{
        Lifecycle::GameplayEvent e{.kind=Lifecycle::GameplayEventKind::GameLeft};
        S::onPlayer(nullptr,&e,nullptr);
        assert(!S::progress.valid&&!S::unsavedWin);
    };
    const auto replaceFile=[&]{
        S::Record newer{};
        assert(S::encode(sorc,{4,orbBit,28},newer));
        std::ofstream out(file,std::ios::binary|std::ios::trunc);
        out.write(reinterpret_cast<const char*>(&newer),sizeof(newer));out.close();assert(out);
    };

    // Another kill of the same boss must retry the unsaved victory.
    block(0);assert(!fs::exists(file));
    WorkshopEvolutionVictoryV1(player,0);
    assert(!S::unsavedWin&&persisted().defeated==1);
    assert(std::string(S::notice.load())=="Boss victory saved.");
    block(1);leave();
    S::load(player,sorc,key);check(0);
    assert(S::progress.plan.defeated==3&&persisted().defeated==3);

    // Another game changed the file after the first failed write.
    // Retry, redemption and exit may not replace the newer point selection.
    WorkshopEvolutionVictoryV1(player,2);WorkshopEvolutionVictoryV1(player,4);
    block(3);replaceFile();
    WorkshopEvolutionVictoryV1(player,3);
    assert(S::unsavedWin&&persisted().earned==4&&persisted().active==orbBit);
    mock={};auto h=mock.put(3);
    S::redeem(nullptr,owner);assert(!mock.destroyed&&mock.find(h));
    leave();S::load(player,sorc,key);check(4,orbBit);
    assert(S::progress.plan.defeated==28);
    // Deletion and creation by another game are also changes.
    block(1);assert(fs::remove(file));
    leave();assert(!fs::exists(file));
    S::load(player,sorc,key);block(0);replaceFile();
    leave();S::load(player,sorc,key);check(4,orbBit);
    S::clear();assert(fs::remove(file));
}
void callbacks(){
    mock={};auto proof=mock.put(2);
    WorkshopPlayer::Id=player;
    auto queue=[](PlayerHandle h,const char* key){
        S::claimJob={h,player,key};S::busy=true;return reinterpret_cast<void*>(++S::claimSerial);
    };
    S::load(player,sorc,ben);
    for(unsigned i=2;i<=4;++i)WorkshopEvolutionVictoryV1(player,i);
    auto stale=queue(owner,ben);
    S::second=true;treeVisible=true;pendingNode=2;S::action=31;
    Lifecycle::GameplayEvent leave{.kind=Lifecycle::GameplayEventKind::GameLeft};
    S::onPlayer(nullptr,&leave,nullptr);
    assert(!S::busy&&!S::second&&!treeVisible&&pendingNode==-1&&S::action==-1);
    assert(!S::progress.valid&&!WorkshopEvolutionV1(S::invalid,~0u));
    S::load(player,sorc,ben);
    auto current=queue(owner,ben);
    S::claim(nullptr,stale);assert(S::busy&&!mock.scans);
    WorkshopPlayer::Id=player+1;
    S::claim(nullptr,current);assert(!S::busy&&!mock.scans);
    WorkshopPlayer::Id=player;
    S::claim(nullptr,queue(owner,ada));assert(!S::busy&&!mock.scans);
    S::claim(nullptr,queue(owner+1,ben));assert(!S::busy&&!mock.attempts);
    S::claim(nullptr,queue(owner,ben));check(7,1);
    assert(!S::busy&&!mock.find(proof)&&mock.destroyed==1);
    S::claim(nullptr,reinterpret_cast<void*>(S::claimSerial));assert(mock.destroyed==1);
}
void reuse(){
    S::clear();
    S::load(player,sorc,ada);check(103,S::progress.plan.active);
    const auto key=S::path();
    S::clear();
    Lifecycle::CharacterCreatedEvent e{.structSize=Lifecycle::CharacterCreatedEventSize,
        .player=owner,.playerId=player,.classId=sorc,.level=1};
    S::onCreated(nullptr,&e,nullptr);
    S::load(player,sorc,ada);check(0);
    assert(!S::progress.plan.defeated&&!fs::exists(key));
    assert(S::save({1,orbBit}));S::clear();
    S::load(player+1,sorc,ada);check(1,orbBit);
    unsigned backups=0;
    for(const auto& entry:fs::directory_iterator(ledger))
        if(entry.path().string().starts_with(key.string()+".previous-")){
            S::Record r{};
            std::ifstream in(entry.path(),std::ios::binary);
            assert(in.read(reinterpret_cast<char*>(&r),sizeof(r))&&r.earned==103);
            in.close();++backups;assert(fs::remove(entry.path()));
        }
    assert(backups==1);
    // Migrate old 36-byte records while rejecting a truncated new record.
    S::clear();S::Record prior{};
    assert(S::encode(sorc,{1,orbBit},prior));prior.magic=0x314f5645;
    std::ofstream out(key,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<char*>(&prior),offsetof(S::Record,defeated));out.close();
    S::load(player,sorc,ada);check(1,orbBit);assert(S::progress.plan.defeated==1);
    assert(S::save(S::progress.plan)&&fs::file_size(key)==sizeof(S::Record));
}
void councilMigration(){
    constexpr char key[]="1-436f756e63696c";
    constexpr unsigned council=28;
    WorkshopPlayer::Id=player;
    // Every old combination of claims remains readable. In particular,
    // previous single-member claims keep their point and never grant two.
    for(unsigned bits=0;bits<64;++bits){
        S::Record old{};old.cls=sorc;old.earned=old.defeated=bits;
        const unsigned expected=(bits&35)|((bits&council)?4:0);
        S::Plan p{};
        assert(S::decode(old,sorc,p)&&p.earned==expected);
        assert(p.defeated==(bits&council?bits|council:bits));
        S::Record migrated{};
        assert(S::encode(sorc,p,migrated)&&S::decode(migrated,sorc,p)&&p.earned==expected);
    }
    // Old unused Essences count only after all three victories. Even when
    // carrying both alternatives, exactly one item can be consumed.
    for(auto retired:{3u,4u}){
        S::clear();S::load(player,sorc,key);check(0);
        mock={};auto first=mock.put(retired);
        WorkshopEvolutionVictoryV1(player,retired);
        S::clear();S::load(player,sorc,key);
        S::redeem(nullptr,owner);check(0);assert(mock.find(first));
        for(unsigned i=2;i<=4;++i)WorkshopEvolutionVictoryV1(player,i);
        S::redeem(nullptr,owner);check(4);assert(!mock.find(first)&&mock.destroyed==1);
        auto duplicate=mock.put(2);mock.put(7-retired);
        S::clear();S::load(player,sorc,key);
        S::redeem(nullptr,owner);check(4);assert(mock.find(duplicate)&&mock.destroyed==1);
        assert(fs::remove(S::path()));
    }
    for(bool legacy:{false,true}){
        S::clear();
        const auto dest=ledger/("evolution-"+std::string(key));
        S::Record old{};old.cls=sorc;old.earned=old.defeated=63;
        for(unsigned i=0;i<6;++i)old.ids[i]=Evolution::at(sorc,5-i)->id;
        S::Plan p{};
        auto corrupt=old;corrupt.ids[5]=corrupt.ids[0];
        assert(!S::decode(corrupt,sorc,p));
        if(legacy)old.magic=0x314f5645;
        const std::string bytes(reinterpret_cast<const char*>(&old),legacy?offsetof(S::Record,defeated):sizeof(old));
        std::ofstream out(dest,std::ios::binary|std::ios::trunc);
        out.write(bytes.data(),bytes.size());out.close();assert(out);
        const auto read=[](const fs::path& path){
            std::ifstream in(path,std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
        };
        S::load(player,sorc,key);check(39,60);
        assert(S::adjustedChoices&&read(dest)==bytes);
        S::toggle(0);check(39,60);assert(read(dest)==bytes);
        S::toggle(5);S::toggle(0);check(39,29);
        S::clear();S::load(player,sorc,key);check(39,29);assert(!S::adjustedChoices);
        unsigned backups=0;
        for(const auto& entry:fs::directory_iterator(ledger))
            if(entry.path().string().starts_with(dest.string()+".before-council-")){
                assert(read(entry.path())==bytes);
                ++backups;assert(fs::remove(entry.path()));
            }
        assert(backups==1&&fs::remove(dest));
    }
}
#ifdef WORKSHOP_EVOLUTION_TEST
void testBudget(){
    static_assert(EvolutionView::testPoints==30&&EvolutionView::freePoints(0,0)==30);
    WorkshopPlayer::Id=player;
    unsigned total=0;
    for(unsigned cls=0;cls<std::size(Evolution::classes);++cls){
        const auto key=std::to_string(cls)+"-54657374";
        S::load(player,cls,key);check(0);
        unsigned mask=0;
        for(unsigned i=0;Evolution::at(cls,i);++i){
            S::toggle(i);mask|=1u<<i;++total;
            assert(S::progress.testActive==mask&&EvolutionView::freePoints(0,std::popcount(mask))==29-i);
        }
        S::clear();S::load(player,cls,key);
        assert(!fs::exists(S::path())&&S::progress.testActive==mask&&!WorkshopEvolutionV1(S::invalid,~0u));
        for(auto& skill:Evolution::skills)if(skill.cls==cls)assert(WorkshopEvolutionV1(player,skill.id));
        S::toggle(0);assert(S::progress.testActive==mask-1);
        assert(fs::remove(S::testPath()));
    }
    assert(total==std::size(Evolution::skills));
    S::load(player,sorc,ada);assert(S::save({1,orbBit}));
    S::clear();S::load(player,sorc,ada);check(1,orbBit);
    S::toggle(std::countr_zero(orbBit));
    S::toggle(std::countr_zero(firstOther));
    assert(S::progress.testActive==firstOther&&persisted().active==orbBit);
    WorkshopEvolutionVictoryV1(player,1);mock.put(1);S::redeem(nullptr,owner);
    assert(persisted().active==orbBit&&persisted().earned==3&&mock.destroyed==1);
    assert(WorkshopEvolutionV1(S::invalid,~0u)==3&&!WorkshopEvolutionV1(player,orb));
    S::load(player,sorc,ben);check(0);
    S::load(player,sorc,ada);
    assert(S::progress.testActive==firstOther&&persisted().active==orbBit);
    S::TestChoices bad{};bad.cls=sorc;bad.ids[0]=bad.ids[1]=orb;
    assert(S::storeSnapshot(S::testPath(),S::progress.testDisk,bad));
    S::clear();S::load(player,sorc,ada);
    S::toggle(0);assert(S::progress.testActive==orbBit);
    S::FileState<S::TestChoices> disk{};
    assert(S::readSnapshot(S::testPath(),disk)&&disk.raw.ids[1]==orb);
    assert(fs::remove(S::testPath())&&fs::remove(S::path()));
}
#endif
void run(){
    const auto temp=fs::temp_directory_path()/("workshop-evolution-state-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    assert(fs::create_directory(temp));ledger=temp;
    InventoryService bag{};bag.forEachInventoryItem=scanBag;inventory=&bag;
    ItemService api{};api.getItemInfo=inspect;api.destroyItem=consume;items=&api;
    catalog();records();
#ifdef WORKSHOP_EVOLUTION_TEST
    testBudget();
    S::clear();items=nullptr;inventory=nullptr;
#else
    invalidFiles();progression();failures();callbacks();reuse();retryWins();councilMigration();
    S::clear();items=nullptr;inventory=nullptr;
    for(auto key:{"1-436f72",ada,ben,amazon})assert(fs::remove(temp/("evolution-"+std::string(key))));
#endif
    assert(fs::remove(temp));
}
}
int main(){
    EvolutionTests::run();
#ifdef WORKSHOP_EVOLUTION_TEST
    std::puts("PASS 30 local test points, all class skills, refunds, reload, regular claims and separate saves.");
#else
    std::puts("PASS Evolution saves, five points, Council kill binding, legacy migration and backups, class isolation, name reuse, claims, rollback, stale callbacks.");
#endif
}
