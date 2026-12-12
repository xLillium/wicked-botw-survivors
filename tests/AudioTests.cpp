#include "audio/Score.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <chrono>

using namespace wild;
using namespace wild::audio;
namespace {
int checks=0,errors=0;
#define CHECK(test) do { ++checks; if(!(test)) { ++errors; std::printf("Audio check failed at %d: %s\n",__LINE__,#test); } } while(false)

struct Analysis {
    double sum=0,diff=0,dc=0;
    float peak=0,delta=0,last=0;
    int count=0;
    bool valid=true;
    void read(const Stereo* data,int n) {
        for(int i=0;i<n;++i) {
            auto a=data[i];
            if(!(std::isfinite(a.l)&&std::isfinite(a.r))) valid=false;
            peak=std::max({peak,std::abs(a.l),std::abs(a.r)});
            sum+=a.l*a.l+a.r*a.r; diff+=std::abs(a.l-a.r);
            dc+=a.l+a.r; delta=std::max(delta,std::abs(a.l-last)); last=a.l;
            ++count;
        }
    }
    double rms() const { return std::sqrt(sum/(count*2)); }
};
Analysis measure(Score& s,int frames) {
    Analysis a;
    Stereo buffer[block];
    while(frames>0) {
        int n=std::min(block,frames);
        s.render(buffer,n); a.read(buffer,n);
        frames-=n;
    }
    return a;
}
void tests() {
    Packet frame;
    frame.mix={Song::Title,1,1,0,.4f};
    Score reference,sliced;
    reference.feed(frame); sliced.feed(frame);
    std::vector<Stereo> a(rate*2),b(a.size());
    reference.render(a.data(),int(a.size()));
    for(int k=0;k<int(b.size());k+=241) sliced.render(&b[k],std::min(241,int(b.size())-k));
    CHECK(!std::memcmp(a.data(),b.data(),a.size()*sizeof(Stereo)));
    CHECK(reference.stats().steps==5 && reference.stats().notes>=4);
    CHECK(reference.stats().peak>.06f && reference.stats().peak<.93f);
    frame.mix.mute=true;
    reference.feed(frame);
    measure(reference,rate/6);
    CHECK(measure(reference,rate).peak<1e-6f);
    frame.mix.mute=false;
    frame.mix.music=frame.mix.effects=0;
    frame.ui=Cue::Win;
    Score zero;
    zero.feed(frame);
    CHECK(measure(zero,rate).peak==0);
    frame.ui=Cue::None;
    for(Song song:{Song::Title,Song::Plains,Song::Hunt,Song::Warden,Song::Dawn,Song::Lost}) {
        Score sc;
        frame.mix={song,.85f,0,.85f,0};
        sc.feed(frame);
        auto audio=measure(sc,rate*3);
        CHECK(audio.valid && audio.rms()>.007 && audio.rms()<.38);
        CHECK(audio.diff>8 && audio.peak<.93);
        CHECK(std::abs(audio.dc/audio.count)<.001f);
        CHECK(sc.stats().steps==(song==Song::Hunt || song==Song::Warden?11:song==Song::Lost?7:8));
        CHECK(sc.stats().peakVoices<=Score::limit);
        std::printf("Song %d   RMS %.4f   peak %.4f   voices %d\n",int(song),audio.rms(),audio.peak,sc.stats().peakVoices);
    }
    for(int i=0;i<=int(Effect::Volley)+5;++i) {
        Score fx;
        frame.mix={Song::Silence,0,1,0,0};
        frame.clear();
        frame.add({i<=int(Effect::Volley)?Effect(i):Effect::Cast,
                  i<=int(Effect::Volley)?Relic::Blade:Relic(i-int(Effect::Volley)),5,0,.3f,1,2.1f,true,true});
        fx.feed(frame);
        auto result=measure(fx,rate/3);
        CHECK(fx.stats().sounds>0 && result.valid && result.peak>.011f && result.peak<.93f);
    }
    Score swarm;
    frame.mix={Song::Warden,1,1,1,1};
    frame.mix.enraged=true;
    Analysis stress;
    for(int i=0;i<240;++i) {
        frame.clear();
        for(int j=0;j<90;++j) frame.add({Effect((i*3+j)%(int(Effect::Volley)+1)),Relic(i%6),5,j,
                float(.61*std::sin(i+j)),1,4.7f,true,true});
        frame.heart=i%45==0;
        frame.warning=i%23==0;
        swarm.feed(frame);
        Stereo d[800];
        swarm.render(d,800);
        stress.read(d,800);
    }
    std::printf("Stress   RMS %.4f   peak %.4f   voices %d   %d SFX\n",stress.rms(),stress.peak,swarm.stats().peakVoices,swarm.stats().sounds);
    CHECK(stress.valid && stress.peak<.93 && stress.rms()<.45);
    CHECK(swarm.stats().peakVoices<=Score::limit && swarm.stats().sounds>500);
    CHECK(swarm.stats().skipped>0 || swarm.stats().stolen>0);
    Session game;
    Listener listener;
    Packet q;
    listener.read(q,game,.016f);
    CHECK(q.mix.song==Song::Title && q.size==0);
    CHECK(game.capture("shrine"));
    game.advance(step,16./9.,{});
    listener.read(q,game,.017f);
    CHECK(q.mix.song==Song::Hunt);
    q.clear();
    listener.read(q,game,.003f);
    CHECK(q.size==0 && !q.warning);
    game.autoPause();
    listener.read(q,game,.016f);
    CHECK(q.mix.duck<.5f && q.mix.paused);
    game.act({Verb::Resume});
    Scenario::state(game.sim).hero.hp=10;
    listener.read(q,game,.016f);
    CHECK(q.heart && listener.pulse>.9f && q.mix.urgency>.5f);
}

// Offline audition and reproducible headroom checks, using the same listener,
// command path and 48 kHz stereo mix as the real XAudio2 stream.
bool demo(const char* path) {
    constexpr int frames=rate*48,bytes=frames*4;
    std::ofstream file(path,std::ios::binary);
    auto u16=[&](uint16_t v){ file.write((char*)&v,2); };
    auto u32=[&](uint32_t v){ file.write((char*)&v,4); };
    file<<"RIFF"; u32(bytes+36); file<<"WAVEfmt "; u32(16); u16(1); u16(2);
    u32(rate); u32(rate*4); u16(4); u16(16); file<<"data"; u32(bytes);
    Score score;
    Listener listener;
    Session game;
    Analysis stats;
    auto start=std::chrono::steady_clock::now();
    for(int tick=0;tick<48*60;++tick) {
        if(tick==12*60) game.capture("meadow");
        if(tick==20*60) game.capture("shrine");
        if(tick==27*60) game.capture("swarm");
        if(tick==32*60) game.capture("warden");
        if(tick==42*60) { Scenario::state(game.sim).phase=Phase::Victory; game.cue=Cue::Win; }
        if(game.phase()==Phase::Draft) game.act({Verb::Pick,pickBuild(game.world())});
        if(tick>=12*60) game.advance(step,16./9.,{dir(tick*.032),tick%156==5});
        Packet q;
        listener.read(q,game,float(step));
        game.cue=Cue::None;
        score.feed(q);
        Stereo buffer[800];
        score.render(buffer,800);
        stats.read(buffer,800);
        for(auto sample:buffer) { u16(uint16_t(int(sample.l*32767))); u16(uint16_t(int(sample.r*32767))); }
    }
    std::printf("Wrote %d samples in %.2fs. RMS %.4f, peak %.4f, voices %d, notes %d, SFX %d\n",
        frames,std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count(),stats.rms(),
        stats.peak,score.stats().peakVoices,score.stats().notes,score.stats().sounds);
    return file.good() && stats.valid && stats.peak<.93f;
}
}
int main(int argc,char** argv) {
    if(argc==3 && !std::strcmp(argv[1],"--demo")) return demo(argv[2])?0:1;
    tests();
    std::printf("Audio   %d checks, %d failed\n",checks,errors);
    return errors?1:0;
}
