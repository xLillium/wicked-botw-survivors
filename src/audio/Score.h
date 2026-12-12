#pragma once
#include "game/Session.h"
#include <cstddef>
#include <cstdint>

namespace wild::audio {
inline constexpr int rate=48000;
inline constexpr int block=480;
enum class Song { Silence, Title, Plains, Hunt, Warden, Dawn, Lost };
struct Mix {
    Song song=Song::Silence;
    float music=0,effects=0,intensity=0,wind=0,duck=1,tone=1,urgency=0;
    bool mute=false,paused=false,enraged=false;
};
struct Sound {
    Effect kind=Effect::Cast;
    Relic relic=Relic::None;
    int amount=0,index=0;
    float pan=0,gain=1,radius=0;
    bool strong=false,evolved=false;
};
// Commands crossing the audio boundary have no links back to the world.
struct Packet {
    Mix mix;
    Cue ui=Cue::None;
    int size=0;
    bool heart=false,warning=false;
    int foot=0;
    std::array<Sound,48> events{};
    void clear() { size=0; ui=Cue::None; heart=warning=false; foot=0; }
    void add(Sound s);
};
struct Listener {
    uint64_t batch=~uint64_t(0);
    float pulse=0,repeat=0,stepTime=0;
    int lastTick=-1,side=1,aimId=0;
    void read(Packet& queue,const Session& game,float dt);
};
struct Stereo {
    float l=0,r=0;
    Stereo& operator+=(Stereo b) { l+=b.l; r+=b.r; return *this; }
    Stereo operator*(float f) const { return {l*f,r*f}; }
    Stereo operator+(Stereo b) const { return {l+b.l,r+b.r}; }
};
static_assert(sizeof(Stereo)==sizeof(float)*2);
struct Ring {
    std::vector<float> memory;
    unsigned cursor=0;
    float low=0;
    explicit Ring(int length):memory(length) {}
    float tap() const { return memory[cursor]; }
    void push(float x) { memory[cursor]=x; if(++cursor>=memory.size()) cursor=0; }
};
struct Hall {
    // Orthogonal feedback network. Separate spaces keep both sliders silent
    // even while a long chime or the previous chord is still decaying.
    float room;
    Ring a,b,c,d,earlyL,earlyR;
    explicit Hall(float scale,float sustain);
    Stereo process(Stereo input);
};
enum class Patch { Sine, String, Flute, Mallet, Chime, Body, Horn, Bass, Drum, Air, Rasp, Gear, Bird };
enum class Bus { Score, Boss, Effect };
struct Voice {
    Patch patch{};
    Bus bus{};
    Stereo level;
    int age=0,attack=0,hold=0,end=0;
    float decay=1,env=0,phase=0,offset=0,increment=0,delta=0,glide=0,
          cut=0,low=0,high=0,impact=1,damping=1,lfo=0;
    int rank=0;
    uint32_t noise=1;
};
struct Stats {
    int peakVoices=0,notes=0,sounds=0,stolen=0,skipped=0,steps=0;
    float peak=0;
};
class Score {
public:
    Score();
    void feed(const Packet& commands);
    void render(Stereo* output,int frames);
    const Stats& stats() const { return metrics; }
    static constexpr int limit=92;
private:
    uint64_t now=0;
    double next=0;
    int stepIndex=0,phrase=0,motif=0,chordCursor=1;
    Mix mix;
    Stats metrics;
    Random music{0x534f4e47},variation{0x57494c44};
    uint32_t windRandom=0x5c71b2ae;
    std::array<float,4097> sine{};
    std::array<Voice,limit> bank{};
    std::array<uint64_t,96> available{};
    std::array<int,96> signs{};
    Hall hall{1.f,.836f},yard{.69f,.70f};
    Ring echoL{14979},echoR{20012};
    float tempo=0,amb=0,intense=0,scoreGain=0,effectsGain=0,duck=1,cutoff=.85f,master=0;
    float windPink[5]{},breeze=0,windLevel=0,smoothed=0,reduction=1;
    Stereo mLow,dc;
    void trigger(Patch mode,Bus bus,float hz,float endHz,float amount,float a,float h,float tail,
                 float pan=0,float offset=0,int priority=1);
    void note(Patch mode,Bus bus,int midi,float level,float length,float pan=0,float delay=0,int rank=1);
    void stepMusic();
    void meadow(int bar,int n);
    void danger(int bar,int n);
    void uiCue(Cue cue);
    void sound(const Sound& sound);
    void stepFX(int side);
    void arpeggio(const int* notes,int count,float spacing,float level,int rank=4);
    float wave(float phase) const;
    float play(Voice& voice);
    Stereo air();
};
} // namespace wild::audio
