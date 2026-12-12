#pragma once
#include "Camera.h"
#include "game/Cloth.h"

namespace wild::gfx {
struct Bone { F4 row[3]; };
struct Instance {
    F4 point;      // position and scale
    F4 turns;      // sin, cos, palette offset, family
    F4 impact;     // hit, cold, rank or swing, mark
    F4 before;     // previous root and scale
    F4 prior;      // previous rotation, joint offset and pigment seed
};
struct Clip {
    uint32_t samples=0;
    float length=0;
    std::vector<float> data;
    void sample(float time,bool loop,int count,Bone* dest,F3* markers=nullptr,float recovery=0) const;
};
struct Mesh {
    uint32_t count=0,joints=0,start=0,instances=0;
    GPUBuffer vertices,indices;
    std::vector<Clip> clips;
};
struct Actors {
    std::array<Mesh,7> rigs;
    std::array<motion::Ribbon,2> tails;
    std::vector<Instance> instances;
    std::vector<Bone> bones;
    // A compact index into last frame's palette keeps reprojection correct
    // when an enemy dies, the draw order changes, or a limb swings.
    struct MotionSample {
        uint32_t identity=0;
        F4 root{},turn{};
        int action=0;
        float crossfade=0;
        F3 lens{};
    };
    std::vector<MotionSample> history,samples;
    std::vector<Bone> previous;
    Upload<Bone> oldPalette;
    Upload<Instance> objects;
    Upload<Bone> palette;
    Texture atlas;
    Pipeline solid,shadow,liquid;
    int current=-1,sequence=-1;
    float clock=0,heading=0,fade=1;
    std::vector<Bone> held,last;
    F3 sword[2]{},head{};
    std::array<F3,3> holds{},markers{};
    F3 lens(uint32_t id,F3 fallback) const;
    void load();
    void pose(const View& v,const World& world);
    void upload(Cmd cmd);
    void shells(Cmd cmd,const Texture& scene,const Texture& info,const Texture& depth,Texture& backdrop) const;
    void draw(Cmd cmd,const Pipeline& pipeline,int pass=0) const;
};
} // namespace wild::gfx
