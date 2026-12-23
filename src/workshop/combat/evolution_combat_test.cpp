#define main AuraBase
#include "aura_test.cpp"
#undef main
#include <set>

namespace {
using Evolution::Bolt;
using Evolution::Pattern;
using Evolution::Skill;

// Keep the expected trigger paths independent from Evolved::melee/Created.
// The handlers and primary missiles are from skills.txt and missiles.txt.
constexpr std::pair<int,int> spells[] = {
    {6,8},{7,8},{11,8},{12,8},{16,8},{19,18},{20,8},{21,8},{22,8},{25,8},{26,12},
    {38,17},{41,22},{42,20},{45,8},{47,8},{48,22},{51,24},{53,26},{55,8},{56,28},
    {59,28},{67,8},{74,55},{83,8},{84,8},{92,22},{93,10},{101,8},{112,73},{116,26},
    {121,80},{130,8},{134,10},{136,8},{137,8},{154,68},{225,117},{230,18},{234,28},
    {240,18},{244,123},{245,118},{253,43},{275,18},{384,165},{388,166},{390,166},
    {392,166},{394,154},{395,8},{398,156},{399,167},{400,157},{401,123},{402,28},{678,18},
    {54,27},{62,144},{66,30},{68,18},{76,30},{77,30},{78,60},{81,61},{82,30},
    {86,59},{87,30},{88,62},{91,30},{256,45},{261,45},{262,45},{264,45},{266,45},
    {271,45},{272,45},{273,45}
};
constexpr std::pair<int,int> direct[] = {
    {15,38},{27,85},{31,28},{35,206},{141,800},{229,453},{251,385}
};
constexpr int strikes[] = {
    10,14,24,30,34,49,73,96,97,106,107,111,126,139,140,143,144,147,151,152,
    232,233,238,242,243,248,254,255,259,260,269,270,274,280,391
};
constexpr auto dispatch = PoeMythicals::Casts(std::make_index_sequence<172>{});
struct Shot { unsigned frame; Pulse::Params p; };
std::vector<Shot> shots;
std::set<int> covered;
Unit enemy, missile;
unsigned enabled=0, start=100, publications=0;
short used=0;
void* row=&used;
void* skills[4]={nullptr,nullptr,nullptr,&row};
bool success=true, nested=false, targeted=true;
int nativeCalls=0;
int aimMissile=0;

int __fastcall Native(void* g,void* u,int id,int level) {
    ++nativeCalls;
    assert(g==game && u==&player && level==27 && PoeMythicals::CastingSkill==id);
    if(aimMissile){
        Pulse::Params p{};
        p.owner=p.origin=u;p.skill=id;p.missile=aimMissile;p.level=27;
        p.x=100;p.y=100;p.targetX=111;p.targetY=108;
        missile.cls=aimMissile;
        missile.x=123;missile.y=109;
        Evolved::Created(g,&p,&missile);
        missile.x=144;missile.y=122;
        p.targetX=155;p.targetY=117;
        Evolved::Created(g,&p,&missile); // same cast, later shots cannot shift the center
    }
    if(nested){
        nested=false;
        // A nested native action must not overwrite the outer cast's target.
        assert(PoeMythicals::Cast<8>(g,u,67,level)==1);
        assert(PoeMythicals::CastingSkill==id);
    }
    if(success && (id==19||id==54)){ player.x=115;player.y=109; }
    if(success && id==74){ enemy.x=0;enemy.y=0; } // corpse consumed
    return success?1:0;
}
void Install() {
    player={};player.id=42;
    void* list=skills;
    std::memcpy(reinterpret_cast<unsigned char*>(&player)+0x100,&list,8);
    enemy.type=1;enemy.id=100;
    missile.type=3;missile.id=101;
    Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
    Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
    Curses::Find=[](void*,int type,unsigned id)->void*{
        return type==0&&id==player.id?&player:nullptr;
    };
    Assassin::GetTarget=[](void*,void*)->void*{return targeted?&enemy:nullptr;};
    Barbarian::AuraArea=[](const void* u) noexcept {return static_cast<const Unit*>(u)->room;};
    AuraBuffs::OriginalBuff=Aura;
    AuraBuffs::ReservedPulse=ReservedClassBuffs::Pulse;
    Evolved::active=[](void* u,unsigned id) noexcept {return u==&player && enabled==id;};
    PoeMythicals::NativeSkills.fill(Native);
    PoeMythicals::BeginAction=Evolved::Begin;
    PoeMythicals::EndAction=Evolved::End;
    Curses::AdditionalMissileCreated=Evolved::Created;
    Curses::AdditionalHitEffects=Evolved::Hit;
    Curses::AdditionalIncomingHit=Evolved::Hit;
    Pulse::OriginalCreate=[](void* g,void* raw)->void*{
        auto& p=*static_cast<Pulse::Params*>(raw);
        assert(Evolved::sending && g==game);
        if(p.missile==Barbarian::QuakeMissile){
            assert(p.skill==137 && p.flags==0x8021 && p.range==18+p.level);
        }else assert(p.flags==0x21 && p.range==0);
        assert(p.owner==&player && p.origin==p.owner && !p.target);
        assert(!p.initializeFunction && !p.initializeArgument);
        shots.push_back({Ramp::Frame(g),p});
        missile.cls=p.missile;
        missile.stats={{21,120*256},{22,240*256},{48,60*256},{56,75}};
        return &missile;
    };
    Amazon::PublishMissiles=[](void* owner,void** s,unsigned char n,void* src,void* target,unsigned short token){
        assert(owner==&missile && n==1 && s[0]==owner && src==owner && !target && !token);
        ++publications;
    };
}
const Skill& Prepare(int id) {
    start+=60;Frame(start);Evolved::Frame(game);
    const auto* s=Evolution::find(id);
    assert(s);
    enabled=id;used=short(id);
    player.cls=s->cls;player.mode=10;player.room=1;player.x=100;player.y=100;
    player.stats[6]=100*256;player.stats[12]=61;
    if(id==68){player.levels[68]=27;player.stats[9]=1000*256;}
    enemy.x=120;enemy.y=100;
    shots.clear();publications=0;nativeCalls=0;success=true;targeted=true;
    return *s;
}
void TriggerMissile(int id,int cls,void* origin=&player) {
    Pulse::Params p{};
    p.owner=&player;p.origin=origin;p.level=27;p.skill=id;p.missile=cls;
    p.targetX=120;p.targetY=100;missile.cls=cls;
    Curses::TagFire(game,&p,&missile);
}
void Strike(int flags=1,int value=256,int kind=0) {
    unsigned char packet[0x180]{};
    std::memcpy(packet,&kind,4);std::memcpy(packet+4,&flags,2);
    std::memcpy(packet+0x134,&value,4);
    Curses::AdditionalHitEffects(game,&player,&enemy,packet);
    Curses::AdditionalIncomingHit(game,&player,&enemy,packet);
}
void Advance(unsigned n){
    Frame(start+n);Evolved::Frame(game);Evolved::Frame(game);
    assert(!Evolved::sending);
}
void CheckQuake(){
    // Pounce uses an untrained Quake. At level one the native weapon
    // snapshot contributes one sixth, with 2-3 flat damage added.
    Prepare(19);player.stats[12]=1;
    assert(dispatch[18](game,&player,19,27)==1);Advance(0);
    assert(shots.size()==8 && publications==shots.size() && shots.back().p.range==19);
    assert(missile.stats[21]==22*256 && missile.stats[22]==43*256);
    assert(missile.stats[48]==10*256 && missile.stats[56]==75);

    // Quake itself, at evolution level 21 with 20 hard points.
    Prepare(137);
    Curses::Evaluate=[](unsigned char,void* u,int,int id,int level){
        assert(u==&player && id==137 && level==21);return 20;
    };
    assert(dispatch[8](game,&player,137,27)==1);
    Advance(0);Advance(8);assert(shots.empty());
    for(unsigned t:{9u,18u,27u}){
        Advance(t);
        assert(missile.stats[21]==164*256 && missile.stats[22]==286*256);
        assert(missile.stats[48]==60*256 && missile.stats[56]==75);
    }
    assert(shots.size()==3 && publications==shots.size() && shots.back().p.range==39);
    Curses::Evaluate=Evaluate;
}
void Check(const Skill& s) {
    if(s.pattern==Pattern::Native||s.pattern==Pattern::PerArrow){
        // A successful base action alone must never re-enable the old volley.
        Advance(0);Advance(40);assert(shots.empty()&&publications==0);
        assert(Evolved::enabled(&player,s.id));
        return;
    }
    // Both endpoints, damage level and activation are sampled just once.
    enabled=0;used=0;player.x=enemy.x=700;player.y=enemy.y=800;player.stats[12]=1;
    const auto pattern=s.pattern;
    const bool twice=pattern==Pattern::Double||pattern==Pattern::Well;
    const unsigned total=s.count*(twice?2u:pattern==Pattern::TripleBurst?3u:1u);
    for(unsigned t=0;t<=40;++t)Advance(t);
    assert(shots.size()==total);
    std::set<std::pair<int,int>> directions,origins;
    unsigned packets=0;
    for(unsigned i=0;i<total;++i){
        const auto& p=shots[i].p;
        unsigned delay=i>=s.count?9:0;
        if(pattern==Pattern::Spiral||pattern==Pattern::TargetSpiral)delay=i;
        if(pattern==Pattern::TripleBurst)delay=i/s.count*5;
        if(pattern==Pattern::Converge)delay=i>=s.count/2?5:0;
        if(pattern==Pattern::Stream)delay=i*(s.bolt==Bolt::Quake?9:s.bolt==Bolt::Thunder?4:5);
        if(s.id==137)delay+=9;
        if(s.id==48)delay+=5;
        assert(shots[i].frame==start+delay && p.level==21);
        Bolt bolt=s.bolt;
        if(pattern==Pattern::Triad)bolt=i==0?Bolt::Fire:i==1?Bolt::Spike:Bolt::Thunder;
        if(pattern==Pattern::Prism)bolt=i%3==0?Bolt::Fire:i%3==1?Bolt::Spike:Bolt::Thunder;
        auto payload=Evolved::payloads[unsigned(bolt)];
        assert(p.missile==payload.missile && p.skill==payload.skill);
        ++packets;
        int dx=p.targetX-p.x,dy=p.targetY-p.y;
        assert(std::abs(std::hypot(double(dx),double(dy))-50.)<1.);
        directions.emplace(dx,dy);origins.emplace(p.x,p.y);
        if(s.id==84)assert(dx>0&&std::abs(dy)<=6&&dy);
        if(s.id==19||s.id==54)assert(p.x==115&&p.y==109);
        else if(pattern==Pattern::Converge){
            int vx=120-p.x,vy=100-p.y;
            assert(std::abs(std::hypot(double(vx),double(vy))-6.)<.75);
            assert(vx*dx+vy*dy>0 && std::abs(vx*dy-vy*dx)<6);
        }
        else if(pattern==Pattern::Burst||pattern==Pattern::Well||pattern==Pattern::TargetSpiral||
                pattern==Pattern::TripleBurst||pattern==Pattern::Prism)assert(p.x==120&&p.y==100);
        else if(pattern==Pattern::Pair||pattern==Pattern::Wall)assert(p.x==100&&dx==50&&dy==0);
        else assert(p.x==100&&p.y==100);
    }
    if(s.bolt!=Bolt::Quake){
        assert(missile.stats[21]==int((120*256*s.damagePct+50)/100));
        assert(missile.stats[48]==int((60*256*s.damagePct+50)/100));
        assert(missile.stats[56]==75);
    }
    assert(publications==packets);
    if(pattern==Pattern::Converge)assert(origins.size()==total);
    if(pattern==Pattern::Pair||pattern==Pattern::Wall)assert(origins.size()==total);
    else if(pattern==Pattern::Stream)assert(directions.size()==1);
    else assert(directions.size()==total);
    for(auto& c:Evolved::queue)assert(!c.skill);
}
}

