#include "Control.h"
#include <windowsx.h>
#include <Xinput.h>

namespace wild {
void Control::message(HWND hwnd,UINT msg,WPARAM key,LPARAM data) {
    switch(msg) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if(key<256) {
            if(!(data&(1ull<<30))) pressed[key]=true;
            held[key]=true;
            pad=false;
        }
        break;
    case WM_KEYUP: case WM_SYSKEYUP:
        if(key<256) held[key]=false;
        break;
    case WM_POINTERDOWN: case WM_POINTERUPDATE: case WM_POINTERUP: {
        POINTER_INFO state{};
        auto id=GET_POINTERID_WPARAM(key);
        if(!GetPointerInfo(id,&state) || state.pointerType!=PT_TOUCH) break;
        POINT xy=state.ptPixelLocation;
        ScreenToClient(hwnd,&xy);
        RECT rect{};
        GetClientRect(hwnd,&rect);
        touch=true; pad=false;
        if(msg==WM_POINTERDOWN) {
            if(playing && xy.x>rect.right*.67 && xy.y>rect.bottom*.62) {
                dashPointer=int(id); touchDash=true;
            } else if(pointer<0) {
                pointer=int(id);
                originX=stickX=float(xy.x); originY=stickY=float(xy.y);
                mx=xy.x; my=xy.y;
                click=drag=moved=true;
                usingStick=playing && xy.y>rect.bottom*.16;
            }
        } else if(msg==WM_POINTERUP || (state.pointerFlags&POINTER_FLAG_CANCELED)) {
            if(int(id)==pointer) { pointer=-1; usingStick=drag=false; released=true; }
            if(int(id)==dashPointer) dashPointer=-1;
        } else if(int(id)==pointer) {
            dx+=xy.x-mx; dy+=xy.y-my;
            mx=xy.x; my=xy.y; moved=true;
            stickX=float(mx); stickY=float(my);
        }
        break;
    }
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN:
        // Windows also promotes contact messages to mouse messages.
        if((GetMessageExtraInfo()&0xffffff00)==0xff515700) return;
        touch=false;
        if(msg==WM_MOUSEMOVE) {
            dx+=GET_X_LPARAM(data)-mx; dy+=GET_Y_LPARAM(data)-my;
            moved=true;
        }
        mx=GET_X_LPARAM(data); my=GET_Y_LPARAM(data);
        if(msg==WM_LBUTTONDOWN) { click=drag=moved=true; dx=dy=0; if(IsWindowVisible(hwnd)) SetCapture(hwnd); }
        if(msg==WM_LBUTTONUP) { released=true; drag=false; if(GetCapture()==hwnd) ReleaseCapture(); }
        if(msg==WM_RBUTTONDOWN) mouseDash=true;
        if(msg!=WM_MOUSEMOVE || std::abs(dx)+std::abs(dy)>2) pad=false;
        break;
    case WM_MOUSEWHEEL: wheel+=GET_WHEEL_DELTA_WPARAM(key)/WHEEL_DELTA; break;
    case WM_CAPTURECHANGED: drag=false; break;
    case WM_KILLFOCUS: cancel(); break;
    }
}
void Control::sample(float dt,bool gameplay,bool hardware) {
    playing=gameplay;
    wait-=dt;
    int ix=0,iy=0;
    stick={};
    lookX=lookY=zoom=0;
    if(hardware && (connected || wait<=0)) {
        XINPUT_STATE state{};
        connected=XInputGetState(0,&state)==ERROR_SUCCESS;
        wait=1;
        if(connected) {
            auto& g=state.Gamepad;
            auto edge=g.wButtons&~buttons;
            buttons=g.wButtons;
            auto raw=[](SHORT v){ return std::clamp(v/32767.f,-1.f,1.f); };
            V input{raw(g.sThumbLX),-raw(g.sThumbLY)};
            auto size=input.length();
            if(size>.22) stick=input.unit()*sat((size-.22)/.78);
            lookX=raw(g.sThumbRX); lookY=-raw(g.sThumbRY);
            if(std::abs(lookX)<.22f) lookX=0;
            if(std::abs(lookY)<.22f) lookY=0;
            zoom=(float(g.bRightTrigger)-float(g.bLeftTrigger))/255;
            if(std::abs(zoom)<.2f) zoom=0;
            int x=int((buttons&XINPUT_GAMEPAD_DPAD_RIGHT)!=0)-int((buttons&XINPUT_GAMEPAD_DPAD_LEFT)!=0);
            int y=int((buttons&XINPUT_GAMEPAD_DPAD_DOWN)!=0)-int((buttons&XINPUT_GAMEPAD_DPAD_UP)!=0);
            if(x || y) stick={double(x),double(y)};
            if(edge || size>.24 || x || y || lookX || lookY || zoom) { pad=true; touch=false; }
            repeat-=dt;
            int sx=stick.x>.47?1:stick.x<-.47?-1:0,sy=stick.z>.47?1:stick.z<-.47?-1:0;
            bool first=sx!=navX || sy!=navY;
            if(first || repeat<=0) { ix=sx; iy=sy; repeat=first?.34f:.123f; }
            navX=sx; navY=sy;
            accept=(edge&XINPUT_GAMEPAD_A)!=0;
            back=(edge&XINPUT_GAMEPAD_B)!=0;
            start=(edge&XINPUT_GAMEPAD_START)!=0;
            buttonX=(edge&XINPUT_GAMEPAD_X)!=0;
            buttonY=(edge&XINPUT_GAMEPAD_Y)!=0;
            shoulderL=(edge&XINPUT_GAMEPAD_LEFT_SHOULDER)!=0;
            shoulderR=(edge&XINPUT_GAMEPAD_RIGHT_SHOULDER)!=0;
            padDash=accept || shoulderR;
            if(rumble>0) {
                rumble-=dt;
                if(rumble<=0) vibration(0,0);
            }
        } else buttons=0;
    }
    directionX=ix?ix:int(hit(VK_RIGHT)||hit('D'))-int(hit(VK_LEFT)||hit('A')||hit('Q'));
    directionY=iy?iy:int(hit(VK_DOWN)||hit('S'))-int(hit(VK_UP)||hit('W')||hit('Z'));
}
Input Control::intent() const {
    V v={double(down(VK_RIGHT)||down('D'))-double(down(VK_LEFT)||down('A')||down('Q')),
         double(down(VK_DOWN)||down('S'))-double(down(VK_UP)||down('W')||down('Z'))};
    if(v.sq()==0) v=stick;
    if(usingStick) {
        v={stickX-originX,stickY-originY};
        double size=v.length();
        v=v.unit()*sat((size-6)/58);
    }
    bool dash=hit(VK_SPACE)||hit(VK_SHIFT)||hit(VK_LSHIFT)||hit(VK_RSHIFT)||mouseDash||padDash||touchDash;
    return {v,dash};
}
void Control::vibration(float intensity,float duration) {
    if(!connected) return;
    XINPUT_VIBRATION motors{};
    motors.wLeftMotorSpeed=WORD(45874*sat(intensity));
    motors.wRightMotorSpeed=WORD(65535*sat(intensity));
    XInputSetState(0,&motors);
    rumble=duration;
}
void Control::clear() {
    pressed.fill(false);
    dx=dy=wheel=0;
    moved=click=released=mouseDash=touchDash=false;
    accept=back=start=buttonX=buttonY=shoulderL=shoulderR=padDash=false;
    directionX=directionY=0;
}
void Control::cancel() {
    clear();
    held.fill(false);
    pointer=dashPointer=-1;
    drag=usingStick=false;
    vibration(0,0);
}
} // namespace wild
