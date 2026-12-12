#include "sim/Scenarios.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

// The committed trace is produced by tools/Reference.mjs in the supplied
// game. It covers the whole journey, then accepts the Endless invitation.
namespace {
using namespace wild;
struct Hash {
    uint32_t value=2166136261u;
    void add(uint32_t n) { value=(value^n)*16777619u; }
    void at(V p) {
        add(int(std::floor(1000*p.x+.5)));
        add(int(std::floor(1000*p.z+.5)));
    }
    void exact(double x) {
        uint64_t bits;
        static_assert(sizeof(bits)==sizeof(x));
        std::memcpy(&bits,&x,sizeof(x));
        add(uint32_t(bits>>32)); add(uint32_t(bits));
    }
};
struct Trace {
    Hash state,contacts,loot,shots,native;
    int hits=0;
    void events(const World& w,int turn) {
        for(auto& e:w.events) {
            if(e.type==Effect::Hit) {
                ++hits;
                contacts.add(turn); contacts.add(e.id); contacts.add(e.amount);
                contacts.add(e.crit); contacts.at(e.pos);
            }
            native.add(int(e.type)); native.add(e.id); native.add(e.amount);
            native.exact(e.pos.x); native.exact(e.pos.z); native.exact(e.yaw);
        }
    }
    void frame(const Simulation& game,int turn) {
        const auto& w=game.state();
        const auto& p=w.hero;
        int damage=0;
        for(auto& slot:w.slots) damage+=int(slot.dealt);
        state.add(turn); state.add(w.ticks); state.add(p.hp);
        state.add(p.kills); state.add(p.level); state.add(p.xp);
        state.add(uint32_t(w.foes.size())); state.add(uint32_t(w.shots.size()));
        state.add(uint32_t(w.drops.size())); state.add(damage);
        state.at(p.pos);
        native.add(game.randomState()); native.add(w.stopFrames); native.add(int(w.phase));
        native.exact(p.pos.x); native.exact(p.pos.z); native.exact(p.stamina);
        for(auto& e:w.foes) {
            state.add(e.id); state.add(e.hp); state.at(e.pos);
            native.exact(e.pos.x); native.exact(e.pos.z); native.exact(e.wait);
        }
        for(auto& d:w.drops) { loot.add(d.id); loot.add(d.value); loot.at(d.pos); }
        for(auto& b:w.shots) {
            shots.add(b.id); shots.at(b.pos);
            native.exact(b.pos.x); native.exact(b.pos.z); native.exact(b.age);
        }
        native.add(state.value); native.add(loot.value); native.add(shots.value);
        native.add(contacts.value);
    }
};
struct Checkpoint {
    int turn,tick;
    uint32_t state,hits,loot,shots;
    int count;
};
bool run(int hz,std::vector<uint32_t>& baseline,const std::vector<Checkpoint>& original) {
    Simulation g;
    g.start(12);
    auto& w=g.state();
    Random cadence{0x976f};
    Trace trace;
    int cursor=0,drafts=0,frames=0;
    double leftover=0;
    bool valid=true;
    int bad[5]{};
    for(int turn=0;turn<5500;++turn) {
        if(w.phase!=Phase::Playing) return false;
        Input input=journey(w,turn);
        // Input decisions occur every five ticks or immediately after a
        // menu. Split presentation intervals at exactly those boundaries.
        double window=step*5;
        while(window>1e-10 && w.phase==Phase::Playing) {
            if(leftover<=1e-10) {
                leftover=hz?1./hz:(.001+cadence()*.036);
                ++frames;
            }
            double dt=std::min(leftover,window);
            trace.events(g.advance(dt,input),turn);
            window-=dt;
            leftover-=dt;
        }
        trace.frame(g,turn);
        if(hz==60) {
            baseline.push_back(trace.native.value);
            if(cursor<int(original.size()) && turn==original[cursor].turn) {
                auto& r=original[cursor++];
                const uint32_t actual[]={uint32_t(w.ticks),trace.state.value,trace.contacts.value,
                    trace.loot.value,trace.shots.value};
                const uint32_t expected[]={uint32_t(r.tick),r.state,r.hits,r.loot,r.shots};
                const char* names[]={"ticks","actors","hits","loot","spells"};
                for(int k=0;k<5;++k) if(actual[k]!=expected[k]) {
                    valid=false;
                    if(!bad[k]++) std::printf("First difference in %s by turn %d. Native %u, source %u, hits %d / %d\n",
                        names[k],turn,actual[k],expected[k],trace.hits,r.count);
                }
                if(trace.hits!=r.count) valid=false;
            }
        } else if(turn>=int(baseline.size()) || baseline[turn]!=trace.native.value) {
            std::printf("Diverged from the 60 Hz replay at turn %d, rate %d\n",turn,hz);
            return false;
        }
        if(w.phase==Phase::Draft) {
            ++drafts;
            if(!g.choose(pickBuild(w))) return false;
        }
        if(w.phase==Phase::Victory) {
            if(turn!=3666 || w.ticks!=17007 || w.hero.kills!=773 || w.hero.hp!=15) return false;
            g.continueEndless();
        }
    }
    if(hz==60 && (cursor!=int(original.size()) || cursor<90)) return false;
    std::printf("Rate %3d  %6d frames  %d ticks  %d hits  %d kills  %d drafts  digest %08X\n",
        hz,frames,w.ticks,trace.hits,w.hero.kills,drafts,trace.native.value);
    return valid && w.endless;
}
}
int main() {
    std::ifstream input("tests/journey.txt");
    std::vector<Checkpoint> original;
    Checkpoint c;
    while(input>>c.turn>>c.tick>>c.state>>c.hits>>c.loot>>c.shots>>c.count) original.push_back(c);
    if(!input.eof() || original.empty() || original.back().turn!=5499) {
        std::printf("Cannot read the complete source trace.\n");
        return 1;
    }
    std::vector<uint32_t> baseline;
    int errors=0;
    for(int hz:{60,30,90,120,144,165,240,359,0}) if(!run(hz,baseline,original)) ++errors;
    std::printf("Replay   %zu input windows, %zu trace checkpoints, 9 rates including jitter, %d failed\n",
        baseline.size(),original.size(),errors);
    return errors?1:0;
}
