#pragma once
#include "Simulation.h"

namespace wild {
// Scripted fixtures use the same director, damage, draft and projectile code
// as normal runs. None of these mutators are used by live game input.
struct Scenario {
    static World& empty(Simulation& game,uint32_t seed=12);
    static Enemy& foe(Simulation& game,Foe kind,V pos,int hp=0);
    static Enemy& polar(Simulation& game,Foe kind,double radius,double yaw,int hp) {
        auto& e=game.spawn(kind,radius,yaw);
        e.hp=e.maxHp=hp;
        return e;
    }
    static void equip(Simulation& game,Relic id,int level,bool evolved=false);
    static World& state(Simulation& game) { return game.w; }
    static void fire(Simulation& game,V pos,double yaw,double speed) { game.malice(pos,yaw,speed); }
    static void draft(Simulation& game) { game.draft(); }
    static void fillCrowd(Simulation& game);
    static void hurt(Simulation& game,int amount) { game.hurt(amount,{}); }
    static void seek(Simulation& game,int tick) {
        game.w.ticks=tick;
        game.secondsPlayed=tick*step;
    }
    static void advanceDirector(Simulation& game,int milestone) { game.milestone=milestone; }
    static void drop(Simulation& game,Item item,V pos,int amount) { game.drop(item,pos,amount); }
    static int strike(Simulation& game,Enemy& e,double dmg,Relic r=Relic::None,double crit=0.) {
        return game.hit(e,dmg,r,0,game.w.hero.pos,crit).dealt;
    }
    static bool force(Simulation& game,const std::string& scene,uint32_t seed=defaultSeed);
};
int pickBuild(const World& world);
Input journey(const World& world,int turn);
// A navigation decision every five fixed steps, shortened by draft boundaries.
struct Pilot {
    int turn=0,held=0;
    Input last;
    Input next(const World& w,bool afterDraft);
};
} // namespace wild
