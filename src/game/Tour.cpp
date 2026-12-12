#include "Tour.h"

namespace wild {
void Tour::open(const std::filesystem::path& path) {
    folder=path;
    table.open(folder/"journey.csv",std::ios::trunc);
    if(!table) fail("Cannot open the tour log.");
    table<<"scene,frame,tick,seconds,level,health,kills,foes,shots,rupees,phase,endless\n";
}
void Tour::visit(const Session& game,int frame,const gfx::Texture& screen,const gfx::Camera& cam) {
    const auto& w=game.world();
    const auto& p=w.hero;
    auto save=[&](int sequence,const char* name) {
        uint64_t mark=uint64_t(1)<<sequence;
        if(taken&mark) return;
        taken|=mark;
        char file[128];
        std::snprintf(file,sizeof(file),"%02d-%s.png",sequence,name);
        auto path=folder/file;
        if(!wi::helper::saveTextureToFile(screen,path.u8string())) fail("Failed to capture a journey milestone.");
        table<<file<<','<<frame<<','<<w.ticks<<','<<w.elapsed()<<','<<p.level<<','<<p.hp<<','<<p.kills<<','
            <<w.foes.size()<<','<<w.shots.size()<<','<<game.profile.rupees<<','<<int(w.phase)<<','<<w.endless<<std::endl;
        log("Tour frame %d tick %d %s",frame,w.ticks,file);
    };
    if(w.phase==Phase::Draft) { ++drafts; save(2,"first-blessing"); }
    for(auto& e:w.events) {
        switch(e.type) {
        case Effect::Purify: ++shrines; save(5,"purified"); break;
        case Effect::Evolve: ++evolutions; save(9,"awakened-relic"); break;
        case Effect::BossKill:
            if(e.foe==Foe::Stalker) ++stalkers;
            else ++victories;
            break;
        default: break;
        }
    }
    if(w.phase==Phase::Victory) {
        firstClear=frame;
        save(15,"victory");
    }
    if(w.phase==Phase::Defeat) save(20,"defeat");
    if(w.endless && game.profile.unlocked()==24 && w.phase==Phase::Playing) save(19,"all-discoveries");
    if(w.phase!=Phase::Playing) return;
    auto inside=[&](V position,double y,float xpad,float ypad) {
        auto q=cam.project(gfx::at(position,y));
        return q.z>0 && std::abs(q.x-.5f)<.5f-xpad && std::abs(q.y-.5f)<.5f-ypad;
    };
    ++active;
    if(inside(p.pos,.94,.085f,.155f)) ++framed;
    if(w.ticks>=140) save(1,"first-steps");
    if(w.ticks>=1365) save(3,"early-meadow");
    if(w.ticks>=4410) save(6,"dusk");
    if(w.ticks>=11211) save(10,"relic-surge");
    if(w.ticks>=14860) save(12,"eclipse");
    for(auto& shrine:w.shrines)
        if(shrine.status==Shrine::Charging && shrine.ticks>=118) save(4,"shrine");
    if(auto boss=w.boss()) {
        if(lastBoss!=boss->id) { lastBoss=boss->id; arrival=0; }
        ++arrival;
        auto distance=dist(boss->pos,p.pos);
        bool inView=inside(boss->pos,boss->kind==Foe::Stalker?1.63:2.33,.092f,.15f);
        if(distance<12) {
            ++encounters;
            if(inView) ++visible;
        }
        if(!inView || arrival<33) return;
        if(boss->kind==Foe::Stalker) {
            if(distance<11) save(stalkers?11:7,stalkers?"second-stalker":"first-stalker");
            if(boss->attack==Attack::Laser && boss->progress>.607 && distance<15) save(8,"laser-lock");
        } else if(!w.endless) {
            if(distance<12) save(13,"ancient-warden");
            if(boss->enraged && distance<12) save(14,"enraged");
        } else if(distance<11) save(18,"return-of-the-warden");
    }
    if(w.endless && firstClear && frame-firstClear>78) save(16,"endless");
    if(w.endless && firstClear && frame-firstClear>1660) save(17,"wilds");
}
void Tour::finish(const Session& game) {
    const auto& w=game.world();
    log("Tour finished. Drafts %d, shrines %d, evolutions %d, Stalkers %d, Wardens %d, initial clear frame %d",
        drafts,shrines,evolutions,stalkers,victories,firstClear);
    log("Tour profile. Journeys %d, victories %d, discoveries %d, rupees %d",
        game.profile.runs,game.profile.victories,game.profile.unlocked(),game.profile.rupees);
    log("Projection within safe area. Hero %d / %d frames. Boss at <12m %d / %d frames",
        framed,active,visible,encounters);
    table.close();
    if(firstClear!=18288 || w.ticks!=24689 || w.hero.kills!=2986 || !w.endless || victories<2 || stalkers!=2 || shrines!=3 || evolutions!=6 ||
       game.profile.unlocked()!=24 || !game.ledger.settled || framed!=active || !encounters || visible<encounters*.94)
        fail("The scripted journey did not reach all gameplay milestones. See journey.csv.");
}
} // namespace wild
