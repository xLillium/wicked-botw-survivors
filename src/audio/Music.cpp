#include "Score.h"

namespace wild::audio {
namespace {
struct Chord { int root,keys[5]; };
constexpr Chord meadowChords[]={
    {38,{57,62,66,69,76}}, {47,{59,62,66,69,74}}, {43,{55,59,62,66,71}}, {45,{57,62,64,69,71}}
};
constexpr Chord lostChords[]={
    {47,{59,62,66,69,74}}, {43,{55,59,62,67,71}}, {40,{55,59,64,67,71}}, {42,{54,61,64,66,73}}
};
constexpr int ocarina[][8]={
    {69,74,0,76,78,0,74,0}, {83,81,78,0,76,74,0,0},
    {71,74,78,0,81,0,83,0}, {81,0,78,74,69,0,0,0},
    {74,0,71,69,66,0,64,0}, {66,0,69,0,62,0,0,0}
};
constexpr int melody[]={74,76,78,81,83,86,88};
constexpr int chase[]={62,65,69,65,63,65,69,72};
constexpr int descend[]={0,0,-4,-2};
constexpr float taiko[]={1,0,0,.42f,.78f,0,.38f,.22f};
}
void Score::feed(const Packet& d) {
    auto before=mix.song;
    mix=d.mix;
    if(mix.song!=before) {
        next=double(now);
        stepIndex=0;
        phrase=0;
        motif=0;
        switch(mix.song) {
            case Song::Hunt: case Song::Warden: tempo=104; break;
            case Song::Lost: tempo=62; break;
            default: tempo=72; break;
        }
        // Release held notes from the previous phrase on game state changes.
        for(auto& v:bank) if(v.bus!=Bus::Effect && v.age<v.end) {
            if(v.age<0) v.age=v.end;
            else { v.hold=v.age; v.end=v.age+int(rate*.81f); v.decay=.999844f; }
        }
        if(!now) {
            amb=(mix.song==Song::Hunt || mix.song==Song::Warden)?0.f:1.f;
            intense=1-amb;
        }
    }
    if(d.ui!=Cue::None) uiCue(d.ui);
    if(d.foot) stepFX(d.foot);
    if(d.heart) {
        float urgency=.10f+.12f*mix.urgency;
        trigger(Patch::Body,Bus::Effect,87,42,urgency,.012f,0,.24f,0,0,3);
        trigger(Patch::Body,Bus::Effect,72,37,urgency*.78f,.013f,0,.16f,0,.179f,3);
    }
    if(d.warning) {
        trigger(Patch::Gear,Bus::Effect,449,904,.075f,.007f,.037f,.166f,0,0,5);
        trigger(Patch::Gear,Bus::Effect,726,1148,.058f,.005f,0,.245f,0,.113f,5);
    }
    for(int k=0;k<d.size;++k) sound(d.events[k]);
}
void Score::stepMusic() {
    int bar=stepIndex/8,n=stepIndex%8;
    if(mix.song==Song::Hunt || mix.song==Song::Warden) danger(bar,n);
    else meadow(bar,n);
    ++stepIndex;
    next+=double(rate)*30./tempo;
    ++metrics.steps;
}
void Score::meadow(int bar,int n) {
    bool lost=mix.song==Song::Lost,dawn=mix.song==Song::Dawn,title=mix.song==Song::Title;
    const auto& chord=(lost?lostChords:meadowChords)[(bar/2)%4];
    float pace=mix.song==Song::Plains?mix.intensity:0;
    float density=lost?.15f:title?.29f:dawn?.42f:.27f+.45f*pace;
    auto human=[&]() { return float(music()*.022); };
    auto key=[&](int midi,float level,float length,float delay=0.f) {
        note(Patch::String,Bus::Score,midi,level,length,std::clamp((midi-62)*.014f,-.5f,.5f),delay,2);
    };
    if(n==0 && bar%2==0) {
        key(chord.root,.18f+pace*.05f,4.81f);
        if(music()<.68) key(chord.root+(music()<.48?12:7),.092f,3.55f,.038f);
        note(Patch::Bass,Bus::Score,chord.root-12,.062f+.028f*pace,6.51f,.24f,.078f,2);
        // The first broken chord gives the title a distinct three-note call.
        if(!bar) {
            key(chord.keys[1],.105f,3.34f,.19f);
            key(chord.keys[3],.113f,3.1f,.414f);
            key(chord.keys[4],.082f,3.16f,.69f);
        }
    } else if(n==0 && music()<.49+pace*.48) key(chord.root+12,.116f,2.5f);
    else if(n==4 && music()<.32+pace*.63) key(chord.root+7,.071f+pace*.052f,2.33f,human());
    if(n && music()<density) {
        chordCursor=std::clamp(chordCursor+(music()<.60?1:-1),0,4);
        if(chordCursor==4 && music()<.41) chordCursor=1;
        key(chord.keys[chordCursor]+(dawn && music()<.32?12:0),.071f+float(music())*.044f,2.2f,human());
    }
    if(n==0 && !motif && music()<.38) phrase=2+int(music()*3);
    if(phrase && !(n%2) && music()<.69) {
        int p=std::clamp(chordCursor+int(music()*4)-1,0,6);
        key(melody[p]-(lost?12:0),.079f+float(music())*.025f,2.49f,human());
        --phrase;
    }
    if(!n && ((title||lost)?bar%7==1:bar%8==3)) motif=lost?5:1+2*int(music()*2);
    if(motif) {
        int id=ocarina[motif-1][n];
        if(id) {
            int length=1;
            while(length+n<8 && !ocarina[motif-1][n+length]) ++length;
            note(Patch::Flute,Bus::Score,id,.089f+float(music())*.021f,length*30.f/tempo,.233f,human(),3);
        }
        if(n==7) motif=motif%2?motif+1:0;
    }
    if(pace>.16f && (n==0 || n==4 || (n==6 && music()<pace)))
        note(Patch::Drum,Bus::Score,44,pace*(n==0?.161f:.094f),.65f,-.26f);
    if(title && n==6 && bar%4==0) {
        trigger(Patch::Bird,Bus::Score,2280,3150,.021f,.031f,.076f,.16f,-.71f);
        trigger(Patch::Bird,Bus::Score,2881,2360,.019f,.017f,.047f,.21f,-.65f,.157f);
    }
}
void Score::danger(int bar,int n) {
    int shift=descend[bar%4];
    bool warden=mix.song==Song::Warden;
    float stride=30.f/tempo;
    if(taiko[n] || music()<.092) {
        float hit=taiko[n]?taiko[n]:.19f;
        note(Patch::Drum,Bus::Boss,46+shift,.39f*hit,.87f,n&1?.18f:-.19f,0,3);
        trigger(Patch::Air,Bus::Boss,2100,615,.052f*hit,.002f,0,.137f,.16f);
    }
    note(Patch::Mallet,Bus::Boss,chase[n]+shift,n%4?.093f:.141f,.63f,.19f);
    if(n==0 && bar%2==0) {
        note(Patch::Bass,Bus::Boss,26+shift,.18f,stride*16,-.28f,0,3);
        note(Patch::Bass,Bus::Boss,33+shift,.103f,stride*16,.25f,.04f,3);
        note(Patch::String,Bus::Boss,38+shift,.172f,3.9f,-.31f);
        note(Patch::String,Bus::Boss,45+shift,.108f,3.65f,-.24f,.021f);
    }
    if(n==0 && bar%4==2) {
        trigger(Patch::Sine,Bus::Boss,587.33f,587.33f,.027f,1.15f,.6f,1.7f,-.5f);
        trigger(Patch::Sine,Bus::Boss,622.25f,622.25f,.019f,1.25f,.6f,1.62f,.5f);
    }
    if(warden && (n==0 || n==3 || n==6)) {
        int lane=n==3?7:n==6?1:0;
        note(Patch::Horn,Bus::Boss,38+shift+lane,.094f,n?.46f:1.04f,-.22f,0,2);
    }
    if(n==4 && bar%4==3) note(Patch::Horn,Bus::Boss,50+shift,.141f,stride*3,.37f,0,3);
    if(mix.enraged) {
        note(Patch::Mallet,Bus::Boss,chase[7-n]+shift+12,.062f,.4f,-.4f,stride*.5f);
        if(n==0 || n==4) trigger(Patch::Rasp,Bus::Boss,6700,1700,.039f,.001f,.019f,.4f,.55f);
    }
}
} // namespace wild::audio
