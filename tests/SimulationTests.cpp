#include "sim/Scenarios.h"
#include "sim/Profile.h"
#include <fstream>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace wild;
namespace {
int checks=0,failed=0,cases=0;
const char* current="";
#define CHECK(expr) do { ++checks; if(!(expr)) { std::printf("FAIL %s:%d  %s\n",current,__LINE__,#expr); ++failed; } } while(false)
#define CASE(name) current=name; ++cases
bool close(double a,double b,double tol=1e-6) { return std::abs(a-b)<=tol; }
int count(const World& w,Bolt kind) {
    return int(std::count_if(w.shots.begin(),w.shots.end(),[&](auto& b){return b.kind==kind;}));
}
struct Trace {
    int effects[128]{},shots[32]{};
    bool saw(Effect e) const { return effects[int(e)]>0; }
    int peak(Bolt kind) const {return shots[int(kind)];}
    void observe(const World& w) {
        for(auto& e:w.events) ++effects[int(e.type)];
        int frame[32]{};
        for(auto& b:w.shots) {
            int k=int(b.kind);
            shots[k]=std::max(shots[k],++frame[k]);
        }
    }
};
Trace run(Simulation& game,int frames,Input input={}) {
    Trace trace;
    for(int i=0;i<frames;++i) trace.observe(game.advance(step,input));
    return trace;
}

void journeyTest() {
    CASE("Original public API run, seed 12");
    Simulation game;
    game.start(12);
    const auto& w=game.state();
    std::vector<Foe> bosses;
    for(int turn=0;turn<5500 && w.phase==Phase::Playing;++turn) {
        game.advance(1./12,journey(w,turn));
        for(auto& e:w.events) if(e.type==Effect::Awaken) bosses.push_back(e.foe);
        if(w.phase==Phase::Draft) CHECK(game.choose(pickBuild(w)));
    }
    std::printf("seed 12  %.2f sec  hp %d  kills %d  level %d  bosses %zu\n",w.elapsed(),w.hero.hp,w.hero.kills,w.hero.level,bosses.size());
    CHECK((bosses==std::vector<Foe>{Foe::Stalker,Foe::Stalker,Foe::Warden}));
    for(auto& s:w.shrines) CHECK(s.status==Shrine::Purified);
    CHECK(w.phase==Phase::Victory);
    CHECK(w.elapsed()>=270 && w.hero.hp>0);
    game.continueEndless();
    CHECK(w.endless && w.phase==Phase::Playing);
}

void basics() {
    Simulation g;
    CASE("Seeded layout and randomness");
    g.reset(12);
    auto layout=g.state();
    CHECK(layout.pots.size()==14 && layout.ruins.size()==10);
    for(auto& pot:layout.pots) {
        CHECK(pot.pos.length()>10);
        for(auto& obstacle:layout.ruins) CHECK(dist(pot.pos,obstacle.pos)>obstacle.radius+1);
    }
    g.reset(13);
    CHECK(g.state().pots[0].pos.x!=layout.pots[0].pos.x);
    g.reset(12);
    CHECK(g.state().pots[0].pos.x==layout.pots[0].pos.x);
    CASE("Unbatched and batched ticks publish identical event streams");
    Simulation a,b;
    a.start(12); b.start(12);
    Scenario::state(a).hero.needed=Scenario::state(b).hero.needed=10000;
    for(int i=0;i<400;++i) {
        Input in{dir(i*.01),i%67==0};
        std::vector<Event> ev;
        for(int j=0;j<4;++j) {
            auto& w=a.advance(step,in);
            ev.insert(ev.end(),w.events.begin(),w.events.end());
        }
        auto& w=b.advance(4*step,in);
        CHECK(a.randomState()==b.randomState());
        CHECK(w.ticks==a.state().ticks && w.hero.pos.x==a.state().hero.pos.x && w.hero.pos.z==a.state().hero.pos.z);
        CHECK(w.events.size()==ev.size());
        for(size_t j=0;j<std::min(ev.size(),w.events.size());++j)
            CHECK(ev[j].type==w.events[j].type && ev[j].id==w.events[j].id && ev[j].amount==w.events[j].amount);
    }
    CASE("Constrained movement, finite input and obstacles");
    auto& w=Scenario::empty(g);
    auto& p=w.hero;
    Input east{{1,0},false};
    CHECK(g.advance(NAN,east).ticks==0);
    CHECK(g.advance(-1,east).ticks==0);
    CHECK(g.advance(1,{{NAN,0},false}).ticks==15 && !p.speed);
    double first=g.advance(step,east).hero.speed;
    run(g,18,east);
    CHECK(p.speed>5 && p.speed>first);
    run(g,30); CHECK(p.speed<.01);
    p.pos={0,.65};
    w.ruins.push_back({{2,0},1,false});
    for(int i=0;i<70;++i) {
        g.advance(step,east);
        CHECK(dist(p.pos,{2,0})>=1.43-1e-8);
    }
    CHECK(p.pos.x>3 && p.pos.z>.65);
    p.pos={45,0}; run(g,60,east); CHECK(p.pos.length()<=45.57+1e-8);
    CASE("Wind-Dash edge buffering, cost, protection and recovery");
    Scenario::empty(g);
    g.advance(.003,{{1,0},true});
    CHECK(!p.dashing);
    g.advance(step-.003,east);
    CHECK(p.dashing && p.stamina==65);
    Scenario::hurt(g,70);
    CHECK(p.hp==100);
    run(g,14,east);
    CHECK(close(p.pos.x,4.32));
    run(g,60,east);
    CHECK(close(p.stamina,91));
    auto dash=run(g,140,{{1,0},true});
    CHECK(dash.effects[int(Effect::Dash)]==1);
    CASE("Pause, hit-stop buffer, death and reset");
    g.pause(true);
    int t=w.ticks; run(g,40); CHECK(w.ticks==t && w.phase==Phase::Paused);
    g.pause(false);
    w.stopFrames=3;
    g.advance(step,east);
    g.advance(step,{{1,0},true});
    run(g,2);
    CHECK(p.dashing && w.ticks==t+1);
    run(g,24);
    Scenario::hurt(g,1000); CHECK(w.phase==Phase::Defeat && p.motion==Motion::Defeat);
    g.start(); CHECK(w.foes.size()==8 && p.hp==100 && w.ticks==0);
    CASE("Magnetic pickup, combo and excess experience");
    Scenario::empty(g);
    p.needed=6;
    Scenario::drop(g,Item::Magnet,{},1);
    Scenario::drop(g,Item::Gem,{17,0},10);
    Scenario::drop(g,Item::Shard,{17,0},2);
    auto pickups=run(g,120);
    CHECK(pickups.effects[int(Effect::Collect)]==3);
    CHECK(w.phase==Phase::Draft && p.level==2 && p.xp==6 && w.choices.size()==3);
    CHECK(!g.choose(3) && g.choose(0) && !g.choose(0));
    CASE("Continuous shrine occupation, heal, wave and chest");
    Scenario::empty(g); p.hp=50;
    p.pos=w.shrines[0].pos;
    run(g,209); CHECK(w.shrines[0].ticks==209);
    p.pos={}; g.advance(step); CHECK(!w.shrines[0].ticks);
    p.pos=w.shrines[0].pos;
    run(g,209); Scenario::foe(g,Foe::Raider,p.pos+V{4,0});
    auto shrine=run(g,40);
    CHECK(shrine.effects[int(Effect::Purify)]==1 && w.foes.empty());
    CHECK(w.shrines[1].status==Shrine::Active && p.hp==85 && p.level==1 && w.phase==Phase::Draft);
    CASE("Single-use breakable pots and seeded drops");
    bool kinds[6]{};
    for(int i=1;i<=64;++i) {
        Scenario::empty(g,i);
        Scenario::equip(g,Relic::Blade,1);
        w.pots.push_back({300,{0,2}});
        auto pots=run(g,9);
        CHECK(pots.effects[int(Effect::Smash)]==1 && w.pots[0].broken() && w.drops.size()==1);
        if(!w.drops.empty()) kinds[int(w.drops[0].kind)]=true;
    }
    CHECK(kinds[int(Item::Heart)] && kinds[int(Item::Magnet)] && kinds[int(Item::Gem)]);
    CASE("Blessing ranks and draft evolution prerequisites");
    for(int i=0;i<6;++i) {
        Scenario::empty(g);
        Scenario::equip(g,Relic(i),5);
        w.blessings[(int(relics[i].pair)+1)%6]=1;
        Scenario::draft(g);
        for(auto c:w.choices) CHECK(c.type!=Gift::Evolution);
        w.blessings[int(relics[i].pair)]=1;
        Scenario::draft(g);
        CHECK(w.choices[0].type==Gift::Evolution && w.choices[0].id==i);
        CHECK(g.choose(0) && w.slots[i].evolved);
        CHECK(g.advance(0).events.size()==1 && w.events[0].type==Effect::Evolve);
        CHECK(g.advance(0).events.empty());
    }
    Scenario::empty(g);
    for(int i=0;i<6;++i) { Scenario::equip(g,Relic(i),5,true); w.blessings[i]=5; }
    p.hp=7;
    Scenario::draft(g);
    CHECK(w.choices.size()==1 && w.choices[0].type==Gift::Heal && g.choose(0) && p.hp==57);
    Scenario::empty(g);
    for(int i=0;i<6;++i) {
        w.phase=Phase::Draft; w.choices={{Gift::Blessing,i,1}}; CHECK(g.choose(0));
    }
    CHECK(p.maxHp==120 && p.hp==120 && close(p.pickup,4.55));
    p.stamina=0;
    run(g,60,east);
    CHECK(close(p.stamina,28.6) && p.speed>6.28);
    auto& target=Scenario::foe(g,Foe::Warden,p.pos+V{3,0});
    CHECK(Scenario::strike(g,target,100,Relic::Blade)==114);
    Scenario::equip(g,Relic::Blade,1);
    g.advance(step);
    CHECK(close(w.slots[0].remaining,.92*.93-step));
    CHECK(!w.shots.empty() && close(w.shots.front().radius,3.84*1.09));
}

void milestones() {
    Simulation g;
    auto& w=Scenario::state(g);
    auto& p=w.hero;
    auto setup=[&](Relic r,int level) {
        Scenario::empty(g);
        Scenario::equip(g,r,std::min(5,level),level==6);
        p.invincible=200;
    };
    auto target=[&](V at,int hp=500) -> Enemy& { return Scenario::foe(g,Foe::Raider,at,hp); };
    for(int id=0;id<6;++id) {
        CASE(relics[id].name);
        setup(Relic(id),1);
        target({0,2.7});
        CHECK(run(g,100).saw(Effect::Cast) && w.slots[id].dealt>0);
        for(int i=0;i<6;++i) CHECK(relics[id].description[i][0] && relics[id].moves[i][0]);
    }
    CASE("Backcut strikes behind hero");
    setup(Relic::Blade,2); target({0,2}); target({0,-2.5});
    CHECK(run(g,10).saw(Effect::Backcut) && w.foes[0].hp<500 && w.foes[1].hp<500);
    CASE("Third Beat spin and knockback");
    setup(Relic::Blade,3); target({3,0});
    auto tr=run(g,160);
    CHECK(tr.saw(Effect::ThirdBeat) && tr.peak(Bolt::Spin)==1 && w.slots[0].dealt>0);
    CASE("Wind Edge pierces");
    setup(Relic::Blade,4); target({0,2}); target({0,5.4});
    CHECK(run(g,35).saw(Effect::Edge) && w.foes[1].hp<500);
    CASE("Dash Cut independent of regular attack");
    setup(Relic::Blade,5); w.slots[0].remaining=5; target({2.4,0});
    CHECK(run(g,18,{{1,0},true}).saw(Effect::DashCut) && w.foes[0].hp<500);
    CASE("Tempest Sever cross, returning edges and critical gusts");
    setup(Relic::Blade,6);
    for(int i=0;i<26;++i) target(dir(i*tau/26)*4,3000);
    tr=run(g,250);
    CHECK(tr.saw(Effect::Cross) && tr.peak(Bolt::WindEdge)>=4 && tr.peak(Bolt::Tempest)==1);
    CHECK(tr.saw(Effect::Gust) && tr.peak(Bolt::Gust)<=6);
    CASE("Ricochet follows live target");
    setup(Relic::Rune,2); target({0,6}); target({3,10});
    CHECK(run(g,85).saw(Effect::Ricochet));
    CASE("Twin Arc mirrored wings");
    setup(Relic::Rune,3); tr=run(g,10);
    CHECK(tr.saw(Effect::Twins) && w.shots.size()==2 && close(w.shots[0].pos.x,-w.shots[1].pos.x));
    CASE("Catch and Throw reuses both flights for one minute");
    setup(Relic::Rune,4); tr=run(g,3600);
    CHECK(tr.effects[int(Effect::Catch)]>140 && w.shots.size()==2 && tr.peak(Bolt::Boomerang)==2);
    CASE("Rune Trail bounded duration");
    setup(Relic::Rune,5); tr=run(g,300);
    CHECK(tr.peak(Bolt::RuneTrail)>4 && tr.peak(Bolt::RuneTrail)<=28 && tr.peak(Bolt::Boomerang)==2);
    CASE("Evolution finishes airborne throws and ends Catch and Throw");
    setup(Relic::Rune,5); run(g,9);
    w.blessings[int(relics[int(Relic::Rune)].pair)]=1;
    Scenario::draft(g);
    CHECK(w.choices[0].type==Gift::Evolution && g.choose(0));
    run(g,1);
    CHECK(count(w,Bolt::Chakram)==2 && count(w,Bolt::Boomerang)==2);
    tr=run(g,124);
    CHECK(!tr.saw(Effect::Catch) && !count(w,Bolt::Boomerang) && count(w,Bolt::Chakram)==2);
    CASE("Astral Chakram speed scaling and moving recall");
    setup(Relic::Rune,6);
    run(g,90,{{1,0}});
    CHECK(count(w,Bolt::Chakram)==2 && dist(w.shots[0].pos,p.pos)>5);
    int recalls=0;
    for(int i=0;i<18;++i) {
        g.advance(step,{{1,0},i==0});
        for(auto& ev:w.events) if(ev.type==Effect::Recall) {
            ++recalls;
            CHECK(lineDist(p.pos,ev.pos,ev.target)<1e-5);
        }
    }
    CHECK(recalls==2);
    CASE("Breathing Orbit");
    setup(Relic::Spirit,2); tr=run(g,40);
    double outer=w.shots.front().pos.length();
    run(g,75);
    CHECK(tr.saw(Effect::Breathe) && tr.peak(Bolt::Spirit)==2 && outer-w.shots.front().pos.length()>1);
    CASE("Kindred Threads damage between spirits");
    setup(Relic::Spirit,3);
    auto& e=target(dir(pi/3)*1.6);
    tr=run(g,2);
    CHECK(tr.peak(Bolt::Spirit)==3 && tr.effects[int(Effect::Threads)]>=2 && e.hp<500);
    CASE("Warding Lights");
    setup(Relic::Spirit,4); Scenario::fire(g,{0,3.2},pi,6);
    CHECK(run(g,2).saw(Effect::Ward) && !count(w,Bolt::Malice));
    CASE("Seeker chooses distant elite and returns");
    setup(Relic::Spirit,5); target({2,0},2000);
    auto& elite=target({0,32},3000); elite.elite=true;
    tr=run(g,165);
    CHECK(tr.saw(Effect::Seek) && elite.hp<3000 && dist(w.shots.front().pos,p.pos)<5);
    CASE("Sanctuary intercepts every incoming angle and refracts across the map");
    setup(Relic::Spirit,6); target({35,0},10000);
    for(int i=0;i<12;++i) Scenario::fire(g,dir(i*tau/12)*3,i*tau/12+pi,7);
    tr=run(g,3);
    CHECK(tr.peak(Bolt::Spirit)==5 && tr.effects[int(Effect::Refract)]==12 && w.foes[0].hp<10000);
    CASE("Scatter Sparks");
    setup(Relic::Ember,2); target({0,5});
    tr=run(g,100); CHECK(tr.peak(Bolt::Spark)==3 && tr.effects[int(Effect::Scatter)]==3);
    CASE("Fuse Chain");
    setup(Relic::Ember,3); target({0,4},1);
    tr=run(g,70); CHECK(tr.saw(Effect::Chain) && tr.peak(Bolt::Fuse)==1);
    CASE("Scorched Earth breaks a fresh pot after the explosion");
    setup(Relic::Ember,4); target({0,5});
    run(g,48); w.pots.push_back({777,{0,5}});
    CHECK(run(g,50).saw(Effect::Smash) && w.pots[0].broken());
    CASE("Twin Lob finds distinct packs");
    setup(Relic::Ember,5);
    for(int i=0;i<4;++i) {target({.5*i,4});target({.5*i,-4});}
    CHECK(run(g,1).saw(Effect::TwinLob) && count(w,Bolt::Bomb)==2 && dist(w.shots[0].target,w.shots[1].target)>6);
    CASE("Calamity Meteor stasis, shatter, storm");
    setup(Relic::Ember,6); target({0,6},500);
    CHECK(run(g,1).saw(Effect::Freeze));
    V frozen=w.foes[0].pos;
    run(g,31); CHECK(dist(frozen,w.foes[0].pos)==0 && w.foes[0].amber>0);
    tr=run(g,20);
    CHECK(tr.saw(Effect::Shatter) && tr.saw(Effect::Burn) && w.foes[0].hp<400);

    CASE("Marked Prey prioritizes the strongest visible foe");
    setup(Relic::Arrow,2); target({0,-4}); target({0,14},20000);
    CHECK(run(g,1).saw(Effect::Mark) && w.foes[0].marked && !w.foes[1].marked);
    run(g,23); CHECK(w.foes[0].hp<=462);
    CASE("Rain Line fires five on every third cast");
    setup(Relic::Arrow,3); tr=run(g,360);
    CHECK(tr.saw(Effect::Rain) && tr.peak(Bolt::Arrow)==5);
    CASE("Shatterfall fragments on kill");
    setup(Relic::Arrow,4); target({0,4},1);
    tr=run(g,32); CHECK(tr.saw(Effect::Splinter) && tr.peak(Bolt::Fragment)==3);
    CASE("Sky Pin interrupts a windup");
    setup(Relic::Arrow,5);
    auto& lizard=Scenario::foe(g,Foe::Skirmisher,{0,4},900);
    lizard.wait=.01;
    run(g,2); CHECK(lizard.attack==Attack::Lunge);
    tr=run(g,28); CHECK(tr.saw(Effect::Pin) && lizard.pin>0 && lizard.attack==Attack::None && !lizard.charge);
    CASE("Divine Barrage pulls then rains exactly twelve strikes");
    setup(Relic::Arrow,6); target({0,3},4000); target({4,3});
    tr=run(g,60); CHECK(tr.saw(Effect::Barrage) && tr.peak(Bolt::Arrow)==12 && dist(w.foes[0].pos,w.foes[1].pos)<1.5);
    CHECK(run(g,100).effects[int(Effect::Strike)]==12);
    CASE("Pulse clears orbs before they hit");
    setup(Relic::Pulse,1); p.invincible=0; Scenario::fire(g,{0,1.3},pi,5);
    run(g,20); CHECK(!count(w,Bolt::Malice) && p.hp==100);
    CASE("Echo Ring on the source's first step after the 0.4 s countdown");
    setup(Relic::Pulse,2);
    CHECK(!run(g,25).saw(Effect::Echo));
    CHECK(run(g,1).saw(Effect::Echo) && count(w,Bolt::Pulse)==2);
    CASE("Updraft vulnerability");
    setup(Relic::Pulse,3);
    auto& raised=target({0,5.4});
    CHECK(run(g,32).saw(Effect::Lift) && raised.lift>0);
    CHECK(Scenario::strike(g,raised,100,Relic::Blade)==130);
    CASE("Return to Sender");
    setup(Relic::Pulse,4);
    Scenario::fire(g,{0,3},pi,5); target({0,9});
    tr=run(g,40); CHECK(tr.saw(Effect::Reflect) && tr.peak(Bolt::Reflected)==1 && w.foes[0].hp<500);
    CASE("Second Wind heals once for eight hits");
    setup(Relic::Pulse,5); p.hp=40;
    for(int i=0;i<8;++i) target(dir(i*tau/8)*3);
    tr=run(g,24); CHECK(tr.effects[int(Effect::Heal)]==1 && p.hp==48);
    CASE("Zephyr Dominion shield, permanent cyclone and health scaling");
    setup(Relic::Pulse,6); p.invincible=0; p.hp=p.maxHp=200;
    run(g,1);
    CHECK(p.shield && count(w,Bolt::Cyclone)==1);
    for(auto& s:w.shots) if(s.kind==Bolt::Pulse) CHECK(s.reach>13);
    Scenario::hurt(g,50); CHECK(!p.shield && p.hp==200);
    run(g,42); Scenario::hurt(g,50); CHECK(p.hp==150);
    CASE("Vortex and cyclone cannot move frozen or pinned actors");
    setup(Relic::Pulse,6); Scenario::equip(g,Relic::Arrow,5,true);
    target({0,2}).amber=2; target({2,0}).pin=2;
    run(g,35);
    CHECK(dist(w.foes[0].pos,{0,2})<1e-8 && dist(w.foes[1].pos,{2,0})<1e-8);
}

void encounters() {
    Simulation g;
    auto& w=Scenario::empty(g);
    CASE("Milestones and recurring Wardens");
    Scenario::advanceDirector(g,0);
    int order=0;
    for(int time:{105,210,270}) {
        Scenario::seek(g,time*60-1); g.advance(step);
        CHECK(w.boss() && w.boss()->kind==(order++<2?Foe::Stalker:Foe::Warden));
        auto& e=w.foes.back();
        Scenario::strike(g,e,e.hp);
        if(w.phase!=Phase::Victory) run(g,10);
    }
    CHECK(w.phase==Phase::Victory && w.warmth==1);
    g.continueEndless(); w.hero.invincible=100;
    run(g,2709); CHECK(w.endless && w.boss() && w.boss()->kind==Foe::Warden);
    if(w.boss()) Scenario::strike(g,w.foes.back(),100000);
    CHECK(w.phase==Phase::Playing);
    CASE("Attack anticipation and lunge");
    Scenario::empty(g);
    auto& l=Scenario::foe(g,Foe::Skirmisher,{0,5}); l.wait=0; run(g,1);
    CHECK(l.attack==Attack::Lunge && l.progress>0);
    run(g,46); CHECK(l.burst>0 && l.vel.length()>13);
    CASE("Locked Stalker beam can be dodged or absorbed");
    for(bool dodge:{false,true}) {
        Scenario::empty(g);
        auto& st=Scenario::foe(g,Foe::Stalker,{0,-6});
        st.wait=0; run(g,48);
        CHECK(st.attack==Attack::Laser && st.progress>.58 && close(dist(st.target,st.pos),22));
        V locked=st.target;
        if(dodge) w.hero.pos.x+=3;
        run(g,15); CHECK(dist(locked,st.target)<1e-7);
        auto tr=run(g,14); CHECK(tr.saw(Effect::Laser) && w.hero.hp==(dodge?100:80));
        st.wait=0; run(g,3); CHECK(st.attack==Attack::Volley);
        tr=run(g,60); CHECK(tr.saw(Effect::Volley) && tr.peak(Bolt::Malice)==7);
    }
    CASE("Warden predictive slam and staggered spiral");
    for(bool angry:{false,true}) {
        Scenario::empty(g);
        auto& boss=Scenario::foe(g,Foe::Warden,{0,-6});
        if(angry) boss.hp=boss.maxHp/2;
        boss.wait=0;
        run(g,1); CHECK(boss.attack==Attack::Slam && close(boss.reach,angry?4.5:4.1));
        CHECK(run(g,72).saw(Effect::Slam) && w.hero.hp==73);
        w.hero.invincible=20;
        boss.wait=0; run(g,1); CHECK(boss.attack==Attack::Volley);
        auto tr=run(g,64);
        CHECK(tr.peak(Bolt::Malice)==(angry?16:14));
        if(!w.shots.empty()) {
            double before=w.shots.front().yaw;
            run(g,2);
            CHECK(!w.shots.empty() && w.shots.front().yaw>before);
        }
        boss.wait=0; run(g,1); CHECK(boss.attack==(angry?Attack::Volley:Attack::Slam));
    }
}

void profileTests() {
    CASE("Ledger, discoveries and incremental Endless payout");
    Simulation g;
    Profile p;
    RunLedger ledger;
    ledger.begin(p);
    auto& w=Scenario::empty(g);
    Scenario::equip(g,Relic::Blade,5,true);
    auto& e=Scenario::foe(g,Foe::Warden,{0,7});
    Scenario::strike(g,e,e.hp);
    w.ticks=275*60;
    w.hero.kills=200;
    w.shrines[0].status=Shrine::Purified;
    CHECK(ledger.observe(p,w) && !ledger.observe(p,w));
    CHECK(p.codex[23].count==1 && p.codex[6].count==1 && p.unlocked()==3);
    CHECK(ledger.settle(p,w)==50+27+12+25+50);
    CHECK(!ledger.settle(p,w) && p.victories==1 && p.runs==1);
    g.continueEndless();
    w.ticks+=100*60; w.hero.kills+=20;
    CHECK(ledger.settle(p,w)==15 && p.victories==1 && p.runs==1);
    CHECK(p.rupees==179 && p.bestKills==220 && p.bestSeconds==375);
    CASE("Upgrade costs, refund, bonuses and save integrity");
    Profile store;
    CHECK(!store.buy(0) && !store.buy(-1) && !store.buy(6));
    store.rupees=store.lifetime=10000;
    for(int i=0;i<6;++i) {
        for(int j=0;j<5;++j) CHECK(store.buy(i));
        CHECK(store.price(i)<0 && !store.buy(i));
    }
    CHECK(store.rupees+store.spent()==store.lifetime);
    auto bonus=store.bonuses();
    CHECK(bonus.hp==50 && bonus.stamina==60 && close(bonus.speed,1.2) && close(bonus.damage,1.3));
    CHECK(close(bonus.pickup,1.5) && close(bonus.regen,1.4) && close(bonus.rupees,1.75));
    g.start(14,bonus);
    CHECK(w.hero.maxHp==150 && w.hero.stamina==160 && close(w.hero.pickup,4.95));
    store.settings.calm=true;
    auto file=std::filesystem::temp_directory_path()/("wildsong-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".save");
    auto first=store.serialize();
    Profile copy;
    CHECK(store.save(file) && copy.load(file) && copy.serialize()==first);
    CHECK(store.refund()>0 && store.rupees==10000 && !store.refund());
    CHECK(store.save(file) && copy.load(file) && copy.rupees==10000);
    std::ofstream(file,std::ios::trunc)<<"torn write";
    CHECK(copy.load(file) && copy.serialize()==first);
    first[20]^=1; CHECK(!copy.parse(first));
    std::filesystem::remove(file); file+=".bak"; std::filesystem::remove(file);
}
} // namespace
int main() {
    basics();
    milestones();
    encounters();
    profileTests();
    journeyTest();
    std::printf("%d cases, %d assertions, %d failures\n",cases,checks,failed);
    return failed?1:0;
}
