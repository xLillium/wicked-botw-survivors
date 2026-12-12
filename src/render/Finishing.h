#pragma once
#include "Camera.h"
namespace wild::gfx {
struct Finishing {
    Texture shafts,ao,painted,history[2],bright,glow[2],blurred;
    Pipeline lightshafts,obscurance,ink,temporal,extract,downsample,soften,grade;
    int which=0;
    void load();
    void resize(unsigned w,unsigned h);
    void run(Cmd cmd,const View& view,const Texture& scene,const Texture& info,const Texture& depth,const Texture& output);
};
struct GpuMeter {
    bool enabled=false;
    GPUQueryHeap stamps;
    static constexpr int count=8;
    static constexpr int frames=GraphicsDevice::GetBufferCount();
    std::array<GPUBuffer,frames> readings;
    std::array<double,count> totals{};
    int age=0,recorded=0;
    void init();
    void at(Cmd cmd,int point);
    void report();
};
} // namespace wild::gfx
