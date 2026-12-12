#include "Simulation.h"

namespace wild {
namespace {
struct Profile { int hp; double speed,radius; int contact; };
constexpr Profile stats[] = {
    {16,1.75,.52,8}, {29,2.55,.55,11}, {13,3.85,.38,7},
    {49,2.85,.62,13}, {490,1.9,1.22,16}, {1600,2.3,1.9,22}
};
constexpr int encounters[]={105,210,270};
constexpr double beamLength=22;
}
const std::array<const char*,6> enemies={"Chuchu","Boko Raider","Dusk Keese","Lizal Skirmisher","Ancient Stalker","Ancient Warden Colossus"};
const std::array<const char*,5> waves={"Meadow Awakening","Dusk Swarm","Relic Surge","The Ancient Warden","Endless Wilds"};

Enemy& Simulation::spawn(Foe kind,double radius,double yaw) {
    auto& e=w.foes.emplace_back();
    auto& p=w.hero;
    const auto& spec=stats[int(kind)];
    e.kind=kind;
    e.id=nextId++;
    e.elite=!e.boss() && secondsPlayed>70 && rng()<.08;
    double scaling=1+std::min(.7,secondsPlayed*.0018)+(w.endless?std::max(0.,secondsPlayed-270)*.005:0);
    e.hp=e.maxHp=int(std::round(spec.hp*scaling*(e.elite?2:1)));
    e.radius=spec.radius*(e.elite?1.18:1);
    e.pos=p.pos+dir(yaw)*radius;
    e.walk=rng()*tau;
    e.target=p.pos;
    e.yaw=yaw+pi;
    if(e.pos.length()>boundary-e.radius && p.pos.length()>boundary-radius*.5)
        e.pos=p.pos+dir(angle(p.pos*(-1))+(rng()-.5)*1.8)*radius;
    slide(e.pos,e.radius);
    e.last=e.pos;
    e.aim=yaw;
    e.wait=e.boss()?1:2+rng()*2;
    if(e.boss()) {
        w.bossId=e.id;
        emit(Effect::Awaken,e.pos).foe=kind;
        banner(std::string(enemies[int(kind)])+" awakens",3,true);
    }
    return e;
}
void Simulation::direct() {
    double t=secondsPlayed;
    int stage=t<60?0:t<135?1:t<225?2:3;
    w.wave=w.endless?5+int(std::max(0.,t-270)/45):stage+1;
    w.warmth=smooth((t-45)/225);
    if(milestone<3 && t>=encounters[milestone]) {
        spawn(milestone==2?Foe::Warden:Foe::Stalker,12,rng()*tau);
        ++milestone;
    }
    if(w.endless && !nextWarden) nextWarden=t+45;
    if(w.endless && t>=nextWarden) {
        spawn(Foe::Warden,13,rng()*tau);
        nextWarden+=45;
    }
    spawnIn=decay(spawnIn);
    if(spawnIn>0) return;
    spawnIn=std::max(.31,1.8-t*.0045);
    int cap=std::min(210,24+int(t*.42));
    int count=std::min(cap-int(w.foes.size()),1+stage+(w.endless?2:0));
    double yaw=rng()*tau;
    for(int i=0;i<count;++i) {
        double f=rng();
        Foe kind=t>72&&f<.18?Foe::Skirmisher:t>=60&&f<.43?Foe::Bat:f>.65?Foe::Raider:Foe::Jelly;
        spawn(kind,11+rng()*6,yaw+i*.18);
    }
}
void Simulation::malice(V at,double yaw,double speed,double radius,double life,double turn) {
    Shot& s=shot(Bolt::Malice,Relic::None,at,at,life,radius,14,yaw);
    s.y=s.lastY=.85;
    s.vel=dir(yaw)*speed;
    s.turn=turn;
}

bool Simulation::special(Enemy& e) {
    if(!e.boss() && e.kind!=Foe::Skirmisher) return false;
    bool warden=e.kind==Foe::Warden,stalker=e.kind==Foe::Stalker;
    auto& p=w.hero;
    if(warden && !e.enraged && e.hp*2<=e.maxHp) {
        e.enraged=true;
        e.sequence=0;
        e.wait=std::min(e.wait,1.85);
        banner("The Warden surges with malice",2.4,true);
        emit(Effect::Enrage,e.pos).foe=e.kind;
    }
    if(e.burst>0) {
        e.burst=decay(e.burst);
        e.vel=dir(e.aim)*14;
        return true;
    }
    if(e.charge>0) {
        e.charge=decay(e.charge);
        e.progress=1-e.charge/e.windup;
        if(e.attack==Attack::Laser && e.progress<=.58) {
            double delta=angle(p.pos-e.pos)-e.aim;
            e.aim+=math::atan2(math::sin(delta),math::cos(delta))*(1-math::exp(-10*step));
            e.target=e.pos+dir(e.aim)*beamLength;
        }
        e.yaw=e.aim;
        e.vel*=.8;
        if(e.charge>0) return true;
        switch(e.attack) {
        case Attack::Slam:
            emit(Effect::Slam,e.target,Relic::None,e.reach);
            w.trauma=std::max(w.trauma,.55);
            if(dist(p.pos,e.target)<=e.reach) hurt(27,e.pos);
            break;
        case Attack::Lunge: e.burst=.48; break;
        case Attack::Laser: {
            V forward=dir(e.aim),delta=p.pos-e.pos;
            double along=delta.dot(forward);
            if(along>=0 && along<=beamLength && std::abs(delta.dot(forward.side()))<=e.reach+.42) hurt(20,e.pos);
            emit(Effect::Laser,e.pos,Relic::None,e.reach,e.aim,e.target).id=e.id;
            for(double offset:{0.,.45,.9}) malice(e.pos-forward*offset,e.aim,24,.34,beamLength/24.);
            break;
        }
        case Attack::Volley: {
            const int count=warden?(e.enraged?16:14):7;
            bool alternate=(e.volleys++%2)!=0;
            emit(Effect::Volley,e.pos,Relic::None,e.radius,e.aim).amount=count;
            for(int i=0;i<count;++i) {
                double a=e.aim+(warden?tau*(i+(alternate?.5:0.))/count:(i-3)*.19);
                double speed=warden?(e.enraged?8.2:6.5):8+std::abs(i-3)*.32;
                malice(e.pos+dir(a)*e.radius,a,speed,.38,3.3,warden?(alternate?-1:1)*(e.enraged?.36:.24):0);
            }
            break;
        }
        default: break;
        }
        e.attack=Attack::None;
        e.progress=e.reach=0;
        e.wait=warden?(e.enraged?1.85:2.35):stalker?2.4:3.2;
        return true;
    }
    e.wait=decay(e.wait);
    if(e.wait>0 || dist(e.pos,p.pos)>(e.boss()?18:8)) return false;
    e.attack=!e.boss()?Attack::Lunge:(e.sequence%(e.enraged?3:2))?Attack::Volley:
        stalker?Attack::Laser:Attack::Slam;
    ++e.sequence;
    e.windup=e.charge=e.attack==Attack::Lunge?.72:e.attack==Attack::Laser?1.15:
        e.attack==Attack::Slam?1.2:stalker?.95:1.05;
    e.aim=angle(p.pos-e.pos);
    e.progress=.001;
    e.reach=1;
    e.target=p.pos;
    if(e.attack==Attack::Laser) {
        e.reach=.65;
        e.yaw=e.aim;
        e.target=e.pos+dir(e.aim)*beamLength;
    } else if(e.attack==Attack::Slam) {
        e.reach=e.enraged?4.5:4.1;
        e.target+=p.vel*std::min(.28,3.5/std::max(p.vel.length(),.01));
    }
    return true;
}

void Simulation::creatures() {
    grid.rebuild(w.foes);
    const double damping=math::exp(-8*step);
    const V player=w.hero.pos;
    for(auto& e:w.foes) {
        bool flying=e.kind==Foe::Bat;
        const Profile& spec=stats[int(e.kind)];
        e.vel-=e.recoil;
        e.flash=decay(e.flash,step*4.8);
        if(e.frozen()) {
            if(e.amber>0) e.amber=decay(e.amber);
            else {
                e.pin=decay(e.pin);
                if(e.attack!=Attack::None || e.burst>0) {
                    e.charge=e.burst=e.progress=e.reach=0;
                    e.wait=std::max(e.wait,1.4);
                    e.attack=Attack::None;
                }
            }
            e.vel=e.recoil={};
            continue;
        }
        e.recoil*=damping;
        if(e.lift>0) {
            e.lift=decay(e.lift);
            e.vel=e.recoil;
            e.pos+=e.vel*step;
            slide(e.pos,e.radius,flying);
            continue;
        }
        e.walk+=step*(flying?8:4);
        if(!special(e)) {
            double d=dist(e.pos,player),yaw=angle(player-e.pos),speed=spec.speed;
            e.yaw=yaw;
            switch(e.kind) {
            case Foe::Jelly: speed*=.8+.65*math::sin(e.walk); break;
            case Foe::Bat: yaw+=.62*math::sin(e.walk*.7); break;
            case Foe::Skirmisher: if(d>4) yaw+=std::copysign(.65,math::cos(double(e.id))); break;
            case Foe::Raider: yaw+=.22*math::sin(e.id+d*.2); break;
            case Foe::Stalker: if(d<8) yaw+=d<4?pi:pi*.48; break;
            default: break;
            }
            V wanted=dir(yaw)*speed;
            grid.visit(e.pos,2.4,[&](int i) {
                const Enemy& other=w.foes[i];
                V v=e.pos-other.pos;
                double gap=e.radius+other.radius;
                if(v.sq()<gap*gap && v.sq()>1e-6) {
                    double distance=v.length();
                    wanted+=v*(((gap-distance)*4)/distance);
                }
            });
            e.vel=mix(e.vel,wanted,1-math::exp(-7*step));
        }
        if(e.attack==Attack::Laser) e.vel=e.recoil={};
        e.vel+=e.recoil;
        e.pos+=e.vel*step;
        slide(e.pos,e.radius,flying);
        if(e.attack==Attack::None && dist(e.pos,player)<e.radius+.43)
            hurt(spec.contact+(e.burst>0?5:0),e.pos);
    }
    grid.rebuild(w.foes);
}

void Simulation::hostileShots() {
    for(auto& s:w.shots) {
        if(s.kind!=Bolt::Malice || s.done()) continue;
        s.age+=step;
        if(s.turn!=0) {
            s.yaw+=s.turn*step;
            s.vel=dir(s.yaw)*s.vel.length();
        }
        s.pos+=s.vel*step;
        if(dist(s.pos,w.hero.pos)<=s.radius+.42) {
            hurt(14,s.pos);
            s.age=s.duration;
        }
    }
}
void Simulation::reap() {
    w.foes.erase(std::remove_if(w.foes.begin(),w.foes.end(),[](auto& e){return e.hp<=0;}),w.foes.end());
    w.shots.erase(std::remove_if(w.shots.begin(),w.shots.end(),[](auto& s){return s.done();}),w.shots.end());
    if(!w.bossId) for(const Enemy& e:w.foes) if(e.boss()) {
        if(!w.bossId || e.kind==Foe::Warden) w.bossId=e.id;
        if(e.kind==Foe::Warden) break;
    }
}
} // namespace wild
