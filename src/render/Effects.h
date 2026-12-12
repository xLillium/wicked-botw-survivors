#pragma once
#include "Motes.h"
#include "Actors.h"
namespace wild::gfx {
constexpr F3 turquoise{.048f,1.88f,1.91f},honey{2.25f,1.19f,.17f},coral{2.97f,.11f,.049f},
    amethyst{1.04f,.3f,2.77f},green{.08f,2.21f,.82f},snow{1.77f,2.04f,1.96f},red{2.8f,.027f,.18f};
inline F3 hues(Relic r) {
    constexpr F3 palette[]={turquoise,honey,{.36f,1.39f,2.9f},coral,{2.62f,1.46f,.29f},green,snow};
    return palette[int(r)];
}
inline F4 tint(F3 rgb,float amount=1,float opacity=0) { return color(rgb*amount,opacity); }
inline F4 fade(F4 c,float f) { return {c.x*f,c.y*f,c.z*f,c.w*f}; }
enum Wash : uint32_t { Flat,Glow,Star,Streak,Marble,Corrupt,Veil,Quake,Plume,Sigil,Torch,Heart,Shadow,Lane,Corona,EmberShell };
struct Flash { F3 p; F4 c; F2 tex; uint32_t brush; };
struct Memory {
    Event e;
    float age,total,seed;
    F3 lens{};
};
struct Lamp { F4 pos; F3 power; };
struct Trail { F3 a,b; float age; };
struct Effects {
    Pipeline flare,resolve,scatter;
    Texture energy,irradiance;
    std::vector<Lamp> lamps;
    uint32_t dangerFrom=0;
    float time=0,dt=0,scale=1;
    F3 facing{},vertical{},eye{};
    std::vector<Flash> strokes;
    std::vector<Memory> memory;
    std::vector<Trail> sword;
    double emissions=0;
    uint64_t batch=~uint64_t(0);
    int grains=0;
    void load();
    void build(Motes& m,const View& v,const World& w,const Actors& rigs,const Camera& cam);
    void draw(Cmd cmd,const View& view,Motes& particles,const Texture& scene,const Texture& info,const Texture& depth);
    void illuminate(Cmd cmd,const View& view);
    void lamp(F3 pos,float reach,F3 hue,float power) {
        if(power>.001f) lamps.push_back({color(pos,reach),hue*power});
    }
    void tri(F3 a,F3 b,F3 c,F4 ink);
    void quad(F3 a,F3 b,F3 c,F3 d,F4 ca,F4 cb,Wash mode=Flat,float y0=-1,float y1=1);
    void panel(F3 p,F3 x,F3 y,F4 c,Wash style=Flat);
    void spot(F3 p,float r,F4 c,Wash style=Glow,float aspect=1);
    void beam(F3 a,F3 b,float width,F4 tint,Wash style=Streak,float tail=1);
    void arc(F3 p,float radius,float width,F4 ink,float angle=0,float sweep=circle,float taper=0,
        float pitch=0,float rise=0,int n=0,bool surface=false);
    void ellipse(F3 p,F3 x,F3 y,float width,F4 ink,float angle=0,float sweep=circle,int n=34);
    void disk(F3 p,float radius,F4 ink,Wash style=Glow);
    void stone(F3 p,float size,float height,F3 pigment,float angle);
    void wheel(F3 center,float radius,float angle,int spokes,F3 dye,float strength);
    void warning(const Enemy& e,const View& v,const Actors& rigs);
    void pickup(const Drop& drop,float abundance);
    void shrine(const Shrine& a,Motes& m);
    void relic(const Shot& s,const View& v,Motes& m);
    void impact(const Memory& flash);
    void remember(const Event& event,Motes& m,const Actors& rigs);
};
} // namespace wild::gfx
