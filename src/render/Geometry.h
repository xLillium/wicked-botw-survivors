#pragma once
#include "Camera.h"

namespace wild::gfx {
constexpr F3 up{0,1,0},right{1,0,0},forward{0,0,1};
constexpr float circle=6.28318530718f;
inline F3 operator+(F3 a,F3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline F3 operator-(F3 a,F3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline F3 operator-(F3 a) { return {-a.x,-a.y,-a.z}; }
inline F3 operator*(F3 a,float x) { return {a.x*x,a.y*x,a.z*x}; }
inline F3 operator*(float x,F3 a) { return a*x; }
inline F3 operator*(F3 a,F3 b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
inline F3 operator/(F3 a,float x) { return a*(1/x); }
inline float dot(F3 a,F3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline F3 cross(F3 a,F3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline float length(F3 a) { return std::sqrt(dot(a,a)); }
inline F3 unit(F3 a) { float d=length(a); return d<1e-7f?up:a/d; }
inline F3 radial(float a,float r=1) { return {std::sin(a)*r,0,std::cos(a)*r}; }
inline F3 side(F3 a) { return {a.z,0,-a.x}; }
inline V xz(F3 v) { return {v.x,v.z}; }
inline float clamp(float a) { return std::clamp(a,0.f,1.f); }
inline F3 rotate(F3 a,float phi) { auto z=radial(phi); return side(z)*a.x+up*a.y+z*a.z; }
inline uint32_t tone(uint32_t rgb,float t) {
    auto c=[&](int n){ return unsigned(std::clamp(float((rgb>>n)&255)*t,0.f,255.f)+.5f)<<n; };
    return c(16)|c(8)|c(0);
}
struct Dice {
    uint32_t state;
    uint32_t next() { auto x=state; x^=x<<13; x^=x>>17; x^=x<<5; return state=x; }
    float operator()() { return (next()>>8)*(1.f/16777216); }
    float operator()(float a,float b) { return a+(b-a)*(*this)(); }
    int choose(int n) { return next()%n; }
    float angle() { return (*this)()*circle; }
};
enum SurfaceId : uint32_t {
    Earth=0,Paving=1,Relief=2,Stone=3,Wood=4,Clay=5,Enamel=6,Copper=7,
    Lichen=8,Bark=9,Crown=10,Petal=11,Herb=12,Cliff=13,Crest=14,Hearth=15,
    Azure=16,Amber=17,Banner=18,Glass=19,Volcanic=20,Slate=21,Water=22,Porcelain=23,Alpine=24
};
struct RockVertex { F3 pos,n; uint32_t pigment,mat; F2 aux; };
struct Sculpt {
    std::vector<RockVertex> vertices;
    std::vector<uint32_t> indices;
    uint32_t count() const { return uint32_t(indices.size()); }
    uint32_t put(F3 p,F3 n,uint32_t color,uint32_t mat,F2 uv={}) {
        vertices.push_back({p,n,color|0xff000000u,mat,uv});
        return uint32_t(vertices.size())-1;
    }
    void tri(uint32_t a,uint32_t b,uint32_t c) { indices.push_back(a); indices.push_back(b); indices.push_back(c); }
    void face(F3 a,F3 b,F3 c,uint32_t pigment,uint32_t mat,F3 outward=up);
    void panel(F3 a,F3 b,F3 c,F3 d,uint32_t pigment,uint32_t mat,F3 outward=up);
    void box(F3 center,F3 half,uint32_t rgb,uint32_t mat,float angle=0);
    void pole(F3 a,F3 b,float ra,float rb,int sides,uint32_t rgb,uint32_t mat,float rotation=0,bool caps=true);
    void rock(F3 center,F3 scale,int cuts,int levels,uint32_t rgb,uint32_t mat,Dice& dice,float roughness=.18f,float wind=0);
    void ring(F3 center,float inner,float outer,float y1,float y2,int n,uint32_t rgb,uint32_t mat,float a=0,float b=circle);
};
struct Geometry {
    GPUBuffer vb,ib;
    uint32_t count=0;
    void upload(const Sculpt& shape);
    void bind(Cmd cmd) const;
    void draw(Cmd cmd,uint32_t first=0,uint32_t n=0) const;
};
} // namespace wild::gfx
