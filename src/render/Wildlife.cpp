#include "Wildlife.h"

namespace wild::gfx {
namespace {
struct Pose {
    F3 center,x,y,z;
    float wing,tip;
    F3 point(float span,float lift,float chord) const { return center+x*span+y*lift+z*chord; }
    F3 joint(float sign,float length,float angle) const {
        return x*(sign*length*std::cos(angle))+y*(length*std::sin(angle));
    }
};
Pose glide(float t,int i,float scale) {
    // The lead bird banks over the gap between the distant ridges.
    // The birds behind it trace the same course at slightly different lags.
    float row=float((i+1)/2),side=i%2==0?1.f:-1.f;
    float a=t*.165f+.193f-row*.059f;
    F3 center={-2.7f+std::sin(a)*29,10.43f+1.57f*std::sin(a*2.7f),-52.f+std::cos(a)*11.f};
    center=center+F3{.91f*std::sin(i*2.78f),std::sin(i*3.13f+t*.96f)*.49f+.37f*side*row,row*side*1.41f};
    float bank=.59f+.38f*std::sin(a*2.7f-.61f+i*.21f);
    F3 z=unit(F3{29*std::cos(a),4.24f*std::cos(a*2.7f),-11*std::sin(a)});
    F3 x=unit(cross(up,z)),y=cross(z,x);
    float gate=clamp(.19f+.986f*std::sin(t*1.74f+i*2.47f));
    float beat=t*(22.7f+i*.34f)+i*1.91f;
    return {center,(x*std::cos(bank)+y*std::sin(bank))*scale,
            (y*std::cos(bank)-x*std::sin(bank))*scale,z*scale,
            .236f+gate*std::sin(beat)*.794f,-.062f+.992f*gate*std::sin(beat-.683f)};
}
Pose flutter(float t,F3 home,float a,float size,float flee) {
    float turn=t*.817f+a+std::sin(a+t*1.49f)*.51f;
    float height=.147f*std::sin(t*3.42f+a)+.111f*std::sin(t*1.55f+a*3.2f);
    F3 center=home+radial(turn,.343f+.16f*std::cos(t*1.283f+a))+up*(height+.92f*flee);
    F3 forward=unit(side(radial(turn))+F3{0,.23f+height*.81f,0});
    F3 x=unit(cross(up,forward)),y=cross(forward,x);
    float wing=.454f+.876f*std::sin(45.916f*t+3.517f*a);
    return {center,x*size,y*size,forward*size,wing,wing+.14f};
}
struct Quill {
    std::vector<Wildlife::Feather>& mesh;
    bool insect;
    using Pair=std::array<F3,2>;
    void tri(Pair a,Pair b,Pair c,F3 col) {
        auto n=unit(cross(b[0]-a[0],c[0]-a[0]));
        for(auto& p:{a,b,c}) mesh.push_back({p[0],p[1],n,col,insect?1.f:0.f});
    }
    void body(std::array<Pose,2> pose,F3 hue) {
        auto at=[&](float x,float y,float z) {
            return Pair{pose[0].point(x,y,z),pose[1].point(x,y,z)};
        };
        auto wing=[&](float d,float root,float span,float offset) {
            Pair pair;
            for(int j=0;j<2;++j) {
                auto& p=pose[j];
                pair[j]=p.center+p.joint(d,root,p.wing)+p.joint(d,span,p.tip)+p.z*offset;
            }
            return pair;
        };
        auto front=at(0,.026f,.273f),tail=at(0,-.021f,-.28f);
        F3 ink{.018f,.021f,.043f};
        for(float d:{1.f,-1.f}) {
            auto shoulder=at(d*.048f,0,.026f);
            tri(front,shoulder,tail,ink);
            tri(front,shoulder,at(0,-.057f,-.016f),ink);
            if(!insect) {
                auto wrist=wing(d,.29f,0,.102f);
                auto elbow=wing(d,.243f,0,-.102f);
                auto tip=wing(d,.29f,.348f,-.163f);
                tri(shoulder,wrist,elbow,hue);
                tri(shoulder,elbow,at(0,0,-.136f),hue*.768f);
                tri(wrist,tip,elbow,ink);
                tri(elbow,tip,wing(d,.386f,.087f,-.178f),hue*.818f);
                tri(at(0,0,-.083f),tail,at(d*.107f,.029f,-.36f),ink);
            } else {
                auto base=at(0,0,-.137f);
                auto a=wing(d,.34f,.09f,.378f);
                auto b=wing(d,.442f,.141f,.233f);
                auto c=wing(d,.316f,.1f,-.048f);
                auto e=wing(d,.38f,.06f,-.261f);
                auto f=wing(d,.226f,.053f,-.321f);
                tri(shoulder,a,b,ink);
                tri(shoulder,b,c,ink);
                tri(shoulder,c,base,hue*.59f);
                tri(base,c,e,ink);
                tri(base,e,f,ink);
                auto patch=wing(d,.411f,.084f,.189f);
                tri(shoulder,wing(d,.341f,.061f,.287f),patch,hue);
                tri(shoulder,patch,wing(d,.309f,.085f,.018f),hue*.84f);
                tri(base,wing(d,.338f,.033f,-.138f),wing(d,.254f,.041f,-.253f),hue*.82f);
            }
        }
        tri(at(-.046f,0,.072f),at(.046f,0,.072f),at(0,0,-.22f),ink);
    }
};
}
void Wildlife::load() {
    pipeline.input.elements={{"POSITION",0,Format::R32G32B32_FLOAT},{"PREVIOUS",0,Format::R32G32B32_FLOAT},
        {"NORMAL",0,Format::R32G32B32_FLOAT},{"COLOR",0,Format::R32G32B32_FLOAT},{"BLEND",0,Format::R32_FLOAT}};
    pipeline.raster.cull_mode=CullMode::NONE;
    pipeline.create("wingVS","wingPS",Depth::Write);
    vertices.reserve(3600);
}
void Wildlife::draw(Cmd cmd,const View& view,const World& world,const Camera& cam) {
    if(cam.frame.mood.y>.1f || view.settings.calm) return;
    float t=view.time,last=t-view.dt;
    vertices.clear();
    bool field=view.stage==Stage::Field;
    if(!field) {
        Quill swallow{vertices,false};
        for(int i=0;i<9;++i) {
            float size=.737f+.21f*std::cos(i*4.49f);
            auto now=glide(t,i,size);
            if(cam.nearScreen(now.center,1.31f))
                swallow.body({now,glide(last,i,size)},{.037f,.043f,.068f});
        }
    }
    auto& p=world.hero;
    Quill insect{vertices,true};
    const F3 hues[]={{1.27f,.331f,.017f},{.974f,.833f,.295f},{.048f,.739f,1.056f},{1.17f,.724f,.573f}};
    auto spawn=[&](F3 home,float phase,int tint,float size) {
        if(!cam.nearScreen(home,1)) return;
        float start=field?float(smooth((4.-dist(xz(home),p.pos))/2.7)):0;
        auto now=flutter(t,home,phase,size,start);
        insect.body({now,flutter(last,home,phase,size,start)},hues[tint]);
    };
    if(!field) {
        spawn({-.688f,1.113f,-2.841f},1.53f,2,.146f);
        spawn({1.787f,1.077f,-2.496f},.39f,0,.162f);
        spawn({1.934f,.839f,-2.926f},3.821f,1,.128f);
        spawn({-1.639f,.84f,-3.563f},5.1f,0,.136f);
    } else if(world.foes.size()<50) {
        Dice d{0x49b8d2};
        for(int j=0;j<172;++j) {
            F3 q=radial(d.angle(),7.4f+std::sqrt(d())*33.f);
            float a=d.angle(),h=d(.67f,1.18f);
            int kind=d.choose(4);
            if(dist(p.pos,xz(q))<18.5) spawn(at(xz(q),h),a,kind,.191f);
        }
    }
    if(vertices.empty()) return;
    stream(cmd,vertices);
    pipeline.use(cmd);
    gpu()->Draw(uint32_t(vertices.size()),0,cmd);
}
} // namespace wild::gfx
