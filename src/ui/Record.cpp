#include "Interface.h"

namespace wild::ui {
namespace {
int cleansed(const World& world) {
    return int(std::count_if(world.shrines.begin(),world.shrines.end(),
        [](const Shrine& a){return a.status==Shrine::Purified;}));
}
std::string blessingPower(Blessing id,int rank) {
    auto show=[](double power) {
        char b[32];
        std::snprintf(b,sizeof(b),"%.2f",power);
        std::string text=b;
        while(text.back()=='0') text.pop_back();
        if(text.back()=='.') text.pop_back();
        return text;
    };
    switch(id) {
        case Blessing::Feather: return "+"+show(8.5*rank)+"% speed   ·   +"+number(10*rank)+"% stamina recovery";
        case Blessing::Truffle: return "+"+number(20*rank)+" maximum health";
        case Blessing::Magnet: return "+"+show(1.25*rank)+" m Spirit Shard pickup radius";
        case Blessing::Whetstone: return "+"+number(14*rank)+"% damage with every relic";
        case Blessing::Amber: return number(7*rank)+"% shorter relic cooldowns";
        case Blessing::Prism: return number(9*rank)+"% wider relic effects and orbits";
    }
    return {};
}
std::string grouped(int64_t value) {
    auto text=std::to_string(value);
    for(int i=int(text.size())-3;i>0;i-=3) text.insert(i,",");
    return text;
}
}
void Interface::result(const Session& s) {
    veil(.79f);
    const auto& world=s.world();
    const auto& ledger=s.ledger;
    const auto& deposit=ledger.credit;
    const bool victory=world.phase==Phase::Victory;
    header(victory?"The Warden falls":world.endless?"End of the Wilds":"Journey’s end",
        victory?"The ruins fall quiet. The Endless Wilds await.":world.endless?
        "Your song carries beyond the ruins.":"Your song lingers in the ruins.");
    const float x=w*.5f,span=narrow?std::min(w-35,516.f):785.f;
    float y=narrow?143:h*.279f;
    auto stat=[&](int i,Text label,Text value,bool record=false) {
        float a=x+(i-1.5f)*span*.25f;
        print(value,a,y,narrow?22.f:31.f,record?ice:cream,Head,Center,0,span*.216f);
        print(label,a,y+(narrow?23:31),narrow?9.8f:11.5f,gold,Body,Center,narrow?1.f:1.75f,span*.21f);
        if(record && !narrow) {
            float end=a+measure(value,31,Head)*.5f+10;
            diamond(end,y-9,3.8f,teal,1.56f);
        }
    };
    stat(0,"SURVIVED",duration(world.ticks/60),ledger.bestTime);
    stat(1,"DEFEATED",grouped(world.hero.kills),ledger.bestKills);
    stat(2,"SHRINES",number(cleansed(world))+" / 3");
    stat(3,"LEVEL",number(world.hero.level));
    rule(x,y+(narrow?43:62),span+14);
    float ax=narrow?x:x-201,ay=y+(narrow?73:109);
    std::string paid="+"+grouped(deposit.total())+(world.endless?" extra rupees":" Rupees");
    auto size=narrow?21.f:26.f;
    icon(36,ax-measure(paid,size,Head)*.5f-7,ay,narrow?26.f:34.f);
    print(paid,ax+13,ay,size,teal,Head);
    const char* labels[]={"Foes","Time","Shrines","Bosses","Victory"};
    const int amount[]={deposit.kills,deposit.time,deposit.shrines,deposit.bosses,deposit.victory};
    for(int i=0;i<5;++i) {
        if(narrow) {
            float a=ax+(i-2)*span*.188f;
            print(labels[i],a,ay+31,12.7f,muted,Book);
            print("+"+grouped(amount[i]),a,ay+51,15.2f,amount[i]?cream:0xff9aa79e,Body,Center,0,span*.175f);
        } else {
            float left=ax-131,right=ax+131,py=ay+46+i*31.f;
            print(labels[i],left,py,17,muted,Book,Left);
            stroke({left+81,py+1},{right-76,py+1},.9f,0x3661ad98,0x0d61ad98);
            print("+"+grouped(amount[i]),right,py,17,amount[i]?cream:0xff8c9d95,Body,Right);
        }
    }
    std::string balance="Wallet    "+grouped(s.profile.rupees)+" rupees";
    print(balance,ax,ay+(narrow?80:214),narrow?14.1f:16,gold,Book);
    if(!narrow) {
        stroke({x,y+94},{x,y+329},1.06f,0x227e8c67,0x897e8c67);
        diamond(x,y+329,3.5f,oldgold);
    }
    float bx=narrow?x:x+201;
    float row=narrow?std::min(55.f,(h-397)/(victory?5.f:4.f)):56.f;
    float by=narrow?ay+111:ay-(victory?14:0);
    float width=narrow?std::min(349.f,span-8):331.f;
    auto action=[&](Text title,Verb v,bool primary=false) {
        button({bx-width*.5f,by,width,row-10},title,v,0,-1,primary?1:0);
        by+=row;
    };
    if(victory) action("Enter Endless Wilds",Verb::Continue,true);
    action("New Journey",Verb::Begin,!victory);
    action("Journey Record",Verb::Journal);
    action("Shrine of Blessings",Verb::Blessings);
    int count=ledger.discoveries();
    auto label=count>0?"Relic Codex  +"+number(count):"Relic Codex";
    button({bx-width*.5f,by,width*.60f-6,row-10},label,Verb::Codex);
    button({bx+width*.10f+6,by,width*.40f-6,row-10},"Title",Verb::Home);
    auto best="Best     "+duration(s.profile.bestSeconds)+"    ·    "+grouped(s.profile.bestKills)+" defeated";
    if(ledger.bestTime || ledger.bestKills)
        best=std::string(ledger.bestTime && ledger.bestKills?"New records":ledger.bestTime?"Longest journey":"Most foes defeated")
            +"    ·    "+duration(s.profile.bestSeconds)+"    ·    "+grouped(s.profile.bestKills)+" defeated";
    if(!narrow) {
        rule(x,h-102,span,0x9875baa2);
        if(victory && !pad) hint(w-226,h-54,"E","Endless Wilds");
    }
    print(best,x,h-(narrow?45:55),narrow?13.4f:16,ledger.bestTime||ledger.bestKills?ice:cream,Book,Center,.05f,span-12);
}
void Interface::journal(const Session& s) {
    const auto& world=s.world();
    std::vector<Relic> list=world.order;
    std::stable_sort(list.begin(),list.end(),[&](Relic a,Relic b){return world.slot(a).dealt>world.slot(b).dealt;});
    int64_t total=0;
    for(auto id:list) total+=world.slot(id).dealt;
    header("Journey Record",std::string(world.endless?"Endless Wilds":world.waveName())+"    ·    "+duration(world.ticks/60)+
        "    ·    Lv. "+number(world.hero.level)+"    ·    "+grouped(world.hero.kills)+" defeated");
    float x=w*.5f,width=narrow?std::min(w-38,565.f):890.f;
    float left=x-width*.5f,top=narrow?139:h*.261f;
    float span=narrow?width:461;
    float gap=narrow?std::min(50.f,(h-424)/6):60;
    print("RELIC DAMAGE",left,top,narrow?12.f:14,gold,Body,Left,2);
    print(grouped(total),left+span,top,narrow?16.f:21,cream,Head,Right);
    for(int i=0;i<int(list.size());++i) {
        auto id=list[i];
        auto& slot=world.slot(id);
        auto& info=relics[int(id)];
        float cy=top+gap*(i+.91f);
        float a=left+(narrow?39:56),right=left+span;
        C tone=slot.evolved?teal:gold;
        auto radius=narrow?15.f:20.f;
        disc(left+radius,cy,radius,0xc207191e);
        arc(left+radius,cy,radius,1.05f,tone);
        icon(int(id),left+radius,cy,radius*1.63f);
        print(slot.evolved?info.evolution:info.name,a,cy-7,narrow?15.3f:18.4f,cream,Book,Left,0,span*.48f);
        print(slot.evolved?"Evolved":"Lv. "+number(slot.level),right-span*.245f,cy-7,narrow?11.8f:14,tone,Body,Right);
        print(grouped(slot.dealt),right,cy-7,narrow?14.f:17,cream,Body,Right,0,span*.21f);
        float progress=total?float(double(slot.dealt)/total):0;
        fill({a,cy+9,right-a,3},0x527f9f92);
        if(progress>0) wash({a,cy+9,(right-a)*progress,3},alpha(tone,.57f),tone);
    }
    if(!narrow) stroke({x+58,top-5},{x+58,top+363},1,0x63ac9a71);
    float start=narrow?left:x+105,py=narrow?top+gap*6.6f:top;
    print("BLESSINGS",start,py,narrow?12.f:14,gold,Body,Left,2);
    print(number(int(world.blessingOrder.size()))+" / 6",left+width,py,narrow?15.f:17,cream,Book,Right);
    if(world.blessingOrder.empty()) print("No blessings yet",start,py+41,16.3f,muted,Italic,Left);
    for(int i=0;i<int(world.blessingOrder.size());++i) {
        int b=int(world.blessingOrder[i]);
        float cy=py+(narrow?37+(i/3)*36:(i+.91f)*gap);
        float cx=narrow?start+width*((i%3)+.5f)/3:start+21;
        if(narrow) {
            icon(6+b,cx-18,cy,30);
            print("Lv. "+number(world.blessings[b]),cx+3,cy,13.4f,ice,Body,Left);
        } else {
            icon(6+b,cx,cy,37);
            print(blessingNames[b],cx+31,cy-8,17.4f,cream,Book,Left);
            print("Lv. "+number(world.blessings[b]),left+width,cy-8,14,teal,Body,Right);
            wrap(blessingPower(Blessing(b),world.blessings[b]),cx+31,cy+11,width-602,13.8f,15.2f,muted,Body,Left,2);
        }
    }
    int pots=int(std::count_if(world.pots.begin(),world.pots.end(),[](auto& p){return p.broken();}));
    float fy=narrow?h-110:h-109;
    rule(x,fy-33,width*.92f);
    auto note="Shrines purified  "+number(cleansed(world))+"     ·     Pots broken  "+number(pots)+
        "     ·     Discoveries  "+number(s.ledger.discoveries());
    print(note,x,fy,narrow?13.6f:16,cream,Book,Center,.12f,width);
    back();
}
} // namespace wild::ui
