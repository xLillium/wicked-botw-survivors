#pragma once
#include "Actors.h"
#include "Weather.h"
#include "Meadow.h"
#include "Finishing.h"
#include "Effects.h"
#include "Wildlife.h"
#include <functional>
namespace wild::gfx {
struct Painter {
    Camera camera;
    Actors actors;
    Weather weather;
    Landscape land;
    Meadow meadow;
    Wildlife wildlife;
    Texture scene,info,depth,output;
    Finishing post;
    GpuMeter meter;
    Motes motes;
    Effects effects;
    std::function<void(Cmd)> overlay;
    void load();
    void render(const View& view,const World& world);
    void compose(Cmd cmd) const;
};
} // namespace wild::gfx
