#pragma once
#include "Math.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace wild {
constexpr double pi = 3.14159265358979323846, tau = pi * 2, step = 1.0 / 60, boundary = 46;
constexpr uint32_t defaultSeed = 0x57494c44;
inline double sat(double v) { return std::clamp(v, 0., 1.); }
inline double smooth(double v) { v = sat(v); return v * v * (3 - 2 * v); }
inline double approach(double a, double b, double rate, double dt = step) { return a + (b - a) * (1 - math::exp(-rate * dt)); }
// Ability thresholds follow the source's double-precision countdowns.
// Only the fixed-step accumulator uses a tolerance. Rounding timers early
// shifts ricochets and can change which target rolls the next critical hit.
inline double decay(double a, double by = step) { return std::max(0.,a-by); }

struct V {
    double x = 0, z = 0;
    V operator+(V b) const { return {x + b.x, z + b.z}; }
    V operator-(V b) const { return {x - b.x, z - b.z}; }
    V operator*(double f) const { return {x * f, z * f}; }
    V operator/(double f) const { return {x / f, z / f}; }
    V& operator+=(V b) { return *this = *this + b; }
    V& operator-=(V b) { return *this = *this - b; }
    V& operator*=(double f) { return *this = *this * f; }
    double dot(V b) const { return x * b.x + z * b.z; }
    V side() const { return {z,-x}; }
    double sq() const { return dot(*this); }
    double length() const {
        // Match the source's scaled 2D hypotenuse, including near-coincident
        // contacts. Avoid overflow from large but finite analog input.
        double m=std::max(std::abs(x),std::abs(z));
        if(!m) return 0;
        double a=x/m,b=z/m;
        return m*std::sqrt(a*a+b*b);
    }
    V unit() const { double d = length(); return d > 1e-9 ? *this / d : V{0,1}; }
};
inline V dir(double a) { return {math::sin(a),math::cos(a)}; }
inline double angle(V v) { return math::atan2(v.x,v.z); }
inline double dist(V a,V b) { return (a-b).length(); }
inline V mix(V a,V b,double u) { return a+(b-a)*u; }
inline double lineDist(V p,V a,V b) {
    V v=b-a;
    return dist(p,a+v*sat((p-a).dot(v)/std::max(1e-10,v.sq())));
}
double ground(V p);

struct Random {
    uint32_t state = defaultSeed;
    double operator()() {
        // Mulberry32. All overflowing arithmetic here is explicitly unsigned.
        uint32_t t = state += 0x6d2b79f5u;
        t = (t ^ (t >> 15)) * (t | 1u);
        t ^= t + (t ^ (t >> 7)) * (t | 61u);
        return (t ^ (t >> 14)) / 4294967296.;
    }
};
enum class Phase { Title, Playing, Draft, Paused, Victory, Defeat };
enum class Motion { Idle, Walk, Run, Turn, Dash, Left, Right, Spin, Cast, Hurt, Rise, Victory, Defeat };
enum class Foe { Jelly, Raider, Bat, Skirmisher, Stalker, Warden };
enum class Attack { None, Lunge, Laser, Slam, Volley };
enum class Item { Shard, Crystal, Gem, Heart, Magnet, Chest };
enum class Relic { Blade, Rune, Spirit, Ember, Arrow, Pulse, None };
enum class Blessing { Feather, Truffle, Magnet, Whetstone, Amber, Prism };
enum class Gift { Relic, Blessing, Evolution, Heal };
enum class Bolt {
    Slash, Spin, WindEdge, DashCut, Gust, Tempest, Boomerang, RuneTrail, Chakram, Spirit,
    Bomb, Spark, Fuse, Crater, Meteor, Arrow, Fragment, Vortex, Pulse, Reflected, Cyclone, Malice
};
enum class Effect {
    Cast, Hit, Kill, Dash, Hurt, Collect, Level, Evolve, Purify, Smash, Awaken, BossKill,
    Blast, Slam, Laser, Strike, Backcut, ThirdBeat, Edge, DashCut, Cross, Gust, Ricochet,
    Twins, Catch, RuneTrail, Recall, Surge, Breathe, Threads, Ward, Seek, Refract, Scatter,
    Chain, Burn, TwinLob, Freeze, Shatter, Mark, Rain, Splinter, Pin, Vortex, Barrage,
    Echo, Lift, Reflect, Heal, Shield, Absorb, Enrage, Volley
};

