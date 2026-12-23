#pragma once
#include "evolution_flags.h"

namespace Evolved {
using Evolution::Pattern;
using Evolution::Bolt;
using Evolution::Skill;
struct Payload {int missile,skill;};
// Native damage, collision and visuals. See evolution_catalog_verify.py.
// The bonus shots bypass native cast handling. Publish each explicitly.
constexpr Payload payloads[]={
    {27,6},{62,47},{261,64},{192,84},{90,48},{118,92},{1025,137},
    {98,601},{58,593},{114,67},{96,55},{55,101},{92,112}
};
static_assert(std::size(payloads)==unsigned(Bolt::Hammer)+1);
constexpr double tau=6.283185307179586;
struct Cast {
    const Skill* skill=nullptr;
    unsigned owner=~0u,frame=0;
    int area=0,x=0,y=0,tx=0,ty=0,level=1;
    unsigned step=0,nextAge=0;
    bool fixedAim=false;
};
inline thread_local Cast casting{};
inline std::array<Cast,64> queue{};
struct Trigger {unsigned owner=~0u,frame=0;};
inline std::array<std::array<Trigger,16>,std::size(Evolution::skills)> last{};
inline void* session=nullptr;
inline unsigned latest=0,logs=0,sessionKey=0;
inline thread_local bool sending=false;
inline bool reset(void* g){
    const unsigned key=WorkshopPlayer::SessionKey.load();
    if(key!=sessionKey||!WorkshopPlayer::Current(key)){
        queue={};last={};casting={};logs=0;session=nullptr;sessionKey=key;
        if(!WorkshopPlayer::Current(key))return false;
    }
    unsigned now=Ramp::Frame(g);
    if(session!=g||now<latest){queue={};last={};logs=0;session=g;}
    latest=now;
    return true;
}
constexpr bool melee(unsigned s){
    switch(s){
    case 10:case 14:case 24:case 30:case 34:case 49:case 73:
    case 96:case 97:case 106:case 107:case 111:case 126:
    case 139:case 140:case 143:case 144:case 147:case 151:case 152:
    case 232:case 233:case 238:case 242:case 243:case 248:
    case 254:case 255:case 259:case 260:case 269:case 270:case 274:case 280:case 391:
        return true;
    default:return false;
    }
}
// If the used-skill slot has already been cleared, accept only the
// animation of this particular skill. The verifier checks skills.txt.
constexpr unsigned castMode(unsigned id){
    switch(id){
    case 6:case 7:case 11:case 12:case 16:case 21:case 22:case 26:
    case 27:case 31:case 678:return 7; // A1
    case 116:return 8; // A2
    case 15:case 20:case 25:case 35:case 134:case 136:case 141:return 11; // TH
    case 251:case 253:case 256:case 261:case 262:case 264:case 266:
    case 271:case 272:case 273:return 14; // S2
    case 53:case 392:return 18; // SQ
    default:return 10; // SC
    }
}
// Frozen Orb is handled at detonation, separately from all other patterns.
inline const Skill* eligible(void* u,int id) noexcept {
    if(id<=0||id==64||sending||Curses::ProcDepth||AuraBuffs::ItemCall||Amazon::CurrentHitMissile||!Curses::Player(u))return nullptr;
    auto s=Evolution::find(unsigned(id));
    if(!s||s->pattern==Pattern::Native||s->pattern==Pattern::PerArrow||
       s->cls!=static_cast<unsigned*>(u)[1]||!active(u,s->id))return nullptr;
    const int used=Barbarian::UsedSkill(u);
    const unsigned mode=static_cast<unsigned*>(u)[3];
    if(used!=id && (used!=0||mode!=castMode(id)))return nullptr;
    return s;
}
inline Cast capture(void* g,void* u,const Skill* s,void* target){
    Cast c{s,Barbarian::Id(u),Ramp::Frame(g)};
    c.area=Barbarian::AuraArea?Barbarian::AuraArea(u):0;
    c.level=(std::clamp(Ramp::GetUnit(u,12,0),1,120)+2)/3;
    c.x=Amazon::X(u);c.y=Amazon::Y(u);
    c.fixedAim=target!=nullptr;
    c.tx=target?Amazon::X(target):Curses::X(u);
    c.ty=target?Amazon::Y(target):Curses::Y(u);
    if(c.tx<=0||c.ty<=0||std::hypot(double(c.tx)-c.x,double(c.ty)-c.y)>100){c.tx=c.x;c.ty=c.y;}
    return c;
}
inline void schedule(void* g,Cast c){
    if(!c.skill||c.skill->pattern==Pattern::Native||c.x<=0||c.y<=0)return;
    if(!reset(g))return;
    // Strafe is already filtered by the creation of a real arrow. Several
    // projectiles can be created on one frame. Do not deduplicate those.
    if(c.skill->pattern==Pattern::PerArrow){
        c.nextAge=5; // Clear the original projectile's four-frame hit delay.
        for(auto& slot:queue)if(!slot.skill){slot=c;break;}
        return;
    }
    // Both damage hooks can see the same hit. Multi-hit skills can reach a
    // whole crowd in one frame. One discharge per owner/skill/frame suffices.
    // Keep recovery per player. Another player's cast must not refresh
    // this player's cooldown or displace their same-frame deduplication.
    auto& recent=last[c.skill-Evolution::skills];
    const unsigned recovery=1u;
    Trigger* trigger=nullptr;
    for(auto& t:recent){
        if(t.owner==c.owner&&c.frame-t.frame<recovery)return;
        if(!trigger&&(t.owner==~0u||c.frame-t.frame>=recovery))trigger=&t;
    }
    if(!trigger)return;
    // The base Nova / Quake already fills this lane on the casting frame.
    if(c.skill->id==48)c.nextAge=5;
    if(c.skill->id==137)c.nextAge=9;
    for(auto& slot:queue)if(!slot.skill){
        slot=c;*trigger={c.owner,c.frame};
        if(Ramp::Log&&logs++<20){
            char msg[144]{};
            std::snprintf(msg,sizeof(msg),"Evolution %u (%s) player=%u frame=%u level=%d",c.skill->id,c.skill->title,c.owner,c.frame,c.level);
            Ramp::Log(msg);
        }
        break;
    }
}
inline void Begin(void* g,void* u,int id,int level) noexcept {
    casting={};
    if(!g||level<1||melee(id)||!reset(g))return;
    if(auto s=eligible(u,id)){
        // Corpse Explosion and movement skills can remove their targets.
        casting=capture(g,u,s,Assassin::GetTarget?Assassin::GetTarget(g,u):nullptr);
    }
}
inline void End(void* g,void* u,int id,int result) noexcept {
    auto c=casting;casting={};
    if(!WorkshopPlayer::Current(sessionKey)||result<=0||!c.skill||int(c.skill->id)!=id||!u||Barbarian::Id(u)!=c.owner)return;
    // Pounce and Teleport discharge at the actual landing, even if the
    // requested destination was obstructed or the cast had no unit target.
    if(id==19||id==54){c.x=Amazon::X(u);c.y=Amazon::Y(u);}
    schedule(g,c);
}
// A ground cast can retain the previous walk destination. For a successful
// outer action prefer its own native center or single directed shot. Never
// let an incidental child, later sub-shot or nested action redirect the cast.
inline void observeAim(const Pulse::Params& p,void* missile) noexcept {
    auto& c=casting;
    if(!c.skill||c.fixedAim||!Curses::Player(p.owner)||c.owner!=Barbarian::Id(p.owner)||
       p.skill!=int(c.skill->id)||(p.origin&&p.origin!=p.owner)||Curses::ProcDepth||
       AuraBuffs::ItemCall||Amazon::CurrentHitMissile)return;
    struct Aim {int skill,missile;bool center;};
    constexpr Aim aims[]={
        {59,158,true},{56,101,true},{121,233,true},{234,461,true},{244,479,true},
        {399,711,true},{400,701,true},{400,688,true},{400,704,true},{401,722,true},{402,709,true},
        {6,1059,false},{7,1061,false},{11,1063,false},{16,41,false},{20,877,false},
        {21,87,false},{22,1067,false},{25,43,false},{45,91,false},{47,62,false},
        {53,93,false},{55,96,false},{83,786,false},{84,192,false},{93,193,false},
        {101,55,false},{116,917,false},{134,797,false},{136,798,false},{137,1025,false},
        {245,478,false},{253,896,false},{388,706,false},{390,707,false},{395,697,false}
    };
    for(auto a:aims)if(p.skill==a.skill&&p.missile==a.missile){
        int tx=a.center?Amazon::X(missile):p.targetX;
        int ty=a.center?Amazon::Y(missile):p.targetY;
        if(tx>0&&ty>0&&(a.center||tx!=c.x||ty!=c.y)&&std::hypot(double(tx)-c.x,double(ty)-c.y)<=100){
            c.tx=tx;c.ty=ty;c.fixedAim=true;
        }
        break;
    }
}
// These skills launch a missile directly, without a server do-function.
inline void Created(void* g,void* raw,void* missile) noexcept {
    if(!g||!raw||!missile||sending||PoeMythicals::ExtraSpawn||PoeMythicals::ReturnSpawn)return;
    auto& p=*static_cast<Pulse::Params*>(raw);
    if(p.missile==Amazon::StrafeArrow||p.missile==Amazon::StrafeBolt){
        if(!enabled(p.owner,26)||Curses::ProcDepth||AuraBuffs::ItemCall||Amazon::CurrentHitMissile||
           PoeMythicals::CastDepth>1||(p.skill>0&&p.skill!=26))return;
        if(p.skill!=26&&Barbarian::UsedSkill(p.owner)!=26&&PoeMythicals::CastingSkill!=26)return;
        auto* target=p.target?p.target:(Assassin::GetTarget?Assassin::GetTarget(g,p.owner):nullptr);
        auto c=capture(g,p.owner,Evolution::find(26),target);
        if(!p.target&&p.targetX>0&&p.targetY>0&&(p.targetX!=c.x||p.targetY!=c.y)&&
           std::hypot(double(p.targetX)-c.x,double(p.targetY)-c.y)<100){
            c.tx=p.targetX;c.ty=p.targetY;
        }
        // Offset the launch point to keep the extra arrow visible, then
        // converge on this shot's aim, even after Strafe has switched targets.
        double a=std::atan2(double(c.ty)-c.y,double(c.tx)-c.x);
        c.x-=int(std::lround(2*std::sin(a)));c.y+=int(std::lround(2*std::cos(a)));
        schedule(g,c);
        return;
    }
    if(PoeMythicals::CastDepth){
        if(PoeMythicals::CastDepth==1)observeAim(p,missile);
        return;
    }
    // Secondary missiles can inherit the parent's skill ID even frames later.
    // Identify the primary missile first. If the engine omits the skill ID,
    // require the player's currently selected action to corroborate it.
    int id;
    switch(p.missile){
    case 38:id=15;break;
    case 85:id=27;break;
    case 28:id=31;break;
    case 206:id=35;break;
    case 800:id=141;break;
    case 453:id=229;break;
    case 385:id=251;break;
    default:return;
    }
    if(!Curses::Player(p.owner)||p.level<1||(p.origin&&p.origin!=p.owner))return;
    if(p.skill>0?p.skill!=id:Barbarian::UsedSkill(p.owner)!=id)return;
    auto s=eligible(p.owner,id);
    if(!s)return;
    auto* target=Assassin::GetTarget?Assassin::GetTarget(g,p.owner):nullptr;
    auto c=capture(g,p.owner,s,target);
    // A ground shot can have a valid target even while walking the other way.
    if(!target&&p.targetX>0&&p.targetY>0&&
       std::hypot(double(p.targetX)-c.x,double(p.targetY)-c.y)<100){
        c.tx=p.targetX;c.ty=p.targetY;
    }
    schedule(g,c);
}
inline void Hit(void* g,void* u,void* target,void* packet) noexcept {
    if(!g||!Curses::Player(u)||!Curses::Monster(target)||!packet||sending||Curses::ProcDepth||
       Amazon::CurrentHitMissile||LeagueEffects::Depth)return;
    unsigned short flags=0;
    std::memcpy(&flags,static_cast<unsigned char*>(packet)+4,2);
    if(!(flags&1)||(flags&0xc3b0))return;
    const int id=Barbarian::UsedSkill(u);
    if(!melee(id))return;
    // Rabies has HitFlags=2 and poison only. A successful bite can carry
    // no immediate damage. Require the exact selected victim in bite range,
    // keeping secondary infections, distant targets and other procs out.
    if(Barbarian::ReadDamage(packet,0)&2){
        if(id!=238||!Assassin::GetTarget||Assassin::GetTarget(g,u)!=target||
           std::hypot(double(Amazon::X(target))-Amazon::X(u),double(Amazon::Y(target))-Amazon::Y(u))>6)return;
    }else if(Barbarian::ReadDamage(packet,0x134)<=0)return;
    if(auto s=eligible(u,id))schedule(g,capture(g,u,s,target));
}
// Scale the newly created missile only. Keep durations, hit effects, the
// owner's stats and every original spell / weapon attack unchanged.
inline void scaleShot(void* shot,unsigned pct){
    if(pct==100)return;
    for(int stat:Amazon::DamageStats){
        if(stat==56||stat==59)continue; // chill and poison length
        const int value=Ramp::GetUnit(shot,stat,0);
        if(value<=0)continue;
        const auto scaled=(std::int64_t{value}*pct+50)/100;
        Ramp::SetUnit(shot,stat,int(std::clamp<std::int64_t>(scaled,1,0x3fffffff)),0);
    }
}
inline void emit(void* g,void* u,const Cast& c,Bolt b,int x,int y,double a){
    if(!WorkshopPlayer::Current(sessionKey))return;
    auto m=payloads[unsigned(b)];
    Pulse::Params p{};
    p.flags=0x21;p.owner=p.origin=u;p.skill=m.skill;p.missile=m.missile;p.level=c.level;
    p.x=x;p.y=y;p.targetX=x+int(std::lround(50*std::cos(a)));p.targetY=y+int(std::lround(50*std::sin(a)));
    // Quake's table supplies a full weapon snapshot. Apply the same range
    // and damage rules as its own cast without dispatching generic on-create procs.
    if(b==Bolt::Quake&&!Curses::FilterFire(g,&p))return;
    auto* shot=Pulse::OriginalCreate(g,&p);
    if(!shot)return;
    if(b==Bolt::Quake)Barbarian::ProjectileCreated(g,&p,shot);
    scaleShot(shot,c.skill->damagePct);
    if(Amazon::PublishMissiles&&WorkshopPlayer::Current(sessionKey)){
        void* volley[]={shot};Amazon::PublishMissiles(shot,volley,1,shot,nullptr,0);
    }
}
inline bool advance(void* g,void* u,Cast& c,unsigned age){
    if(age<c.nextAge)return true;
    auto& s=*c.skill;
    const bool remote=s.pattern==Pattern::Burst||s.pattern==Pattern::Well||
        s.pattern==Pattern::TargetSpiral||s.pattern==Pattern::TripleBurst||
        s.pattern==Pattern::Prism||s.pattern==Pattern::Converge;
    int x=remote?c.tx:c.x,y=remote?c.ty:c.y;
    double axis=std::atan2(double(c.ty)-c.y,double(c.tx)-c.x);
    unsigned count=s.count;
    const bool spiral=s.pattern==Pattern::Spiral||s.pattern==Pattern::TargetSpiral;
    if(s.pattern==Pattern::Stream||spiral){
        emit(g,u,c,s.bolt,x,y,axis+(spiral?tau*c.step/count:0));
        // NextDelay is 8 frames for shock waves, 4 for common direct shots.
        // Count from the actual release, including a delayed first tick.
        c.nextAge=age+(spiral?1u:s.bolt==Bolt::Quake?9u:s.bolt==Bolt::Thunder?4u:5u);
        return ++c.step<count;
    }
    const bool triple=s.pattern==Pattern::TripleBurst;
    const bool converge=s.pattern==Pattern::Converge;
    const unsigned waves=triple?3u:(converge||s.pattern==Pattern::Double||s.pattern==Pattern::Well?2u:1u);
    c.nextAge=age+(triple||converge?5u:9u);
    // Interleave the spokes so each incoming wave covers the full circle.
    for(unsigned i=converge?c.step:0;i<count;i+=converge?2u:1u){
        double mid=double(i)-(count-1)*.5;
        int px=x,py=y;double a=axis;
        Bolt b=s.bolt;
        switch(s.pattern){
        case Pattern::Fan:a+=mid*(count==2&&b!=Bolt::Spear?.4:.225);break;
        case Pattern::Wall:case Pattern::Pair:{
            double offset=mid*(s.pattern==Pattern::Pair?4.:1.65);
            px-=int(std::lround(offset*std::sin(axis)));py+=int(std::lround(offset*std::cos(axis)));
            break;
        }
        case Pattern::Triad:b=i==0?Bolt::Fire:i==1?Bolt::Spike:Bolt::Thunder;a+=mid*.19;break;
        case Pattern::Prism:
            b=i%3==0?Bolt::Fire:i%3==1?Bolt::Spike:Bolt::Thunder;
            a+=tau*i/count;break;
        case Pattern::Converge:{
            // Start four yards out. Aim at the center from the actual
            // rounded subtile so diagonal shots also meet at the mark.
            double outward=axis+tau*i/count;
            px+=int(std::lround(6*std::cos(outward)));
            py+=int(std::lround(6*std::sin(outward)));
            if(px<=0||py<=0)continue;
            a=std::atan2(double(y)-py,double(x)-px);
            break;
        }
        default:a+=tau*(i+double(c.step)/waves)/count;break;
        }
        emit(g,u,c,b,px,py,a);
    }
    return ++c.step<waves;
}
inline void Frame(void* g){
    if(!g||!Curses::Find||!Pulse::OriginalCreate)return;
    if(!reset(g))return;
    for(auto& c:queue)if(c.skill){
        if(!WorkshopPlayer::Current(sessionKey))return;
        auto* u=Curses::Find(g,0,c.owner);
        unsigned age=latest-c.frame;
        if(!Curses::Player(u)||AuraBuffs::Dead(u)||age>40||
           (c.area&&Barbarian::AuraArea&&Barbarian::AuraArea(u)!=c.area)){c={};continue;}
        sending=true;
        const bool repeat=advance(g,u,c,age);
        sending=false;
        if(!repeat)c={};
    }
}
}
