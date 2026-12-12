#include "game/Session.h"
#include <chrono>
#include <cstdio>
#include <fstream>

using namespace wild;
namespace {
int errors=0,checks=0;
#define CHECK(test) do { ++checks; if(!(test)) { std::printf("Session failure %d: %s\n",__LINE__,#test); ++errors; } } while(false)

void flow() {
    Session s;
    auto& w=s.world();
    CHECK(s.phase()==Phase::Title && !s.field() && !s.playing());
    s.act({Verb::Back}); CHECK(s.panel==Panel::Exit && !s.quit);
    s.act({Verb::Back}); CHECK(s.panel==Panel::None);
    s.act({Verb::Guide}); CHECK(s.panel==Panel::Guide);
    s.act({Verb::Back});
    s.act({Verb::Studio}); CHECK(s.inStudio && s.clock==0);
    for(int i=0;i<13;++i) {
        s.act({Verb::Clip,i}); CHECK(s.studio.clip==i && s.studio.time==0);
        s.advance(.1,1,{});
        CHECK(s.studio.time>0);
        s.act({Verb::Playback});
        auto age=s.studio.time;
        s.advance(.2,1.77,{});
        CHECK(s.studio.time==age);
        s.act({Verb::Playback});
    }
    s.act({Verb::ChangeClip,1}); CHECK(s.studio.clip==0);
    s.act({Verb::ChangeClip,-1}); CHECK(s.studio.clip==12);
    for(int i=0;i<7;++i) {
        s.act({Verb::Lens,i});
        s.studio.orbit(5,2);
        s.act({Verb::Zoom,100});
        CHECK(s.studio.zoom>=.58f && s.studio.tilt<=1.04f && s.studio.yaw==-5);
        s.act({Verb::ResetCamera});
        CHECK(s.studio.preset==i && s.studio.zoom==1 && !s.studio.yaw && !s.studio.tilt);
    }
    for(float speed:{1.5f,.25f,.5f,1.f}) { s.act({Verb::Rate}); CHECK(s.studio.speed==speed); }
    s.act({Verb::Hide}); CHECK(s.studio.hidden);
    s.act({Verb::Back}); CHECK(!s.studio.hidden && s.inStudio);
    s.act({Verb::Back}); CHECK(!s.inStudio && s.phase()==Phase::Title);
    s.act({Verb::Begin});
    CHECK(s.playing() && s.stages==1);
    auto seed=s.seed;
    s.advance(step,16./9.,{{0,-1},true});
    CHECK(w.hero.dashing);
    s.autoPause(); CHECK(s.phase()==Phase::Paused);
    auto stamp=w.ticks; auto clock=s.clock;
    s.act({Verb::Options});
    for(int i=0;i<120;++i) s.advance(step,1.77,{{-1,0},true});
    CHECK(s.panel==Panel::Options && w.ticks==stamp && clock==s.clock);
    s.act({Verb::Back}); CHECK(s.phase()==Phase::Paused && s.panel==Panel::None);
    s.act({Verb::Home}); CHECK(s.panel==Panel::Leave);
    s.act({Verb::Back}); CHECK(s.phase()==Phase::Paused);
    s.act({Verb::Resume}); CHECK(s.playing());
    s.act({Verb::Pause}); s.act({Verb::Home}); s.act({Verb::Abandon});
    CHECK(s.phase()==Phase::Title && !s.profile.rupees && !s.profile.runs);
    s.act({Verb::Begin}); CHECK(s.stages==2 && s.seed!=seed);
    Scenario::draft(s.sim);
    s.act({Verb::Back}); CHECK(s.phase()==Phase::Draft);
    s.act({Verb::Pick,3}); CHECK(s.phase()==Phase::Draft && s.cue==Cue::Error);
    auto i=pickBuild(w);
    auto c=w.choices[i];
    s.act({Verb::Pick,i}); CHECK(s.playing() && s.cue==Cue::Pick);
    if(c.type==Gift::Relic) CHECK(s.profile.codex[c.id].found && s.dirty);
    s.act({Verb::Pause}); s.act({Verb::Codex});
    s.act({Verb::Chapter,-1}); CHECK(s.chapter==3 && !s.inspect);
    s.act({Verb::Inspect,-1}); CHECK(s.inspect==5);
    s.act({Verb::Chapter,4}); CHECK(!s.chapter && !s.inspect);
    s.act({Verb::Milestone,-1}); CHECK(s.milestone==4);
    s.act({Verb::Inspect,2}); CHECK(s.milestone==0);
    s.act({Verb::Back}); CHECK(s.phase()==Phase::Paused);
    s.act({Verb::Journal}); CHECK(s.panel==Panel::Journal);
    s.act({Verb::Back}); CHECK(s.phase()==Phase::Paused);
    s.act({Verb::Back}); CHECK(s.playing());
    s.act({Verb::Journal}); CHECK(s.playing());
}
void optionsAndSave() {
    Session s;
    s.act({Verb::Options});
    auto& a=s.profile.settings;
    s.act({Verb::SelectOption,0},1);
    CHECK(a.quality==0);
    s.act({Verb::SelectOption,0},-1);
    CHECK(a.quality==2);
    for(int k:{1,2,6,7,8}) s.act({Verb::SelectOption,k});
    CHECK(a.calm && a.lowFlash && !a.numbers && a.vsync && a.fullscreen);
    CHECK(a.frameLimit==165);
    for(int limit:{240,0,60,90,120,144,165}) {
        s.act({Verb::SelectOption,9});
        CHECK(a.frameLimit==limit);
    }
    s.act({Verb::SelectOption,9},-1);
    CHECK(a.frameLimit==144);
    Profile broken=s.profile;
    broken.settings.frameLimit=-1;
    CHECK(!broken.parse(broken.serialize()));
    for(int d:{-1,1}) {
        for(int i=0;i<33;++i) for(int k:{3,4,5}) s.act({Verb::SelectOption,k},d);
        CHECK(a.music==(d<0?0:100) && a.shake==a.music && a.effects==a.music);
    }
    s.slider(3,62); s.slider(4,-4); s.slider(5,102);
    CHECK(a.music==62 && !a.effects && a.shake==100);
    s.slider(1,44);
    CHECK(a.vsync && a.shake==100);
    s.act({Verb::Mute}); s.act({Verb::Fullscreen}); CHECK(a.mute && !a.fullscreen);
    auto root=std::filesystem::temp_directory_path()/("wildsong-profile-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    auto file=root/"sub"/"profile.wild";
    std::filesystem::create_directories(root);
    std::ofstream(root/"sub")<<"Read-only obstacle";
    s.save(file);
    CHECK(s.dirty && s.failedSave && s.noticeTime>0);
    std::filesystem::remove(root/"sub");
    s.save(file);
    CHECK(!s.dirty && !s.failedSave);
    s.act({Verb::Back});
    s.act({Verb::Blessings});
    s.act({Verb::Buy,0});
    CHECK(s.cue==Cue::Error && s.profile.ranks[0]==0);
    s.profile.rupees=s.profile.lifetime=500;
    for(int k=0;k<6;++k) s.act({Verb::Buy,k});
    CHECK(s.profile.spent()==155 && s.profile.rupees==345);
    s.save(file);
    Session boot;
    CHECK(boot.profile.load(file) && boot.profile.serialize()==s.profile.serialize());
    boot.act({Verb::Begin});
    CHECK(boot.world().hero.maxHp==110 && boot.world().hero.maxStamina==112);
    boot.act({Verb::Pause}); boot.act({Verb::Home}); boot.act({Verb::Abandon});
    boot.act({Verb::Blessings}); boot.act({Verb::Refund}); boot.act({Verb::Back});
    CHECK(boot.panel==Panel::Shrine && boot.profile.spent()==155);
    boot.act({Verb::Refund}); boot.act({Verb::Repay});
    CHECK(boot.panel==Panel::Shrine && !boot.profile.spent() && boot.profile.rupees==500);
    boot.save(file);
    std::ofstream(file,std::ios::trunc)<<"Invalid";
    Profile restore; CHECK(restore.load(file) && restore.spent()==155 && restore.settings.mute);
    std::filesystem::remove(file);
    auto backup=file; backup+=".bak";
    std::filesystem::remove(backup);
    std::filesystem::remove(file.parent_path()); std::filesystem::remove(root);
}
void captureScenes() {
    for(const char* scene:{"meadow","intro","title","shrine","swarm","warden","endless","crowd",
        "studio","options","guide","codex","blessings","draft","pause","victory","defeat","journal","summary"}) {
        Session s;
        CHECK(s.capture(scene));
        auto n=s.screen();
        auto& w=s.world();
        for(int k=0;k<24;++k) s.advance(step,16./9.,{});
        CHECK(s.screen()==n && std::isfinite(s.clock));
        std::string name=scene;
        if(name=="warden" || name=="endless" || name=="shrine") CHECK(w.boss()!=nullptr);
        if(name=="draft") CHECK(w.choices.size()==3 && w.phase==Phase::Draft);
        if(name=="swarm") for(auto& slot:w.slots) CHECK(slot.evolved);
        if(name=="crowd") CHECK(w.foes.size()>=105);
        if(name=="journal") CHECK(s.panel==Panel::Journal && s.ledger.discoveries()>=12);
        if(name=="victory" || name=="defeat" || name=="summary") CHECK(s.profile.runs==1 && s.ledger.settled);
    }
    Session bad;
    CHECK(!bad.capture("missing"));
}
void runAndEndless() {
    Session s;
    s.seed=12;
    s.act({Verb::Begin});
    auto& w=s.world();
    Pilot pilot;
    int purify=0,stalker=0,warden=0,drafts=0,frames=0;
    while(frames++<20000) {
        if(w.phase==Phase::Victory || w.phase==Phase::Defeat) break;
        bool draft=w.phase==Phase::Draft;
        if(draft) { ++drafts; s.act({Verb::Pick,pickBuild(w)}); }
        s.advance(step,16./9.,pilot.next(w,draft));
        for(auto& e:w.events) {
            if(e.type==Effect::Purify) ++purify;
            if(e.type==Effect::BossKill) {
                if(e.foe==Foe::Stalker) ++stalker;
                else if(e.foe==Foe::Warden) ++warden;
            }
        }
    }
    std::printf("60 Hz session cycle %d. Tick %d level %d kills %d drafts %d rupees %d\n",
        frames-1,w.ticks,w.hero.level,w.hero.kills,drafts,s.profile.rupees);
    CHECK(purify==3 && stalker==2 && warden==1 && drafts==26);
    CHECK(w.phase==Phase::Victory && w.ticks==17007 && w.hero.kills==773 && w.hero.level==24);
    CHECK(frames-1==18288 && w.hero.hp==15);
    CHECK(s.profile.rupees==382 && s.profile.victories==1 && s.profile.runs==1);
    CHECK(s.ledger.reward.shrines==36 && s.ledger.reward.bosses==75 && s.ledger.reward.victory==50);
    CHECK(s.ledger.credit.total()==382 && s.ledger.discoveries()==s.profile.unlocked()-1);
    CHECK(s.ledger.bestTime && s.ledger.bestKills);
    CHECK(s.profile.codex[22].count==2 && s.profile.codex[23].count==1);
    int defeats=0;
    for(int n=18;n<24;++n) defeats+=s.profile.codex[n].count;
    CHECK(defeats==w.hero.kills);
    s.advance(.16,1.77,{}); CHECK(s.profile.rupees==382 && w.ticks==17007);
    s.act({Verb::Continue}); CHECK(w.endless && s.playing());
    pilot.held=0;
    int moreWardens=0,milestones=0;
    for(int k=0;k<13000 && w.phase!=Phase::Defeat;++k) {
        bool draft=w.phase==Phase::Draft;
        if(draft) s.act({Verb::Pick,pickBuild(w)});
        s.advance(step,16./9.,pilot.next(w,draft));
        for(auto& e:w.events) if(e.type==Effect::Awaken && e.foe==Foe::Warden) ++moreWardens;
        if(!milestones && s.profile.unlocked()==24) milestones=frames+k;
    }
    std::printf("Endless after %.2fs. Wardens %d, kills %d\n",w.elapsed(),moreWardens,w.hero.kills);
    CHECK(moreWardens==4 && w.ticks==27983 && w.hero.kills==4031);
    std::printf("24 Codex entries at frame %d. Wardens slain %d. HP %d, level %d\n",
        milestones,s.profile.codex[23].count,w.hero.hp,w.hero.level);
    CHECK(milestones>0 && s.profile.codex[23].count==5 && s.profile.unlocked()==24);
    CHECK(s.profile.runs==1 && s.profile.victories==1);
    if(s.playing() || w.phase==Phase::Draft) {
        if(w.phase==Phase::Draft) s.act({Verb::Pick,0});
        auto& x=Scenario::state(s.sim);
        x.hero.hp=1; x.hero.invincible=0; x.hero.shield=false; x.stopFrames=0;
        Scenario::foe(s.sim,Foe::Bat,x.hero.pos);
        s.advance(step,16./9.,{});
    }
    CHECK(w.phase==Phase::Defeat && s.profile.runs==1 && s.profile.victories==1);
    CHECK(s.profile.rupees==s.ledger.reward.total() && s.profile.rupees>382);
    CHECK(s.ledger.credit.total()==s.profile.rupees-382);
    CHECK(s.ledger.credit.victory==0 && s.ledger.credit.shrines==0 && s.ledger.credit.bosses>0);
    auto payout=s.profile.rupees;
    for(int k=0;k<5;++k) s.advance(.21,1.5,{});
    CHECK(payout==s.profile.rupees && s.profile.bestKills==w.hero.kills);
}
}
int main() {
    flow(); optionsAndSave(); captureScenes(); runAndEndless();
    std::printf("Session   %d checks, %d failed\n",checks,errors);
    return errors?1:0;
}
