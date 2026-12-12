#pragma once
#include "Device.h"
#include "game/Session.h"

namespace wild::gfx {
constexpr float rad=0.01745329252f;
enum class Stage { Title, Field, Studio };
struct Preset {
    const char* name;
    float yaw,elevation,distance,height,fov;
};
inline constexpr std::array<Preset,7> lenses={{
    {"Portrait",-.86f,1.504f,.868f,1.59f,27.5f},
    {"Front",-.35f,1.51f,.881f,1.59f,28},
    {"Profile",-1.487f,1.489f,.93f,1.59f,27},
    {"Three-quarter",-.34f,1.17f,1.86f,1.402f,32},
    {"Full figure",.28f,1.08f,3.88f,.881f,34},
    {"Back",2.92f,1.12f,3.88f,.881f,34},
    {"Orbit",.45f,1.24f,3.65f,.94f,36}
}};
inline constexpr const char* motions[]={
    "Living idle","Meadow walk","Hero sprint","Banking turn","Wind step","Forehand","Backhand",
    "Tempest spin","Relic cast","Impact recoil","Blessing","Victory","Heroic kneel"
};

struct View {
    Stage stage=Stage::Title;
    Studio studio;
    Settings settings;
    float time=0,dt=0,alpha=1;
    int width=1280,height=720;
    bool cut=true,clean=false;
};
struct Frame {
    Mat vp,prev,inv,light[2];
    F4 eye,focus,sun,sunTint,sky,groundTint;
    F4 resolution,wind,mood,hero,lens,shadow;
};
struct Camera {
    Frame frame{};
    Mat stable{};
    F3 center{};
    V lead;
    float bias=0,zoom=0,expand=0;
    int age=0;
    F3 framing{};
    float distance=0;
    void update(const View& view,const World& world,uint32_t width,uint32_t height,F3 head);
    F3 project(F3 p) const;
    bool nearScreen(F3 p,float radius=1) const;
};
inline F3 at(V p,double offset=0) { return {float(p.x),float(ground(p)+offset),float(p.z)}; }
inline F3 blend(F3 a,F3 b,float t) { return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t}; }
inline F4 color(F3 rgb,float a=1) { return {rgb.x,rgb.y,rgb.z,a}; }
inline float relax(float a,float b,float speed,float dt) { return a+(b-a)*(1-std::exp(-speed*dt)); }
} // namespace wild::gfx
