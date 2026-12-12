#include "Landscape.h"

namespace wild::gfx {
namespace {
float salt(int x,int y) {
    uint32_t h=0x9e3779b9u*unsigned(x)+0x8538e8d9u*unsigned(y);
    h^=h>>16; h*=0x846ca68bu; h^=h>>15;
    return (h&0xffff)*(1.f/65535);
}
float cubic(float f) { return f*f*(3-2*f); }
float mixf(float a,float b,float t) { return a+(b-a)*t; }
}
float fieldNoise(float x,float y) {
    int a=int(std::floor(x)),b=int(std::floor(y));
    float u=cubic(x-a),v=cubic(y-b);
    return mixf(mixf(salt(a,b),salt(a+1,b),u),mixf(salt(a,b+1),salt(a+1,b+1),u),v);
}
float pathDistance(float x,float z) {
    // Three old roads lead out to the shrines. Their wandering edges are also
    // sampled by the vegetation generator, leaving irregular trodden paths.
    float d=std::sqrt(x*x+z*z);
    float split=z<0?std::abs(std::abs(x)+z+.64f*std::sin(.56f*d))*.7071f:std::abs(x-.52f*std::sin(.48f*d));
    float arc=std::abs(d-32+1.6f*std::sin(x*.26f+z*.13f));
    float alt=std::abs(z+3.1f*std::sin(.35f*x)-2.5f)*.85f+std::max(0.f,d-15.f)*.4f;
    float base=std::min({split+std::max(0.f,d-27)*.35f,arc+.26f,alt+.54f});
    return base+.59f*(fieldNoise(x*.69f,z*.69f)-.5f)+.28f*(fieldNoise(x*2.7f,z*2.7f)-.5f);
}
float elevation(float x,float z) {
    float d=std::sqrt(x*x+z*z);
    if(d<46) return float(ground({x,z}));
    float h=float(ground({x*46/d,z*46/d}));
    float rim=std::min(5.f,(d-46)*.28f);
    return h+rim*(.12f+fieldNoise(x*.078f,z*.078f)*1.48f)+.54f*std::sin((d-46)*.21f);
}
float meadowDensity(float x,float z) {
    float d=std::sqrt(x*x+z*z);
    float plaza=clamp((d-5.86f)*1.63f+(fieldNoise(x*1.1f,z*1.1f)-.5f)*1.24f);
    float road=clamp((pathDistance(x,z)-.48f)*1.18f);
    return plaza*cubic(road);
}
void groundMesh(Sculpt& s) {
    constexpr int n=320;
    for(int z=0;z<=n;++z) for(int x=0;x<=n;++x) {
        float a=(x-n/2)*.4f,b=(z-n/2)*.4f;
        float y=elevation(a,b);
        F3 normal=unit({elevation(a-.25f,b)-elevation(a+.25f,b),.5f,elevation(a,b-.25f)-elevation(a,b+.25f)});
        float path=pathDistance(a,b);
        float green=fieldNoise(a*.15f,b*.15f)*.71f+fieldNoise(a*.49f,b*.49f)*.29f;
        auto i=s.put({a,y,b},normal,0xffffff,Earth,{path,green});
        if(x && z) { s.tri(i-n-2,i-n-1,i-1); s.tri(i,i-n-1,i-1); }
    }
}
void ancientMark(Sculpt& s,F3 p,F3 x,F3 y,uint32_t rgb,uint32_t mat,int motif) {
    auto line=[&](float a,float b,float c,float d,float w=.052f) {
        F3 q=p+x*a+y*b,r=p+x*c+y*d;
        F3 off=unit(cross(cross(x,y),q-r))*w*std::min(length(x),length(y));
        s.panel(q-off,q+off,r+off,r-off,rgb,mat,cross(y,x));
    };
    switch(motif%5) {
    case 0:
        line(-.5f,.42f,0,.42f); line(0,.46f,0,-.42f); line(0,0,.46f,0); line(.46f,0,.46f,-.41f); break;
    case 1:
        line(-.46f,0,-.15f,.41f); line(-.15f,.41f,.15f,0); line(.15f,0,-.15f,-.41f);
        line(-.15f,-.41f,-.46f,0); line(.13f,0,.45f,0); line(.45f,-.36f,.45f,.39f); break;
    case 2:
        line(-.47f,.4f,.02f,.4f); line(.02f,.4f,.02f,.02f); line(-.3f,.02f,.45f,.02f);
        line(-.3f,.02f,-.3f,-.43f); line(-.3f,-.43f,.15f,-.43f); break;
    case 3:
        line(-.4f,.36f,-.4f,-.32f); line(-.4f,.36f,.4f,-.32f); line(.4f,-.32f,.4f,.36f);
        line(-.35f,-.36f,.03f,-.36f); break;
    default:
        line(-.5f,0,.5f,0); line(0,0,.32f,.38f); line(.32f,.38f,0,.38f);
        line(0,-.03f,-.32f,-.41f); line(-.32f,-.41f,0,-.41f); break;
    }
}
static void slab(Sculpt& s,float r,float R,float a,float b,float top,int n,uint32_t rgb,Dice& dice) {
    // Each flagstone owns its joints and hand-chipped bevel. Small wedges on
    // the outer ring let tiny plants and grass grow into the fractures.
    float bevel=dice(.016f,.038f);
    std::vector<F3> edge;
    for(int i=0;i<=n;++i) {
        float angle=mixf(a,b,float(i)/n);
        float notch=dice(0,.018f)+(dice()<.08f?dice(0,.085f):0);
        edge.push_back(radial(angle,R-notch));
    }
    for(int i=n;i>=0;--i) {
        float angle=mixf(a,b,float(i)/n);
        edge.push_back(radial(angle,r+dice(0,.018f)));
    }
    F3 center=radial((a+b)*.5f,(r+R)*.5f)+up*top;
    for(size_t i=0;i<edge.size();++i) {
        F3 x=edge[i],z=edge[(i+1)%edge.size()];
        F3 h=x+up*(top-bevel),k=z+up*(top-bevel);
        F3 u=blend(x+up*top,center,.045f),v=blend(z+up*top,center,.045f);
        s.face(center,u,v,rgb,Paving);
        s.panel(u,v,k,h,tone(rgb,.91f),Paving,up);
        s.panel(x-up*.06f,z-up*.06f,k,h,tone(rgb,.65f),Stone,h-center);
    }
}
void plaza(Sculpt& s) {
    Dice d{0x9fe278};
    s.ring({},0,6.45f,-.02f,.006f,120,0x776a51,Stone);
    float cuts[]={1.72f,2.52f,3.54f,4.78f,6.45f};
    int steps[]={13,19,23,29};
    uint32_t pigments[]={0xb9ac89,0xc3b492,0xb3a683,0xcebd9a,0xbdb194,0xc5b99d,0xc7b68d};
    for(int row=0;row<4;++row) {
        float r=cuts[row],R=cuts[row+1],step=circle/steps[row];
        float offset=row*.51f,a=offset;
        for(int i=0;i<steps[row];++i) {
            float b=offset+step*(i+1+(i==steps[row]-1?0:d(-.08f,.08f)));
            float outer=R-(row==3?d(0,.25f):0);
            float h=d(.042f,.069f);
            auto color=pigments[d.choose(7)];
            if(d()<.21f) {
                float m=(a+b)*.5f;
                slab(s,r+.008f,outer-.008f,a+.002f,m-.001f,h,3,color,d);
                slab(s,r+.008f,outer-.008f,m+.001f,b-.002f,h*.88f,3,tone(color,.95f),d);
            } else slab(s,r+.009f,outer-.009f,a+.003f,b-.002f,h,5,color,d);
            a=b;
        }
    }
    // A bronze astronomical instrument inset into the first circle.
    s.ring({},0,1.71f,-.043f,.068f,112,0xa48d63,Relief);
    s.ring({},0,1.63f,.068f,.072f,112,0x566660,Relief);
    s.ring({},0,1.56f,.072f,.076f,112,0x7d8c77,Relief);
    s.ring({},1.02f,1.046f,.075f,.079f,112,0xddb465,Copper);
    s.ring({},1.135f,1.155f,.075f,.079f,112,0x374b40,Enamel);
    s.ring({},1.49f,1.515f,.075f,.078f,112,0xeac077,Copper);
    s.ring({},1.58f,1.596f,.072f,.075f,112,0x5ddfd8,Azure);
    s.ring({},.47f,.49f,.077f,.079f,80,0x56ecdb,Azure);
    s.ring({},.54f,.56f,.076f,.078f,80,0xb78a44,Copper);
    for(int i=0;i<32;++i) {
        float a=i*circle/32;
        F3 z=radial(a),x=side(z);
        if(i%8) ancientMark(s,z*1.316f+up*.081f,x*.187f,z*.246f,0x55ffef,Azure,i);
        else {
            auto c=up*.079f;
            s.face(c+z*.62f,c+z*1.48f-x*.094f,c+z*1.25f,0x48bac1,Azure);
            s.face(c+z*.62f,c+z*1.48f+x*.094f,c+z*1.25f,0x95faf3,Azure);
        }
        if(i%4==0) {
            auto c=up*.078f;
            auto p=c+z*(i%8?.89f:1.04f);
            s.face(p,c+z*.16f-x*.108f,c+z*.33f,0xd1ad65,Copper);
            s.face(p,c+z*.16f+x*.108f,c+z*.33f,0x6a6645,Relief);
        }
        for(int k=0;k<4;++k) {
            auto n=radial(a+k*circle/128);
            auto m=side(n);
            auto b=n*1.645f+up*.07f;
            s.panel(b-m*.007f,b+m*.007f,b+n*.044f+m*.007f,b+n*.044f-m*.007f,0x5c513b,Enamel);
        }
    }
    for(int i=0;i<99;++i) {
        float a=i*(circle/99)+d(-.009f,.009f);
        if(std::abs(std::sin(a*2))<.13f || d()<.28f) continue;
        F3 p=radial(a,d(6.39f,6.65f));
        s.box(p,{d(.105f,.215f),d(.049f,.144f),d(.095f,.165f)},tone(0x9c937d,d(.68f,1.16f)),Stone,a+d(-.09f,.09f));
        if(d()<.46f) s.rock(p+up*.09f,{.16f,.064f,.14f},6,3,0x798339,Lichen,d);
    }
}
} // namespace wild::gfx
