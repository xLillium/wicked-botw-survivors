#pragma once
#include "render/Device.h"
#include <string_view>
namespace wild::ui {
using gfx::F2;
using C=uint32_t;
using Text=std::string_view;
constexpr C white=0xffffffff,cream=0xfffff5d7,muted=0xffc7c9bc,gold=0xffedcd84,
    oldgold=0xffb19359,teal=0xff6cf2d5,ice=0xffa4fbef,ink=0xff0b1a20,black=0xff02090c,shadowColor=0xd809121a;
inline C alpha(C c,float factor) {
    return (c&0xffffffu)|(uint32_t(std::clamp(factor,0.f,1.f)*(c>>24)+.5f)<<24);
}
inline F2 operator+(F2 a,F2 b) { return {a.x+b.x,a.y+b.y}; }
inline F2 operator-(F2 a,F2 b) { return {a.x-b.x,a.y-b.y}; }
inline F2 operator*(F2 a,float f) { return {a.x*f,a.y*f}; }
enum Font { Body, Head, Italic, Logo, Book, FontCount };
enum Align { Left, Center, Right };
struct Glyph {
    F2 size,offset,uv0,uv1;
    float advance;
};
struct Lettering {
    std::array<Glyph,116> glyph{};
    float height=0,cap=0;
};
struct Box {
    float x,y,w,h;
    bool contains(float px,float py) const { return px>=x && py>=y && px<=x+w && py<=y+h; }
    float center() const { return x+w*.5f; }
    float middle() const { return y+h*.5f; }
};
struct Vertex { F2 p,uv; C color; uint32_t mode; };
struct Canvas {
    gfx::Pipeline pipeline;
    gfx::Texture letters,icons;
    Lettering styles[FontCount];
    std::vector<Vertex> vertices;
    float w=1280,h=720,dpi=1,opacity=1,t=0;
    bool narrow=false;
    void load();
    void begin(int width,int height,float seconds);
    void flush(gfx::Cmd cmd,const gfx::Texture& t);
    void face(F2 a,F2 b,F2 c,C aColor,C bColor,C cColor);
    void tri(F2 a,F2 b,F2 c,C color) { face(a,b,c,color,color,color); }
    void quad(Box box,C a,C b,C c,C d,uint32_t mode=0,F2 uv={0,0},F2 end={1,1});
    void fill(Box box,C color) { quad(box,color,color,color,color); }
    void wash(Box box,C a,C b,bool vertical=false);
    void stroke(F2 a,F2 b,float width,C color,C end=0);
    void diamond(float x,float y,float size,C color,float stretch=1);
    void disc(float x,float y,float r,C color,bool soft=false);
    void arc(float x,float y,float r,float width,C color,float amount=1,float angle=-1.57079633f);
    void bevel(Box box,float corner,C color,C border=0,float outline=1);
    void rule(float x,float y,float width,C color=oldgold);
    void icon(int index,float x,float y,float size,C color=white);
    float measure(Text text,float size,Font face=Body,float tracking=0) const;
    void print(Text text,float x,float y,float size,C color=cream,Font face=Body,Align align=Center,
        float tracking=0,float maxWidth=0,float shadow=0);
    int wrap(Text text,float x,float y,float width,float size,float spacing,C color=muted,
             Font face=Body,Align align=Center,int maxLines=6);
};
std::string number(int n);
std::string duration(int seconds);
} // namespace wild::ui
