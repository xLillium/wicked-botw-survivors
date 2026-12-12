#include "sim/Scenarios.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

using namespace wild;
void journeyReport(int begin,int end,bool extended) {
    Simulation game;
    game.start(12);
    auto& w=game.state();
    auto& p=w.hero;
    for(int turn=0;turn<5500 && w.phase==Phase::Playing;++turn) {
        game.advance(1./12,journey(w,turn));
        if(turn>=begin && turn<=end) {
            for(auto& e:w.events) if(e.type==Effect::Hit)
                std::printf("hit %d %.14f %.14f %.8f %.8f %d %d\n",e.id,e.pos.x,e.pos.z,std::sin(e.yaw),std::cos(e.yaw),e.amount,int(e.relic));
            for(auto& e:w.foes) std::printf("foe %d %.7f %.7f %.6f %.6f %d\n",e.id,e.pos.x,e.pos.z,e.vel.x,e.vel.z,e.hp);
            for(auto& d:w.drops) if(d.kind>Item::Gem)
                std::printf("gift %d %.7f %.7f %d\n",int(d.kind),d.pos.x,d.pos.z,d.id);
            for(auto& b:w.shots) std::printf("spell %d %.6f %.7f %.7f\n",int(b.kind),b.age,b.pos.x,b.pos.z);
        }
        V center{};
        int hp=0,dealt=0;
        for(auto& e:w.foes) { hp+=e.hp; center+=e.pos; }
        for(auto& slot:w.slots) dealt+=int(slot.dealt);
        std::printf("%d %d %d %d %d %d %zu %zu %zu %d %d %.5f %.5f %.5f %.5f\n",turn,w.ticks,
            p.hp,p.kills,p.level,p.xp,w.foes.size(),w.shots.size(),w.drops.size(),hp,dealt,
            p.pos.x,p.pos.z,center.x,center.z);
        if(w.phase==Phase::Draft) game.choose(pickBuild(w));
        if(w.phase==Phase::Victory && extended) game.continueEndless();
    }
}
int main(int argc,char** argv) {
    if(argc>1 && (std::string(argv[1])=="--journey" || std::string(argv[1])=="--extended")) {
        journeyReport(argc>2?std::atoi(argv[2]):-1,argc>3?std::atoi(argv[3]):-1,std::string(argv[1])=="--extended");
        return 0;
    }
    std::ifstream input("tests/reference.txt");
    int count=0,errors=0,total=0;
    for(int id=0;id<6;++id) for(int stage=1;stage<=8;++stage) {
        auto relic=Relic(id);
        Simulation game;
        auto& world=Scenario::empty(game,103+id*8+stage);
        world.hero.invincible=1000;
        Scenario::equip(game,relic,std::min(5,stage),stage==6 || stage==8);
        for(int i=0;i<9;++i)
            Scenario::polar(game,Foe::Raider,1.63+.746*i,.14+2.285*i,20000);
        int contacts=0,crits=0,peak=0;
        // The last two trials move and dash with the fully leveled and
        // evolved Relic. Hash the ordered hit stream to a millimetre.
        constexpr V moves[]={{.8,.6},{-.6,.8},{-.8,-.6},{.6,-.8}};
        uint32_t hash=2166136261u;
        auto fold=[&](int n){ hash=(hash^uint32_t(n))*16777619u; };
        bool detailed=argc>1 && (std::string(argv[1])=="--report" ||
            std::to_string(id)+"-"+std::to_string(stage)==argv[1]);
        for(int frame=1;frame<=360;++frame) {
            game.advance(step,stage<=6?Input{}:Input{moves[(frame-1)/90],frame%90==9});
            for(auto& e:world.events) if(e.type==Effect::Hit) {
                ++contacts;
                ++total;
                fold(frame); fold(e.id); fold(e.amount); fold(int(e.crit));
                fold(int(std::floor(e.pos.x*1000+.5))); fold(int(std::floor(e.pos.z*1000+.5)));
                if(e.crit) ++crits;
                if(detailed) std::printf("%d-%d %d %d %d %d %.3f %.3f\n",id,stage,frame,e.id,e.amount,int(e.crit),e.pos.x,e.pos.z);
            }
            peak=std::max(peak,int(world.shots.size()));
            if(frame!=30 && frame!=90 && frame!=180 && frame!=360) continue;
            int item,tier,when,ticks,damage,hits,critical,concurrent;
            uint32_t digest;
            if(!(input>>item>>tier>>when>>ticks>>damage>>hits>>critical>>concurrent>>digest) ||
               id!=item || stage!=tier || when!=frame) {
                std::printf("Invalid source reference at row %d\n",count+1);
                return 1;
            }
            int dealt=int(world.slot(relic).dealt);
            ++count;
            if(world.ticks!=ticks || dealt!=damage || contacts!=hits || crits!=critical || peak!=concurrent || hash!=digest) {
                ++errors;
                if(argc<=1 || detailed)
                    std::printf("%d-%d frame %3d  ticks %3d/%3d damage %4d/%4d hits %3d/%3d crits %2d/%2d peak %2d/%2d hash %u/%u\n",
                        id,stage,frame,world.ticks,ticks,dealt,damage,contacts,hits,crits,critical,peak,concurrent,hash,digest);
            }
        }
    }
    std::printf("Reference   %d checkpoints, %d hits, %d differences\n",count,total,errors);
    return errors?1:0;
}
