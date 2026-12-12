#include "Output.h"
#include "render/Device.h"
#include <xaudio2.h>
#include <mutex>
#include <thread>
#include <atomic>

namespace wild::audio {
// The XAudio callback only signals an event. Mixing work is isolated from the
// DX12 frame loop, and the worker owns every sample and voice until shutdown.
struct Output::Stream final : IXAudio2VoiceCallback, IXAudio2EngineCallback {
    IXAudio2* engine=nullptr;
    IXAudio2MasteringVoice* master=nullptr;
    IXAudio2SourceVoice* source=nullptr;
    HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    std::mutex guard;
    std::thread worker;
    std::atomic<bool> stop=false,failed=false;
    std::atomic<uint64_t> played=0;
    bool subscribed=false;
    Score score;
    Packet commands;
    static constexpr int queueDepth=3;
    Stereo buffers[queueDepth][block]{};
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnStreamEnd() override {}
    void STDMETHODCALLTYPE OnBufferStart(void*) override {}
    void STDMETHODCALLTYPE OnBufferEnd(void*) override { played+=block; SetEvent(ready); }
    void STDMETHODCALLTYPE OnLoopEnd(void*) override {}
    void STDMETHODCALLTYPE OnVoiceError(void*,HRESULT) override { failed=true; SetEvent(ready); }
    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT) override { failed=true; SetEvent(ready); }
    ~Stream() {
        stop=true;
        if(ready) SetEvent(ready);
        if(worker.joinable()) worker.join();
        if(source) { source->Stop(); source->DestroyVoice(); }
        if(master) master->DestroyVoice();
        if(engine) {
            if(subscribed) engine->UnregisterForCallbacks(this);
            engine->Release();
        }
        if(ready) CloseHandle(ready);
    }
    HRESULT init(bool silent) {
        if(!ready) return E_FAIL;
        HRESULT hr=XAudio2Create(&engine,0,XAUDIO2_DEFAULT_PROCESSOR);
        if(FAILED(hr)) return hr;
        hr=engine->RegisterForCallbacks(this);
        if(FAILED(hr)) return hr;
        subscribed=true;
        hr=engine->CreateMasteringVoice(&master,XAUDIO2_DEFAULT_CHANNELS,XAUDIO2_DEFAULT_SAMPLERATE,0,nullptr,nullptr,AudioCategory_GameEffects);
        if(FAILED(hr)) return hr;
        WAVEFORMATEX fmt{};
        fmt.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;
        fmt.nChannels=2;
        fmt.nSamplesPerSec=rate;
        fmt.nBlockAlign=sizeof(Stereo);
        fmt.wBitsPerSample=32;
        fmt.nAvgBytesPerSec=rate*sizeof(Stereo);
        hr=engine->CreateSourceVoice(&source,&fmt,XAUDIO2_VOICE_NOPITCH,1,this);
        if(FAILED(hr)) return hr;
        if(silent) source->SetVolume(0);
        hr=source->Start();
        if(FAILED(hr)) return hr;
        worker=std::thread([this]() { mixLoop(); });
        return S_OK;
    }
    void mixLoop() {
        auto hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
        int index=0;
        while(!stop && !failed) {
            XAUDIO2_VOICE_STATE state{};
            source->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(state.BuffersQueued>=queueDepth) {
                WaitForSingleObject(ready,80);
                continue;
            }
            Packet frame;
            {
                std::lock_guard<std::mutex> held(guard);
                frame=commands;
                commands.clear();
            }
            score.feed(frame);
            score.render(buffers[index],block);
            XAUDIO2_BUFFER buf{};
            buf.AudioBytes=sizeof(buffers[0]);
            buf.pAudioData=reinterpret_cast<const BYTE*>(buffers[index]);
            if(FAILED(source->SubmitSourceBuffer(&buf))) failed=true;
            index=(index+1)%queueDepth;
        }
        if(SUCCEEDED(hr)) CoUninitialize();
    }
};
Output::Output()=default;
Output::~Output()=default;
bool Output::open(bool silent) {
    stream=std::make_unique<Stream>();
    HRESULT hr=stream->init(silent);
    if(FAILED(hr)) {
        log("No audio endpoint available (XAudio2 0x%08x)",unsigned(hr));
        stream.reset();
        return false;
    }
    log("XAudio2 stereo stream 48000 Hz, %d ms buffers%s",1000*block/rate,silent?" (muted device check)":"");
    return true;
}
void Output::update(const Session& game,float dt) {
    if(stream && stream->failed) open();
    if(stream) {
        std::lock_guard<std::mutex> held(stream->guard);
        listener.read(stream->commands,game,dt);
    } else {
        discard.clear();
        listener.read(discard,game,dt);
    }
}
void Output::suspend(bool pause) {
    if(!stream) return;
    if(pause) stream->engine->StopEngine(); else stream->engine->StartEngine();
}
uint64_t Output::played() const { return stream?stream->played.load():0; }
} // namespace wild::audio
