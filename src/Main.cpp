#include "render/Painter.h"
#include "game/Rehearsal.h"
#include "game/Tour.h"
#include "game/Recording.h"
#include "audio/Output.h"
#include <shellapi.h>
#include <objbase.h>
#include "wiImage.h"
#include "wiBacklog.h"
#include "wiTextureHelper.h"

namespace wild {
namespace fs=std::filesystem;
bool scripted=false;
static FILE* trace=nullptr;
void log(const char* fmt,...) {
    if(!trace) return;
    va_list args;
    va_start(args,fmt); vfprintf(trace,fmt,args); va_end(args);
    fputc('\n',trace);
    fflush(trace);
}
[[noreturn]] void fail(const std::string& msg) {
    log("ERROR %s",msg.c_str());
    if(!scripted) MessageBoxA(nullptr,msg.c_str(),"Wildsong",MB_ICONERROR|MB_OK);
    ExitProcess(1);
}
// Wait on the per-process timer without changing the system timer period.
// Track absolute deadlines so rounding by the OS cannot accumulate drift.
struct FramePacer {
    using Clock=std::chrono::steady_clock;
    Clock::time_point deadline{};
    int hz=0;
    HANDLE event=nullptr;
    FramePacer() {
#ifdef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
        event=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                     TIMER_MODIFY_STATE|SYNCHRONIZE);
#endif
        if(!event) event=CreateWaitableTimerW(nullptr,FALSE,nullptr);
    }
    ~FramePacer() { if(event) CloseHandle(event); }
    void wait(int limit) {
        if(!limit) { hz=0; return; }
        auto now=Clock::now();
        auto period=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1./limit));
        if(limit!=hz || now-deadline>period) deadline=now;
        hz=limit;
        auto left=std::chrono::duration_cast<std::chrono::nanoseconds>(deadline-now).count();
        if(left>90000 && event) {
            LARGE_INTEGER interval;
            interval.QuadPart=-left/100;
            if(SetWaitableTimer(event,&interval,0,nullptr,nullptr,FALSE)) WaitForSingleObject(event,100);
        }
        deadline+=period;
    }
};
struct Options {
    int width=1600,height=900,frames=24,warmup=0,quality=-1,lens=-1,clip=0;
    bool benchmark=false,clean=false,audioProbe=false,smoke=false;
    int pace=0;
    int skip=0,seek=0,dwell=0;
    bool continueEndless=false;
    fs::path tour,record;
    float zoom=1,yaw=0,tilt=0;
    fs::path file,folder;
    std::wstring scene=L"title";
    void parse() {
        int n=0;
        auto args=CommandLineToArgvW(GetCommandLineW(),&n);
        for(int i=1;i<n;++i) {
            std::wstring k=args[i];
            auto next=[&](){ return ++i<n?args[i]:L""; };
            if(k==L"--capture") { scripted=true; file=fs::absolute(next()); }
            else if(k==L"--tour") { scripted=true; tour=fs::absolute(next()); }
            else if(k==L"--pace") { scripted=benchmark=true; warmup=90; pace=std::clamp(_wtoi(next()),30,360); }
            else if(k==L"--record") { scripted=true; record=fs::absolute(next()); }
            else if(k==L"--seek") seek=std::clamp(_wtoi(next()),0,60000);
            else if(k==L"--dwell") dwell=std::clamp(_wtoi(next()),0,600);
            else if(k==L"--continue") continueEndless=true;
            else if(k==L"--skip") skip=std::clamp(_wtoi(next()),0,30000);
            else if(k==L"--scene") scene=next();
            else if(k==L"--benchmark") { scripted=benchmark=true; warmup=90; }
            else if(k==L"--clean") clean=true;
            else if(k==L"--smoke") scripted=smoke=true;
            else if(k==L"--audio-probe") audioProbe=true;
            else if(k==L"--lens") lens=std::clamp(_wtoi(next()),0,6);
            else if(k==L"--clip") clip=std::clamp(_wtoi(next()),0,12);
            else if(k==L"--yaw") yaw=float(_wtof(next()));
            else if(k==L"--tilt") tilt=std::clamp(float(_wtof(next())),-.62f,1.04f);
            else if(k==L"--zoom") zoom=std::clamp(float(_wtof(next())),.58f,2.1f);
            else if(k==L"--quality") quality=std::clamp(_wtoi(next()),0,2);
            else if(k==L"--width") width=std::clamp(_wtoi(next()),360,7680);
            else if(k==L"--height") height=std::clamp(_wtoi(next()),320,4320);
            else if(k==L"--frames") frames=std::clamp(_wtoi(next()),1,30000);
        }
        LocalFree(args);
        if(!tour.empty()) {
            benchmark=smoke=false; pace=warmup=0; scene=L"journey"; frames=27373;
            continueEndless=true; seek=dwell=0;
            width=std::max(640,(width+8)/16*16); height=width*9/16;
        }
        if(smoke) { benchmark=clean=false; pace=warmup=0; quality=2; scene=L"title"; frames=Rehearsal::frames; }
        wchar_t local[1024]{};
        GetEnvironmentVariableW(L"LOCALAPPDATA",local,1024);
        folder=fs::path(local)/"Wildsong";
        if(scripted) folder=folder/L"Diagnostics";
        if(!file.empty()) folder=file.parent_path();
        if(!tour.empty()) folder=tour;
        if(!record.empty()) folder=record.parent_path();
        std::error_code ec;
        fs::create_directories(folder,ec);
        auto logPath=folder/L"last-run.log";
        trace=_wfsopen(logPath.c_str(),L"wb",_SH_DENYNO);
        log("WILDSONG   %d x %d",width,height);
        if(seek && (!scripted || scene!=L"journey" || benchmark || smoke))
            fail("Use --seek with a journey capture or recording.");
        if(!record.empty()) {
            if(benchmark || smoke || !tour.empty() || !file.empty()) fail("Run recording separately.");
            if(record.extension()!=L".wav") fail("Use a WAV file for the recording audio track.");
            frames+=skip;
        }
    }
} options;
struct Path final : wi::RenderPath {
    gfx::View view;
    mutable gfx::Painter painter;
    Session game;
    audio::Output output;
    Control controls;
    ui::Interface ui;
    fs::path profilePath;
    Pilot pilot;
    int dwellLeft=0;
    Tour tour;
    Recording recording;
    int count=0,played=0;
    int peakFoes=0,minFoes=10000,peakShots=0;
    int64_t foeTotal=0;
    bool snap=false;
    double savedAt=-100;
    uint64_t lastBatch=~uint64_t(0);
    void Load() override {
        auto& settings=game.profile.settings;
        if(!scripted && (options.scene==L"title" || options.scene==L"studio")) {
            profilePath=options.folder/L"profile.wild";
            if(game.profile.load(profilePath)) log("Loaded profile, %d journeys",game.profile.runs);
        }
        if(!game.capture(fs::path(options.scene).string())) fail("Unknown scripted scene.");
        // Jump by replaying the same inputs through the normal session.
        // Leave the camera, TAA, GPU effects and mix to warm up after seeking.
        if(options.seek) {
            for(int i=0;i<options.seek;++i) {
                auto intent=playback(true);
                game.advance(step,double(options.width)/options.height,intent);
                game.cue=Cue::None;
            }
            game.cut=true;
            log("Seeked to journey frame %d tick %d",options.seek,game.world().ticks);
        }
        if(options.quality>=0) settings.quality=options.quality;
        if(options.lens>=0) game.studio.lens(options.lens);
        game.studio.select(options.clip);
        game.studio.zoom=options.zoom;
        game.studio.tilt=options.tilt;
        game.studio.yaw=options.yaw;
        if(!options.record.empty()) recording.open(options.record,options.frames-options.skip,options.skip);
        if(!options.tour.empty()) tour.open(options.tour);
        painter.meter.enabled=options.benchmark;
        painter.load();
        ui.load();
        painter.overlay=[this](gfx::Cmd cmd) {
            ui.render(cmd,painter.output,painter.camera,game,controls,view);
        };
        if(!scripted || options.audioProbe) output.open(options.audioProbe);
        log("Session ready");
    }
    Input playback(bool seeking=false) {
        if(!seeking && dwellLeft>0 && game.phase()==Phase::Draft) { --dwellLeft; return {}; }
        if(options.continueEndless && game.phase()==Phase::Victory) {
            game.act({Verb::Continue});
            pilot.held=0;
        }
        bool draft=game.phase()==Phase::Draft;
        if(draft && options.scene!=L"draft") game.act({Verb::Pick,pickBuild(game.world())});
        if(options.scene==L"journey") return pilot.next(game.world(),draft);
        if(options.scene==L"crowd") {
            Scenario::fillCrowd(game.sim);
            return {dir(count*.033)*.52,count%131==77};
        }
        if(options.scene==L"meadow") return {{-.56,.41}};
        if(options.scene==L"swarm") return {{.53,-.42}};
        if(options.scene==L"shrine") return {{.08,.14}};
        if(options.scene==L"warden") return {{-.53,.06}};
        return {};
    }
    void feedback() {
        auto& w=game.world();
        if(w.batch==lastBatch || scripted || !controls.connected) return;
        lastBatch=w.batch;
        float force=0;
        for(auto& e:w.events) {
            if(e.type==Effect::Hurt) force=1.f;
            else if(e.type==Effect::Dash) force=std::max(force,.28f);
            else if(e.type==Effect::Purify || e.type==Effect::BossKill) force=std::max(force,.73f);
            else if(e.type==Effect::Hit && e.crit && e.heavy) force=std::max(force,.17f);
        }
        auto& o=game.profile.settings;
        if(force>0 && !o.calm && o.shake>0) controls.vibration(force*o.shake*.01f,.035f+force*.112f);
    }
    void Update(float raw) override {
        view.width=GetPhysicalWidth(); view.height=GetPhysicalHeight();
        bool fixed=scripted && !options.pace;
        float dt=fixed?1.f/60:std::min(raw,.12f);
        ui.frameMs=gfx::relax(ui.frameMs,raw*1000,4,dt);
        Input intent;
        if(scripted && !options.smoke) intent=playback();
        else {
            controls.sample(dt,game.playing(),!options.smoke);
            intent=ui.navigate(game,controls,dt);
            snap=controls.hit(VK_F10);
        }
        bool advanced=game.playing();
        if(advanced) ++played;
        game.advance(fixed?step:double(dt),double(view.width)/view.height,intent);
        if(scripted && options.dwell && game.phase()==Phase::Draft && advanced) dwellLeft=options.dwell;
        if(scripted && count>=options.warmup) {
            auto& w=game.world();
            foeTotal+=w.foes.size();
            peakFoes=std::max(peakFoes,int(w.foes.size()));
            minFoes=std::min(minFoes,int(w.foes.size()));
            peakShots=std::max(peakShots,int(w.shots.size()));
        }
        output.update(game,dt);
        if(!options.record.empty()) recording.mix(game);
        ui.heartbeat=output.pulse();
        ui.update(game,dt);
        view.settings=game.profile.settings;
        view.stage=game.inStudio?gfx::Stage::Studio:game.field()?gfx::Stage::Field:gfx::Stage::Title;
        view.dt=game.frozen()?0:dt;
        view.time=float(game.clock);
        view.studio=game.studio;
        view.alpha=float(game.sim.interpolation());
        view.cut=game.cut || !count;
        view.clean=options.clean || (snap && game.inStudio);
        feedback();
        // Batch continuous slider input and retry transient IO errors without
        // ever throwing away the unsaved in-memory profile.
        double interval=game.failedSave?5.0:game.playing()?1.0:controls.drag?.3:0.0;
        if(!profilePath.empty() && game.dirty && game.uiTime-savedAt>=interval) {
            game.save(profilePath);
            savedAt=game.uiTime;
        }
        game.cue=Cue::None;
        controls.clear();
        if(!count) log("First frame %d x %d",view.width,view.height);
        ++count;
    }
    void Render() const override { painter.render(view,game.world()); }
    void Compose(gfx::Cmd cmd) const override { painter.compose(cmd); }
};
static wi::Application* app=nullptr;
static Path* current=nullptr;
static bool resize=false;
LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM key,LPARAM data) {
    if(current && (!scripted || options.smoke)) current->controls.message(hwnd,msg,key,data);
    switch(msg) {
        case WM_GETMINMAXINFO:
            if(!scripted) reinterpret_cast<MINMAXINFO*>(data)->ptMinTrackSize={392,370};
            return 0;
        case WM_SIZE: if(app && key!=SIZE_MINIMIZED) resize=true; return 0;
        case WM_ACTIVATEAPP:
            if(app) app->is_window_active=scripted||key!=0;
            if(current && !scripted) {
                if(!key) { current->game.autoPause(); current->controls.cancel(); }
                current->output.suspend(!key);
            }
            return 0;
        case WM_ENTERSIZEMOVE: if(current && !scripted) current->game.autoPause(); return 0;
        case WM_KILLFOCUS: if(current && (!scripted || options.smoke)) current->game.autoPause(); return 0;
        case WM_DPICHANGED: {
            auto r=reinterpret_cast<RECT*>(data);
            SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
            return 0;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
        case WM_SYSKEYDOWN: if(key==VK_RETURN) return 0; break;
        case WM_POINTERDOWN: case WM_POINTERUPDATE: case WM_POINTERUP: if(current && current->controls.touch) return 0; break;
        case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcW(hwnd,msg,key,data);
}
struct Display {
    WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
    bool borderless=false;
    void apply(HWND hwnd,const Settings& settings) {
        if(borderless==settings.fullscreen) return;
        borderless=settings.fullscreen;
        auto frame=SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED;
        if(borderless) {
            GetWindowPlacement(hwnd,&saved);
            MONITORINFO m{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&m);
            auto& r=m.rcMonitor;
            SetWindowLongPtrW(hwnd,GWL_STYLE,(GetWindowLongPtrW(hwnd,GWL_STYLE)&~WS_OVERLAPPEDWINDOW)|WS_POPUP);
            SetWindowPos(hwnd,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,frame);
        } else {
            SetWindowLongPtrW(hwnd,GWL_STYLE,(GetWindowLongPtrW(hwnd,GWL_STYLE)&~WS_POPUP)|WS_OVERLAPPEDWINDOW);
            SetWindowPlacement(hwnd,&saved);
            SetWindowPos(hwnd,nullptr,0,0,0,0,frame|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
        }
        resize=true;
    }
};
void photograph(Path& path) {
    auto dir=options.folder/L"Photos";
    std::error_code ec;
    fs::create_directories(dir,ec);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t name[96];
    swprintf_s(name,L"Wildsong-%04d%02d%02d-%02d%02d%02d-%03d.png",now.wYear,now.wMonth,now.wDay,
               now.wHour,now.wMinute,now.wSecond,now.wMilliseconds);
    auto file=dir/name;
    bool ok=!ec && wi::helper::saveTextureToFile(path.painter.output,file.u8string());
    path.game.message(ok?"Saved to Wildsong / Photos":"Could not save your photo",2);
    log("Photo %s %s",ok?"saved":"failed",file.u8string().c_str());
}
int run(HINSTANCE inst) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    options.parse();
    wchar_t exe[4096]{};
    GetModuleFileNameW(nullptr,exe,4096);
    SetCurrentDirectoryW(fs::path(exe).parent_path().c_str());
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc);
    wc.hInstance=inst;
    wc.lpfnWndProc=WindowProc;
    wc.lpszClassName=L"WildsongWindowClass";
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));
    wc.hIconSm=(HICON)LoadImageW(inst,MAKEINTRESOURCEW(101),IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
    RegisterClassExW(&wc);
    RECT client={0,0,options.width,options.height};
    DWORD style=scripted?WS_POPUP:WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&client,style,FALSE);
    int x=CW_USEDEFAULT,y=CW_USEDEFAULT;
    int width=client.right-client.left,height=client.bottom-client.top;
    if(!scripted) {
        RECT work{};
        SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
        width=std::min(width,int(work.right-work.left));
        height=std::min(height,int(work.bottom-work.top));
        x=(work.left+work.right-width)/2; y=(work.top+work.bottom-height)/2;
    }
    auto hwnd=CreateWindowExW(0,wc.lpszClassName,L"WILDSONG   •   Echoes of the Ruins",style,
        x,y,width,height,nullptr,nullptr,inst,nullptr);
    if(!hwnd) fail("Could not open the game window.");
    wi::backlog::SetLogFile((options.folder/"wicked.log").generic_u8string());
    wi::arguments::Parse(scripted?L"dx12 alwaysactive":L"dx12");
    wi::renderer::SetShaderPath(wi::helper::GetCurrentPath()+"/shaders/");
    wi::jobsystem::Initialize(5);
    wi::Application engine;
    engine.allow_hdr=false;
    engine.swapChain.desc.vsync=false;
    engine.SetWindow(hwnd);
    app=&engine;
    log("DX12 on %s",gfx::gpu()->GetAdapterName().c_str());
    // The game owns a forward render path. Start its Wicked components only.
    // Avoid prewarming the editor's large deferred / physics pipeline set.
    wi::texturehelper::Initialize();
    wi::image::Initialize();
    log("Wicked ready");
    auto path=std::make_unique<Path>();
    path->Load();
    engine.ActivatePath(path.get());
    current=path.get();
    Display display;
    Rehearsal rehearsal;
    if(!scripted) {
        ShowWindow(hwnd,SW_SHOW);
        UpdateWindow(hwnd);
        display.apply(hwnd,path->game.profile.settings);
    }
    bool done=false;
    FramePacer pacer;
    wi::Timer timer;
    std::vector<double> times;
    times.reserve(options.frames+2);
    wi::Timer meter;
    double begin=0;
    while(!done) {
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT) { done=true; break; }
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        if(done || path->game.quit) break;
        if(!scripted && (!engine.is_window_active || IsIconic(hwnd))) {
            WaitMessage();
            timer.record_elapsed_seconds();
            continue;
        }
        if(options.smoke) rehearsal.before(hwnd,path->count,options.width,options.height,path->game,path->ui);
        auto& displaySettings=path->game.profile.settings;
        if(!scripted) display.apply(hwnd,displaySettings);
        if(resize || engine.swapChain.desc.vsync!=displaySettings.vsync) {
            engine.swapChain.desc.vsync=displaySettings.vsync;
            engine.SetWindow(hwnd);
            resize=false;
            path->game.cut=true;
            timer.record();
        }
        path->init(engine.canvas);
        path->Update(float(timer.record_elapsed_seconds()));
        path->Render();
        path->game.cut=false;
        auto g=gfx::gpu();
        // A hidden capture still uses the entire DX12 render path. Present
        // only its final frame to avoid per-frame throttling by the desktop
        // compositor. Benchmarks and live rehearsals include every Present.
        if(!scripted || options.benchmark || options.smoke || path->count==options.frames) {
            auto cmd=g->BeginCommandList();
            wi::image::SetCanvas(engine.canvas);
            g->RenderPassBegin(&engine.swapChain,cmd);
            path->Compose(cmd);
            g->RenderPassEnd(cmd);
        }
        g->SubmitCommandLists();
        if(!options.record.empty()) path->recording.frame(path->painter.output);
        if(!options.tour.empty()) path->tour.visit(path->game,path->count,path->painter.output,path->painter.camera);
        if(options.pace) pacer.wait(options.pace);
        else if(!scripted) {
            bool idle=!path->game.playing() && !path->game.inStudio;
            pacer.wait(idle?60:displaySettings.frameLimit);
        }
        if(path->snap) photograph(*path);
        if(scripted && options.benchmark) {
            double ms=meter.record_elapsed_seconds()*1000;
            if(path->count>options.warmup) { times.push_back(ms); begin+=ms; }
        }
        if(scripted && path->count%600==0 && !options.benchmark)
            log("Render frame %d, tick %d",path->count,path->game.world().ticks);
        if(scripted && path->count>=options.frames+options.warmup) {
            if(!options.record.empty()) path->recording.finish();
            if(!options.tour.empty()) path->tour.finish(path->game);
            if(options.benchmark && !times.empty()) {
                if(options.pace) log("Real-time pacing at %d Hz using elapsed frame time",options.pace);
                path->painter.meter.report();
                std::sort(times.begin(),times.end());
                log("Benchmark %d frames @ %d x %d Q%d after %d warmup",int(times.size()),options.width,options.height,path->view.settings.quality,options.warmup);
                log("Mean %.2f fps  %.3f ms  median %.3f ms  P95 %.3f ms  P99 %.3f ms",times.size()*1000/begin,begin/times.size(),times[times.size()/2],times[times.size()*95/100],times[times.size()*99/100]);
            }
            if(options.benchmark) log("Live enemies min %d mean %.2f peak %d, peak projectiles %d",
                path->minFoes,double(path->foeTotal)/options.frames,path->peakFoes,path->peakShots);
            auto& state=path->game.world();
            log("Session %d active frames, phase %d at tick %d, %d foes, %d kills, level %d",
                path->played,int(state.phase),state.ticks,int(state.foes.size()),state.hero.kills,state.hero.level);
            if(!options.file.empty()) {
                bool ok=wi::helper::saveTextureToFile(path->painter.output,options.file.u8string());
                if(!ok) fail("Could not save frame.");
                log("Wrote %s",options.file.u8string().c_str());
            }
            done=true;
        }
    }
    if(options.audioProbe) log("XAudio2 completed %llu frames",path->output.played());
    current=nullptr;
    path->controls.cancel();
    if(path->game.field()) path->game.dirty=true;
    path->game.save(path->profilePath);
    gfx::gpu()->WaitForGPU();
    engine.ActivatePath(nullptr);
    path.reset();
    wi::jobsystem::ShutDown();
    app=nullptr;
    log("Clean shutdown");
    if(trace) fclose(trace);
    return 0;
}
} // namespace wild
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int) { return wild::run(inst); }
