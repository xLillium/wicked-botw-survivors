#pragma once
#include "Desktop.h"
#include "sim/Simulation.h"
namespace wild {
struct Control {
    std::array<bool,256> held{},pressed{};
    bool hit(int key) const { return pressed[key]; }
    bool down(int key) const { return held[key]; }
    int mx=-100,my=-100,dx=0,dy=0,wheel=0;
    bool moved=false,click=false,drag=false,released=false,mouseDash=false,touch=false;
    bool pad=false,connected=false,start=false,accept=false,back=false,buttonX=false,buttonY=false,shoulderL=false,shoulderR=false;
    bool padDash=false,usingStick=false,touchDash=false;
    int directionX=0,directionY=0;
    float lookX=0,lookY=0,zoom=0;
    float stickX=0,stickY=0,originX=0,originY=0;
    int pointer=-1,dashPointer=-1;
    bool playing=false;
    V stick;
    void message(HWND hwnd,UINT msg,WPARAM key,LPARAM data);
    void sample(float dt,bool gameplay,bool hardware=true);
    Input intent() const;
    void clear();
    void cancel();
    void vibration(float intensity,float duration);
private:
    uint32_t buttons=0;
    float wait=0,repeat=0,rumble=0;
    int navX=0,navY=0;
};
} // namespace wild
