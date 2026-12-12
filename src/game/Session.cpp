#include "Session.h"
namespace wild {
void Session::save(const std::filesystem::path& path) {
    if(!dirty || path.empty()) return;
    if(!profile.save(path)) {
        if(!failedSave) message("Could not save progress. Retrying…",4);
        failedSave=true;
        return;
    } else failedSave=false;
    dirty=false;
}
void Session::message(std::string text,double duration) {
    notice=std::move(text);
    noticeTime=duration;
}
void Session::autoPause() {
    if(playing()) { sim.pause(true); cue=Cue::Pause; transition=0; }
}
void Session::ending() {
    if(!completed && (phase()==Phase::Victory || phase()==Phase::Defeat)) {
        ledger.settle(profile,world());
        cue=phase()==Phase::Victory?Cue::Win:Cue::Lose;
        completed=dirty=true;
    }
}
void Session::home() {
    inStudio=false;
    panel=Panel::None;
    if(field()) dirty=true;
    sim.reset();
    clock=0;
    cut=true;
    cue=Cue::Cancel;
    noticeTime=0;
}
void Session::launch() {
    cut=true;
    completed=inStudio=false;
    panel=Panel::None;
    ledger.begin(profile);
    sim.start(seed,profile.bonuses());
    seed=seed*1664525u+1013904223u;
    cue=Cue::Play;
    clock=noticeTime=0;
    ++stages;
}
void Session::slider(int row,int percent) {
    auto& a=profile.settings;
    if(row<3 || row>5) return;
    auto& value=row==3?a.music:row==4?a.effects:a.shake;
    percent=std::clamp(percent,0,100);
    if(value!=percent) { dirty=true; value=percent; }
}
void Session::adjust(int row,int direction) {
    auto& a=profile.settings;
    auto volume=[&](int& n) { n=std::clamp(n+direction*5,0,100); };
    switch(row) {
        case 0: a.quality=(a.quality+direction+3)%3; break;
        case 1: a.vsync=!a.vsync; break;
        case 2: a.fullscreen=!a.fullscreen; break;
        case 3: volume(a.music); break;
        case 4: volume(a.effects); break;
        case 5: volume(a.shake); break;
        case 6: a.calm=!a.calm; break;
        case 7: a.lowFlash=!a.lowFlash; break;
        case 8: a.numbers=!a.numbers; break;
        case 9: {
            auto pos=std::find(frameLimits.begin(),frameLimits.end(),a.frameLimit)-frameLimits.begin();
            a.frameLimit=frameLimits[(int(pos)+int(frameLimits.size())+direction)%int(frameLimits.size())];
            break;
        }
        default: return;
    }
    dirty=true;
    cue=Cue::Move;
}
void Session::act(Action a,int direction) {
    int before=screen(),n=a.index;
    cue=Cue::Confirm;
    switch(a.verb) {
    case Verb::None: case Verb::Dash: cue=Cue::None; return;
    case Verb::Begin: launch(); break;
    case Verb::Home:
        if(phase()==Phase::Paused) panel=Panel::Leave;
        else home();
        break;
    case Verb::Abandon: home(); break;
    case Verb::Back:
        cue=Cue::Cancel;
        if(panel==Panel::Refund) panel=Panel::Shrine;
        else if(panel!=Panel::None) panel=Panel::None;
        else if(inStudio) { if(studio.hidden) studio.hidden=false; else home(); }
        else if(phase()==Phase::Paused) sim.pause(false);
        else if(playing()) autoPause();
        else if(phase()==Phase::Title) panel=Panel::Exit;
        else if(phase()!=Phase::Draft) home();
        break;
    case Verb::Pause: autoPause(); break;
    case Verb::Resume: sim.pause(false); break;
    case Verb::Exit: panel=Panel::Exit; break;
    case Verb::Close: quit=true; break;
    case Verb::Continue:
        if(phase()==Phase::Victory) { sim.continueEndless(); completed=false; cue=Cue::Play; }
        break;
    case Verb::Pick:
        if(sim.choose(n)) {
            cue=Cue::Pick;
            if(ledger.observe(profile,world())) dirty=true;
        }
        else cue=Cue::Error;
        break;
    case Verb::Blessings: panel=Panel::Shrine; break;
    case Verb::Codex: panel=Panel::Codex; chapter=inspect=milestone=0; break;
    case Verb::Options: panel=Panel::Options; break;
    case Verb::Journal:
        if(phase()==Phase::Paused || phase()==Phase::Victory || phase()==Phase::Defeat) panel=Panel::Journal;
        break;
    case Verb::Guide: panel=Panel::Guide; break;
    case Verb::Studio:
        if(!field()) { inStudio=true; studio={}; cut=true; clock=0; }
        break;
    case Verb::Buy:
        if(profile.buy(n)) {
            cue=Cue::Purchase;
            dirty=true;
            message(std::string(upgrades[n].name)+" strengthened");
        } else {
            cue=Cue::Error;
            message(profile.price(n)<0?"Already at maximum rank":"Earn more rupees in the Wilds");
        }
        break;
    case Verb::Refund:
        if(profile.spent()>0) panel=Panel::Refund;
        else { cue=Cue::Error; message("No blessings to refund"); }
        break;
    case Verb::Repay:
        message(std::to_string(profile.refund())+" rupees returned");
        dirty=true;
        panel=Panel::Shrine;
        cue=Cue::Purchase;
        break;
    case Verb::Chapter: chapter=(n+4)%4; inspect=milestone=0; break;
    case Verb::Inspect: inspect=(n+6)%6; milestone=0; break;
    case Verb::Milestone: milestone=(n+5)%5; break;
    case Verb::SelectOption: adjust(n,direction); break;
    case Verb::Mute:
        profile.settings.mute=!profile.settings.mute;
        message(profile.settings.mute?"Sound off":"Sound on",.9);
        dirty=true;
        break;
    case Verb::Fullscreen: adjust(2,1); break;
    case Verb::Lens: studio.lens(n); cut=true; break;
    case Verb::Clip: studio.select(n); break;
    case Verb::ChangeClip: studio.select(studio.clip+n); break;
    case Verb::ChangeLens: studio.lens(studio.preset+n); cut=true; break;
    case Verb::Playback: studio.paused=!studio.paused; break;
    case Verb::Rate:
        studio.speed=studio.speed<.5f?.5f:studio.speed<1?1.f:studio.speed<1.5f?1.5f:.25f; break;
    case Verb::ResetCamera: studio.lens(studio.preset); cut=true; break;
    case Verb::Zoom: studio.dolly(float(n)); break;
    case Verb::Hide: studio.hidden=!studio.hidden; break;
    }
    if(before!=screen()) { transition=0; if(cue==Cue::Confirm) cue=Cue::Open; }
}
void Session::advance(double dt,double aspect,Input input) {
    auto old=screen();
    dt=std::clamp(dt,0.,.25);
    uiTime+=dt; transition+=dt; noticeTime=decay(noticeTime,dt);
    sim.setAspect(aspect);
    if(!frozen()) clock+=dt;
    if(inStudio && !studio.paused) studio.time+=float(dt)*studio.speed;
    if(playing()) {
        sim.advance(dt,input);
        if(ledger.observe(profile,world())) dirty=true;
        ending();
    }
    if(old!=screen()) transition=0;
}
bool Session::capture(const std::string& scene) {
    if(scene=="title") return true;
    if(scene=="studio") { act({Verb::Studio}); return true; }
    if(scene=="blessings" || scene=="codex" || scene=="options" || scene=="guide") {
        panel=scene=="blessings"?Panel::Shrine:scene=="codex"?Panel::Codex:scene=="guide"?Panel::Guide:Panel::Options;
        return true;
    }
    if(scene=="journal" || scene=="summary") {
        // Stage a real completed loadout, including the damage and discoveries.
        seed=12;
        launch();
        Pilot pilot;
        for(int i=0;i<20000 && (playing() || phase()==Phase::Draft);++i) {
            bool draft=phase()==Phase::Draft;
            if(draft) act({Verb::Pick,pickBuild(world())});
            advance(step,16./9.,pilot.next(world(),draft));
        }
        if(phase()!=Phase::Victory) return false;
        if(scene=="journal") panel=Panel::Journal;
        return true;
    }
    bool draft=scene=="draft",paused=scene=="pause";
    bool win=scene=="victory",lost=scene=="defeat";
    if(!Scenario::force(sim,draft || paused?"meadow":win || lost?"warden":scene)) return false;
    ledger.begin(profile);
    if(win || lost) {
        auto& w=Scenario::state(sim);
        if(lost) Scenario::hurt(sim,w.hero.hp);
        else for(auto& e:w.foes) if(e.kind==Foe::Warden) {
            Scenario::strike(sim,e,e.hp);
            break;
        }
        ending();
    }
    if(draft) Scenario::draft(sim);
    if(paused) sim.pause(true);
    clock=world().elapsed();
    return true;
}
} // namespace wild
