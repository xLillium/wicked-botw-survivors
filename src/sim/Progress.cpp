#include "Simulation.h"

namespace wild {
const std::array<const char*,6> blessingNames={
    "Swiftleaf Feather","Hearty Truffle","Magnet Stone","Hylian Whetstone","Chrono Amber","Echo Prism"
};
const std::array<const char*,6> blessingEffects={
    "Move 8.5% faster and recover stamina 10% faster.",
    "Gain 20 maximum health and restore 20 health.",
    "Draw Spirit Shards from 1.25 metres farther away.",
    "Deal 14% more damage with every relic.",
    "Shorten all relic cooldowns by 7%.",
    "Widen all relic effects and spirit orbits by 9%."
};
const std::array<RelicInfo,6> relics={{
    {"Gale Blade","Tempest Sever",Blessing::Whetstone,.92,
        {"Wind Cleave","Backcut","Third Beat","Wind Edge","Dash Cut","Tempest Sever"},
        {"Sweep the nearest foe with a crescent of wind.",
         "Each swing sends a second crescent behind you.",
         "Every third swing spins through a full circle and throws foes back.",
         "Launch a piercing wind crescent with each slash.",
         "Slice every foe along your Wind-Dash.",
         "Spin on every swing. Every third swing sends four returning crescents. Critical hits leave cutting gusts."}},
    {"Rune Boomerang","Astral Chakram",Blessing::Feather,2.45,
        {"Rune Flight","Ricochet","Twin Arc","Catch and Throw","Rune Trail","Astral Chakram"},
        {"Throw a piercing rune that curves back to your hand.",
         "Bounce to a nearby foe on the way back.",
         "A second rune mirrors the first in a figure eight.",
         "Rethrow instantly on catch and deal double damage on the return.",
         "Leave a trail of damaging runes for one second.",
         "Twin chakrams spiral out as you run. Dash to slice through foes on recall."}},
    {"Spirit Orbs","Sanctuary Ring",Blessing::Prism,3.,
        {"Guiding Light","Breathing Orbit","Kindred Threads","Warding Lights","Seeker","Sanctuary Ring"},
        {"Call a spirit to orbit you and strike on contact.",
         "Two spirits sweep between near and distant foes.",
         "Three spirits weave threads of light that cut through foes.",
         "Orbiting spirits intercept hostile orbs.",
         "Every four seconds a spirit hunts an elite or boss and returns.",
         "Five spirits form a closed ring. Blocked projectiles become beams that seek enemies."}},
    {"Ember Bombs","Calamity Meteor",Blessing::Amber,3.4,
        {"Ember Lob","Scatter Sparks","Fuse Chain","Scorched Earth","Twin Lob","Calamity Meteor"},
        {"Lob a fiery bomb into the densest pack.",
         "Each blast scatters three bouncing embers that explode on landing.",
         "Slain foes explode in a chain reaction.",
         "Leave a burning crater that damages foes and shatters pots for two seconds.",
         "Lob a second bomb into another cluster of enemies.",
         "Freeze a pack in amber, then shatter it with a falling meteor and a storm of embers."}},
    {"Skyfall Arrows","Divine Barrage",Blessing::Magnet,2.8,
        {"Skyfall","Marked Prey","Rain Line","Shatterfall","Sky Pin","Divine Barrage"},
        {"Call down arrows of light on nearby foes.",
         "Mark the strongest visible foe. Arrows seek it and deal 50% more damage.",
         "Every third cast sweeps five arrows ahead of you.",
         "Killing strikes split into three ground-skimming shards.",
         "Pin enemies for half a second and interrupt their attacks.",
         "Pull enemies into a sky rune for one second, then rain twelve arrows on them."}},
    {"Gale Pulse","Zephyr Dominion",Blessing::Truffle,4.2,
        {"Wind Ring","Echo Ring","Updraft","Return to Sender","Second Wind","Zephyr Dominion"},
        {"Push enemies back and clear hostile orbs with an expanding ring.",
         "A smaller ring follows the first after 0.4 seconds.",
         "Lift foes into the air. Airborne foes take 30% more damage.",
         "Turn hostile orbs into wind shards that seek nearby foes.",
         "Restore health when a pulse hits eight or more enemies.",
         "A cyclone guards you. Each pulse grows with maximum health and grants a one-hit shield."}}
}};
const char* title(Choice c) {
    switch(c.type) {
    case Gift::Blessing: return blessingNames[c.id];
    case Gift::Relic: return relics[c.id].name;
    case Gift::Evolution: return relics[c.id].evolution;
    default: return "Heart Bloom";
    }
}
const char* description(Choice c) {
    switch(c.type) {
    case Gift::Blessing: return blessingEffects[c.id];
    case Gift::Relic: return relics[c.id].description[c.level-1];
    case Gift::Evolution: return relics[c.id].description[5];
    default: return "Restore half your maximum health.";
    }
}

void Simulation::draft() {
    w.phase=Phase::Draft;
    w.hero.motion=Motion::Rise;
    w.choices.clear();
    std::array<Choice,12> pool{};
    int n=0;
    for(int i=0;i<6;++i) {
        const auto& s=w.slots[i];
        if(s.level<5) pool[n++]={Gift::Relic,i,s.level+1};
        else if(!s.evolved && w.rank(relics[i].pair)>0 && w.choices.size()<3)
            w.choices.push_back({Gift::Evolution,i,5});
    }
    for(int i=0;i<6;++i) if(w.blessings[i]<5) pool[n++]={Gift::Blessing,i,w.blessings[i]+1};
    for(int i=n-1;i>0;--i) std::swap(pool[i],pool[int(rng()*(i+1))]);
    for(int i=0;i<n && w.choices.size()<3;++i) w.choices.push_back(pool[i]);
    if(w.choices.empty()) w.choices.push_back({});
    emit(Effect::Level,w.hero.pos).amount=w.hero.level;
}
bool Simulation::choose(int index) {
    if(w.phase!=Phase::Draft || index<0 || index>=int(w.choices.size())) return false;
    auto c=w.choices[index];
    auto& p=w.hero;
    switch(c.type) {
    case Gift::Relic:
        if(!w.slots[c.id].level) w.order.push_back(Relic(c.id));
        ++w.slots[c.id].level;
        break;
    case Gift::Blessing:
        if(!w.blessings[c.id]) w.blessingOrder.push_back(Blessing(c.id));
        ++w.blessings[c.id];
        if(c.id==int(Blessing::Truffle)) { p.hp+=20; p.maxHp+=20; }
        if(c.id==int(Blessing::Magnet)) p.pickup+=1.25;
        break;
    case Gift::Evolution: {
        w.slots[c.id].evolved=true;
        Event event;
        event.type=Effect::Evolve; event.pos=p.pos; event.relic=Relic(c.id); event.evolved=true;
        pending.push_back(event);
        banner(std::string(relics[c.id].evolution)+" awakened",3);
        break;
    }
    case Gift::Heal: p.hp=std::min(p.maxHp,p.hp+p.maxHp/2); break;
    }
    w.choices.clear();
    w.phase=Phase::Playing;
    p.motion=Motion::Idle;
    return true;
}
} // namespace wild