int main(){
    AuraBase();Install();
    // Bound the boost while retaining durations and low-level fractions.
    missile.stats={{21,1},{22,0x30000000},{48,100},{54,256},{56,45},{58,160},{59,50}};
    Evolved::scaleShot(&missile,200);
    assert(missile.stats[21]==2&&missile.stats[22]==0x3fffffff&&missile.stats[48]==200);
    assert(missile.stats[56]==45&&missile.stats[59]==50&&missile.stats[58]==320);
    Evolved::scaleShot(&missile,40);
    assert(missile.stats[21]==1&&missile.stats[58]==128&&missile.stats[54]==205);
    CheckQuake();
    for(auto [id,handler]:spells){
        auto& s=Prepare(id);
        assert(covered.insert(id).second && !Evolved::melee(id));
        success=false;assert(dispatch[handler](game,&player,id,27)==0);
        Advance(0);assert(shots.empty());
        success=true;nested=id==74;
        assert(dispatch[handler](game,&player,id,27)==1);
        assert(PoeMythicals::CastingSkill==-1 && !PoeMythicals::CastDepth);
        Check(s);
        assert(nativeCalls==(id==74?3:2)); // no skill replay
    }
    for(int id:strikes){
        auto& s=Prepare(id);
        assert(covered.insert(id).second && Evolved::melee(id));
        player.mode=7;
        assert(PoeMythicals::Cast<8>(game,&player,id,27)==1); // swing, no hit yet
        Strike(0);Strike(0x4021);Strike(0x81);Strike(0x101);Strike(0x201);Strike(0x8001);Strike(1,0);Strike(1,256,2);
        Amazon::CurrentHitMissile=&missile;Strike();Amazon::CurrentHitMissile=nullptr;
        ++Curses::ProcDepth;Strike();--Curses::ProcDepth;
        Advance(0);assert(shots.empty());
        Strike();Strike(); // multiple targets / both damage hooks
        Check(s);
    }
    // The direct Rabies bite is poison-only and uses HitFlags=2.
    Prepare(238);player.mode=15;
    Strike(1,0,2); // too far away
    enemy.x=103;targeted=false;
    Strike(1,0,2); // not the selected victim
    targeted=true;
    Strike(0x21,0,2); // blocked
    Amazon::CurrentHitMissile=&missile;Strike(1,0,2);Amazon::CurrentHitMissile=nullptr;
    Advance(0);assert(shots.empty());
    Strike(1,0,2);Advance(0);
    assert(shots.size()==8&&shots.front().p.missile==118);
    for(auto [id,cls]:direct){
        auto& s=Prepare(id);
        assert(covered.insert(id).second);
        ++PoeMythicals::CastDepth;TriggerMissile(id,cls);--PoeMythicals::CastDepth;
        TriggerMissile(id,999);TriggerMissile(id,cls,&enemy);
        PoeMythicals::ExtraSpawn=true;TriggerMissile(id,cls);PoeMythicals::ExtraSpawn=false;
        PoeMythicals::ReturnSpawn=true;TriggerMissile(id,cls);PoeMythicals::ReturnSpawn=false;
        Advance(0);assert(shots.empty());
        TriggerMissile(id,cls);TriggerMissile(id,cls);
        Check(s);
        Prepare(id);targeted=false;
        TriggerMissile(0,cls); // native primary missile without skill metadata
        Check(s);
        Prepare(id);used=0;
        const int mode=(id==27||id==31)?7:id==229?10:id==251?14:11;
        player.mode=mode==7?10:7;
        TriggerMissile(id,cls); // valid ID but wrong animation
        player.mode=mode;
        TriggerMissile(0,cls); // neither skill field identifies the action
        ++PoeMythicals::CastDepth;TriggerMissile(id,cls);--PoeMythicals::CastDepth;
        Advance(0);assert(shots.empty());
        TriggerMissile(id,cls);
        Check(s);
    }
    // Shooting at the floor with an old walk destination must use the missile aim.
    Prepare(141);targeted=false;
    alignas(8) unsigned short path[]={0,100,0,100,0,0,0,0,90,100};
    void* pp=path;
    std::memcpy(reinterpret_cast<unsigned char*>(&player)+0x38,&pp,8);
    Assassin::NativePositions=true;
    Curses::X=[](void*){return 90;};
    TriggerMissile(141,800);Advance(0);
    assert(shots.size()==6&&shots.front().p.x==120&&shots.front().p.y==100);
    Assassin::NativePositions=false;
    Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
    for(int id:{253,388}){
        Prepare(id);targeted=false;
        aimMissile=id==253?896:706;
        dispatch[id==253?43:166](game,&player,id,27);
        aimMissile=0;
        bool seen=false;
        for(const auto& c:Evolved::queue)if(c.skill&&c.skill->id==id){
            assert(c.fixedAim&&c.tx==111&&c.ty==108);
            seen=true;
        }
        assert(seen);
        Advance(40);
    }
    // Ground casts: no unit target and no used skill, while the player
    // remains in the casting animation. Sample aim before native changes.
    for(auto [id,handler]:spells)if(handler==45||id==62||id==77){
        Prepare(id);targeted=false;
        Assassin::NativePositions=true;
        Curses::X=[](void*){return 120;};
        player.mode=handler==45?14:10;used=0;
        ++Curses::ProcDepth;dispatch[handler](game,&player,id,27);--Curses::ProcDepth;
        Advance(0);assert(shots.empty());
        assert(dispatch[handler](game,&player,id,27)==1);
        Assassin::NativePositions=false;
        Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
        Check(*Evolution::find(id));
    }
    // Each hidden formula must see the right owner, class and toggle, without
    // granting the skill to monsters. A sentry uses its actual summoner.
    std::set<unsigned> formulas;
    for(unsigned i=0;i<std::size(Evolved::formulaOwners);++i){
        auto id=Evolved::formulaOwners[i];
        auto& s=Prepare(id);
        const auto helper=Evolved::firstFormula+i;
        assert(formulas.insert(id).second&&s.pattern==Pattern::Native);
        assert(TreeEffects::Evaluate(3,&player,0,helper,1)==1);
        assert(TreeEffects::Evaluate(3,nullptr,0,helper,1)==0);
        assert(TreeEffects::Evaluate(3,&enemy,0,helper,1)==0);
        player.cls=(s.cls+1)%8;
        assert(!TreeEffects::Evaluate(3,&player,0,helper,1));
        player.cls=s.cls;
        enabled=0;assert(!TreeEffects::Evaluate(3,&player,0,helper,1));
    }
    // Client-side units have no server AI data. Deliberately expose only
    // the type, class and ID and fail on any attempt to resolve an owner.
    auto oldGame=Curses::Game;auto oldOwner=Curses::Owner;
    auto oldMinion=Curses::MinionOwner;auto oldFind=Curses::Find;
    Curses::Game=[](void*)->void*{assert(false);return nullptr;};
    Curses::Owner=[](void*,void*)->void*{assert(false);return nullptr;};
    Curses::MinionOwner=[](void*)->void*{assert(false);return nullptr;};
    Curses::Find=[](void*,int,unsigned)->void*{assert(false);return nullptr;};
    player.cls=6;
    for(unsigned cls:Assassin::NativeSentryClasses){
        const unsigned id=Assassin::SentryStats::SkillId(cls);
        assert(id);enabled=id;
        enemy.cls=cls;enemy.id=1000+cls;
        unsigned client[]={1,cls,enemy.id};
        auto read=[&](unsigned skill){
            for(unsigned i=0;i<std::size(Evolved::formulaOwners);++i)
                if(Evolved::formulaOwners[i]==skill)
                    return TreeEffects::Evaluate(3,client,0,Evolved::firstFormula+i,1);
            assert(skill==272); // Flameburst speed lives in the scheduler.
            return Assassin::SentryStats::Read(client,skill);
        };
        assert(!read(id));
        Assassin::BindSentry(&enemy,&player,start);
        assert(read(id)==1&&!read(id==271?264:271));
        ++client[2];assert(!read(id));--client[2];
        client[1]=99;assert(!read(id));client[1]=cls;
        enabled=0;Assassin::BindSentry(&enemy,&player,start);
        assert(!read(id));
        enabled=id;Assassin::BindSentry(&enemy,&player,start);
        assert(read(id)==1);
        Assassin::BindSentry(&enemy,nullptr,start);
        assert(!read(id));
    }
    enemy.cls=99;enemy.id=100;
    Curses::Game=oldGame;Curses::Owner=oldOwner;
    Curses::MinionOwner=oldMinion;Curses::Find=oldFind;
    for(const auto& skill:Evolution::skills)if(skill.pattern==Pattern::Native&&!formulas.count(skill.id)){
        assert(skill.id==22||skill.id==49||skill.id==272||skill.id==256);
    }
    Prepare(272);
    assert(Assassin::SentrySpeed(&player,415,0)==30);
    assert(Assassin::SentrySpeed(&player,415,10)==75);
    assert(Assassin::SentrySpeed(&player,411,10)==45);
    enabled=0;
    assert(Assassin::SentrySpeed(&player,415,0)==0);
    assert(Assassin::SentrySpeed(&player,415,10)==45);
    // The animation can yield multiple real missiles on a tick. Splash and
    // item duplicates never trigger a second arrow, even if they inherit id 26.
    Prepare(26);
    auto arrow=[](int cls,int x,int y){
        Pulse::Params p{};p.owner=p.origin=&player;p.missile=cls;p.skill=26;
        p.x=p.y=100;p.targetX=x;p.targetY=y;
        Evolved::Created(game,&p,&missile);
    };
    PoeMythicals::CastDepth=1;
    arrow(682,120,100);arrow(683,100,120);
    PoeMythicals::CastDepth=0;
    arrow(682,80,100);
    arrow(1108,120,100);
    PoeMythicals::ExtraSpawn=true;arrow(682,100,120);PoeMythicals::ExtraSpawn=false;
    PoeMythicals::ReturnSpawn=true;arrow(683,120,100);PoeMythicals::ReturnSpawn=false;
    enabled=0;arrow(683,120,100);
    Advance(4);assert(shots.empty());Advance(5);Advance(40);
    assert(shots.size()==3&&publications==3);
    for(const auto& shot:shots)assert(shot.p.missile==27&&shot.p.skill==6&&shot.frame==start+5);
    assert(shots[0].p.targetX>120&&shots[1].p.targetY>120&&shots[2].p.targetX<80);
    // A real Bone Armor cast spends the usual mana and never starts a Teeth volley.
    Prepare(68);
    assert(AuraBuffs::Index(68)<0&&AuraBuffs::Index(235)<0);
    for(unsigned tick:{0u,10u,20u}){
        assert(dispatch[18](game,&player,68,27)==1);Advance(tick);assert(shots.empty());
    }
    // Missing a server tick must not shorten the following delay.
    Prepare(678);dispatch[18](game,&player,678,27);
    Advance(2);Advance(9);Advance(10);assert(shots.size()==1);
    Advance(11);assert(shots.size()==2);
    assert(covered.size()==120);
    for(const auto& s:Evolution::skills)assert(covered.count(s.id)==(s.id!=64));
    Prepare(64);PoeMythicals::Cast<8>(game,&player,64,27);TriggerMissile(64,260);
    Advance(0);assert(shots.empty()); // Galaxy has its own detonation path
    Prepare(7);enabled=0;PoeMythicals::Cast<8>(game,&player,7,27);
    enabled=7;player.cls=1;PoeMythicals::Cast<8>(game,&player,7,27);
    player.cls=0;used=0;player.mode=10;PoeMythicals::Cast<8>(game,&player,7,27);
    player.mode=7;Amazon::CurrentHitMissile=&missile;PoeMythicals::Cast<8>(game,&player,7,27);
    Amazon::CurrentHitMissile=nullptr;
    used=7;AuraBuffs::ItemCall=true;PoeMythicals::Cast<8>(game,&player,7,27);AuraBuffs::ItemCall=false;
    Advance(0);assert(shots.empty());
    for(int i=0;i<4;i++){
        Prepare(7);player.stats[12]=200;
        PoeMythicals::Cast<8>(game,&player,7,27);Advance(0);
        assert(shots.size()==1&&shots[0].p.level==40);
        if(i==0)player.room=2;
        if(i==1)player.stats[6]=0;
        if(i==2){Frame(1);Evolved::Frame(game);}
        Advance(i==3?41:5);
        assert(shots.size()==1);
    }
    using K=D2RL::Lifecycle::GameplayEventKind;
    auto lifecycle=[](K kind){
        D2RL::Lifecycle::GameplayEvent e{};e.kind=kind;e.playerId=player.id;
        WorkshopPlayer::Event(nullptr,&e,nullptr);
    };
    // Close during Haunting, with an old projectile still in flight. One
    // simulation processes the exit immediately, the other only sees a
    // new session at the same address and a recycled player ID.
    for(bool immediate:{false,true}){
        Prepare(93);dispatch[10](game,&player,93,27);Advance(0);
        assert(shots.size()==1&&shots[0].p.missile==192);
        lifecycle(K::GameLeft);
        if(immediate)Advance(5);
        lifecycle(K::GameJoined);lifecycle(K::LocalPlayerReady);
        Advance(10);assert(shots.size()==1);
        for(const auto& c:Evolved::queue)assert(!c.skill);
    }
    Prepare(93);dispatch[10](game,&player,93,27);
    Advance(0);Advance(5);Advance(10);
    assert(shots.size()==3&&publications==3);
    // Never use a disconnected player to create more attacks. The original
    // frame still runs exactly once, including during native teardown.
    static int originalCount=0,modCount=0;
    static unsigned char data[0xa0]{};
    void* connected=&player;
    SoulHarvest::PlayerData=[](void*)->void*{return data;};
    assert(AuraBuffs::FrameAlive(game,WorkshopPlayer::SessionKey.load()));
    std::memcpy(data+0x98,&connected,sizeof(connected));
    assert(AuraBuffs::FrameAlive(game,WorkshopPlayer::SessionKey.load()));
    std::memset(data+0x98,0,sizeof(connected));
    Curses::OriginalFrame=[](void*){++originalCount;};
    AuraBuffs::FeatureFrame=[](void*){++modCount;};
    SoulHarvest::DropCount=1;
    AuraBuffs::Frame(game);
    assert(originalCount==1&&modCount==0&&!Curses::ObservedGame);
    assert(!SoulHarvest::DropCount&&!SoulHarvest::Session);
    lifecycle(K::GameLeft);
    AuraBuffs::Frame(game);
    assert(originalCount==2&&modCount==0&&!Curses::ObservedGame);
    lifecycle(K::GameJoined);lifecycle(K::LocalPlayerReady);
    Curses::OriginalFrame=[](void*){
        ++originalCount;
        SoulHarvest::DropCount=1;
        D2RL::Lifecycle::GameplayEvent e{};e.kind=K::GameLeft;
        WorkshopPlayer::Event(nullptr,&e,nullptr);
    };
    Curses::PollInfection=[](void*) noexcept {assert(false);};
    AuraBuffs::Frame(game);
    assert(originalCount==3&&modCount==1&&!Curses::ObservedGame);
    assert(!SoulHarvest::DropCount&&!SoulHarvest::Session);
    std::puts("PASS: all 120 non-Orb evolutions, 78 server casts, 35 melee attacks and 7 primary missiles; sentry snapshots, Bone Spirit exit, native teardown and session reuse.");
    return 0;
}
