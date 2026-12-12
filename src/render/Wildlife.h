#pragma once
#include "Geometry.h"

namespace wild::gfx {
// Small animated silhouettes. Wing roots, wrists, tips, tails and bodies
// move in 3D. A second pose supplies the motion vector for each feather.
struct Wildlife {
    struct Feather { F3 p,previous,n,pigment; float insect; };
    Pipeline pipeline;
    std::vector<Feather> vertices;
    void load();
    void draw(Cmd cmd,const View& view,const World& world,const Camera& cam);
};
} // namespace wild::gfx
