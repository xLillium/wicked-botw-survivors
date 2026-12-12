#include "Interface.h"

namespace wild::ui {
void Interface::studio(const Session& s) {
    auto& p=s.studio;
    float x=w*.5f;
    wash({0,0,w,narrow?109.f:149.f},0xb306131d,0x00071621,true);
    float base=narrow?h-190:h-128;
    wash({0,base-68,w,h-base+68},0x00091822,0xf204141d,true);
    if(!narrow) {
        emblem(76,62,.6f);
        print("Aelion",131,50,33,cream,Head,Left,.6f,0,2);
        print("HERO STUDIO",133,82,12.4f,gold,Body,Left,3.8f,0,1.3f);
        float ax=w-118;
        for(int i=0;i<7;++i) {
            float y=153+i*39.f;
            bool here=i==p.preset;
            bool f=choose({w-207,y-18,184,36},Verb::Lens,i);
            wash({w-238,y-19,238,38},0x000b1d22,here?0xf4114646:f?0xf0223940:0xc0051920);
            diamond(w-41,y,here?4.7f:2.f,here?teal:f?gold:cream);
            print(gfx::lenses[i].name,w-59,y,16.3f,here?ice:f?gold:cream,Book,Right,.09f,124,1.3f);
            if(!pad) print(number(i+1),w-202,y,12.5f,cream,Body,Right,0,0,1.5f);
        }
        float y=h-82;
        hint(38,y,pad?"R stick":"Drag","Orbit");
        hint(38,y+38,pad?"LT / RT":"Wheel","Zoom");
        button({w-217,y-16,175,35},"Reset view",Verb::ResetCamera);
        button({w-217,y+26,175,35},"Back to Title",Verb::Back);
        print("MOTION     "+number(p.clip+1)+"  /  13",x,y-26,12,gold,Body,Center,2.1f,0,1.33f);
    } else {
        print("Aelion",22,32,28,cream,Head,Left,.41f,0,1.85f);
        print("HERO STUDIO",24,56,10.6f,gold,Body,Left,2);
        roundButton(38,h-41,41,Verb::Back,18);
        roundButton(w-38,h-41,29,Verb::ResetCamera,18);
    }
    auto selector=[&](float cx,float cy,float span,const char* text,Verb change) {
        float a=cx-span*.5f;
        wash({a+22,cy-20,span-44,40},0xd1081c23,0xd1081c23);
        for(int dir:{-1,1}) {
            float px=cx+(span*.5f-20)*dir;
            bool f=choose({px-24,cy-22,48,44},change,dir);
            disc(px,cy,20,f?0xf0365f5e:0xf2091a23);
            arc(px,cy,19.5f,1.2f,f?teal:oldgold);
            stroke({px-2*dir,cy-6},{px+4*dir,cy},1.86f,cream);
            stroke({px-2*dir,cy+6},{px+4*dir,cy},1.86f,cream);
        }
        print(text,cx,cy,19.2f,cream,Head,Center,.05f,span-90);
    };
    float y=narrow?h-94:h-69;
    if(narrow) selector(x,y-54,305,gfx::lenses[p.preset].name,Verb::ChangeLens);
    selector(x,y,narrow?305.f:308.f,gfx::motions[p.clip],Verb::ChangeClip);
    roundButton(x-(narrow?75:190),narrow?y+55:y,p.paused?28:27,Verb::Playback,20);
    const char* rate=p.speed==1?"1×":p.speed==.5f?"0.5×":p.speed==.25f?"0.25×":"1.5×";
    button({x+(narrow?15:169),narrow?y+37:y-18,79,36},rate,Verb::Rate);
    button({w-(narrow?155:186),narrow?23.f:37.f,narrow?130.f:146.f,35},pad?"Y    Hide UI":"H    Hide UI",Verb::Hide);
    if(!narrow) print(pad?"LB / RB   Change motion     ·     X   Pause":"← →  Change motion     ·     Space  Pause",x,h-23,13.8f,cream,Body,Center,.23f);
}
} // namespace wild::ui
