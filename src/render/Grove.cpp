#include "Landscape.h"

namespace wild::gfx {
namespace {
constexpr uint32_t leaves[]={0x6a913b,0x456f4e,0x698b47,0x779737,0xa7a839,0x496e53,0x668747};
void tuft(Sculpt& s,Dice& d,F3 center,F3 radii,uint32_t rgb,int detail,float wind) {
    // Layer lit clumps, ragged peripheral sprigs and overhanging two-sided
    // leaves. Each little group has its own sway and normal.
    const int steps=detail==2?10:7;
    s.rock(center,radii*.86f,steps,detail==2?6:4,tone(rgb,.91f),Crown,d,.264f,wind);
    int clusters=detail==2?21:detail?11:3;
    for(int k=0;k<clusters;++k) {
        float a=d.angle(),y=d(-.73f,.84f);
        F3 normal=radial(a,std::sqrt(1-y*y))+up*y;
        F3 root=center+normal*radii*.844f;
        F3 small=radii*d(.215f,.464f);
        uint32_t pigment=tone(rgb,d(.78f,1.18f)+y*.157f);
        s.rock(root,small,6,3,pigment,Crown,d,.36f,wind*1.1f);
        if(detail==0) continue;
        int count=detail==2?42:19;
        for(int leaf=0;leaf<count;++leaf) {
            F3 q=unit(normal+radial(d.angle(),d(.55f,1.4f))+up*d(-.61f,.85f));
            F3 p=root+small*q*d(.83f,1.26f);
            F3 axis=(radial(d.angle())+up*d(-.8f,.55f))*d(.057f,.138f);
            F3 across=side(axis)*d(.264f,.561f)+up*d(-.038f,.038f);
            F3 n=unit(q*.72f+up*.8f+radial(d.angle(),.29f));
            float motion=d(.76f,1.36f)*wind;
            auto color=tone(pigment,d(.69f,1.29f)+n.y*.18f);
            auto it=s.put(p-axis,n,tone(color,.84f),Crown,{motion,.21f});
            s.put(p+across-axis*.32f,n,color,Crown,{motion,.38f});
            s.put(p+axis*.46f+across*.85f,n,color,Crown,{motion,.72f});
            s.put(p+axis,n,tone(color,1.13f),Crown,{motion*1.15f,1});
            s.put(p-across,n,color,Crown,{motion,.5f});
            s.tri(it,it+1,it+2); s.tri(it,it+2,it+4); s.tri(it+2,it+3,it+4);
        }
    }
}
void oak(Sculpt& s,Dice& d,F3 pos,float scale,uint32_t base,int detail,float lean=0) {
    auto bark=tone(0x5c4334,d(.79f,1.22f));
    auto o=pos-up*.21f;
    F3 a=o+(radial(d.angle(),.17f)+up*1.75f)*scale;
    F3 b=a+(F3{lean*.6f,1.29f,d(-.19f,.17f)})*scale;
    s.pole(o,a,.37f*scale,.21f*scale,8,bark,Bark);
    s.pole(a,b,.235f*scale,.143f*scale,7,bark,Bark);
    if(detail>0) for(int j=0;j<7;++j) {
        auto outward=radial(d.angle());
        auto r=o+outward*d(.6f,1.69f)*scale;
        r.y=elevation(r.x,r.z)-.031f;
        s.pole(o+up*d(.22f,.84f)*scale,r,.22f*scale,.027f*scale,6,bark,Bark);
    }
    int arms=detail==2?9:detail==1?7:4;
    float phase=d.angle();
    for(int i=0;i<arms;++i) {
        auto dir=radial(phase+i*2.39f);
        float level=float(i)/arms,h=1.27f+level*1.74f;
        auto r=blend(a,b,level);
        auto m=r+(dir*d(.48f,1.07f)+up*d(.42f,1.02f)+right*lean*.36f)*scale;
        auto tip=a+(dir*d(1.33f,2.1f)*(1-.5f*level)+up*h+right*lean)*scale;
        s.pole(r,m,d(.102f,.179f)*scale,.09f*scale,6,bark,Bark);
        s.pole(m,tip,.11f*scale,.033f*scale,6,bark,Bark);
        float span=d(.891f,1.532f)*scale;
        F3 size={span,span*d(.364f,.68f),span*d(.78f,1.28f)};
        if(detail>0) {
            F3 sideTip=blend(m,tip,.61f)+side(dir)*(.78f*scale)+up*.235f;
            s.pole(m,sideTip,.068f*scale,.036f*scale,5,bark,Bark);
            tuft(s,d,sideTip,size*.54f,tone(base,.85f+level*.24f),detail-1,.078f);
        }
        tuft(s,d,tip,size,tone(base,d(.72f,.98f)+level*.31f),detail,.11f);
    }
}
// Each whorl has a drooping midrib with feathered side shoots. Keep the
// wind weight at the trunk near zero to avoid gaps between swaying layers.
void bough(Sculpt& s,Dice& d,F3 base,F3 end,float span,float lift,uint32_t color,int detail) {
    F3 along=unit(end-base);
    F3 across=unit(side(along));
    F3 normal=unit(up+along*.53f);
    F3 elbow=blend(base,end,.69f)-up*(span*.13f);
    auto frond=[&](F3 a,F3 b,F3 side,float root,float tip,uint32_t hue) {
        auto n=unit(normal+side*.31f);
        F3 rib=blend(a,b,.537f)+up*span*.072f;
        float middle=.5f*(root+tip);
        auto k=s.put(a,n,tone(hue,.494f),Crown,{root,.08f});
        s.put(rib+side,n,tone(hue,.807f),Crown,{middle,.38f});
        s.put(rib+up*span*.066f,n,tone(hue,1.083f),Crown,{middle,.714f});
        s.put(rib-side,n,tone(hue,.873f),Crown,{middle,.43f});
        s.put(b,unit(n+up*.36f),tone(hue,1.249f),Crown,{tip,.968f});
        s.tri(k,k+1,k+2); s.tri(k,k+2,k+3);
        s.tri(k+1,k+4,k+2); s.tri(k+2,k+4,k+3);
    };
    float flex=.064f+lift*.106f;
    frond(base,elbow,across*span*.286f,.007f,flex*.63f,tone(color,.861f));
    frond(blend(base,elbow,.51f),end,across*span*.233f,.031f,flex,color);
    if(!detail) return;
    for(int k=0;k<4;++k) {
        float t=.26f+.149f*k;
        F3 start=blend(base,elbow,t*1.22f);
        for(float sign:{-1.f,1.f}) {
            F3 q=blend(start,end,.427f)+across*sign*span*d(.238f,.449f)*(1.27f-t)+up*d(-.163f,.103f)*span;
            F3 dir=unit(side(q-start));
            frond(start,q,dir*span*(.16f-.075f*t),flex*t*.7f,flex,tone(color,d(.783f,1.22f)));
            if(k!=3) {
                F3 root=blend(start,q,.49f);
                F3 bud=q+along*(span*.141f)+dir*(sign*span*.056f)+up*(span*d(-.17f,.066f));
                frond(root,bud,dir*(span*.064f),flex*.71f,flex*1.27f,tone(color,d(.904f,1.26f)));
            }
        }
    }
}
void pine(Sculpt& s,Dice& d,F3 p,float height,int detail) {
    auto bark=0x5c4232u;
    auto crown=tone(0x447863,d(.78f,1.14f));
    auto top=p+up*height;
    s.pole(p-up*.38f,top,.033f*height,.007f*height,6,bark,Bark);
    int layers=detail?9:5;
    Dice needles{d.state^0xba71811};
    for(int i=0;i<layers;++i) {
        float f=i/float(layers),span=height*(.186f-.135f*f);
        auto o=p+up*height*(.26f+.678f*f);
        float phase=d.angle();
        auto hue=tone(crown,.816f+.459f*f);
        int spokes=detail?9:4;
        for(int k=0;k<spokes;++k) {
            F3 z=radial(phase+k*circle/spokes+needles(-.126f,.126f));
            auto q=o+z*span*d(.76f,1.33f)-up*span*d(.096f,.411f);
            auto ink=tone(hue,d(.848f,1.137f));
            bough(s,needles,o+up*(span*.32f),q,span,f,ink,detail);
        }
        auto inner=F3{span*.747f,span*(detail?.84f:1.034f),span*.746f};
        s.rock(o+up*(span*.259f),inner,7,4,tone(hue,.768f),Crown,needles,.296f,.013f+f*.092f);
    }
    // The thin leader bends with the upper fans and tapers to a point.
    for(int k=0;k<23;++k) {
        float t=k/23.f;
        float reach=height*(.057f-.049f*t);
        F3 start=top-up*(height*(.077f-.091f*t));
        F3 tip=start+radial(k*2.39f,reach*needles(.6f,1.18f))-up*(reach*.36f);
        bough(s,needles,start+up*reach*.613f,tip,reach,1,tone(crown,1.04f+.21f*t),0);
    }
}
void fence(Sculpt& s,Dice& d,F3 center,float angle,int posts) {
    F3 last{};
    for(int i=0;i<posts;++i) {
        auto p=center+side(radial(angle))*(i*1.97f);
        p.y=elevation(p.x,p.z);
        F3 lean=radial(d.angle(),d(0,.26f));
        auto top=p+up*d(.84f,1.15f)+lean;
        uint32_t log=tone(0x805133,d(.69f,1.19f));
        s.pole(p-up*.18f,top,.098f,.083f,6,log,Wood);
        s.pole(top,top+up*.096f,.083f,.043f,6,0xc99564,Wood);
        for(int j=0;j<3;++j) s.pole(top-up*(.162f+j*.042f),top-up*(.133f+j*.042f),.103f,.103f,7,0xb89c6c,Wood);
        if(i>0) {
            auto a=last-up*.22f;
            auto b=top-up*.22f;
            s.pole(a,b,.071f,.077f,6,log,Wood,d.angle());
            if(i%4!=3) s.pole(a-up*.411f,b-up*d(.29f,.58f),.05f,.057f,6,log,Wood,d.angle());
        }
        last=top;
    }
}
}
void treeLine(Sculpt& s) {
    Dice d{0x19e2ba};
    for(int i=0;i<186;++i) {
        float a=d.angle(),r=d(49.5f,73.f);
        auto p=radial(a,r);
        p.y=elevation(p.x,p.z);
        float scale=p.z<0 && std::abs(p.x/p.z+.06f)<.26f?.45f:1;
        if(i%3==0) pine(s,d,p,d(4.53f,10.32f)*scale,0);
        else oak(s,d,p,d(.76f,1.74f)*scale,leaves[d.choose(7)],0);
    }
    for(int i=0;i<36;++i) {
        float a=i*circle/36+d(-.054f,.054f),r=d(28,45);
        F3 p=radial(a,r);
        if(p.z<0 && p.x/p.z<.15f && p.x/p.z>-.24f) continue;
        p.y=elevation(p.x,p.z);
        if(i%4==0) pine(s,d,p,d(5.35f,8.52f),1);
        else oak(s,d,p,d(.6f,1.27f),leaves[d.choose(7)],1);
    }
    auto plant=[&](float x,float z,float h,uint32_t rgb,int detail,float lean) {
        oak(s,d,{x,elevation(x,z),z},h,rgb,detail,lean);
    };
    plant(-6.3f,-13.1f,1.18f,0x759d34,2,1.24f);
    plant(-2.95f,-17.35f,.71f,0xc0962e,1,-1.23f);
    plant(16.25f,-12.6f,1.19f,0xa7a535,2,-.89f);
    plant(9.86f,-6.61f,1.18f,0x8bb448,2,-1.23f);
    plant(2.06f,-32.84f,.49f,0x407647,1,.41f);
    plant(14.55f,-28.3f,.93f,0x957f2c,1,.85f);
    for(auto p:{F3{-11,0,-12},F3{-4,0,-23},F3{15,0,-19},F3{14,0,-17}})
        pine(s,d,p,d(4.85f,7.6f),1);
    fence(s,d,{-8.3f,0,-9.6f},.23f,5);
    fence(s,d,{5.1f,0,-9.85f},-.24f,6);
    fence(s,d,{-.58f,0,-23.9f},.39f,5);
    for(int i=0;i<73;++i) {
        float a=d.angle();
        F3 p=radial(a,d(11.f,39.f));
        p.y=elevation(p.x,p.z)-.14f;
        s.rock(p,{d(.41f,1.13f),d(.44f,1.26f),d(.36f,.91f)},7,4,tone(0x7d8773,d(.54f,1.34f)),Stone,d,.4f);
    }
}

// Preserve the combat collision map. Low ruins, rocks and wayside fences
// are decorative. Taller tree crowns open up in front of the player in
// stonePS. Groups are culled separately for the eye and the shadow maps.
void Landscape::grow() {
    Sculpt s;
    Dice d{0x361b77};
    s.vertices.reserve(640000);
    s.indices.reserve(1850000);
    uint32_t first=0;
    auto end=[&](F3 p,float r,int kind) {
        if(first==s.count()) return;
        clusters.push_back({first,s.count()-first,p,r,kind,0});
        first=s.count();
    };
    auto floor=[](F3 q,float offset=0.f) { q.y=elevation(q.x,q.z)+offset; return q; };
    auto stone=[&](F3 q,float h) {
        F3 p=floor(q,-.101f*h);
        auto rock=tone(d()<.61f?0x777e70:0x9b947e,d(.72f,1.08f));
        F3 span={h*d(.73f,1.61f),h*d(.55f,1.04f),h*d(.82f,1.24f)};
        s.rock(p,span,7,4,rock,Slate,d,.44f);
        if(h>.35f && d()<.88f) {
            F3 cap=p+up*(span.y*.714f)+radial(d.angle(),h*.192f);
            s.rock(cap,span*F3{.863f,.39f,.781f},7,4,tone(0x697f32,d(.89f,1.31f)),Lichen,d,.36f);
            for(int i=0;i<5;++i){
                auto a=cap+radial(d.angle(),h*d(.41f,.84f));
                s.rock(a,{h*.19f,h*.238f,h*.251f},5,3,tone(0x718639,d(.85f,1.29f)),Lichen,d,.332f);
            }
        }
    };
    auto understory=[&](F3 p,int count,float scale) {
        for(int i=0;i<count;++i) {
            auto a=radial(d.angle());
            float r=d(.49f,1.63f)*scale;
            auto q=floor(p+a*r,-.057f);
            if(i%3==0) stone(q,scale*d(.274f,.79f));
            else wildPlants(s,d,q,scale*d(.61f,1.42f),i%3==1?7:6);
        }
    };
    auto plant=[&](F3 pos,float scale,uint32_t tint,bool fir=false) {
        auto p=floor(pos);
        if(fir) pine(s,d,p,scale*6.37f,1);
        else oak(s,d,p,scale,tint,1,d(-.977f,.977f));
        end(p+up*(2.61f*scale),scale*5.33f,5);
        understory(p,9,scale);
        end(p,3.54f*scale,3);
    };
    // Golden oaks overhang the old roads. Leave three clear views toward
    // the charging shrines, recognizable from either direction.
    plant({-10.74f,0,-1.91f},1.216f,0x809c39);
    plant({11.14f,0,-5.22f},1.169f,0x56874a);
    plant({-10.1f,0,14.33f},.84f,0xabb142);
    plant({8.65f,0,15.57f},.83f,0x739741);
    plant({-22.58f,0,-18.54f},1.064f,0x8e9b46);
    plant({-11.19f,0,-21.65f},.794f,0x658543);
    plant({-7.44f,0,-21.21f},1.101f,0x739348,true);
    plant({-20.79f,0,-25.72f},.934f,0x588462,true);
    plant({12.56f,0,-22.48f},1.023f,0x9d8c3d);
    plant({19.8f,0,-19.35f},.893f,0x558439);
    plant({22.52f,0,-14.5f},.75f,0x5c7359,true);
    plant({-5.837f,0,20.064f},.97f,0x98a435);
    plant({5.43f,0,23.931f},1.184f,0x6a9c59);
    plant({20.257f,0,7.88f},1.23f,0x7d9c39);
    plant({7.95f,0,6.976f},.864f,0x86a147);
    plant({-20.677f,0,4.573f},1.151f,0x547346);
    for(int i=0;i<26;++i) {
        float a=i*circle/26+d(-.09f,.09f);
        auto p=radial(a,d(26.87f,43.58f));
        if(pathDistance(p.x,p.z)<1.9f) continue;
        plant(p,d(.628f,1.16f),leaves[d.choose(7)],i%4==1);
    }
    for(int i=0;i<73;++i) {
        float a=i*circle/73+d(-.024f,.024f);
        auto p=floor(radial(a,d(46.78f,52.74f)));
        if(i%3) pine(s,d,p,d(4.76f,8.15f),0);
        else oak(s,d,p,d(.94f,1.615f),leaves[d.choose(7)],0);
        stone(p,d(.85f,1.73f));
        end(p+up*2.7f,6.83f,3);
    }
    auto rail=[&](float x,float z,float a,int posts) {
        auto origin=floor({x,0,z});
        fence(s,d,origin,a,posts);
        F3 along=side(radial(a));
        for(int j=0;j<posts;++j) {
            auto p=floor(origin+along*(1.97f*j));
            if(j%2) understory(p,4,.79f);
            if(j==posts-1 || !j) stone(p+radial(d.angle(),.53f),d(.267f,.57f));
        }
        end(origin+along*((posts-1)*.985f),1.96f+posts,3);
    };
    rail(-12.2f,-2.61f,.48f,4);
    rail(6.7f,-3.66f,.29f,4);
    rail(-11.82f,8.56f,.041f,3);
    rail(-22.18f,-9.41f,-.21f,3);
    rail(-11.39f,-20.603f,.49f,4);
    rail(-22.86f,-21.15f,-.16f,4);
    rail(18.43f,-21.74f,-.64f,4);
    rail(7.31f,4.75f,.186f,3);
    rail(16.03f,5.43f,-.32f,3);
    rail(3.43f,24.14f,.104f,5);
    rail(-8.14f,19.02f,.86f,4);
    for(int i=0;i<13;++i) {
        float a=circle*i/13+.31f;
        F3 p=radial(a,d(34.85f,42.96f));
        rail(p.x,p.z,a+d(-.38f,.38f),d.choose(3)+3);
    }

    // Lower broken foundations at the path edges. Stone age and plant
    // clusters vary independently of the seed used by the simulation.
    for(int i=0;i<36;++i) {
        float a=circle*i/36+.41f;
        F3 p=radial(a,i<8?d(8.7f,15.2f):d(18.86f,44.07f));
        if(pathDistance(p.x,p.z)<1.86f) continue;
        float angle=a+d(-.76f,.76f);
        F3 x=side(radial(angle));
        int stones=2+d.choose(4);
        for(int j=0;j<stones;++j) {
            F3 q=floor(p+x*(1.106f*j));
            float h=d(.137f,.307f);
            float w=d(.448f,.572f);
            auto ink=tone(0x958a72,d(.81f,1.176f));
            s.box(q+up*.067f,{w,h,.354f},ink,Stone,angle+d(-.096f,.096f));
            if(d()<.526f) s.box(q+up*(h+.147f),{.463f,.116f,.33f},tone(ink,.959f),Stone,angle+d(-.16f,.16f));
            for(int k=0;k<6;++k) {
                auto r=q+radial(d.angle(),d(.165f,.526f))+up*(h+.074f);
                s.rock(r,{.207f,.138f,.165f},5,3,tone(0x79934e,d(.73f,1.293f)),Lichen,d,.291f);
            }
            if(j==0 || d()<.36f) understory(q,5,.88f);
        }
        end(floor(p+x*(.551f*stones)),.69f*stones+1.83f,3);
    }
    for(int i=0;i<124;++i) {
        auto p=floor(radial(d.angle(),d(7.5f,45.24f)));
        if(pathDistance(p.x,p.z)<1.57f) continue;
        understory(p,7,d(.65f,1.01f));
        end(p,3.55f,4);
    }
    for(int j=-5;j<5;++j) for(int i=-5;i<5;++i) {
        F3 center={i*10.f+5,0,j*10.f+5};
        if(length(center)>54) continue;
        for(int k=0;k<81;++k) {
            F3 p=floor(center+F3{d(-5,5),0,d(-5,5)});
            float r=length(p);
            if(r<6.12f || pathDistance(p.x,p.z)>d(.428f,1.648f)) continue;
            float b=d(.049f,.188f);
            bool large=k%4==0;
            uint32_t base=large?0x777d78:k%3==0?0xc1ac8a:0xaa9370;
            for(int m=0,n=d.choose(3)+3;m<n;++m) {
                auto q=floor(p+radial(d.angle(),d(.054f,.397f)),.007f);
                float size=m?b*d(.129f,.702f):b;
                s.rock(q,{size,size*d(.213f,.453f),size*d(.491f,.921f)},5,3,tone(base,d(.65f,1.329f)),Slate,d,.53f);
            }
        }
        end(floor(center),7.8f,4);
    }
    log("Woodland %zu clusters, %zu vertices",clusters.size(),s.vertices.size());
    woodland.upload(s);
}
} // namespace wild::gfx
