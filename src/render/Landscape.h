#pragma once
#include "Geometry.h"
namespace wild::gfx {
float elevation(float x,float z);
float pathDistance(float x,float z);
float fieldNoise(float x,float z);
float meadowDensity(float x,float z);
void groundMesh(Sculpt& s);
void plaza(Sculpt& s);
void mountains(Sculpt& s);
void castle(Sculpt& s);
void treeLine(Sculpt& s);
void pillars(Sculpt& s,const Obstacle& o,Dice& rng);
void pottery(Sculpt& s,F3 pos,Dice& rng);
void sanctuary(Sculpt& s,const Shrine& shrine);
void ancientMark(Sculpt& s,F3 p,F3 x,F3 y,uint32_t rgb,uint32_t mat,int motif);
void wildPlants(Sculpt& s,Dice& rng,F3 p,float h,int kind,int detail=1);

struct Landscape {
    struct Batch {
        uint32_t first,count;
        F3 pos;
        float radius;
        int kind,index;
    };
    Geometry arena,distant,grove,objects,woodland;
    std::vector<Batch> batches,clusters;
    Pipeline solid,shadow,canopy;
    Texture behind,under;
    uint32_t layoutHash=0;
    void load();
    void grow();
    void refresh(const World& world);
    void foreground(Cmd cmd,const View& view,const World& world,const Camera& cam,
                    const Texture& scene,const Texture& info,const Texture& depth);
    void draw(Cmd cmd,const View& view,const World& w,const Camera& cam,int cascade=-1) const;
};
} // namespace wild::gfx
