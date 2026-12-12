#pragma once
#include "Camera.h"
namespace wild::gfx {
struct Weather {
    Texture fields,volume,clouds,cascades[2];
    Pipeline scatter,background;
    void load();
    void begin(Cmd cmd,Camera& cam,const View& view);
    void skyPass(Cmd cmd,const View& view);
    void shadowPass(Cmd cmd,int pass);
    void light(Cmd cmd);
};
} // namespace wild::gfx
