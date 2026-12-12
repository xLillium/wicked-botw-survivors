#pragma once
#include "ui/Interface.h"
namespace wild {
// Exercises the real hidden HWND, control mapping, input focus, option
// toggles, layout, render targets, and live session. No desktop automation.
struct Rehearsal {
    static constexpr int frames=114;
    int tick=0,checks=0;
    float time=0;
    void before(HWND window,int frame,int width,int height,Session& game,const ui::Interface& ui);
};
} // namespace wild
