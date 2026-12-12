#include "Rehearsal.h"

namespace wild {
void Rehearsal::before(HWND window,int frame,int width,int height,Session& game,const ui::Interface& ui) {
    auto& w=game.world();
    auto& settings=game.profile.settings;
    auto require=[&](bool ok,const char* name) {
        ++checks;
        if(!ok) fail("Rehearsal at frame "+std::to_string(frame)+" failed on "+name);
    };
    auto key=[&](int k) {
        SendMessageW(window,WM_KEYDOWN,k,0);
        SendMessageW(window,WM_KEYUP,k,0);
    };
    auto point=[&](float x,float y) { return MAKELPARAM(int(x*ui.dpi+.5f),int(y*ui.dpi+.5f)); };
    auto click=[&](Verb v,int index=0,float along=.5f) {
        for(auto& btn:ui.buttons) if(btn.action==Action{v,index}) {
            auto& box=btn.box;
            auto p=point(box.x+box.w*along,box.middle());
            SendMessageW(window,WM_MOUSEMOVE,0,p);
            SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,p);
            SendMessageW(window,WM_LBUTTONUP,0,p);
            return;
        }
        fail("No control for action "+std::to_string(int(v))+" during frame "+std::to_string(frame));
    };
    auto checkFocus=[&](Verb expected) {
        require(ui.focus>=0 && ui.focus<int(ui.buttons.size()) && ui.buttons[ui.focus].action.verb==expected,
            "restored focus");
    };
    auto dragSlider=[&](UINT msg,float amount) {
        for(auto& btn:ui.buttons) if(btn.action==Action{Verb::SelectOption,4}) {
            auto bar=ui.track(btn.box);
            SendMessageW(window,msg,msg==WM_LBUTTONUP?0:MK_LBUTTON,point(bar.x+bar.w*amount,bar.middle()));
            return;
        }
        fail("No effects slider");
    };
    auto resize=[&](int x,int y) {
        SetWindowPos(window,nullptr,0,0,x,y,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOMOVE);
    };
    if(frame>0) {
        require(ui.page==game.screen(),"presented page");
        require(!ui.vertices.empty() || game.studio.hidden,"visible interface");
        for(size_t i=0;i<ui.buttons.size();++i) {
            auto& b=ui.buttons[i].box;
            require(b.x>=-.5f && b.y>=-.5f && b.x+b.w<ui.w+.5f && b.y+b.h<ui.h+.5f,"in-bounds control");
            require(ui.locate(b.center(),b.middle())==int(i),"unobstructed control");
        }
    }
    switch(frame) {
    case 1: require(ui.focus==0 && !game.field(),"default focus"); key(VK_RETURN); break;
    case 2: require(game.playing(),"start"); SendMessageW(window,WM_KEYDOWN,'Z',0); break;
    case 3: require(w.hero.pos.z<0,"move"); key(VK_SPACE); break;
    case 4: require(w.hero.dashing && w.hero.stamina<100,"dash"); SendMessageW(window,WM_KILLFOCUS,0,0); break;
    case 5: require(w.phase==Phase::Paused,"focus-loss pause"); tick=w.ticks; click(Verb::Options); break;
    case 6: require(game.panel==Panel::Options,"pause options"); key(VK_LEFT); break;
    case 7: require(settings.quality==1,"quality"); click(Verb::SelectOption,3,.97f); break;
    case 8: require(settings.music==70,"volume"); click(Verb::SelectOption,1); break;
    case 9: require(settings.vsync,"enable vsync"); break;
    case 10: click(Verb::SelectOption,1); break;
    case 11: require(!settings.vsync,"disable vsync"); key(VK_ESCAPE); break;
    case 12: checkFocus(Verb::Options); require(game.panel==Panel::None && w.ticks==tick,"frozen play"); key('P'); break;
    case 13: require(w.ticks>tick && game.playing(),"unpause"); Scenario::draft(game.sim); break;
    case 14: require(w.choices.size()==3,"draft"); key('2'); break;
    case 15: require(game.playing() && w.choices.empty(),"pick blessing"); key('M'); break;
    case 16: require(settings.mute,"mute"); click(Verb::Pause); break;
    case 17: click(Verb::Guide); break;
    case 18: require(game.panel==Panel::Guide,"guide"); click(Verb::Back); break;
    case 19: click(Verb::Home); break;
    case 20: require(game.panel==Panel::Leave,"leave confirmation"); click(Verb::Abandon); break;
    case 21: require(!game.field() && game.profile.runs==0,"no payout for abandoned run"); key(VK_DOWN); break;
    case 22: require(ui.focus==1,"menu arrows"); key(VK_RETURN); break;
    case 23: require(game.panel==Panel::Shrine,"blessing store"); game.profile.rupees=game.profile.lifetime=100; click(Verb::Buy); break;
    case 24: require(game.profile.ranks[0]==1 && game.profile.rupees==75,"purchase"); click(Verb::Refund); break;
    case 25: click(Verb::Repay); break;
    case 26: checkFocus(Verb::Refund); require(game.profile.rupees==100 && !game.profile.ranks[0],"refund"); key(VK_ESCAPE); break;
    case 27: click(Verb::Codex); break;
    case 28: key(VK_RIGHT); break;
    case 29: require(game.chapter==1,"codex category"); key(VK_DOWN); break;
    case 30: require(game.inspect==1,"codex entry"); key(VK_ESCAPE); break;
    case 31: click(Verb::Studio); break;
    case 32: require(game.inStudio,"studio"); key('5'); break;
    case 33: require(game.studio.preset==4,"full figure"); key(VK_RIGHT); break;
    case 34: require(game.studio.clip==1,"change clip"); key(VK_SPACE); time=game.studio.time; break;
    case 35: require(game.studio.paused && game.studio.time==time,"playback pause");
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,point(ui.w*.5f,ui.h*.5f)); break;
    case 36: SendMessageW(window,WM_MOUSEMOVE,MK_LBUTTON,point(ui.w*.6f,ui.h*.56f)); break;
    case 37: require(std::abs(game.studio.yaw)>.2f && game.studio.tilt>.1f,"mouse orbit");
        SendMessageW(window,WM_LBUTTONUP,0,point(ui.w*.6f,ui.h*.56f));
        SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0); break;
    case 38: require(game.studio.zoom<1,"zoom"); key('R'); break;
    case 39: require(!game.studio.yaw && game.studio.zoom==1,"reset"); key('H'); break;
    case 40: require(game.studio.hidden && ui.buttons.empty(),"clean studio"); key(VK_ESCAPE); break;
    case 41: require(!game.studio.hidden && game.inStudio,"restore interface"); key(VK_ESCAPE); break;
    case 42: checkFocus(Verb::Studio); require(!game.inStudio,"leave studio"); resize(454,817); break;
    case 44: require(ui.narrow,"portrait"); click(Verb::Begin); break;
    case 45: click(Verb::Dash); break;
    case 46: require(w.hero.dashing,"dash seal"); Scenario::draft(game.sim); break;
    case 47: click(Verb::Pick,2); break;
    case 48: require(game.playing(),"portrait draft"); key(VK_ESCAPE); break;
    case 49: click(Verb::Home); break;
    case 50: click(Verb::Abandon); break;
    case 51: click(Verb::Studio); break;
    case 52: click(Verb::ChangeLens,1); break;
    case 53: require(game.studio.preset==4,"portrait lens"); click(Verb::Back); break;
    case 54: click(Verb::Options); break;
    case 55: click(Verb::SelectOption,7); break;
    case 56: require(settings.lowFlash,"gentle flashes"); click(Verb::Back); break;
    case 57: resize(width,height); break;
    case 59: require(game.capture("victory"),"victory setup"); game.cut=true; break;
    case 60: require(w.phase==Phase::Victory,"victory"); key('E'); break;
    case 61: require(w.endless && game.playing(),"endless"); break;
    case 64: require(w.ticks>0,"tick after continue"); key('P'); break;
    case 65: click(Verb::Home); break;
    case 66: click(Verb::Abandon); break;
    case 67: key(VK_ESCAPE); break;
    case 68: require(game.panel==Panel::Exit,"quit confirmation"); key(VK_RETURN); break;
    case 69: require(!game.quit && game.panel==Panel::None,"cancel by default"); break;
    case 72: key(VK_F11); break;
    case 73: require(settings.fullscreen,"fullscreen command"); key(VK_F11); break;
    case 74: require(!settings.fullscreen,"windowed command"); break;
    case 75: click(Verb::Options); break;
    case 76: dragSlider(WM_LBUTTONDOWN,.625f); break;
    case 77: require(std::abs(settings.effects-63)<=1,"track click"); dragSlider(WM_MOUSEMOVE,-.1f); break;
    case 78: require(settings.effects==0,"drag floor"); dragSlider(WM_MOUSEMOVE,1.1f); break;
    case 79: require(settings.effects==100,"drag ceiling"); dragSlider(WM_LBUTTONUP,.36f); break;
    case 80: require(std::abs(settings.effects-36)<=1 && ui.sliding<0,"drag release"); key(VK_ESCAPE); break;
    case 81: checkFocus(Verb::Options); click(Verb::Codex); break;
    case 82: key('5'); break;
    case 83: require(game.milestone==4,"fifth milestone"); click(Verb::Milestone,2); break;
    case 84: require(game.milestone==2,"inspect level three"); key(VK_ESCAPE); break;
    case 85: checkFocus(Verb::Codex); click(Verb::Studio); break;
    case 86: key('H'); break;
    case 87: SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,point(ui.w*.5f,ui.h*.5f)); break;
    case 88: SendMessageW(window,WM_MOUSEMOVE,MK_LBUTTON,point(ui.w*.61f,ui.h*.5f)); break;
    case 89: SendMessageW(window,WM_LBUTTONUP,0,point(ui.w*.61f,ui.h*.5f)); break;
    case 90: require(std::abs(game.studio.yaw)>.2f && game.studio.hidden,"clean orbit");
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,point(ui.w*.51f,ui.h*.51f));
        SendMessageW(window,WM_LBUTTONUP,0,point(ui.w*.51f,ui.h*.51f)); break;
    case 91: require(!game.studio.hidden,"click restores UI"); click(Verb::Back); break;
    case 92: click(Verb::Begin); break;
    case 93: key('P'); break;
    case 94: click(Verb::Journal); break;
    case 95: require(game.panel==Panel::Journal,"in-run record"); click(Verb::Back); break;
    case 96: checkFocus(Verb::Journal); click(Verb::Home); break;
    case 97: click(Verb::Abandon); break;
    case 98: require(game.capture("defeat"),"defeat setup"); game.cut=true; break;
    case 99: require(w.phase==Phase::Defeat && game.ledger.settled,"defeat pay"); click(Verb::Journal); break;
    case 100: require(game.panel==Panel::Journal,"final record"); key(VK_ESCAPE); break;
    case 101: checkFocus(Verb::Journal); click(Verb::Home); break;
    case 102: resize(610,610); break;
    case 104: click(Verb::Codex); break;
    case 105: click(Verb::Milestone,3); break;
    case 106: require(game.milestone==3,"square milestones"); click(Verb::Back); break;
    case 107: resize(width,height); break;
    case frames-1:
        require(!game.field() && game.panel==Panel::None,"title restored");
        log("Rehearsal passed %d checks across %d DX12 frames",checks,frames);
        break;
    default: break;
    }
}
} // namespace wild
