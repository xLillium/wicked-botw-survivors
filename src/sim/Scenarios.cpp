#include "Scenarios.h"

namespace wild {
World& Scenario::empty(Simulation& game,uint32_t seed) {
    game.start(seed);
    auto& w=game.w;
    w.foes.clear(); w.drops.clear(); w.pots.clear(); w.ruins.clear();
    w.order.clear(); w.slots={}; w.events.clear();
    w.hero.needed=99999;
    game.spawnIn=1e9;
    game.milestone=3;
    return w;
}
Enemy& Scenario::foe(Simulation& game,Foe kind,V pos,int hp) {
    auto& e=game.spawn(kind,dist(pos,game.w.hero.pos),angle(pos-game.w.hero.pos));
    if(hp>0) e.hp=e.maxHp=hp;
    return e;
}
void Scenario::equip(Simulation& game,Relic id,int level,bool evolved) {
    auto& w=game.w;
    auto& slot=w.slots[int(id)];
    if(!slot.level) w.order.push_back(id);
    slot.level=level;
    slot.evolved=evolved;
}
bool Scenario::force(Simulation& game,const std::string& scene,uint32_t seed) {
    game.start(scene=="journey"?12:seed);
    if(scene=="intro" || scene=="journey") return true;
    if(scene=="crowd") {
        force(game,"swarm",seed);
        auto& world=game.w;
        world.hero.invincible=1e6;
        world.hero.needed=1000000000;
        world.hero.xp=0;
        for(auto& e:world.foes) e.hp=e.maxHp=680;
        fillCrowd(game);
        return true;
    }
    const bool dawn=scene=="meadow",relic=scene=="swarm",shrine=scene=="shrine";
    const bool endless=scene=="endless",boss=scene=="warden" || endless;
    if(!dawn && !relic && !shrine && !boss) return false;
    World& w=game.w;
    auto& p=w.hero;
    Random dice{seed^0xcf8123u};
    w.foes.clear();
    w.events.clear();
    int seconds=dawn?18:shrine?113:relic?184:endless?317:275;
    seek(game,seconds*60-18);
    game.spawnIn=1.1;
    game.milestone=dawn?0:shrine || relic?1:3;
    game.nextWarden=endless?360:0;
    w.endless=endless;
    w.wave=dawn?1:shrine?2:relic?3:endless?6:4;
    p.last=p.pos=dawn?V{-.55,6.12}:shrine?w.shrines[0].pos+V{1.46,1.08}:relic?V{12.85,10.64}:V{-1.25,4.76};
    p.yaw=-.85;
    p.level=dawn?5:shrine?14:relic?31:26;
    p.needed=6+p.level*27/10;
    p.xp=p.needed/3;
    p.kills=dawn?9:shrine?138:relic?429:614;
    auto give=[&](Relic r,int level,double delay,bool evolution=false) {
        equip(game,r,level,evolution);
        w.slots[int(r)].remaining=delay;
        if(evolution) {
            auto b=relics[int(r)].pair;
            w.blessings[int(b)]=1;
            w.blessingOrder.push_back(b);
        }
    };
    if(dawn) {
        give(Relic::Blade,2,.246);
        give(Relic::Rune,2,.063);
        give(Relic::Spirit,1,0);
    } else if(shrine) {
        give(Relic::Blade,4,.79);
        give(Relic::Rune,3,.43);
        give(Relic::Spirit,2,0);
        give(Relic::Ember,2,.78);
        p.hp=84;
        w.shrines[0].ticks=114;
        w.shrines[0].status=Shrine::Charging;
        auto& e=foe(game,Foe::Stalker,p.pos+V{-5.12,-4.43});
        e.wait=0;
        game.special(e);
        e.charge=.76;
    } else {
        for(auto& a:w.shrines) a.status=Shrine::Purified;
        give(Relic::Blade,5,relic?.21:.73,true);
        give(Relic::Rune,5,.67,relic);
        give(Relic::Spirit,relic?5:3,0,relic);
        give(Relic::Ember,relic?5:4,relic?.061:1.75,relic);
        give(Relic::Arrow,relic?5:2,relic?.013:1.5,relic);
        if(relic) give(Relic::Pulse,5,.58,true);
        p.maxHp=120;
        p.hp=boss?87:116;
        if(boss) {
            auto& e=foe(game,Foe::Warden,p.pos+V{.83,-7.12});
            e.enraged=true;
            e.hp=e.maxHp*43/100;
            e.wait=0;
            e.sequence=1;
            game.special(e);
            e.charge=.071;
        }
    }
    w.banner.clear(); w.bannerTime=0;
    int count=dawn?18:shrine?24:relic?76:38;
    for(int i=0;i<count;++i) {
        double a=i*2.39996323+dice()*.31;
        double radius=dawn?3.54+dice()*6.44:shrine?5.55+dice()*6:relic?3.48+dice()*9.22:7.1+dice()*6.61;
        V pos=p.pos+dir(a)*radius;
        auto kind=dice()<.46?Foe::Raider:Foe::Jelly;
        if(!dawn && i%5==1) kind=Foe::Skirmisher;
        if(!dawn && i%4==0) kind=Foe::Bat;
        if(dawn && i==0) { pos=p.pos+V{-3.11,-1.23}; kind=Foe::Raider; }
        if(boss && std::abs(pos.x)<4 && pos.z<p.pos.z) pos.x+=(pos.x<0?-5:5);
        auto& e=foe(game,kind,pos);
        e.yaw=angle(p.pos-e.pos);
    }
    if(dawn) for(V at:std::array<V,4>{{{-6.2,5.1},{-5.8,6.42},{1.73,9.12},{7.4,1.95}}})
        w.pots.push_back({game.nextId++,at});
    for(int i=0;i<(dawn?5:17);++i) {
        V at=p.pos+dir(dice()*tau)*(3.07+dice()*6.25);
        game.drop(i%4==1?Item::Crystal:Item::Shard,at,i%4==1?4:2);
    }
    w.events.clear();
    game.grid.rebuild(w.foes);
    return true;
}
void Scenario::fillCrowd(Simulation& game) {
    auto& w=game.w;
    // A repeatable load test. Replacements enter in a golden-angle ring.
    // Extra health keeps the stress population up between the large bursts.
    while(w.foes.size()<130) {
        int id=game.nextId;
        double a=id*2.39996323;
        double r=5.1+3.99*(.5+.5*math::sin(id*17.99));
        auto& e=foe(game,Foe(id%4),w.hero.pos+dir(a)*r,680);
        e.yaw=angle(w.hero.pos-e.pos);
    }
}
int pickBuild(const World& world) {
    int index=0,score=-1;
    for(int i=0;i<int(world.choices.size());++i) {
        auto c=world.choices[i];
        int value=c.type==Gift::Evolution?4:c.type==Gift::Relic?(c.level==1?3:2):1;
        if(value>score) { index=i; score=value; }
    }
    return index;
}
Input journey(const World& world,int turn) {
    double a=turn*.05;
    V goal=dir(a*.5)*12;
    for(auto& shrine:world.shrines) if(shrine.status==Shrine::Active || shrine.status==Shrine::Charging) {
        goal=shrine.pos;
        break;
    }
    for(auto& e:world.foes) if(e.boss()) { goal=e.pos+dir(a)*7; break; }
    V move=goal-world.hero.pos;
    return {move/std::max(1.,move.length()),false};
}
Input Pilot::next(const World& w,bool afterDraft) {
    if(!held || afterDraft) { held=5; last=journey(w,turn++); }
    --held;
    return last;
}
} // namespace wild
