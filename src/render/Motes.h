#pragma once
#include "Geometry.h"
namespace wild::gfx {
enum class Flake { Spark, Star, Leaf, Dust, Chip, Fire, Glint, Ash, Smoke, Drop, Confetti };
struct Particle {
    F4 location; // remaining life
    F4 velocity; // gravity
    F4 energy;   // initial duration
    F4 shape;    // diameter, type, angle, ground
};
struct Motes {
    static constexpr uint32_t capacity=16384;
    GPUBuffer alive;
    Shader compute;
    Pipeline billboards;
    Upload<Particle> upload;
    std::vector<Particle> newborn;
    uint32_t head=0;
    Dice dice{0xb55ace};
    double fraction=0;
    void load();
    void add(Flake type,F3 pos,F3 velocity,F3 color,float size,float life,float gravity=0);
    void burst(Flake type,F3 pos,F3 color,int n,float speed,float radius,float size,float life,float gravity=0);
    void air(const View& v,const World& w);
    void simulate(Cmd cmd,const View& v);
    void draw(Cmd cmd);
};
} // namespace wild::gfx
