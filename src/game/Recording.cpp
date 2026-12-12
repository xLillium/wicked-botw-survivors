#include "Recording.h"

namespace wild {
void Recording::open(const std::filesystem::path& audioPath,int frames,int skip) {
    // Separate our stream from any SDK or C runtime console diagnostics.
    auto pipe=GetStdHandle(STD_OUTPUT_HANDLE);
    auto self=GetCurrentProcess();
    if(GetFileType(pipe)!=FILE_TYPE_PIPE ||
       !DuplicateHandle(self,pipe,self,&raw,0,FALSE,DUPLICATE_SAME_ACCESS))
        fail("Recording requires a raw RGBA pipe. Use tools/Record.ps1.");
    FILE* ignored=nullptr;
    freopen_s(&ignored,"NUL","wb",stdout);
    score=std::make_unique<audio::Score>();
    skipped=skip; total=frames;
    track.open(audioPath,std::ios::binary|std::ios::trunc);
    if(!track) fail("Cannot open the recording audio track.");
    auto word=[&](uint16_t n){ track.write(reinterpret_cast<const char*>(&n),2); };
    auto size=[&](uint32_t n){ track.write(reinterpret_cast<const char*>(&n),4); };
    uint32_t bytes=frames*samples*4;
    track<<"RIFF"; size(bytes+36);
    track<<"WAVEfmt "; size(16);
    word(1); word(2); size(audio::rate); size(audio::rate*4);
    word(4); word(16);
    track<<"data"; size(bytes);
}
void Recording::mix(const Session& game) {
    audio::Packet commands;
    listener.read(commands,game,1.f/60);
    score->feed(commands);
    std::array<audio::Stereo,samples> stereo;
    score->render(stereo.data(),samples);
    if(skipped) return;
    auto shortSample=[](float v) { return int16_t(std::lround(32767.f*std::clamp(v,-1.f,1.f))); };
    std::array<int16_t,samples*2> pcm;
    for(int i=0;i<samples;++i) {
        pcm[2*i]=shortSample(stereo[i].l);
        pcm[2*i+1]=shortSample(stereo[i].r);
    }
    track.write(reinterpret_cast<const char*>(pcm.data()),sizeof(pcm));
    if(!track) fail("Audio recording interrupted.");
}
void Recording::frame(const gfx::Texture& screen) {
    if(skipped) { --skipped; return; }
    if(screen.desc.format!=gfx::Format::R8G8B8A8_UNORM ||
       !wi::helper::saveTextureToMemory(screen,pixels) ||
       pixels.size()!=size_t(screen.desc.width)*screen.desc.height*4)
        fail("Failed to read the RGBA frame from the GPU.");
    DWORD remaining=DWORD(pixels.size());
    const uint8_t* src=pixels.data();
    while(remaining) {
        DWORD n=0;
        if(!WriteFile(raw,src,remaining,&n,nullptr) || n==0)
            fail("The recording pipe is closed.");
        src+=n;
        remaining-=n;
    }
    ++sent;
}
void Recording::finish() {
    track.close();
    CloseHandle(raw);
    if(!track || sent!=total) fail("Incomplete film recording.");
    log("Recording complete. %d RGBA frames, %d stereo samples per channel.",sent,sent*samples);
}
} // namespace wild
