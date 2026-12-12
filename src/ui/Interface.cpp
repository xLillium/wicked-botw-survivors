#include "Interface.h"

namespace wild::ui {
using namespace gfx;
int Interface::locate(float x,float y) const {
    for(int i=int(buttons.size())-1;i>=0;--i) if(buttons[i].box.contains(x,y)) return i;
    return -1;
}
bool Interface::choose(Box b,Verb v,int n) {
    auto i=int(buttons.size());
    buttons.push_back({b,{v,n}});
    return i==focus;
}
void Interface::move(int dx,int dy) {
    if(buttons.empty()) return;
    if(focus<0 || focus>=int(buttons.size())) { focus=0; return; }
    auto root=buttons[focus].box;
    float best=1e10f,wrap=1e10f;
    int next=-1,retry=-1;
    for(int i=0;i<int(buttons.size());++i) if(i!=focus) {
        auto& b=buttons[i].box;
        float x=b.center()-root.center(),y=b.middle()-root.middle();
        float along=dx*x+dy*y,across=std::abs(dx*y-dy*x);
        float score=along+across*2.7f;
        if(along>1 && score<best) { next=i; best=score; }
        if(along<-1 && score<wrap) { retry=i; wrap=score; }
    }
    if(next>=0) focus=next;
    else if(retry>=0) focus=retry;
}
Input Interface::navigate(Session& s,const Control& c,float dt) {
    cursorX=c.mx/dpi; cursorY=c.my/dpi; pad=c.pad;
    if(c.hit(VK_F3)) showDebug=!showDebug;
    if(c.hit('M')) s.act({Verb::Mute});
    if(c.hit(VK_F11) || (c.down(VK_MENU)&&c.hit(VK_RETURN))) { s.act({Verb::Fullscreen}); return {}; }
    if(c.hit(VK_ESCAPE) || c.back) { s.act({Verb::Back}); return {}; }
    if((c.hit('P') || c.start) && s.field() && s.panel==Panel::None) {
        if(s.playing()) s.act({Verb::Pause});
        else if(s.phase()==Phase::Paused) s.act({Verb::Resume});
        return {};
    }
    if(s.screen()!=page) { hover=-1; dragging=false; sliding=-1; }
    int over=s.screen()==page?locate(cursorX,cursorY):-1;
    auto slide=[&](int i) {
        auto& b=buttons[i];
        auto bar=track(b.box);
        float amount=100.f*std::clamp((cursorX-bar.x)/bar.w,0.f,1.f);
        s.slider(b.action.index,int(amount+.5f));
        focus=i;
        sliding=c.drag?i:-1;
    };
    if(sliding>=0 && sliding<int(buttons.size())) {
        if(c.drag || c.released) { slide(sliding); return {}; }
        sliding=-1;
    }
    auto previous=focus;
    if(c.moved || c.click) {
        hover=over;
        if(hover>=0) focus=hover;
    }
    if(c.click && over>=0 && page==s.screen()) {
        auto& b=buttons[over];
        focus=over;
        if(b.action.verb==Verb::SelectOption && b.action.index>=3 && b.action.index<=5) {
            auto bar=track(b.box);
            if(cursorX>=bar.x-5 && cursorX<=bar.x+bar.w+5) {
                slide(over);
                s.cue=Cue::Move;
                return {};
            }
        }
        float pivot=b.action.verb==Verb::SelectOption?b.box.x+b.box.w*.779f:b.box.center();
        int direction=cursorX<pivot? -1:1;
        if(b.action.verb==Verb::Dash) { auto i=c.intent(); i.dash=true; return i; }
        s.act(b.action,direction);
        return {};
    }
    if(s.playing()) { if(over<0) focus=-1; return c.intent(); }
    int digit=-1;
    for(int k=0;k<9;++k) if(c.hit('1'+k) || c.hit(VK_NUMPAD1+k)) digit=k;
    bool confirm=c.hit(VK_RETURN) || c.accept || c.start;
    int dx=c.directionX,dy=c.directionY;
    if(s.inStudio) {
        if(c.click && over<0) { dragging=true; orbitTravel=0; }
        if(dragging) {
            orbitTravel+=(std::abs(c.dx)+std::abs(c.dy))/dpi;
            if(orbitTravel>3) s.studio.orbit(c.dx*.0076f/dpi,c.dy*.0064f/dpi);
            if(c.released && orbitTravel<=3 && s.studio.hidden) s.act({Verb::Hide});
            if(!c.drag) dragging=false;
        }
        if(c.lookX || c.lookY) s.studio.orbit(c.lookX*dt*2,c.lookY*dt*1.52f);
        if(c.wheel || c.zoom) s.studio.dolly(c.wheel+c.zoom*dt*9.5f);
        if(c.hit('H') || c.buttonY) s.act({Verb::Hide});
        if(c.hit('R')) s.act({Verb::ResetCamera});
        if(c.hit(VK_SPACE) || c.buttonX) s.act({Verb::Playback});
        if(digit>=0 && digit<7) s.act({Verb::Lens,digit});
        if(c.shoulderL || c.shoulderR) s.act({Verb::ChangeClip,c.shoulderL?-1:1});
        if(!pad) {
            if(dx) s.act({Verb::ChangeClip,dx});
            if(dy) s.act({Verb::ChangeLens,dy});
            dx=dy=0;
        }
        if(s.studio.hidden) return {};
    } else if(s.panel==Panel::Codex) {
        if(s.chapter==0 && s.profile.codex[s.inspect].found && ((digit>=0 && digit<5) || c.buttonX)) {
            s.act({Verb::Milestone,c.buttonX?s.milestone+1:digit});
            focus=10+s.milestone;
            return {};
        }
        if(dx || c.shoulderL || c.shoulderR) {
            s.act({Verb::Chapter,s.chapter+(dx?dx:c.shoulderL?-1:1)});
            focus=s.chapter;
            return {};
        }
        if(c.wheel || dy) { s.act({Verb::Inspect,s.inspect+(dy?dy:c.wheel>0?-1:1)}); focus=4+s.inspect; return {}; }
    } else if(s.panel==Panel::Options) {
        if((dx || c.wheel) && focus>=0 && focus<int(buttons.size()) && buttons[focus].action.verb==Verb::SelectOption) {
            s.act(buttons[focus].action,dx?dx:c.wheel>0?1:-1);
            return {};
        }
    } else if(s.panel==Panel::None) {
        if(s.phase()==Phase::Draft && digit>=0 && digit<3) { s.act({Verb::Pick,digit}); return {}; }
        if(s.phase()==Phase::Victory && c.hit('E')) { s.act({Verb::Continue}); return {}; }
        if(s.phase()==Phase::Title && c.hit(VK_SPACE)) { s.act({Verb::Begin}); return {}; }
    }
    if(c.hit(VK_TAB) && !buttons.empty()) focus=(focus+(c.down(VK_SHIFT)?-1:1)+int(buttons.size()))%int(buttons.size());
    if(dx || dy) { hover=-1; move(dx,dy); }
    if(focus!=previous && s.cue==Cue::None) { s.cue=Cue::Move; beat=1; }
    if(confirm && focus>=0 && focus<int(buttons.size()) && page==s.screen()) s.act(buttons[focus].action);
    else if(confirm && s.screen()==int(Phase::Title)) s.act({Verb::Begin});
    return {};
}
void Interface::update(const Session& game,float dt) {
    auto& w=game.world();
    if(game.cut) { batch=~uint64_t(0); hits.clear(); hitFade=combo=level=0; lastHp=lastLevel=lastKills=0; }
    beat=std::max(0.f,beat-dt*4);
    if(game.frozen()) return;
    for(auto& h:hits) h.age+=dt;
    hits.erase(std::remove_if(hits.begin(),hits.end(),[](auto& h){return h.age>.68f;}),hits.end());
    hitFade=std::max(0.f,hitFade-dt*2.89f); combo=std::max(0.f,combo-dt*.59f); level=std::max(0.f,level-dt*.88f);
    if(auto boss=w.boss()) {
        float health=float(boss->hp)/boss->maxHp;
        if(game.cut || threat!=boss->id) {
            threat=boss->id;
            delayedHealth=bossHealth=health;
            healthHold=arrival=0;
        }
        arrival+=dt;
        if(health<bossHealth) healthHold=.169f;
        healthHold=std::max(0.f,healthHold-dt);
        if(healthHold<=0) delayedHealth=std::max(health,delayedHealth-dt*.42f);
        bossHealth=health;
    } else threat=0;
    if(w.batch==batch) return;
    batch=w.batch;
    if(w.hero.hp<lastHp) hitFade=1;
    if(w.hero.level>lastLevel && lastLevel>0) level=1;
    if(w.hero.kills>lastKills) combo=1;
    lastKills=w.hero.kills; lastHp=w.hero.hp; lastLevel=w.hero.level;
    if(!game.profile.settings.numbers) return;
    for(auto& e:w.events) {
        if(e.type!=Effect::Hit && e.type!=Effect::Heal && e.type!=Effect::Hurt) continue;
        float height=e.foe==Foe::Warden?3.9f:e.foe==Foe::Stalker?3.2f:e.foe==Foe::Bat?2.16f:1.55f;
        bool existing=false;
        // A fast multi-hit may share a number. Damage and healing, or
        // hits on two enemies in the same patch of grass, never add up.
        for(auto& h:hits) if(e.type==Effect::Hit && h.target==e.id && h.age<.157f && !h.good && h.number>0) {
            h.number+=e.amount;
            h.crit=h.crit||e.crit;
            existing=true;
            break;
        }
        if(existing) continue;
        bool vital=e.type!=Effect::Hit || e.foe==Foe::Warden || e.foe==Foe::Stalker;
        if(hits.size()>=(w.foes.size()>50?18:24)) {
            if(!vital && !e.crit) continue;
            auto replace=std::find_if(hits.begin(),hits.end(),[&](const auto& h) {
                return h.number>0 && !h.good && (vital || !h.crit);
            });
            if(replace==hits.end()) continue;
            hits.erase(replace);
        }
        hits.push_back({e.pos,0,height,float(std::sin(e.id*5.7)),e.type==Effect::Hurt?-e.amount:e.amount,
            e.crit,e.type==Effect::Heal,e.id});
    }
}
void Interface::render(Cmd cmd,const Texture& rt,const Camera& cam,const Session& s,const Control& c,const View& v) {
    begin(v.width,v.height,float(s.uiTime));
    if(v.clean) return;
    if(s.screen()!=page) {
        int initial=s.playing()?-1:s.inStudio&&!narrow?s.studio.preset:0;
        if(!returnFocus.empty() && returnFocus.back().first==s.screen()) {
            initial=returnFocus.back().second;
            returnFocus.pop_back();
        } else if((s.panel!=Panel::None || s.inStudio) && page>=0) {
            returnFocus.push_back({page,focus});
        } else returnFocus.clear();
        focus=initial;
        hover=-1;
        beat=0;
        page=s.screen();
        dragging=false;
        sliding=-1;
    }
    buttons.clear();
    if(s.inStudio) { if(!s.studio.hidden) studio(s); }
    else if(s.panel!=Panel::None) {
        veil();
        switch(s.panel) {
            case Panel::Journal: journal(s); break;
            case Panel::Options: options(s); break;
            case Panel::Guide: guide(s); break;
            case Panel::Codex: codex(s); break;
            case Panel::Shrine: shrine(s); break;
            default: confirm(s); break;
        }
    } else switch(s.phase()) {
        case Phase::Title: titlePage(s); break;
        case Phase::Playing: combat(s,cam,c); break;
        case Phase::Paused: pause(s); break;
        case Phase::Draft: draft(s); break;
        default: result(s); break;
    }
    if(s.noticeTime>0 && !s.studio.hidden) {
        opacity=float(sat(s.noticeTime*5));
        float a=w*.5f,b=h-56,span=std::min(w-36,measure(s.notice,16)+48);
        bevel({a-span*.5f,b-18,span,36},9,0xed091a20,oldgold);
        print(s.notice,a,b,16,cream,Body,Center,.2f,span-20);
        opacity=1;
    }
    if(showDebug) {
        char msg[100];
        std::snprintf(msg,sizeof(msg),"DX12  %d x %d   %.0f fps   %.2f ms",v.width,v.height,1000.f/std::max(.01f,frameMs),frameMs);
        fill({10,h-31,260,23},0xda031015);
        print(msg,18,h-20,13,teal,Body,Left);
    }
    flush(cmd,rt);
}
} // namespace wild::ui
