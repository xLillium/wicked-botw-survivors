#include "Score.h"

namespace wild::audio {
namespace {
constexpr float hzToPhase=1.f/rate;
int frames(float seconds) { return int(seconds*rate+.5f); }
float noise(uint32_t& seed) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return (seed>>8)*(1.f/8388608)-1;
}
float limitSample(float x) {
    float a=std::abs(x);
    if(a<.68f) return x;
    float high=a-.68f;
    return std::copysign(.68f+high/(1+high*4.1f),x);
}
}
Hall::Hall(float f,float sustain):room(sustain),
    a(int(1747*f)),b(int(1999*f)),c(int(2203*f)),d(int(2473*f)),earlyL(int(503*f)),earlyR(int(811*f)) {}
Stereo Hall::process(Stereo in) {
    float l=earlyL.tap(),r=earlyR.tap();
    earlyL.push(in.l); earlyR.push(in.r);
    float v0=a.tap(),v1=b.tap(),v2=c.tap(),v3=d.tap();
    float w=(v0+v1+v2+v3)*.5f;
    auto write=[&](Ring& tap,float v,float inject) {
        tap.low+=.39f*((w-v)*room-tap.low);
        tap.push(tap.low+.32f*inject);
    };
    write(a,v0,l+.41f*in.l); write(b,v1,r-.41f*in.r);
    write(c,v2,in.l-.29f*r); write(d,v3,in.r+.29f*l);
    return {.52f*(v0-v2+v1)+.09f*l,.52f*(v3-v1+v2)+.09f*r};
}
Score::Score() {
    for(int k=0;k<=4096;++k) sine[k]=float(std::sin(k*tau/4096.));
    for(auto& s:signs) s=1;
}
void Score::trigger(Patch patch,Bus bus,float hz,float endHz,float amount,
                    float attack,float hold,float tail,float pan,float start,int rank) {
    // The score and SFX have independent voice budgets. Never replace a
    // warning or a downbeat to make room for a cheap crowd impact.
    int first=bus==Bus::Effect?34:0,last=first?limit:34;
    int slot=-1;
    float cost=1e7f;
    for(int i=first;i<last;++i) {
        auto& v=bank[i];
        if(v.age>=v.end) { slot=i; break; }
        float weight=v.rank+.76f*v.env;
        if(v.rank<=rank && weight<cost) { cost=weight; slot=i; }
    }
    if(slot<0) { ++metrics.skipped; return; }
    auto& v=bank[slot];
    if(v.age<v.end) ++metrics.stolen;
    v={};
    v.patch=patch; v.bus=bus; v.rank=rank;
    pan=std::clamp(pan,-1.f,1.f);
    v.level={std::sqrt(.5f-.5f*pan)*amount,std::sqrt(.5f+.5f*pan)*amount};
    v.age=-frames(start);
    v.attack=std::max(3,frames(attack));
    v.hold=v.attack+frames(hold);
    v.end=v.hold+std::max(24,frames(tail));
    v.decay=std::exp(-6.43f/float(v.end-v.hold));
    v.increment=hz*hzToPhase;
    v.delta=(endHz-hz)*hzToPhase;
    v.glide=std::exp(-5.3f/float(v.end));
    v.cut=0;
    v.damping=std::exp(-1.f/(rate*(patch==Patch::String?.175f:patch==Patch::Chime?.24f:.052f)));
    v.noise=0x6a8bc59u+uint32_t(now)*23u+uint32_t(slot*345613u);
    v.noise|=1;
    if(bus==Bus::Effect) ++metrics.sounds; else ++metrics.notes;
}
void Score::note(Patch p,Bus b,int midi,float level,float length,float pan,float delay,int rank) {
    float hz=440*std::exp2((midi-69)/12.f);
    float onset=.007f,sustain=0,tail=length;
    float end=hz;
    switch(p) {
        case Patch::Flute: onset=.062f; sustain=length*.77f; tail=.34f; hz*=.987f; break;
        case Patch::Bass: onset=.44f; sustain=length*.59f; tail=length*.6f; break;
        case Patch::Horn: onset=.14f; sustain=length*.71f; tail=.76f; hz*=.973f; break;
        case Patch::String: onset=.003f; hz*=1.0016f; break;
        case Patch::Mallet: onset=.002f; break;
        case Patch::Chime: onset=.004f; break;
        case Patch::Drum: end=hz*.45f; onset=.0025f; break;
        default: break;
    }
    trigger(p,b,hz,end,level,onset,sustain,tail,pan,delay,rank);
}
float Score::wave(float phase) const {
    // All phase arguments are bounded by the instrument polynomials.
    float p=(phase+8.f)*4096;
    int i=int(p);
    auto k=i&4095;
    return sine[k]+(sine[k+1]-sine[k])*(p-i);
}
float Score::play(Voice& v) {
    int i=v.age++;
    if(i<0) return 0;
    if(i<v.attack) v.env=(i+1)/float(v.attack);
    else if(i>=v.hold) v.env*=v.decay;
    v.increment+=v.delta*(1-v.glide);
    v.delta*=v.glide;
    v.impact*=v.damping;
    float f=v.increment;
    float phase=v.phase;
    float w=wave(phase);
    float bright=v.impact;
    v.phase+=f;
    if(v.phase>=1) v.phase-=1;
    // The second oscillator can drift slightly relative to the fundamental.
    v.offset+=f*1.0037f;
    if(v.offset>=1) v.offset-=1;
    switch(v.patch) {
    case Patch::String:
        w=.62f*w+.16f*wave(v.offset)+(.221f+.12f*bright)*wave(phase*2)
            +bright*(.2f*wave(v.offset*3)+.118f*wave(phase*4)+.04f*noise(v.noise));
        break;
    case Patch::Flute: {
        float a=wave(i*(5.2f/rate));
        float n=noise(v.noise);
        v.low+=.24f*(n-v.low);
        v.high+=.075f*(v.low-v.high);
        float pos=phase+.051f*(1-bright)*a;
        w=(wave(pos)+.123f*wave(2*pos)+.034f*wave(3*pos))*(.91f+.08f*a)
            +(.146f+.196f*bright)*(v.low-v.high);
        break;
    }
    case Patch::Mallet:
        w=.85f*w+.39f*bright*wave(v.offset*4)+.087f*bright*noise(v.noise);
        break;
    case Patch::Chime:
        w=.674f*w+.21f*wave(v.offset*2)+bright*(.223f*wave(phase*3)+.092f*wave(v.offset*5));
        break;
    case Patch::Body:
        v.low+=.067f*(noise(v.noise)-v.low);
        w=(.88f*w+.41f*wave(2*phase)+.133f*wave(3*phase))+bright*v.low;
        break;
    case Patch::Horn:
        w=.62f*w+.2f*wave(v.offset)+.293f*wave(2*phase)+.18f*wave(3*v.offset)+.129f*wave(4*phase)
            +.081f*wave(5*phase)+.052f*wave(6*phase);
        break;
    case Patch::Bass: w=.49f*(w+wave(v.offset))+.27f*wave(2*phase)+.1f*wave(3*v.offset); break;
    case Patch::Drum:
        v.low+=.15f*(noise(v.noise)-v.low);
        w=.92f*w+.41f*bright*wave(2*v.offset)+.29f*bright*wave(3*phase)+bright*.68f*v.low;
        break;
    case Patch::Air: case Patch::Rasp: {
        float filter=std::min(.89f,f*5.7f);
        v.low+=filter*(noise(v.noise)-v.low);
        v.high+=filter*.253f*(v.low-v.high);
        w=(v.low-v.high)*(v.patch==Patch::Air?2.45f:1.75f+1.23f*wave(.21f*phase+v.lfo));
        v.lfo+=.0023f; if(v.lfo>=1) v.lfo-=1;
        break;
    }
    case Patch::Gear: w=.78f*wave(phase+.19f*wave(v.offset*3))+.21f*wave(phase*2); break;
    case Patch::Bird: w=wave(phase+.066f*wave(i*16.f/rate)); break;
    case Patch::Sine: break;
    }
    return w*v.env;
}
Stereo Score::air() {
    // Diffuse pink-noise bed with a slow, non-repeating pair of gusts.
    float pink=0;
    constexpr float factors[]={.0047f,.011f,.023f,.057f,.132f};
    for(int k=0;k<5;++k) {
        windPink[k]+=factors[k]*(noise(windRandom)-windPink[k]);
        pink+=windPink[k];
    }
    breeze+=.006f*(pink-breeze);
    float wind=(pink-.92f*breeze)*windLevel*.061f;
    auto v=windPink[4]*windLevel*.024f;
    return {wind+v,wind-v};
}
void Score::render(Stereo* samples,int count) {
    // Process gain changes at sample rate. The event thread never writes the
    // voice bank and all changes are applied at buffer boundaries.
    constexpr float relax=1.f/(.016f*rate);
    for(int k=0;k<count;++k,++now) {
        if(now>=next && mix.song!=Song::Silence) stepMusic();
        bool boss=mix.song==Song::Hunt || mix.song==Song::Warden;
        master+=((mix.mute?0.f:1.f)-master)*.0032f;
        scoreGain+=(mix.music-scoreGain)*relax;
        effectsGain+=(mix.effects-effectsGain)*relax;
        amb+=((!boss?1.f:0.f)-amb)*.000067f;
        intense+=((boss?1.f:0.f)-intense)*.000071f;
        duck+=(mix.duck-duck)*(mix.duck<duck?.0026f:.00019f);
        cutoff+=(mix.tone-cutoff)*.00037f;
        if(!(now&127)) {
            float t=float(now%(rate*1024ull))/rate;
            windLevel=mix.wind*(.73f+.22f*wave(.067f*t)+.21f*wave(.151f*t));
        }
        Stereo buses[3]{};
        int voices=0;
        for(auto& v:bank) if(v.age<v.end) {
            ++voices;
            float sample=play(v);
            buses[int(v.bus)]+=v.level*sample;
        }
        metrics.peakVoices=std::max(metrics.peakVoices,voices);
        Stereo m=buses[0]*amb+buses[1]*intense;
        Stereo echo{echoL.tap(),echoR.tap()};
        echoL.push(m.r+echo.r*.305f);
        echoR.push(m.l+echo.l*.361f);
        m+=echo*.176f;
        m+=hall.process(m)*.65f;
        mLow=mLow*(1-cutoff)+m*cutoff;
        Stereo fx=buses[2]+air()*duck;
        fx+=yard.process(fx)*.36f;
        Stereo out=mLow*(scoreGain*duck*.95f)+fx*effectsGain;
        // DC removal, linked compressor and smooth peak ceiling.
        dc=dc*.99892f+out*.00108f;
        out=(out+dc*(-1))*1.81f;
        float peak=std::max(std::abs(out.l),std::abs(out.r));
        smoothed+=(peak-smoothed)*(peak>smoothed?.031f:.000177f);
        float compress=smoothed<.33f?1.f:.32f+.2244f/smoothed;
        reduction+=(compress-reduction)*(compress<reduction?.008f:.000195f);
        float gain=std::clamp(master,0.f,1.f)*reduction;
        samples[k]={limitSample(out.l*gain),limitSample(out.r*gain)};
        metrics.peak=std::max({metrics.peak,std::abs(samples[k].l),std::abs(samples[k].r)});
    }
}
} // namespace wild::audio
