#pragma once
#include "Landscape.h"
namespace wild::gfx {
struct Meadow {
    struct Root { F3 p; float h,seed,hue,light,tilt; };
    struct Stamp { F2 p; float radius,magnitude; };
    static constexpr int species=11;
    struct Cell {
        F3 pos;
        uint32_t first,count;
        std::array<std::vector<Root>,species> patches;
    };
    struct Range { uint32_t first,count; };
    std::vector<Cell> cells;
    std::vector<Stamp> stamps;
    std::array<std::vector<Root>,species> visible;
    std::array<Range,species> models;
    std::vector<Root> wildflowers;
    Upload<Root> field;
    Geometry templates;
    GPUBuffer roots,blades;
    Pipeline grass,flowers,trample,relax;
    Texture tracks[2];
    int latest=-1;
    void load();
    void bend(Cmd cmd,const View& v,const World& world);
    void draw(Cmd cmd,const View& view,const Camera& cam);
};
} // namespace wild::gfx
