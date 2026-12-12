#include "Interface.h"

namespace wild::ui {
void Interface::draft(const Session& s) {
    auto& w0=s.world();
    auto& choices=w0.choices;
    float x=w*.5f;
    veil(.63f);
    header("Choose a blessing","LEVEL "+number(w0.hero.level)+"     ·     Time stands still");
    int count=int(choices.size());
    float width=narrow?std::min(w-42,490.f):std::min(295.f,(w-128)/3);
    float height=narrow?std::min(164.f,(h-214)/3):343.f;
    float line=narrow?height+12:width+22;
    for(int i=0;i<count;++i) {
        auto a=choices[i]; int id=a.id;
        bool evolved=a.type==Gift::Evolution,relic=a.type==Gift::Relic,heal=a.type==Gift::Heal;
        auto pair=relics[id].pair;
        auto symbol=heal?34:relic||evolved?id:6+id;
        float offset=(i-(count-1)*.5f)*line;
        float cx=narrow?x:x+offset;
        float cy=(narrow?h*.566f:h*.531f)+(narrow?offset:0);
        auto box=Box{cx-width*.5f,cy-height*.5f,width,height};
        bool hot=choose(box,Verb::Pick,i);
        bool paired=s.world().rank(pair)>0;
        auto hue=evolved?teal:relic?gold:0xffa7ebbb;
        if(!narrow && hot) { cy-=6; box.y-=6; }
        auto l=box.x,y=box.y;
        if(hot) {
            disc(cx,cy,height*.86f,alpha(hue,.194f),true);
            bevel({l-4,y-4,width+8,height+8},17,0x00000000,alpha(hue,.81f),1.3f);
        }
        bevel(box,14,hot?0xf6103036:0xf5091923,hot?cream:alpha(hue,.65f),hot?2.16f:1.04f);
        wash({l+4,y+19,width-8,height*.54f},alpha(hue,hot?.125f:.052f),alpha(hue,0),true);
        float ax=narrow?l+48:cx,ay=narrow?cy-11:y+91;
        float r=narrow?31.f:45.f;
        disc(ax,ay,r*2.16f,alpha(hue,.16f),true);
        disc(ax,ay,r,0x970c2025);
        arc(ax,ay,r,1.56f,hue);
        for(int k=0;k<4;++k) {
            auto a0=k*1.5708f;
            arc(ax,ay,r+5,.97f,alpha(hue,.81f),.16f,a0+t*.36f);
            diamond(ax+r*std::cos(a0),ay+r*std::sin(a0),3.7f,hue);
        }
        icon(symbol,ax,ay,r*1.52f);
        auto type=evolved?"EVOLUTION":heal?"RECOVERY":relic?(a.level==1?"NEW RELIC":"RELIC"):"BLESSING";
        std::string info=type;
        if(!evolved && !heal) info+="   ·   Lv. "+number(a.level);
        if(narrow) {
            auto tx=l+96,maxw=width-111;
            print(info,tx,y+20,10.8f,hue,Body,Left,1.4f,maxw);
            print(title(a),tx,y+45,20.5f,cream,Head,Left,.18f,maxw);
            auto lines=wrap(description(a),tx,y+70,maxw,13.7f,17.1f,muted,Body,Left,4);
            if(relic && lines<=3)
                print(std::string(paired?"Paired with ":"Pair with ")+blessingNames[int(pair)],tx,y+height-18,12.3f,
                      paired?teal:gold,Body,Left,.04f,maxw);
            print(number(i+1),ax,cy+39,15,hue,Head);
        } else {
            print(info,cx,y+24,12,hue,Body,Center,1.9f,width-24);
            print(title(a),cx,y+161,25,cream,Head,Center,.05f,width-33);
            if(relic) print(relics[id].moves[a.level-1],cx,y+190,16,hue,Italic,Center,.13f,width-35);
            if(evolved) print(std::string(relics[id].name)+" + "+blessingNames[int(pair)],cx,y+190,14.4f,teal,Italic,Center,0,width-38);
            wrap(description(a),cx,y+(relic||evolved?223:210),width-42,15.2f,20.5f,muted,Body,Center,4);
            if(relic && !evolved) {
                auto text=std::string(paired?"Paired with ":"Pair with ")+blessingNames[int(pair)];
                print(text,cx,y+294,12.9f,paired?teal:gold,Body,Center,.18f,width-25);
            }
            if(!pad) {
                diamond(cx,y+height,16.9f,hue); diamond(cx,y+height,14.8f,hot?hue:ink);
                print(number(i+1),cx,y+height,16,hot?ink:cream,Head);
            }
        }
    }
    if(!narrow) print(pad?"Choose with the stick     ·     A to accept":"Press a number or select a blessing",x,h-59,16,cream,Book);
}
void Interface::pause(const Session& s) {
    veil(.72f);
    auto& world=s.world();
    float x=w*.5f;
    header("Journey paused",std::string(world.waveName())+"    ·    "+duration(world.ticks/60));
    float y=h*.35f;
    for(int i=0;i<int(world.order.size());++i) {
        auto id=world.order[i];
        float px=x+(i-.5f*(world.order.size()-1))*54;
        disc(px,y-65,24,0xdc07161a);
        arc(px,y-65,24,1.25f,world.slot(id).evolved?teal:gold);
        icon(int(id),px,y-65,37);
        print(world.slot(id).evolved?"E":number(world.slot(id).level),px+17,y-47,14,cream,Head,Center,.1f,0,1.32f);
    }
    button({x-145,y,290,48},"Resume",Verb::Resume,0,-1,1);
    button({x-145,y+60,290,43},"Journey Record",Verb::Journal);
    button({x-145,y+112,290,43},"Relic Codex",Verb::Codex);
    button({x-145,y+164,290,43},"Options",Verb::Options);
    button({x-145,y+216,290,43},"How to Play",Verb::Guide);
    button({x-145,y+268,290,43},"Return to Title",Verb::Home);
    print("Lv. "+number(world.hero.level)+"      ·      "+number(world.hero.kills)+" defeated",x,h-55,16,cream,Book);
}
void Interface::confirm(const Session& s) {
    auto refund=s.panel==Panel::Refund,exit=s.panel==Panel::Exit;
    float x=w*.5f,y=h*.5f;
    auto msg=refund?"Refund blessings?":exit?"Leave the Wilds?":"End this journey?";
    auto note=refund?"Return all "+number(s.profile.spent())+" rupees and clear every shrine rank."
        :exit?(s.failedSave?"Progress could not be saved. Quit anyway?":"Your progress is saved on this computer.")
        :s.world().endless?"You keep your victory reward. Leaving forfeits any extra rupees from Endless Wilds."
        :"Returning to the title ends this run without a rupee reward.";
    float width=std::min(w-42,494.f);
    bevel({x-width*.5f,y-142,width,284},24,0xf20a1e26,oldgold,1.56f);
    rule(x,y-107,width*.76f);
    print(msg,x,y-62,31,cream,Head,Center,.35f,width-42);
    wrap(note,x,y-13,width-60,16.5f,23,muted,Book);
    float bw=(width-82)*.5f;
    button({x-bw-7,y+59,bw,43},"Cancel",Verb::Back);
    button({x+7,y+59,bw,43},refund?"Refund":exit?"Quit":"End run",refund?Verb::Repay:exit?Verb::Close:Verb::Abandon);
}
} // namespace wild::ui