struct Input { V move; bool dash = false; };
struct Bonuses {
    int hp = 0, stamina = 0;
    double damage = 1, speed = 1, regen = 1, pickup = 1, rupees = 1;
};
struct Event {
    Effect type = Effect::Cast;
    V pos, target;
    double radius = 0, yaw = 0;
    int id = 0, amount = 0, extra = 0;
    Relic relic = Relic::None;
    Foe foe = Foe::Jelly;
    Item item = Item::Shard;
    bool evolved = false, crit = false, heavy = false, elite = false;
};
struct Player {
    V pos, last, vel;
    double yaw = 0, speed = 0, stamina = 100, maxStamina = 100, pickup = 3.3;
    int hp = 100, maxHp = 100, level = 1, xp = 0, needed = 6, kills = 0, streak = 0;
    double invincible = 0, hurt = 0, dashProgress = 0;
    bool dashing = false, shield = false;
    Motion motion = Motion::Idle, attack = Motion::Left;
    int sequence = 0;
};
struct Enemy {
    int id = 0;
    Foe kind = Foe::Jelly;
    V pos, last, vel, recoil, target;
    int hp = 0, maxHp = 0;
    bool elite = false, enraged = false, marked = false;
    double radius = 0, yaw = 0, flash = 0, walk = 0, amber = 0, pin = 0, lift = 0;
    Attack attack = Attack::None;
    double progress = 0, reach = 0, wait = 0, charge = 0, windup = 0, burst = 0, aim = 0;
    int sequence = 0, volleys = 0;
    bool boss() const { return kind == Foe::Warden || kind == Foe::Stalker; }
    bool frozen() const { return amber > 0 || pin > 0; }
};
struct Drop {
    int id;
    Item kind;
    V pos;
    int value;
    bool drawn = false;
    double age = 0, pull = 0;
};
struct Obstacle { V pos; double radius; bool arch; };
struct Pot { int id; V pos; double hp = 15; bool broken() const { return hp <= 0; } };
struct Shrine {
    enum Status { Dormant, Active, Charging, Purified } status = Dormant;
    V pos;
    int ticks = 0;
    double progress() const { return ticks / 210.; }
};
struct Contact { int id; double until; };
struct Shot {
    int id = 0;
    Bolt kind = Bolt::Slash;
    Relic relic = Relic::None;
    V pos, last, origin, target, vel;
    double y = 1, lastY = 1, yaw = 0, heading = 0, phase = 0, age = 0, duration = 1;
    double damage = 0, radius = 0, reach = 0, timer = 0, turn = 0;
    int level = 1, count = 0, index = 0, targetId = 0;
    bool evolved = false, returning = false, used = false, echo = false;
    std::vector<Contact> contacts;
    bool done() const { return age >= duration; }
    double fraction() const { return sat(age / duration); }
    bool admit(int object, double gap = 1e12);
};
struct Slot {
    int level = 0;
    bool evolved = false;
    double remaining = 0, cooldown = 0;
    int64_t dealt = 0;
    double power(double base) const { return base * (1+.16*(level-1)) * (evolved ? 1.42 : 1); }
};
struct Choice {
    Gift type = Gift::Heal;
    int id = 0, level = 0;
};
struct RelicInfo {
    const char* name;
    const char* evolution;
    Blessing pair;
    double interval;
    std::array<const char*,6> moves, description;
};
extern const std::array<RelicInfo,6> relics;
extern const std::array<const char*,6> blessingNames, blessingEffects, enemies;
extern const std::array<const char*,5> waves;
const char* title(Choice option);
const char* description(Choice option);
struct World {
    Phase phase = Phase::Title;
    Player hero;
    int ticks = 0, wave = 1, bossId = 0, stopFrames = 0;
    bool endless = false, bossBanner = false;
    double warmth = 0, trauma = 0, bannerTime = 0;
    std::string banner;
    std::array<Slot,6> slots{};
    std::array<int,6> blessings{};
    std::vector<Relic> order;
    std::vector<Blessing> blessingOrder;
    std::vector<Choice> choices;
    std::vector<Enemy> foes;
    std::vector<Drop> drops;
    std::vector<Shot> shots;
    std::vector<Obstacle> ruins;
    std::vector<Pot> pots;
    std::array<Shrine,3> shrines{};
    std::vector<Event> events;
    uint64_t batch = 0;
    double elapsed() const { return ticks * step; }
    int rank(Blessing b) const { return blessings[int(b)]; }
    const Slot& slot(Relic r) const { return slots[int(r)]; }
    const Enemy* boss() const;
    const char* waveName() const { return waves[std::min(wave,5)-1]; }
};
class Grid {
    static constexpr int side = 26;
    std::array<int,side*side> head{};
    std::vector<int> next;
    static int cell(double x) { return std::clamp(int(std::floor(x*.25))+side/2,0,side-1); }
public:
    void rebuild(const std::vector<Enemy>& actors);
    template<class Fn> void visit(V at,double r,Fn f) const {
        for(int x=cell(at.x-r); x<=cell(at.x+r); ++x)
            for(int z=cell(at.z-r); z<=cell(at.z+r); ++z)
                for(int i=head[x*side+z];i>=0;i=next[i]) f(i);
    }
};
struct Scenario;
class Simulation {
public:
    explicit Simulation(uint32_t seed=defaultSeed);
    void reset(uint32_t seed=defaultSeed, Bonuses stats={});
    void start(uint32_t seed=defaultSeed, Bonuses stats={});
    void setAspect(double aspect);
    void pause(bool paused);
    bool choose(int index);
    void continueEndless();
    const World& advance(double seconds,Input input={});
    const World& state() const { return w; }
    double interpolation() const { return w.phase == Phase::Playing ? sat(accumulator/step) : 1.; }
    uint32_t randomState() const { return rng.state; }
private:
    friend struct Scenario;
    World w;
    Grid grid;
    Random rng;
    Bonuses bonuses;
    std::vector<Event> pending;
    int nextId=1, combo=0, chests=0, milestone=0;
    double aspect=16./9, accumulator=0, dashLeft=0, dashAngle=0, comboTime=0;
    double attackTime=0, streakTime=0, impactLock=0, spawnIn=1.25;
    bool dashQueued=false, dashHeld=false, dashingLast=false;
    int swings=0, rains=0, lastMark=0;
    double chakraAngle=0, chakraRadius=3.1, recall=0, echoTime=0, echoDamage=0, echoReach=0;
    // The original director and orbit phases advance by repeated addition.
    // Keep that clock separate from the exact integer display tick counter.
    double seekerTime=1.4,secondsPlayed=0,nextWarden=0;
    std::vector<Contact> threadHits, recallHits, dashHits;
    std::vector<Shot> children;
    bool updatingShots=false;
    void layout();
    void tick(Input input);
    void move(Input input);
    void slide(V& at,double r,bool fly=false) const;
    void shrines();
    void collect();
    void draft();
    void banner(std::string text,double duration,bool boss=false);
    Event& emit(Effect effect,V pos,Relic relic=Relic::None,double radius=0,double yaw=0,V target={});
    void drop(Item item,V pos,int value);
    void hurt(int amount,V source);
    struct Result { int dealt=0; bool crit=false, killed=false; };
    Result hit(Enemy& e,double damage,Relic source,double push,V origin,double crit=.09);
    void breakPot(Pot& pot,double amount);
    void direct();
    Enemy& spawn(Foe kind,double radius,double yaw);
    bool special(Enemy& e);
    void creatures();
    void malice(V at,double yaw,double speed,double radius=.38,double life=3.3,double turn=0);
    void hostileShots();
    void reap();
    Enemy* nearest(V at,double range,int except=0,bool eliteOnly=false);
    Enemy* cluster(double radius,const V* excluded=nullptr);
    void arsenal();
    void persistent();
    void cast(Relic id,double interval);
    Shot& shot(Bolt kind,Relic id,V at,V target,double duration,double radius,double damage,
               double yaw=0,double reach=0,double phase=0);
    void flight(Shot& s);
    void blade(Shot& s);
    void rune(Shot& s);
    void spirit(Shot& s);
    void ember(Shot& s);
    void arrows(Shot& s);
    void pulse(Shot& s);
    void connections();
    void gust(V at,double power);
    void trail(Shot& s,double multiple);
    void reflect(Shot& s);
    void explode(Shot& s);
    int active(Bolt kind) const;
    template<class Filter, class OnHit>
    void area(V at,double r,double amount,Relic source,double push,Filter accept,OnHit after,double crit=.09) {
        grid.visit(at,r+2.5,[&](int i) {
            Enemy& e=w.foes[i];
            if (e.hp>0 && dist(at,e.pos)<=r+e.radius && accept(e.pos,e.id,e.radius)) {
                Result result=hit(e,amount,source,push,at,crit);
                if (result.dealt) after(e,result);
            }
        });
        for(auto& p:w.pots)
            if(!p.broken() && dist(at,p.pos)<=r+.45 && accept(p.pos,p.id,.45)) breakPot(p,amount);
    }
    void circle(V at,double r,double amount,Relic source,double push);
};
} // namespace wild
