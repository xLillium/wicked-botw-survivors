#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace wild::motion {
// Animated knot and pleats come from the original rig. This solver controls
// the bending of each segment in world space, including drag during turns.
struct Pt {
    float x=0,y=0,z=0;
    Pt operator+(Pt b) const { return {x+b.x,y+b.y,z+b.z}; }
    Pt operator-(Pt b) const { return {x-b.x,y-b.y,z-b.z}; }
    Pt operator*(float f) const { return {x*f,y*f,z*f}; }
    float dot(Pt b) const { return x*b.x+y*b.y+z*b.z; }
    Pt cross(Pt b) const { return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x}; }
    float norm() const { return std::sqrt(dot(*this)); }
    Pt normal() const { float l=norm(); return l>.000001f?*this*(1/l):Pt{0,-1,0}; }
    Pt turn(float sine,float cosine) const { return {x*cosine+z*sine,y,z*cosine-x*sine}; }
};
struct Bend {
    Pt axis{};
    float inverse=0;
    Bend()=default;
    Bend(Pt a,Pt b) {
        axis=a.cross(b);
        inverse=1/std::max(.15f,1+a.dot(b));
    }
    Pt apply(Pt v) const {
        auto dv=axis.cross(v);
        return v+dv+axis.cross(dv)*inverse;
    }
};
struct Ribbon {
    static constexpr int rows=23;
    using Chain=std::array<Pt,rows>;
    Chain bind{},direction{},speed{};
    int base=-1;
    // Keep length exactly equal to the posed spline, even under a strong
    // impulse. Slower response along the free end carries a wave to the tip.
    void move(Chain& spine,float sine,float cosine,Pt travel,float dt,float time,
              int ribbon,float gust,bool reset) {
        Pt last=spine.front();
        float windSign=ribbon?1.f:-1.f;
        for(int i=1;i<rows;++i) {
            float t=float(i)/(rows-1);
            Pt rest=spine[i]-last;
            last=spine[i];
            Pt axis=rest.normal().turn(sine,cosine);
            float a=time*2.83f-t*4.2f+.576f*ribbon;
            float wave=.407f*std::sin(a)+.21f*std::sin(a*1.76f+.17f)+.293f*std::sin(.451f*a);
            Pt wind={.88f+.51f*wave,.246f+wave*.638f,-.163f+wave*.195f};
            Pt split=Pt{windSign*.34f,.02f,-.19f}.turn(sine,cosine);
            Pt force=wind*gust+split-travel*.119f;
            float push=force.norm();
            if(push>1.49f) force=force*(1.49f/push);
            Pt goal=(axis+force*(t*(1.33f-.29f*t))).normal();
            auto& d=direction[i];
            auto& v=speed[i];
            if(reset) { d=goal; v={}; }
            // Semi-implicit integration with a bounded step during hitches.
            float hz=40.f-27.f*t;
            int substeps=std::max(1,int(std::ceil(dt*144.f)));
            float h=dt/substeps;
            for(int j=0;j<substeps && h>0;++j) {
                v=(v+(goal-d)*(h*hz*hz))*(1/(1+1.57f*hz*h));
                d=(d+v*h).normal();
                v=v-d*d.dot(v);
            }
            float flip=std::max(0.f,.122f-d.dot(axis));
            if(flip>0) { d=(d+axis*(flip+.036f)).normal(); v=v*.64f; }
            spine[i]=spine[i-1]+d.turn(-sine,cosine)*rest.norm();
        }
    }
};
} // namespace wild::motion
