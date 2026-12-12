#pragma once
#include "Canvas.h"
#include "game/Control.h"
#include "render/Camera.h"

namespace wild::ui {
struct Button { Box box; Action action; };
struct FloatText { V pos; float age,height,offset; int number; bool crit,good; int target; };
struct Interface : Canvas {
    std::vector<Button> buttons;
    std::vector<std::pair<int,int>> returnFocus;
    int sliding=-1;
    float orbitTravel=0;
    static Box track(Box row) {
        return {row.x+.594f*row.w+13,row.y,.37f*row.w-72,row.h};
    }
    std::vector<FloatText> hits;
    int focus=0,page=-1,hover=-1;
    float cursorX=-1,cursorY=-1,beat=0,hitFade=0,blink=0,level=0,combo=0;
    int lastHp=0,lastLevel=0,lastKills=0;
    int threat=0;
    float bossHealth=1,delayedHealth=1,healthHold=0,arrival=0;
    uint64_t batch=~uint64_t(0);
    bool pad=false,dragging=false,showDebug=false;
    float frameMs=0,heartbeat=0;
    void render(gfx::Cmd cmd,const gfx::Texture& rt,const gfx::Camera& cam,
        const Session& game,const Control& control,const gfx::View& view);
    Input navigate(Session& s,const Control& c,float dt);
    void update(const Session& s,float dt);
    int locate(float x,float y) const;
    bool choose(Box b,Verb v,int n=0);
    void move(int dx,int dy);
    void button(Box b,Text label,Verb v,int n=0,int symbol=-1,int style=0);
    void roundButton(float x,float y,int symbol,Verb v,float radius=17,int n=0,bool active=false);
    void back();
    void emblem(float x,float y,float scale);
    void titlePage(const Session& s);
    void combat(const Session& s,const gfx::Camera& cam,const Control& control);
    void draft(const Session& s);
    void pause(const Session& s);
    void result(const Session& s);
    void journal(const Session& s);
    void options(const Session& s);
    void guide(const Session& s);
    void shrine(const Session& s);
    void codex(const Session& s);
    void confirm(const Session& s);
    void studio(const Session& s);
    void header(Text name,Text sub={});
    void veil(float a=.8f);
    void hint(float x,float y,Text key,Text text);
};
} // namespace wild::ui
