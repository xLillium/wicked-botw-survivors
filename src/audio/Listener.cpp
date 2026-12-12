#include "Score.h"

namespace wild::audio {
void Packet::add(Sound s) {
    if(size<int(events.size())) { events[size++]=s; return; }
    // Preserve unique cues on high-density frames such as a meteor impact.
    if(s.kind==Effect::Hit || s.kind==Effect::Kill || s.kind==Effect::Collect || s.kind==Effect::Burn) return;
    for(int k=size-1;k>=0;--k) {
        auto type=events[k].kind;
        if(type==Effect::Hit || type==Effect::Kill || type==Effect::Collect || type==Effect::Burn) {
            events[k]=s; return;
        }
    }
}
void Listener::read(Packet& d,const Session& game,float dt) {
    auto& w=game.world();
    auto& p=w.hero;
    auto boss=w.boss();
    auto& options=game.profile.settings;
    auto& m=d.mix;
    auto gain=[](int v){ return v*.01f*(.36f+v*.0064f); };
    m.music=gain(options.music);
    m.effects=gain(options.effects);
    m.mute=options.mute;
    m.paused=w.phase==Phase::Paused;
    m.enraged=boss && boss->enraged;
    m.intensity=float(sat(w.foes.size()/52.+.27*w.warmth+p.streak*.007));
    m.song=w.phase==Phase::Title?Song::Title:w.phase==Phase::Victory?Song::Dawn:
        w.phase==Phase::Defeat?Song::Lost:boss?(boss->kind==Foe::Stalker?Song::Hunt:Song::Warden):Song::Plains;
    m.duck=m.paused?.39f:w.phase==Phase::Draft?.67f:w.stopFrames?.41f:1;
    m.tone=m.paused?.096f:w.phase==Phase::Draft?.27f:.49f+.39f*m.intensity;
    m.urgency=game.playing()?float(sat(1-p.hp/(p.maxHp*.31))):0.f;
    m.wind=game.inStudio?.33f:game.field()?.65f+.22f*float(w.warmth):.47f;
    if(options.calm) m.wind*=.61f;
    if(game.cue!=Cue::None && (game.cue!=Cue::Move || d.ui==Cue::None)) d.ui=game.cue;
    pulse=std::max(0.f,pulse-dt*3.1f);
    if(m.urgency>0) {
        repeat-=dt;
        if(repeat<=0) { d.heart=true; repeat=.92f-.33f*m.urgency; pulse=1; }
    } else repeat=0;
    if(!game.field() || w.ticks<lastTick) {
        stepTime=0; lastTick=w.ticks; aimId=0; batch=~uint64_t(0);
    }
    if(!game.field() || w.batch==batch) return;
    if(game.playing() && p.speed>.86 && !p.dashing && lastTick>=0) {
        stepTime+=float((w.ticks-lastTick)*step)*std::min(1.2f,.47f+float(p.speed)*.10f);
        if(stepTime>.294f) { d.foot=side; side=-side; stepTime-=.294f; }
    } else stepTime=.16f;
    lastTick=w.ticks;
    batch=w.batch;
    if(!boss || boss->attack==Attack::None) aimId=0;
    else if(boss->progress>.57 && aimId!=boss->id) { d.warning=true; aimId=boss->id; }
    for(auto& e:w.events) {
        V dir=e.pos-p.pos;
        float volume=.29f+.71f*float(sat(1.-dir.length()/16));
        int index=e.type==Effect::Collect?int(e.item):int(e.foe);
        auto pan=std::clamp(float(dir.x*.085),-.87f,.87f);
        if(e.type==Effect::Collect) index+=16*std::clamp(e.extra,0,500);
        d.add({e.type,e.relic,e.amount,index,pan,volume,float(e.radius),e.crit||e.heavy||e.elite,e.evolved});
    }
}
} // namespace wild::audio
