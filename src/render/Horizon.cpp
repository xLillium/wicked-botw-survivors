#include "Landscape.h"
namespace wild::gfx {
namespace {
F3 compass(float bearing,float radius) { return {std::sin(bearing)*radius,0,-std::cos(bearing)*radius}; }
float line(float a,float k) { return fieldNoise(std::sin(a)*k+21.74f,std::cos(a)*k-11.65f); }
void ridge(Sculpt& s,int ring,Dice& d) {
    constexpr int n=240;
    constexpr int shelves=7;
    const float radius[]={195,132,81};
    const uint32_t colors[]={0x516888,0x435f72,0x3f7268};
    float radius0=radius[ring],thickness=ring==0?76.f:ring==1?49.f:25.f;
    F3 prev[shelves+1]{},first[shelves+1]{};
    auto pigment=colors[ring];
    for(int k=0;k<=n;++k) {
        float a=circle*k/n;
        float b=a+ring*3.1f;
        float spiky=std::pow(line(b,9),1.85f);
        float h=radius0*(.036f+line(b,2)*.07f+.123f*spiky+.035f*line(b,24)+d(-.011f,.011f));
        if(!ring) h*=1.24f;
        if(ring==2) h*=.82f;
        if(std::cos(a)>.85f) {
            // A valley opens beyond the hilltop citadel.
            float t=std::exp(-std::pow((std::sin(a)-.13f)*8,2.f));
            h*=1-t*(ring?.68f:.4f);
        }
        F3 next[shelves+1];
        for(int j=0;j<=shelves;++j) {
            float u=float(j)/shelves;
            float radius1=radius0-(1-u)*thickness+line(b,5)*11+d(-1.5f,1.5f);
            float y=h*std::pow(u,1.25f)-3*(1-u)+d(-.8f,.8f);
            if(j==0) y=-7;
            F3 q=compass(a+(j%2?.006f:0),radius1)+up*y;
            if(k==0) first[j]=q;
            if(k==n) q=first[j];
            next[j]=q;
            if(k && j) {
                F3 out=-compass(a,1)+up*.57f;
                bool snow=ring==0 && y>radius0*.185f+d(-3,4);
                auto c=snow?0xeedcd9:tone(pigment,(.69f+.45f*u)*d(.87f,1.12f));
                s.face(prev[j-1],prev[j],q,c,Cliff,out);
                s.face(prev[j-1],next[j-1],q,tone(c,d(.91f,1.04f)),Cliff,out);
            }
        }
        std::copy(next,next+shelves+1,prev);
    }
}
// A broken alpine skyline wraps all the way around the hero. Ridges
// descend at an angle from the peaks so the snow falls in long ravines.
void highlands(Sculpt& s) {
    constexpr int n=724,steps=15;
    struct Peak { float bearing,slope,width; };
    // Two saddles frame the castle spires and the rising sun.
    constexpr Peak peaks[]={{-.445f,.184f,.134f},{-.197f,.263f,.119f},{-.108f,.178f,.074f},
        {-.031f,.139f,.083f},{.013f,.18f,.091f},{.052f,.212f,.086f},{.084f,.166f,.035f},{.156f,.094f,.13f},
        {.272f,.156f,.072f},{.306f,.13f,.07f},{.483f,.18f,.082f},
        {.576f,.291f,.172f},{.681f,.224f,.083f},{.853f,.295f,.174f},{.94f,.204f,.106f}};
    F3 prev[steps+1]{},first[steps+1]{};
    Dice d{0x5627ab};
    for(int k=0;k<=n;++k) {
        float a=circle*k/n;
        float bearing=a>circle*.5f?a-circle:a;
        float slope=.064f+line(a,3)*.116f+.136f*std::pow(line(a,13),2.1f);
        if(bearing>-.554f && bearing<1.064f) {
            slope=.072f;
            for(auto& peak:peaks) {
                float t=std::abs(peak.bearing-bearing)/peak.width;
                slope=std::max(slope,.063f+(peak.slope-.063f)*std::max(0.f,1-t));
            }
        }
        slope+=.063f*(line(a,31)-.47f)+.037f*(line(a,74)-.47f)+d(-.007f,.007f);
        float rad=251+19.7f*line(a,6)+7.7f*line(a,24);
        float crag=line(a,57)-.42f;
        F3 next[steps+1];
        for(int j=0;j<=steps;++j) {
            float t=1-j/float(steps);
            float run=(.37f-.12f*crag)*t;
            float radius=rad*(1-run)+d(-1.61f,1.61f);
            float height=slope*rad*(1-std::pow(t,1.13f))+(1.87f+4.1f*t)*crag+d(-1.37f,1.32f);
            float twist=.043f*t*std::sin(a*23.4f)+.017f*t+.005f*(j%2);
            F3 q=compass(a+twist,radius)+up*height;
            if(k==0) first[j]=q;
            if(k==n) q=first[j];
            next[j]=q;
            if(k && j) {
                F3 out=-compass(a,1)+up*.76f;
                auto pigment=tone(0x687497,d(.84f,1.13f)+.18f*crag);
                s.face(prev[j-1],prev[j],q,pigment,Alpine,out);
                s.face(prev[j-1],next[j-1],q,tone(pigment,d(.8f,1.08f)),Alpine,out);
            }
        }
        std::copy(next,next+steps+1,prev);
    }
}
void volcano(Sculpt& s,Dice& d) {
    F3 p={-6,0,-117};
    constexpr int cuts=32;
    F3 sides[7][cuts];
    float radii[]={31,22,17,13,9,5.5f,4.7f};
    float heights[]={0,5,7.9f,11.8f,15.2f,20.8f,22.4f};
    for(int k=0;k<cuts;++k) {
        float a=k*circle/cuts;
        float rim=d(-1,1);
        for(int i=0;i<7;++i) {
            float radius=radii[i]*d(.91f,1.11f);
            auto v=p+radial(a,radius);
            v.y=heights[i]+rim*(i<5?2.45f:1)+d(-.51f,.51f);
            sides[i][k]=v;
        }
    }
    for(int k=0;k<cuts;++k) {
        int next=(k+1)%cuts;
        for(int i=1;i<7;++i) {
            F3 a=sides[i-1][k],b=sides[i-1][next],c=sides[i][next],f=sides[i][k];
            auto rgb=tone(i==6?0xa35b45:0x5b4761,d(.9f,1.18f));
            s.face(a,b,c,rgb,Cliff,a-p);
            s.face(a,c,f,tone(rgb,d(.83f,1.18f)),Cliff,f-p);
            if(k%5==1 && i>=4) s.pole(a+up*.18f,f+up*.18f,.18f,.24f,4,0xff863a,Volcanic);
        }
    }
    s.pole(p+up*19,p+up*21.84f,4.4f,5.6f,12,0xff8826,Volcanic);
}
void pennant(Sculpt& s,F3 origin,float length,uint32_t hue) {
    constexpr int n=12;
    for(int k=0;k<=n;++k) {
        float t=k/float(n);
        F3 edge=origin+F3{length*t,-.28f*t,.32f*t};
        float width=length*(.23f-.123f*t);
        float notch=k>9?.49f*(k-9)/3:0;
        uint32_t i=s.put(edge,forward,0xffd186,Banner,{t,0});
        s.put(edge-up*width*.17f,forward,hue,Banner,{t,.16f});
        s.put(edge-up*width*.8f-right*notch,forward,tone(hue,.91f),Banner,{t,.8f});
        s.put(edge-up*width,forward,0xff9f4f,Banner,{t,1});
        if(k) for(unsigned j=i;j<i+3;++j) {
            s.tri(j-4,j,j+1); s.tri(j-4,j+1,j-3);
        }
    }
}
void spire(Sculpt& s,F3 p,float r,float h,Dice& d,bool banner=false) {
    auto stone=tone(0x747685,d(.85f,1.15f));
    auto roof=tone(0x333e59,d(.86f,1.26f));
    auto top=p+up*h;
    s.pole(p,top,1.04f*r,r,8,stone,Cliff);
    s.pole(top-up*r*.8f,top-up*.24f*r,.94f*r,1.32f*r,8,0x9b8a7a,Cliff);
    s.pole(top-up*.24f*r,top+up*.27f*r,1.3f*r,1.3f*r,8,stone,Cliff);
    float height=d(2.4f,4.52f)*r;
    s.pole(top+up*.25f*r,top+up*1.1f*r,1.58f*r,.83f*r,8,roof,Cliff);
    s.pole(top+up*r,top+up*height,.91f*r,.021f,8,roof,Cliff);
    for(int i=0;i<8;i+=2) {
        auto outward=radial(circle*i/8,r);
        auto o=top+outward-up*r;
        s.pole(o-up*2*r,o,.083f*r,.086f*r,4,0xc0ad8e,Cliff);
        s.pole(o-up*.79f*r+side(outward)*.31f,o+side(outward)*.31f,.09f*r,.075f*r,4,0xffc261,Hearth);
    }
    F3 tip=top+up*height;
    if(banner) {
        s.pole(tip-up*.1f,tip+up*1.6f,.054f,.034f,5,0xa37c4a,Cliff);
        pennant(s,tip+up*1.51f,2.77f+.46f*r,0xd73127);
        s.pole(tip+up*1.5f,tip+up*1.91f,.123f,.0f,5,0xffc87a,Hearth);
    }
}
// The western road crosses a gorge, climbing toward a hamlet at the
// citadel gates. The arcade is open on both sides.
void aqueduct(Sculpt& s,F3 hill) {
    Dice d{0x42c375};
    auto p=hill+F3{-31.6f,0,1.2f};
    F3 along=unit({1,.0f,.134f}),normal=-side(along);
    for(int i=0;i<8;++i) {
        auto pier=p+along*(i*3.47f);
        float y=7.65f+.263f*i;
        auto top=pier+up*y;
        s.pole(pier-up,top,1.047f,.43f,7,0x646c77,Cliff);
        s.pole(top-up*3.24f,top-up*2.83f,.573f,.686f,8,0x927c6a,Cliff);
        s.pole(top-up*.73f,top+up*.27f,.52f,.967f,7,0x9b8169,Cliff);
        auto rail=top+up*.62f;
        s.pole(rail-up*.69f,rail+up*.435f,.21f,.164f,5,0x68585b,Cliff);
        if(i%2==1) s.pole(rail+up*.39f,rail+up*.78f,.15f,.12f,5,0xffbf73,Hearth);
        if(i==7) continue;
        auto tangent=along*3.47f+up*.263f;
        s.box(top+tangent*.5f,{1.851f,.251f,.64f},0x8e8073,Cliff,-.135f);
        for(float sign:{-1.f,1.f}) s.pole(rail+normal*.57f*sign,rail+normal*.57f*sign+tangent,.087f,.114f,5,0xb99570,Cliff);
        auto curve=[&](int section) {
            float u=section/10.f;
            return top+tangent*(.5f-.5f*std::cos(u*3.141593f))+up*(2.93f*std::sin(u*3.141593f)-3.36f);
        };
        for(int j=0;j<10;++j) {
            F3 a=curve(j),b=curve(j+1);
            auto ink=tone(0x756672,d(.87f,1.15f));
            s.panel(a,b,b+up*.87f,a+up*.87f,ink,Cliff,forward);
            s.pole(a,b,.334f,.337f,5,tone(ink,1.073f),Cliff);
        }
    }
    for(int i=0;i<5;++i) {
        float x=d(-2.2f,3.8f);
        s.rock(p+right*x+up*1.68f,{d(3.2f,4.7f),d(4.29f,6.53f),5.41f},7,4,0x3c6563,Cliff,d);
    }
    spire(s,p+up*6.37f,.863f,4.39f,d,true);
    for(int j=0;j<17;++j) {
        auto q=p+F3{d(-6.3f,4.57f),d(3.4f,5.53f),d(1.8f,3.9f)};
        float r=d(.46f,1.f),h=d(1.61f,3.05f);
        s.pole(q-up*2,q+up*h,r,r,5,0xab876d,Cliff);
        s.pole(q+up*h,q+up*(h+1.35f),r*1.5f,0,5,tone(0x814343,d(.77f,1.31f)),Cliff);
        auto window=q+forward*r+up*(h-.78f);
        s.pole(window,window+up*.41f,.085f,.11f,4,0xffd488,Hearth);
    }
}
void foothills(Sculpt& s) {
    Dice d{0x71546c};
    for(int i=0;i<373;++i) {
        float a=d(-.87f,1.07f),r=d(58,72);
        auto root=compass(a,r);
        float floor=4+2.55f*line(a+.58f,7)+.77f*line(a*3,11);
        if(a>-.36f && a<.29f) floor*=.63f;
        float h=d(.8f,2.71f)+d(.87f,2.14f)*line(a,16);
        auto color=tone(0x285751,d(.74f,1.191f));
        s.rock(root+up*1.4f,{d(1.45f,4.36f),floor-1.42f,d(1.8f,5.1f)},6,3,color,Cliff,d,.242f);
        s.pole(root+up*(floor-.36f),root+up*(floor+h),h*d(.16f,.376f),0,5,color,Cliff);
        s.pole(root+up*(floor-.91f),root+up*(floor+h*.6f),h*d(.29f,.491f),.06f,6,tone(color,1.1f),Cliff);
    }
}
}
void mountains(Sculpt& s) {
    Dice d{0x19a42};
    highlands(s);
    foothills(s);
    for(int ring=0;ring<3;++ring) ridge(s,ring,d);
    volcano(s,d);
    for(int i=0;i<92;++i) {
        float a=(i+d())*circle/92;
        float r=d(56,83),e=d(3.2f,8.5f);
        auto p=compass(a,r); p.y=d(-1,3.8f);
        s.rock(p,{e*d(1,2),e,e*d(1,2)},8,4,tone(0x456956,d(.8f,1.22f)),Cliff,d,.31f);
    }
}
void castle(Sculpt& s) {
    Dice d{0x86c942};
    F3 hill={14.f,0,-88};
    for(int j=0;j<21;++j) {
        float a=d.angle(),r=d(0,9.5f);
        auto p=hill+radial(a,r);
        float h=10-r*.62f;
        s.rock(p+up*1.15f,{d(4.5f,7.44f),h+1.4f,d(5.5f,8.75f)},9,5,tone(0x496359,d(.81f,1.08f)),Cliff,d);
    }
    aqueduct(s,hill);
    F3 p=hill+up*7.7f;
    s.pole(p-up*2,p+up*2.7f,9,7,10,0x82766c,Cliff);
    for(int i=0;i<41;++i) {
        float a=i*circle/41;
        auto q=p+up*2.69f+radial(a,6.9f);
        s.box(q,{.329f,.496f,.41f},0x887d7a,Cliff,a);
        if(i%4==0) s.pole(q-up*2.36f+radial(a,.83f),q-up*.96f+radial(a,.51f),.11f,.125f,4,0xffb35d,Hearth);
    }
    for(int k=0;k<12;++k) {
        float a=k*circle/12;
        auto at=p+radial(a,6.65f);
        spire(s,at,d(.5f,1.f),d(3.6f,6.2f),d);
        if(k%4==0) spire(s,p+radial(a,4.25f),d(.82f,1.18f),d(6.6f,9.2f),d);
    }
    s.box(p+up*4.5f,{2.97f,4.33f,2.1f},0x9a8b7b,Cliff,.26f);
    spire(s,p+up*2,1.84f,12.55f,d,true);
    spire(s,p+F3{-2.4f,2.1f,0},1.06f,9.24f,d);
    spire(s,p+F3{2.56f,2.1f,1.15f},.84f,7.47f,d,true);
    // Broken causeway at the foot of the citadel.
    for(int i=0;i<8;++i) {
        auto foot=hill+F3{8.f+i*4.2f,0,3.f+.55f*i};
        auto cap=foot+up*(8.6f-.17f*i);
        s.pole(foot,cap,1,.61f,6,0x6a7774,Cliff);
        s.pole(cap-up*2.6f,cap, .64f,1.66f,6,0x766a66,Cliff);
        if(i!=3) s.box(cap+right*1.88f,{2.16f,.48f,1.26f},0x756958,Cliff,-.13f);
    }
}
} // namespace wild::gfx
