#include "Interface.h"

namespace wild::ui {
namespace {
constexpr const char* fieldNotes[]={
    "Watch the soft blue body ripple before it hops. Even a small group can close an escape route.",
    "These scavengers press close in a pack. Move around their flank to line them up for a cleave.",
    "A crooked flight path carries them straight over ruined pillars. Keep an eye on your back.",
    "A sideways feint gives way to a straight lunge. Step aside when the charge line appears.",
    "Six feet brace against the earth as the eye tracks you. Cross the line once its aim locks.",
    "Crack the old sentinel’s shell and malice seeps through its seals. Dash across the beam and through the gaps between orbs."};
constexpr const char* fieldStats[]={
    "16 base health   ·   8 contact damage","29 base health   ·   11 contact damage","13 base health   ·   Flight",
    "49 base health   ·   0.72 s lunge windup","Tracking beam   ·   Seven-orb fan","Slam   ·   Beam   ·   Malice barrage"};
int symbol(int chapter,int i) { return (chapter<2?0:chapter==2?6:12)+i; }
const char* entryName(int ch,int i) {
    return ch==0?relics[i].name:ch==1?relics[i].evolution:ch==2?blessingNames[i]:enemies[i];
}
}
void Interface::codex(const Session& s) {
    auto& p=s.profile;
    int ch=s.chapter,n=s.inspect;
    auto& info=p.codex[ch*6+n];
    header("Relic Codex",number(p.unlocked())+" of 24 discoveries");
    float x=w*.5f;
    float width=narrow?std::min(w-32,610.f):920.f;
    float left=x-width*.5f,tab=width/4;
    float y=narrow?134:h*.245f;
    const char* chapters[]={"Relics","Evolutions","Blessings","Enemies"};
    for(int i=0;i<4;++i) {
        float a=left+tab*i;
        bool f=choose({a,y-19,tab,38},Verb::Chapter,i);
        bool here=i==ch;
        if(here || f) wash({a,y-19,tab,38},0x001d6159,here?0x5d33b6a8:0x30eed791,true);
        stroke({a,y+19},{a+tab,y+19},here?2.f:1.f,here?teal:0x6bb2a979);
        if(here) diamond(a+tab*.5f,y+19,3.8f,teal);
        print(chapters[i],a+tab*.5f,y,narrow?14.f:19.f,here?ice:f?gold:muted,Book);
    }
    float top=y+44;
    for(int i=0;i<6;++i) {
        auto& e=p.codex[ch*6+i];
        float px=narrow?left+width*(i+.5f)/6:left+34,py=narrow?top+19:top+32+61*i;
        bool f=choose(narrow?Box{px-27,py-26,54,52}:Box{left,py-26,340,52},Verb::Inspect,i);
        if(i==n || f) {
            if(!narrow) wash({left,py-26,333,52},i==n?0x58279088:0x34e6bf6d,0x0008171c);
            arc(px,py,22,1.53f,i==n?teal:gold);
        }
        icon(e.found?symbol(ch,i):40,px,py,35,e.found?white:0xb8c6c1a8);
        if(s.field() && (s.ledger.discovered&(1u<<(6*ch+i)))) {
            if(narrow) diamond(px+20,py-16,3.8f,teal);
            else print("NEW",left+313,py,10.8f,teal,Body,Right,1.3f);
        }
        if(!narrow) print(e.found?entryName(ch,i):"Undiscovered",px+42,py,17.4f,i==n?ice:e.found?cream:0xff9aaba7,Book,Left,0,254);
    }
    float cx=narrow?x:x+173;
    float start=narrow?top+77:top;
    float wide=narrow?width:535;
    if(!narrow) stroke({x-128,top+8},{x-128,top+363},1.25f,0x72c8ae6b);
    int id=info.found?symbol(ch,n):40;
    bool details=ch==0 && info.found;
    float iy=start+(narrow?33:details?38:51);
    disc(cx,iy,98,alpha(info.found?teal:gold,.146f),true);
    float r0=narrow?34.f:details?39.f:48.f;
    arc(cx,iy,r0,1,oldgold);
    icon(id,cx,iy,1.61f*r0);
    float titleY=start+(narrow?91:details?101:125);
    print(info.found?entryName(ch,n):"Undiscovered",cx,titleY,narrow?24.f:30.f,cream,Head,Center,.17f,wide-10);
    auto& r=relics[n];
    int pair=n;
    if(ch==2) for(int j=0;j<6;++j) if(int(relics[j].pair)==n) pair=j;
    std::string hintText;
    if(ch<2) hintText=std::string(r.name)+" Lv. 5   +   "+blessingNames[int(r.pair)];
    else if(ch==2) hintText="Pairs with "+std::string(relics[pair].name);
    else if(info.found) hintText=fieldStats[n];
    if(!info.found) {
        auto text=ch==1?"Bring a relic to level five and find the blessing that resonates with it.":
            ch==3?"Encounter this foe in the Wilds to record its trail.":"Choose it during a journey to reveal this entry.";
        wrap(text,cx,titleY+54,wide*.85f,17,24,muted,Book);
        if(ch==1) print(hintText,cx,titleY+147,17,gold,Book,Center,.15f,wide-11);
    } else {
        print(hintText,cx,titleY+33,15.7f,gold,Book,Center,.14f,wide-10);
        if(ch==0) {
            float a=cx-wide*.445f,b=cx-wide*.24f,dy=narrow?24.5f:28.f;
            for(int j=0;j<5;++j) {
                float line=titleY+(narrow?58:64)+dy*j;
                Box bounds{a-9,line-dy*.48f,wide*.89f+18,dy*.96f};
                bool hot=choose(bounds,Verb::Milestone,j),selected=j==s.milestone;
                if(selected || hot) {
                    wash(bounds,selected?0x5433b6a8:0x38f2de8a,0x15173d3b);
                    diamond(bounds.x+bounds.w-12,line,selected?4.f:3.f,selected?teal:gold);
                }
                print("Lv. "+number(j+1),a,line,narrow?12.4f:13.6f,teal,Body,Left);
                print(r.moves[j],b,line,narrow?14.1f:16.f,selected?ice:cream,Book,Left,.12f,wide*.60f);
            }
            float textY=titleY+(narrow?182:208);
            wrap(r.description[s.milestone],cx,textY,wide*.915f,narrow?14.5f:16.5f,narrow?18.f:21.f,cream,Book,Center,3);
            print("Evolves into "+std::string(r.evolution)+"    ·    Journeys  "+number(info.count),cx,textY+(narrow?55:60),
                narrow?14.f:16.3f,teal,Italic,Center,.12f,wide-10);
        } else {
            auto text=ch==1?r.description[5]:ch==2?blessingEffects[n]:fieldNotes[n];
            wrap(text,cx,titleY+83,wide*.84f,narrow?16.f:19.f,narrow?22.f:26.f,cream,Book);
            rule(cx,titleY+190,wide*.68f);
            print(std::string(ch==3?"Defeated  ":"Journeys  ")+number(info.count),cx,titleY+221,15,teal,Body,Center,.6f);
        }
    }
    if(!narrow) {
        if(details) hint(w-522,h-54,pad?"X":"1 – 5","Milestone");
        hint(w-347,h-54,pad?"LB / RB":"← →","Chapter");
        hint(w-170,h-54,pad?"D-pad":"W / S","Entry");
    }
    back();
}
} // namespace wild::ui
