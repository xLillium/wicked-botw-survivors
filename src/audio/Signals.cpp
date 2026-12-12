#include "Score.h"

namespace wild::audio {
void Score::arpeggio(const int* notes,int count,float spacing,float level,int rank) {
    for(int k=0;k<count;++k)
        note(Patch::Chime,Bus::Effect,notes[k],level,1.3f+.137f*k,(k%2?1.f:-1.f)*.21f,k*spacing,rank);
}
void Score::uiCue(Cue cue) {
    constexpr int confirm[]={69,74},pick[]={66,69,76},blessing[]={62,69,74,78},win[]={62,69,74,78,81,86};
    switch(cue) {
    case Cue::Move: note(Patch::Mallet,Bus::Effect,81+int(variation()>.5)*2,.056f,.142f); break;
    case Cue::Open: case Cue::Confirm: case Cue::Accept: arpeggio(confirm,2,.041f,.068f); break;
    case Cue::Purchase: arpeggio(blessing,4,.062f,.114f); break;
    case Cue::Cancel: case Cue::Pause:
        note(Patch::Mallet,Bus::Effect,69,.082f,.42f);
        note(Patch::Mallet,Bus::Effect,62,.102f,.42f,.08f,.055f);
        break;
    case Cue::Pick: arpeggio(pick,3,.047f,.084f); break;
    case Cue::Error: trigger(Patch::Body,Bus::Effect,240,119,.095f,.005f,0,.24f); break;
    case Cue::Play:
        arpeggio(blessing,4,.081f,.107f);
        trigger(Patch::Air,Bus::Effect,680,3200,.089f,.13f,.073f,.89f,.24f);
        break;
    case Cue::Win:
        arpeggio(win,6,.092f,.144f);
        for(int key:{50,57,62,66,69}) note(Patch::Horn,Bus::Effect,key,.098f,1.49f,.31f-.03f*(key-50),.235f,5);
        break;
    case Cue::Lose:
        for(int k=0;k<4;++k) {
            constexpr int end[]={71,69,66,59};
            note(Patch::String,Bus::Effect,end[k],.17f,2.7f,.28f-k*.16f,k*.206f,5);
        }
        note(Patch::Horn,Bus::Effect,35,.18f,1.62f,-.2f,.16f,5);
        break;
    default: break;
    }
}
void Score::stepFX(int side) {
    float pitch=.92f+float(variation()*.16);
    trigger(Patch::Body,Bus::Effect,163*pitch,65,.045f,.004f,0,.13f,.13f*side);
    trigger(Patch::Air,Bus::Effect,3120*pitch,889,.041f,.006f,0,.18f,.31f*side,.019f);
}
void Score::sound(const Sound& s) {
    auto kind=s.kind;
    int key=kind==Effect::Cast?60+int(s.relic):int(kind);
    if(kind==Effect::Hit && s.strong) key=70;
    if(kind==Effect::Collect && (s.index&15)>=int(Item::Heart)) key=71;
    if(available[key]>now) return;
    float minGap=kind==Effect::Hit?.035f:kind==Effect::Kill?.064f:kind==Effect::Collect?.047f:
        kind==Effect::Burn?.26f:kind==Effect::RuneTrail || kind==Effect::Threads?.18f:.09f;
    available[key]=now+uint64_t(minGap*rate);
    int sign=signs[key]=-signs[key];
    float pitch=1+sign*(.019f+.056f*float(variation()));
    float g=s.gain*(.894f+float(variation())*.19f)*(s.evolved?1.13f:1.f);
    float pan=s.pan;
    int priority=kind==Effect::Hit || kind==Effect::Kill || kind==Effect::Burn?1:2;
    auto strike=[&](Patch mode,float a,float b,float amp,float duration,float offset=0.f,float attack=.003f) {
        trigger(mode,Bus::Effect,a*pitch,b*pitch,amp*g,attack,0,duration,pan,offset,priority);
    };
    auto pluck=[&](int midi,float level,float length=.73f,float delay=0.f) {
        note(Patch::Chime,Bus::Effect,midi,level*g,length,pan,delay,priority);
    };
    auto impact=[&](float weight) {
        strike(Patch::Body,159,36,.269f*weight,.57f);
        strike(Patch::Rasp,3800,172,.217f*weight,.65f,.006f);
        strike(Patch::Drum,88,41,.147f*weight,.82f,.029f);
    };
    auto whoosh=[&](float weight) {
        strike(Patch::Air,1210,6240,weight*.146f,.192f,0,.034f);
        strike(Patch::Air,5621,554,weight*.177f,.226f,.037f,.014f);
        strike(Patch::Sine,376,102,weight*.063f,.175f,.021f);
    };
    switch(kind) {
    case Effect::Cast: {
        float boost=1+std::clamp(s.amount-1,0,4)*.038f;
        g*=boost;
        switch(s.relic) {
        case Relic::Blade: whoosh(1.f); if(s.evolved) pluck(86,.055f,.53f); break;
        case Relic::Rune:
            strike(Patch::Rasp,641,3560,.087f,.51f,0,.021f);
            strike(Patch::Chime,719,1055,.059f,.35f);
            break;
        case Relic::Spirit: pluck(86,.063f); pluck(90,.059f,.64f,.073f); break;
        case Relic::Ember:
            strike(Patch::Body,120,348,.143f,.343f);
            strike(Patch::Air,1680,713,.118f,.34f,.019f);
            break;
        case Relic::Arrow: strike(Patch::String,878,295,.094f,.261f); strike(Patch::Air,2755,6950,.089f,.286f); break;
        case Relic::Pulse:
            strike(Patch::Bass,274,82,.118f,.62f,.022f,.036f);
            strike(Patch::Air,461,4760,.135f,.625f,0,.09f);
            break;
        default: break;
        }
        break;
    }
    case Effect::Hit:
        strike(Patch::Body,s.strong?211.f:319.f,82,s.strong?.194f:.119f,.104f);
        strike(Patch::Air,4152,1034,.128f,.105f);
        if(s.strong) strike(Patch::Gear,1221,696,.056f,.188f);
        break;
    case Effect::Kill:
        strike(Patch::Mallet,461,153,.099f,.211f,.017f);
        strike(Patch::Rasp,1779,684,.073f,.31f);
        if(s.strong) impact(.67f);
        break;
    case Effect::Dash: priority=4; whoosh(1.34f); strike(Patch::Flute,635,1197,.068f,.257f,.027f,.032f); break;
    case Effect::Hurt: priority=5; impact(.86f); strike(Patch::Gear,361,88,.19f,.29f,.015f); break;
    case Effect::Collect: {
        constexpr int scale[]={74,76,78,81,83,86,88,90,93,95,98};
        int tap=std::min(s.index>>4,10);
        auto item=Item(s.index&15);
        if(item==Item::Heart) { pluck(78,.111f); pluck(86,.09f,.64f,.104f); }
        else if(item==Item::Magnet) strike(Patch::Chime,553,1520,.171f,.75f,0,.041f);
        else if(item==Item::Chest) { constexpr int chest[]={69,74,78,81}; arpeggio(chest,4,.082f,.081f); }
        else { pluck(scale[tap],.072f,.46f); if(item!=Item::Shard) pluck(scale[tap]-12,.059f,.6f,.027f); }
        break;
    }
    case Effect::Level: {
        constexpr int keys[]={74,78,81,86}; arpeggio(keys,4,.078f,.105f);
        break;
    }
    case Effect::Evolve: case Effect::Purify: {
        constexpr int keys[]={57,62,66,69,74,78,81,86}; arpeggio(keys,8,.068f,.126f);
        priority=4;
        strike(Patch::Air,530,4420,.118f,1.3f,0,.14f);
        for(int midi:{50,57,66,74}) note(Patch::Horn,Bus::Effect,midi,.079f,1.05f,.05f,.16f,4);
        break;
    }
    case Effect::Smash:
        strike(Patch::Air,3902,720,.195f,.28f);
        for(int k=0;k<4;++k) strike(Patch::Gear,620+float(variation())*950,540,.068f,.155f,k*.041f);
        break;
    case Effect::Awaken: case Effect::Enrage:
        priority=5;
        strike(Patch::Horn,69,111,.234f,1.51f,0,.193f);
        strike(Patch::Horn,105,173,.163f,1.26f,.13f,.14f);
        strike(Patch::Gear,420,244,.098f,1.12f,.09f,.31f);
        break;
    case Effect::BossKill: {
        priority=5;
        impact(1.36f);
        if(mix.song!=Song::Dawn) { constexpr int keys[]={62,69,74,78,81,86}; arpeggio(keys,6,.101f,.117f); }
        break;
    }
    case Effect::Blast: impact(std::clamp(s.radius*.24f,.37f,.94f)); break;
    case Effect::Slam: priority=4; impact(1.56f); break;
    case Effect::Laser:
        priority=4;
        strike(Patch::Gear,1514,144,.162f,.53f);
        strike(Patch::Rasp,6105,711,.139f,.67f,0,.011f);
        break;
    case Effect::Strike: strike(Patch::Air,5301,1323,.086f,.15f); strike(Patch::Body,418,154,.094f,.12f); break;
    case Effect::Backcut: case Effect::ThirdBeat: case Effect::Edge: case Effect::DashCut:
    case Effect::Cross: case Effect::Gust:
        whoosh(kind==Effect::ThirdBeat?.92f:.53f);
        strike(Patch::String,1201,911,.044f,.225f,.08f);
        break;
    case Effect::Ricochet: case Effect::Twins: case Effect::Catch: case Effect::RuneTrail:
    case Effect::Recall: case Effect::Surge:
        strike(Patch::Gear,590,kind==Effect::Catch?332.f:1240.f,.049f,.173f);
        strike(Patch::Air,3473,1185,.061f,.29f,.019f);
        break;
    case Effect::Breathe: case Effect::Threads: case Effect::Ward: case Effect::Seek: case Effect::Refract: {
        constexpr int orbs[]={86,88,90,93,95};
        pluck(orbs[(key+int(variation()*3))%5],.047f,.587f);
        if(kind==Effect::Ward || kind==Effect::Refract) pluck(81,.06f,.47f,.031f);
        break;
    }
    case Effect::Scatter: case Effect::Chain: case Effect::Burn: case Effect::TwinLob:
        strike(Patch::Rasp,1590,400,.076f,.26f);
        strike(Patch::Drum,209,105,.074f,.23f);
        break;
    case Effect::Freeze: pluck(90,.081f); strike(Patch::Air,5370,1283,.12f,.44f,0,.079f); break;
    case Effect::Shatter: impact(1.27f); pluck(81,.079f,.89f,.064f); break;
    case Effect::Mark: case Effect::Rain: case Effect::Splinter: case Effect::Pin:
        strike(Patch::String,1103,504,.047f,.234f);
        strike(Patch::Air,6891,3640,.064f,.135f);
        break;
    case Effect::Vortex: case Effect::Barrage: case Effect::Echo: case Effect::Lift: case Effect::Reflect:
        strike(Patch::Air,970,4160,.122f,.51f,0,.07f);
        strike(Patch::Flute,365,717,.071f,.417f);
        break;
    case Effect::Heal: case Effect::Shield: case Effect::Absorb:
        pluck(74,.091f); pluck(kind==Effect::Absorb?69:81,.082f,.92f,.093f);
        break;
    case Effect::Volley:
        priority=4;
        strike(Patch::Gear,162,352,.114f,.451f);
        strike(Patch::Air,1540,4220,.144f,.32f,.026f,.046f);
        strike(Patch::Bass,162,57,.175f,.73f);
        break;
    }
}
} // namespace wild::audio
