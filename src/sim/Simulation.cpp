#include "Simulation.h"

namespace wild {
double ground(V p) {
    double d = p.length(), rim = std::max(0., d-42) * .1;
    return (math::sin(p.x*.085)*math::cos(p.z*.075)*.65 + math::sin((p.x+p.z)*.045)*.35)
        * smooth((d-9.5)/8) + rim*rim*1.4;
}

const Enemy* World::boss() const {
    for(const auto& e:foes) if(e.id==bossId && e.hp>0) return &e;
    return nullptr;
}

void Grid::rebuild(const std::vector<Enemy>& actors) {
    head.fill(-1);
    next.resize(actors.size());
    // Reverse insertion preserves spawn order within a cell, including ties.
    for(int i=int(actors.size())-1; i>=0; --i) {
        V p=actors[i].pos;
        int& first=head[cell(p.x)*side+cell(p.z)];
        next[i]=first;
        first=i;
    }
}

Simulation::Simulation(uint32_t seed) : rng{seed} { layout(); }
void Simulation::reset(uint32_t seed, Bonuses stats) {
    const double ratio=aspect;
    *this=Simulation(seed);
    aspect=ratio;
    bonuses=stats;
    Player& p=w.hero;
    p.hp=p.maxHp=100+stats.hp;
    p.stamina=p.maxStamina=100+stats.stamina;
    p.pickup=3.3*stats.pickup;
}
void Simulation::layout() {
    w.foes.reserve(256);
    w.shots.reserve(384);
    w.drops.reserve(512);
    w.events.reserve(128);
    children.reserve(64);
    w.order.reserve(6);
    w.blessingOrder.reserve(6);
    w.choices.reserve(3);
    w.order.push_back(Relic::Blade);
    w.slots[0].level=1;
    w.shrines[0]={Shrine::Active,dir(-.75*pi)*22};
    w.shrines[1]={Shrine::Dormant,dir(.75*pi)*22};
    w.shrines[2]={Shrine::Dormant,{0,22}};
    for(int i=0;i<10;++i) {
        double a=(i+.25+.4*rng())*tau/10;
        double r=(i%2)?31+rng()*6:13+rng()*3;
        w.ruins.push_back({dir(a)*r,.85+rng()*.6,i%3==0});
    }
    while(w.pots.size()<14) {
        double a=rng()*tau;
        V at=dir(a)*(11+27*rng());
        bool ok=true;
        for(auto o:w.ruins) if(dist(at,o.pos)<o.radius+1) ok=false;
        for(auto o:w.shrines) if(dist(at,o.pos)<4) ok=false;
        for(auto o:w.pots) if(dist(at,o.pos)<1.5) ok=false;
        if(ok) w.pots.push_back({nextId++,at});
    }
}

void Simulation::start(uint32_t seed, Bonuses stats) {
    reset(seed,stats);
    w.phase=Phase::Playing;
    for(int i=0;i<8;++i) spawn(i%3==2 ? Foe::Raider : Foe::Jelly,4.4+i*.83,i*2.4+rng()*.4);
}
void Simulation::setAspect(double value) {
    if(std::isfinite(value) && value>0) aspect=std::clamp(value,.35,3.2);
}
void Simulation::pause(bool paused) {
    if(paused && w.phase==Phase::Playing) {
        w.phase=Phase::Paused;
        accumulator=0;
        dashQueued=false;
        w.trauma=0;
    } else if(!paused && w.phase==Phase::Paused) w.phase=Phase::Playing;
}
void Simulation::continueEndless() {
    if(w.phase!=Phase::Victory) return;
    w.phase=Phase::Playing;
    w.endless=true;
    w.wave=5;
    w.hero.motion=Motion::Idle;
    w.hero.invincible=1;
    nextWarden=0;
    accumulator=0;
    banner("Endless Wilds",2.5);
}
void Simulation::banner(std::string text,double duration,bool boss) {
    w.bossBanner=boss;
    w.banner=std::move(text);
    w.bannerTime=duration;
}
Event& Simulation::emit(Effect type,V at,Relic id,double radius,double yaw,V target) {
    Event& e=w.events.emplace_back();
    e.type=type;
    e.pos=at;
    e.target=target;
    e.relic=id;
    e.radius=radius;
    e.yaw=yaw;
    e.evolved=id!=Relic::None && w.slot(id).evolved;
    return e;
}

const World& Simulation::advance(double seconds,Input in) {
    ++w.batch;
    w.events.clear();
    w.events.swap(pending);
    if(w.phase!=Phase::Playing) return w;
    if(!std::isfinite(in.move.x)) in.move.x=0;
    if(!std::isfinite(in.move.z)) in.move.z=0;
    if(std::isfinite(seconds)) accumulator+=std::clamp(seconds,0.,.25);
    if(in.dash && !dashHeld) dashQueued=true;
    dashHeld=in.dash;
    while(accumulator+1e-10>=step && w.phase==Phase::Playing) {
        accumulator=std::max(0.,accumulator-step);
        tick(in);
    }
    if(w.phase!=Phase::Playing) {
        accumulator=0;
        dashQueued=false;
        w.trauma=0;
    }
    return w;
}
void Simulation::tick(Input in) {
    Player& p=w.hero;
    w.trauma=decay(w.trauma,4.6*step);
    p.last=p.pos;
    for(auto& e:w.foes) e.last=e.pos;
    for(auto& b:w.shots) { b.last=b.pos; b.lastY=b.y; }
    if(w.stopFrames>0) { --w.stopFrames; return; }
    ++w.ticks;
    secondsPlayed+=step;
    w.bannerTime=decay(w.bannerTime);
    if(!w.bannerTime) w.banner.clear();
    impactLock=decay(impactLock);
    attackTime=decay(attackTime);
    streakTime=decay(streakTime);
    comboTime=decay(comboTime);
    if(!streakTime) p.streak=0;
    move(in);
    direct();
    creatures();
    if(w.phase==Phase::Playing) arsenal();
    if(w.phase==Phase::Playing) hostileShots();
    if(w.phase==Phase::Playing) shrines();
    reap();
    if(w.phase==Phase::Playing) collect();
    if(w.phase==Phase::Playing)
        p.motion=p.dashing?Motion::Dash:p.hurt>0?Motion::Hurt:attackTime>0?p.attack:
            p.speed>3.1?Motion::Run:p.speed>.18?Motion::Walk:Motion::Idle;
}
void Simulation::slide(V& p,double radius,bool flying) const {
    if(!flying) for(const auto& o:w.ruins) {
        double gap=radius+o.radius;
        V v=p-o.pos;
        if(v.sq()<gap*gap) p=o.pos+(v.sq()>1e-16?v.unit():V{1,0})*gap;
    }
    if(p.sq()>(boundary-radius)*(boundary-radius)) p*=(boundary-radius)/p.length();
}
void Simulation::move(Input in) {
    Player& p=w.hero;
    const int feather=w.rank(Blessing::Feather);
    double mag=in.move.length();
    p.invincible=decay(p.invincible);
    p.hurt=decay(p.hurt);
    if(dashQueued && !dashLeft && p.stamina>=35) {
        dashLeft=.24;
        dashAngle=mag>.05?angle(in.move):p.yaw;
        p.stamina-=35;
        p.invincible=std::max(.24,p.invincible);
        emit(Effect::Dash,p.pos,Relic::None,0,dashAngle);
    }
    dashQueued=false;
    p.dashing=dashLeft>0;
    if(p.dashing) {
        p.yaw=dashAngle;
        p.vel=dir(p.yaw)*((18+feather)*std::min(1.,dashLeft/step));
        dashLeft=decay(dashLeft);
        p.dashProgress=1-dashLeft/.24;
    } else {
        p.dashProgress=0;
        p.stamina=std::min(p.maxStamina,p.stamina+26*(1+.1*feather)*bonuses.regen*step);
        V wanted=(in.move/std::max(1.,mag))*(5.8*bonuses.speed*(1+.085*feather));
        p.vel=mix(p.vel,wanted,1-math::exp(-(p.hurt>0?6.:mag>.02?17.:22.)*step));
        if(mag>.05) p.yaw=angle(in.move);
    }
    p.pos+=p.vel*step;
    slide(p.pos,.43);
    p.vel=(p.pos-p.last)/step;
    p.speed=p.vel.length();
}
void Simulation::shrines() {
    Player& p=w.hero;
    for(auto& a:w.shrines) {
        if(a.status!=Shrine::Active && a.status!=Shrine::Charging) continue;
        if(dist(a.pos,p.pos)>3) {
            a.status=Shrine::Active;
            a.ticks=0;
            return;
        }
        a.status=Shrine::Charging;
        if(++a.ticks<210) return;
        a.status=Shrine::Purified;
        for(auto& b:w.shrines) if(b.status==Shrine::Dormant) { b.status=Shrine::Active; break; }
        emit(Effect::Purify,a.pos,Relic::None,10).id=int(&a-w.shrines.data());
        circle(a.pos,10,110,Relic::None,16);
        p.hp=std::min(p.maxHp,p.hp+35);
        drop(Item::Chest,a.pos,1);
        w.trauma=.75;
        banner("Shrine purified",2.5);
        return;
    }
}

void Simulation::drop(Item kind,V at,int value) { w.drops.push_back({nextId++,kind,at,value}); }
void Simulation::collect() {
    Player& p=w.hero;
    for(auto& d:w.drops) {
        d.age+=step;
        double r=dist(p.pos,d.pos);
        if(d.age>.15 && r<p.pickup) d.drawn=true;
        if(!d.drawn) continue;
        if(r>.58) {
            d.pull=std::min(.75,d.pull+step);
            d.pos=mix(d.pos,p.pos,sat((5+72*d.pull*d.pull)*step/r));
            if(dist(p.pos,d.pos)>.58) continue;
        }
        combo=comboTime>0?combo+1:0;
        comboTime=.8;
        auto& e=emit(Effect::Collect,d.pos);
        e.item=d.kind; e.amount=d.value; e.extra=combo;
        if(d.kind==Item::Heart) p.hp=std::min(p.maxHp,p.hp+d.value);
        else if(d.kind==Item::Chest) ++chests;
        else if(d.kind==Item::Magnet) {
            for(auto& shard:w.drops) if(shard.kind<=Item::Gem) shard.drawn=true;
        } else p.xp+=d.value;
        d.value=0;
    }
    w.drops.erase(std::remove_if(w.drops.begin(),w.drops.end(),[](auto& d){return !d.value;}),w.drops.end());
    if(p.xp>=p.needed) {
        p.xp-=p.needed;
        ++p.level;
        p.needed=6+p.level*27/10;
        draft();
    } else if(chests>0) { --chests; draft(); }
}

void Simulation::hurt(int amount,V source) {
    Player& p=w.hero;
    if(p.invincible>0 || w.phase!=Phase::Playing) return;
    if(p.shield) {
        p.shield=false;
        p.invincible=.55;
        w.trauma=std::max(.28,w.trauma);
        emit(Effect::Absorb,p.pos,Relic::Pulse,2.8);
        return;
    }
    p.hp=std::max(0,p.hp-amount);
    p.hurt=.25;
    p.invincible=.85;
    p.vel=dir(angle(p.pos-source))*6;
    w.trauma=std::max(.58,w.trauma);
    emit(Effect::Hurt,p.pos).amount=amount;
    if(p.hp<=0) {
        w.phase=Phase::Defeat;
        p.motion=Motion::Defeat;
        p.speed=0;
        p.vel={};
    }
}
Simulation::Result Simulation::hit(Enemy& e,double amount,Relic source,double push,V origin,double chance) {
    if(e.hp<=0 || w.phase!=Phase::Playing) return {};
    bool armed=source!=Relic::None;
    bool crit=armed && rng()<chance;
    double power=armed?(1+.14*w.rank(Blessing::Whetstone))*bonuses.damage:1;
    int dmg=int(std::round(amount*power*(e.lift>0?1.3:1.)*(crit?1.8:1.)));
    int dealt=std::min(dmg,e.hp);
    if(origin.x==e.pos.x && origin.z==e.pos.z) origin=w.hero.pos;
    const auto hitAngle=angle(e.pos-origin);
    V impulse=dir(hitAngle);
    if(armed) {
        w.slots[int(source)].dealt+=dealt;
        auto& event=emit(Effect::Hit,e.pos,source,e.radius,hitAngle);
        event.id=e.id; event.foe=e.kind; event.crit=crit; event.amount=dmg;
        event.heavy=crit||push>=6.5||dmg>=45||(event.evolved&&dmg>=30);
    }
    e.hp-=dealt;
    e.flash=1;
    if(e.hp>0 && !e.frozen()) {
        V kick=impulse*(push*(e.boss()?.18:1.));
        e.recoil+=kick;
        e.vel+=kick;
    }
    w.trauma=std::max(w.trauma,e.hp==0?.56:crit?.48:.09);
    if((crit||e.hp==0) && impactLock<=0) {
        w.stopFrames=e.hp==0?4:3;
        impactLock=.25;
    }
    if(e.hp>0) return {dealt,crit,false};
    Player& p=w.hero;
    ++p.kills;
    p.streak=streakTime>0?p.streak+1:1;
    streakTime=2;
    Event& death=emit(Effect::Kill,e.pos,source,e.radius,hitAngle);
    death.id=e.id; death.foe=e.kind; death.elite=e.elite;
    bool medium=e.elite || e.kind==Foe::Skirmisher;
    drop(e.boss()?Item::Gem:medium?Item::Crystal:Item::Shard,e.pos,e.boss()?16:medium?4:2);
    if(e.boss()) {
        drop(Item::Chest,e.pos,1);
        emit(Effect::BossKill,e.pos).foe=e.kind;
        w.stopFrames=7;
        w.trauma=.9;
        if(w.bossId==e.id) w.bossId=0;
        if(e.kind==Foe::Warden && !w.endless) {
            w.phase=Phase::Victory;
            p.motion=Motion::Victory;
        }
    }
    return {dealt,crit,true};
}
void Simulation::breakPot(Pot& pot,double amount) {
    pot.hp=std::max(0.,pot.hp-amount);
    if(!pot.broken()) return;
    emit(Effect::Smash,pot.pos);
    double roll=rng();
    if(roll<.35) drop(Item::Heart,pot.pos,28);
    else if(roll<.58) drop(Item::Magnet,pot.pos,1);
    else drop(Item::Gem,pot.pos,10);
}
void Simulation::circle(V at,double r,double amount,Relic source,double push) {
    area(at,r,amount,source,push,[](V,int,double){return true;},[](Enemy&,Result){});
}
} // namespace wild
