#include "Interface.h"

namespace wild::ui {
void Interface::options(const Session& s) {
    auto& o=s.profile.settings;
    header("Options",o.mute?"Sound is muted. Press M to listen.":"Changes are saved automatically");
    constexpr const char* labels[]={"World detail","Vertical sync","Fullscreen","Music","Sound effects",
        "Camera shake","Reduced motion","Gentle flashes","Damage numbers","Frame limit"};
    constexpr const char* names[]={"Light","Balanced","Cinematic"};
    float x=w*.5f,span=std::min(w-38,655.f);
    float gap=narrow?std::min(48.f,(h-246)/10):42.f;
    float start=narrow?139:h*.261f;
    constexpr int rows[]={0,9,1,2,3,4,5,6,7,8};
    for(int row=0;row<10;++row) {
        int i=rows[row];
        float y=start+row*gap;
        Box b{x-span*.5f,y-gap*.45f,span,gap*.90f};
        bool hot=choose(b,Verb::SelectOption,i);
        if(hot) {
            wash(b,0x1e6afbe0,0x334bdac5);
            stroke({b.x,b.y+1},{b.x,b.y+b.h-1},2.4f,teal);
            diamond(b.x+7,y,3.8f,teal,1.31f);
        }
        if(i) stroke({b.x,y-gap*.5f},{b.x+span,y-gap*.5f},.84f,0x5178a595);
        print(labels[i],b.x+18,y,narrow?16.f:18.f,hot?cream:muted,Book,Left,0,span*.44f);
        auto val=i==1?o.vsync:i==2?o.fullscreen:i==6?o.calm:i==7?o.lowFlash:o.numbers;
        auto volume=i==3?o.music:i==4?o.effects:o.shake;
        bool slider=i>2&&i<6;
        float px=b.x+span*.779f,r=span*.185f;
        C accent=hot?teal:gold;
        for(float d:{1.f,-1.f}) {
            float a=px+r*d;
            stroke({a-4*d,y-5},{a+d,y},1.66f,accent); stroke({a+d,y},{a-4*d,y+5},1.66f,accent);
        }
        if(slider) {
            auto bar=track(b);
            float a=bar.x,bx=a+bar.w,u=a+bar.w*volume/100;
            fill({a,y-1,bx-a,2},0x57789790);
            fill({a,y-1,u-a,2},accent);
            diamond(u,y,4.2f,accent,1.6f);
            print(number(volume)+"%",px+r-11,y,14,cream,Body,Right);
        } else {
            std::string text=i==9?(o.frameLimit?number(o.frameLimit)+" FPS":"Unlimited"):i==0?names[o.quality]:val?"On":"Off";
            print(text,px,y,17,i==0 || i==9 || val?accent:muted,Body,Center,.05f,2*r-19);
        }
    }
    button({x-94,start+gap*10-1,188,37},o.mute?"Enable sound":"Mute sound",Verb::Mute,0,o.mute?26:25);
    back();
    if(!narrow) {
        hint(w-367,h-54,pad?"D-pad":"← →","Adjust");
        hint(w-192,h-54,"F11","Fullscreen");
    }
}
void Interface::guide(const Session&) {
    header("How to Play","Hold the plateau until the Ancient Warden arrives at 4:30.");
    float x=w*.5f,span=std::min(w-48,804.f),left=x-span*.5f;
    float top=narrow?155:h*.283f,gap=narrow?std::min((h-237)/5,107.f):83.f;
    const char* labels[]={"Keep moving","Wind-Dash","Gather Spirit Shards","Awaken a relic","Purify the shrines"};
    const char* details[]={
        pad?"Steer with the left stick or D-pad. Relics attack automatically.":
            "Move with WASD, ZQSD, the arrow keys or a touch drag. Relics attack automatically.",
        pad?"Press A or RB to burst through danger. Watch the green stamina arc.":
            "Press Space, Shift or right-click to dash through danger. On touch, tap the dash seal.",
        "Collect glowing shards to level up. Break clay pots for supplies. A magnet draws in distant shards.",
        "Raise a relic to level five and find its matching blessing. Choose its evolution at your next level.",
        "Follow the blue beacon. Stand in the circle for 3.5 seconds to claim the shrine’s reward."};
    constexpr int symbols[]={31,39,33,38,37};
    for(int i=0;i<5;++i) {
        float y=top+gap*i,x0=left+(narrow?59:86),length=span-(x0-left);
        float ax=left+(narrow?22:34),r=narrow?21.f:26.f;
        disc(ax,y,r,0x8e091620); arc(ax,y,r,1,oldgold);
        icon(symbols[i],ax,y,r*1.53f);
        print(labels[i],x0,y-18,narrow?18.f:21.5f,gold,Head,Left);
        wrap(details[i],x0,y+(narrow?3.f:11.f),length,narrow?13.5f:16.5f,narrow?16.8f:20.3f,cream,Body,Left,4);
        if(i<4) stroke({x0,y+gap*.56f},{x0+length,y+gap*.56f},.81f,0x68749288,0x1081ac97);
    }
    back();
    if(!narrow) {
        hint(w-441,h-54,pad?"Start":"P","Pause");
        hint(w-322,h-54,"M","Mute");
        hint(w-205,h-54,"F3","Frame time");
    }
}
void Interface::shrine(const Session& s) {
    auto& p=s.profile;
    header("Shrine of Blessings","Carry each blessing into every new journey.");
    float x=w*.5f,y=narrow?131:h*.239f;
    auto wallet=number(p.rupees)+" Rupees";
    icon(36,x-measure(wallet,19,Head)*.5f-5,y,28);
    print(wallet,x+13,y,19,teal,Head);
    float width=narrow?std::min(w-38,495.f):404.f;
    float gap=narrow?std::min(75.f,(h-261)/6):116.f;
    float height=gap-(narrow?7:13);
    for(int i=0;i<6;++i) {
        float cx=narrow?x:x+(i%2-.5f)*(width+20);
        float cy=y+(narrow?22:39)+height*.5f+gap*(narrow?i:i/2);
        Box b{cx-width*.5f,cy-height*.5f,width,height};
        bool active=choose(b,Verb::Buy,i);
        int cost=p.price(i),rank=p.ranks[i];
        bool afford=cost>=0 && p.rupees>=cost;
        bevel(b,11,active?0xe818393d:0xc7091923,active?gold:0x8879a396,active?2.f:1.f);
        float sx=b.x+(narrow?33:47);
        if(active) disc(sx,cy,57,0x274fcab4,true);
        icon(18+i,sx,cy,narrow?41.f:55.f);
        float a=sx+(narrow?31:43),r=b.x+width;
        float d=narrow?15.f:23.f;
        print(upgrades[i].name,a,cy-d,narrow?16.f:21.f,cream,Head,Left,0,r-a-101);
        print(upgrades[i].effect,a,cy+1,narrow?12.4f:14.8f,muted,Body,Left,.03f,r-a-80);
        for(int j=0;j<5;++j) {
            float px=a+5+j*15;
            diamond(px,cy+d+1,4.3f,rank>j?teal:oldgold);
            if(rank<=j) diamond(px,cy+d+1,3.1f,ink);
        }
        if(rank>0) {
            const char* stat[]={" HP","% damage","% speed"," stamina","% range","% rupees"};
            constexpr int perRank[]={10,6,4,12,10,15};
            auto total="+"+number(perRank[i]*rank)+stat[i];
            if(i==3) total+="  +"+number(8*rank)+"% recovery";
            print(total,a+81,cy+d+1,narrow?10.f:12.3f,teal,Body,Left,0,r-a-92);
        }
        if(cost>=0) {
            icon(36,r-57,cy,20,afford?white:0xbab8aaa6);
            print(number(cost),r-31,cy,16.9f,afford?teal:muted,Body);
        } else print("MAX",r-38,cy,14,teal,Body,Center,1);
    }
    button({x-103,narrow?h-109:h-118,206,35},"Refund blessings",Verb::Refund);
    if(!narrow) print(number(p.spent())+" rupees invested",x,h-53,15,muted,Book);
    back();
}
} // namespace wild::ui
