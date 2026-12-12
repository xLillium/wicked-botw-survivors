#pragma once
#include "sim/Profile.h"
#include "sim/Scenarios.h"

namespace wild {
enum class Panel { None, Shrine, Codex, Options, Guide, Refund, Leave, Exit, Journal };
enum class Cue { None, Move, Open, Cancel, Confirm, Purchase, Error, Play, Pause, Pick, Accept, Lose, Win };
enum class Verb {
    None, Begin, Back, Home, Abandon, Resume, Pause, Continue, Pick, Blessings, Codex, Options, Guide,
    Studio, Exit, Close, Buy, Refund, Repay, Chapter, Inspect, SelectOption, Mute, Fullscreen,
    Lens, Clip, ChangeClip, ChangeLens, Playback, Rate, ResetCamera, Hide, Zoom, Dash, Journal, Milestone
};
struct Action {
    Verb verb=Verb::None;
    int index=0;
    bool operator==(Action rhs) const { return verb==rhs.verb && index==rhs.index; }
};
struct Studio {
    int clip=0,preset=3;
    float yaw=0,tilt=0,zoom=1,time=0,speed=1;
    bool paused=false,hidden=false;
    void lens(int n) { preset=(n%7+7)%7; yaw=tilt=0; zoom=1; }
    void select(int n) { clip=(n%13+13)%13; time=0; }
    void dolly(float amount) { zoom=std::clamp(zoom*std::exp(-.096f*amount),.58f,2.1f); }
    void orbit(float dx,float dy) { yaw-=dx; tilt=std::clamp(tilt+dy,-.62f,1.04f); }
};
class Session {
public:
    Simulation sim;
    Profile profile;
    RunLedger ledger;
    Studio studio;
    Panel panel=Panel::None;
    uint32_t seed=defaultSeed;
    int chapter=0,inspect=0,milestone=0,stages=0;
    bool inStudio=false,quit=false,dirty=false,cut=true,failedSave=false;
    double clock=0,uiTime=0,transition=0,noticeTime=0;
    std::string notice;
    Cue cue=Cue::None;
    const World& world() const { return sim.state(); }
    Phase phase() const { return world().phase; }
    bool field() const { return phase()!=Phase::Title; }
    bool playing() const { return phase()==Phase::Playing && panel==Panel::None; }
    bool frozen() const { return phase()==Phase::Paused || phase()==Phase::Draft; }
    int screen() const { return inStudio?80:panel!=Panel::None?10+int(panel):int(phase()); }
    bool capture(const std::string& scene);
    void act(Action a,int direction=1);
    void slider(int row,int percent);
    void advance(double dt,double aspect,Input input);
    void save(const std::filesystem::path& path);
    void message(std::string text,double duration=1.6);
    void autoPause();
private:
    void ending();
    void home();
    void launch();
    bool completed=false;
    void adjust(int row,int direction);
};
} // namespace wild
