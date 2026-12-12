#include "Effects.h"

namespace wild::gfx {
void Effects::relic(const Shot& s,const View& v,Motes& m) {
    auto xz0=mix(s.last,s.pos,v.alpha);
    float y=float(s.lastY+(s.y-s.lastY)*v.alpha);
    F3 p=at(xz0,y),floor=at(xz0,.153f);
    float r=float(s.radius),a=float(s.yaw),life=float(s.fraction()),age=float(s.age);
    auto z=radial(a),x=side(z);
    float bright=std::min(1.f,std::min(life,1-life)*5.5f);
    switch(s.kind) {
    case Bolt::Slash: case Bolt::Spin: case Bolt::Tempest: {
        bool slash=s.kind==Bolt::Slash;
        float reach=float(s.reach),angle=float(s.heading);
        float sweep=slash?2.45f:circle;
        float sign=float(s.phase);
        float length=reach*(.68f+.32f*float(smooth(life*1.85)));
        auto base=at(xz0,.56f);
        float power=(slash?.92f:s.evolved?.64f:.79f)*bright*scale;
        float start=angle-sweep*.5f*sign;
        float trail=sweep*sign*(.26f+.74f*float(smooth(life*1.89)));
        auto inner=s.evolved?F3{.038f,1.411f,1.571f}:turquoise;
        arc(base,length,length*.137f,tint(inner,.41f*power),start,trail,1,.29f,.19f,52);
        arc(base,length+.043f,.137f,tint(snow,1.52f*power),start,trail,1,.29f,.19f,64);
        arc(base,length-.31f,.066f,tint(inner,.93f*power),start+.16f,trail*.86f,1,.29f,.31f,64);
        // Long, triangular brush taper at the leading edge. Keep the centre
        // open for the hero and the targets being hit.
        float phi=start+trail;
        auto edge=base+radial(phi,length)+up*(std::sin(phi)*.29f+.19f);
        for(int k=0;k<6;++k) {
            float u=(k+.5f)/6;
            lamp(base+radial(start+u*trail,length*.94f),1.93f,turquoise,power*.219f*u);
        }
        beam(edge,base+up*.16f,.106f,tint(turquoise,power*.94f),Streak,0);
        if(s.evolved) {
            // Four advancing wind fronts with bright edges and a veil
            // fading toward the protected centre of the cyclone.
            arc(base,length*.889f,length*.234f,tint(turquoise,.241f*power,.153f*power),start,trail,1,.29f,.22f,78);
            arc(base,length*.812f,.138f,tint(turquoise,.913f*power),start,trail*.946f,.73f,.29f,.26f,78);
            arc(base,length*.682f,.099f,tint(honey,.729f*power),start+.385f,trail*.694f,1,.49f,.81f,60);
            wheel(base+up*.125f,length*.768f,phi*.45f,12,honey,.77f*power);
            for(int j=0;j<4;++j) {
                float a0=phi+circle*j/4;
                auto q=base+radial(a0,length*.94f);
                spot(q,.528f,tint(honey,power),Star);
                arc(base,length*.89f,.196f,tint(honey,power*.841f),a0-1.11f,1.19f,.86f,.29f,.56f,27);
                arc(base,length*.726f,.455f,tint(inner,.402f*power,.08f),a0-.382f,1.12f,1,-.324f,.861f,17);
                F3 w=radial(a0),side0=side(w);
                tri(q-side0*.469f,q+w*.492f,q+side0*.769f,tint(honey,power*.851f,.37f));
            }
        }
        if(grains) m.burst(Flake::Spark,edge,turquoise,3,2.41f,.177f,.19f,.32f);
        break;
    }
    case Bolt::WindEdge:
        arc(p,r,.375f,tint(turquoise,.87f*bright),a-1.11f,2.22f,1,.12f);
        arc(p,r+.06f,.087f,tint(snow,1.4f*bright),a-1.21f,2.42f,1,.12f);
        if(grains) m.burst(Flake::Star,p,turquoise,2,1.86f,.49f,.11f,.29f);
        break;
    case Bolt::DashCut:
        for(int k:{-1,1}) beam(p+x*(1.12f*k),p-z*3.86f+x*(.48f*k),.37f,tint(turquoise,bright*.91f),Streak,0);
        break;
    case Bolt::Gust:
        for(int i=0;i<3;++i) arc(floor+up*(.16f+.33f*i),r*(.43f+.2f*i),.093f,tint(turquoise,bright*.61f),a+i*2.39f,3.8f,1,.17f,.54f);
        break;
    case Bolt::Boomerang: case Bolt::Chakram: {
        bool chakram=s.kind==Bolt::Chakram;
        float size=chakram?.72f:.54f;
        auto base=at(xz0,.96f+.12f*std::sin(a*.42f));
        auto blue=tint(turquoise,.74f,.68f);
        float yaw=length(F3{float(s.vel.x),0,float(s.vel.z)})>.1f?float(angle(s.vel)):a;
        beam(base,base-radial(yaw,1.38f),.225f,tint(honey,.54f),Streak,0);
        for(int j=0;j<(chakram?3:2);++j) {
            float phi=a+circle*j/(chakram?3:2);
            F3 z0=radial(phi),x0=side(z0);
            auto end=base+z0*size-x0*(size*.46f);
            tri(base-x0*.16f,base+x0*.13f,end,tint(honey,.85f,.81f));
            tri(base+z0*.13f,base+x0*.04f-z0*.033f,end,blue);
            arc(base,size*.81f,.133f,tint(honey,.94f),phi-.59f,1.98f,1);
        }
        if(chakram) {
            arc(base,size*.76f,.096f,tint(honey,1.26f,.55f));
            arc(base,size*.49f,.092f,blue);
            // Bronze outer teeth and a dark jade hub keep the chakram
            // recognizable even with the gentle flash option on.
            for(int k=0;k<8;++k) {
                F3 axis=radial(a+k*circle/8),tangent=side(axis);
                auto pivot=base+axis*(size*.75f);
                F3 tip=base+axis*size*1.1f+tangent*.168f;
                tri(pivot-tangent*.157f,pivot+tangent*.154f,tip,tint(honey,.63f,.91f));
                tri(pivot-tangent*.157f,pivot,tip,tint({.39f,.125f,.014f},.84f,.92f));
            }
            arc(base,size*.492f,.157f,tint({.028f,.213f,.187f},.856f,.836f));
            arc(base,size*.431f,.047f,tint(turquoise,.796f));
        }
        stone(base,.126f,.244f,turquoise,a);
        lamp(base,2.11f,honey,.264f);
        spot(base,size*1.44f,tint(honey,.42f));
        if(grains) m.add(Flake::Star,base,up*.55f,honey,.123f,.36f);
        break;
    }
    case Bolt::RuneTrail:
        disk(floor,r*.67f,tint(honey,bright*.36f),Sigil);
        break;
    case Bolt::Spirit: {
        float size=s.evolved?.31f:.235f;
        F3 col=s.evolved?F3{.44f,2.35f,1.56f}:F3{.12f,1.4f,2.53f};
        lamp(p,2.69f,col,s.evolved?.31f:.446f);
        spot(p,size*2.78f,tint(col,.26f));
        spot(p,size,tint(col,.66f,.96f),Marble);
        spot(p+up*.06f,size*1.363f,tint(snow,.414f),Star);
        if(s.evolved) {
            float t=time*2.4f+s.index;
            ellipse(p,facing*size*1.317f,vertical*size*1.317f,.041f,tint(honey,.81f,.284f),t,5.156f,34);
            ellipse(p,facing*size*1.619f,vertical*size*1.619f,.025f,tint(turquoise,.842f),-t,5.461f,36);
            wheel(p+up*.033f,size*2.163f,-t,6,honey,.847f);
            for(float q:{1.f,-1.f}) {
                auto a0=p+facing*q*.163f;
                auto wing=facing*q*(.432f+.055f*std::sin(time*8+s.index))+vertical*.289f;
                tri(a0,a0+vertical*.172f,a0+wing,tint(honey,.657f,.635f));
                tri(a0-vertical*.059f,a0+vertical*.07f,a0+wing*.88f-vertical*.114f,tint(turquoise,.75f,.685f));
                auto tip=p+vertical*q*size*1.54f;
                quad(tip+vertical*.108f,tip-facing*.063f,tip-vertical*.108f,tip+facing*.063f,
                    tint(honey,.92f,.681f),tint(snow,.758f));
            }
        }
        if(grains) m.add(Flake::Glint,p,{.17f,.36f,.15f},col,.164f,.39f);
        break;
    }
    case Bolt::Bomb: case Bolt::Spark: case Bolt::Fuse: case Bolt::Meteor: {
        bool meteor=s.kind==Bolt::Meteor;
        float size=meteor?.74f:s.kind==Bolt::Bomb?.363f:.156f;
        auto at0=at(s.target,.17f);
        float reach=float(s.reach);
        if(s.kind==Bolt::Bomb || meteor) {
            arc(at0,reach,.076f,tint(honey,.52f),age,5.86f,0,0,0,60,true);
            arc(at0,reach*(1-life),.079f,tint(coral,.62f),time,4.1f,1,0,0,51,true);
            disk(at0,reach,tint(coral,.125f,.042f),Quake);
        }
        lamp(p,meteor?6.28f:2.26f,{2.56f,.396f,.078f},scale*(meteor?1.17f:.312f));
        if(meteor) {
            wheel(at0+up*.087f,reach*.819f,a+time*.687f,10,coral,.516f*bright);
            F3 prior=p+F3{-.46f,5.37f,.16f};
            beam(p,prior,.98f,tint(coral,1.05f),Streak,0);
            beam(p,prior,.44f,tint(honey,1.52f),Streak,0);
            stone(p,.73f,.8f,{.493f,.076f,.023f},a+age*7);
            for(int j=0;j<5;++j) {
                float angle=time*7+circle*j/5;
                F3 edge=p+radial(angle,.652f);
                F3 tail=prior+radial(angle-.78f,.957f)-up*.8f;
                beam(edge,tail,.263f,tint(j%2?honey:coral,.833f),Streak,0);
                arc(p,.718f,.074f,tint(honey,.905f),angle,1.087f,.42f,.271f,.171f);
            }
        }
        if(s.kind==Bolt::Bomb) {
            // The dark vessel and its lit wick distinguish a friendly lob
            // from the red projectiles expelled by ancient machines.
            float tilt=.48f*std::sin(age*9.41f+a);
            F3 stem=vertical*std::cos(tilt)+facing*std::sin(tilt);
            F3 across=facing*std::cos(tilt)-vertical*std::sin(tilt);
            auto cap=p+stem*size;
            auto bend=cap+stem*.174f+across*.042f;
            auto ember=bend+across*.147f+stem*.037f;
            spot(p,size*2.06f,tint(honey,.32f));
            panel(cap,across*.155f,stem*.086f,tint(honey,.74f,1));
            beam(cap,bend,.046f,{.282f,.09f,.012f,1});
            beam(bend,ember,.045f,{.358f,.114f,.019f,1});
            panel(p,across*size,stem*size,{1,1,1,1},EmberShell);
            spot(ember,.159f,tint(honey,1.53f),Star);
            spot(ember,.423f,tint(coral,.77f));
            if(grains) {
                m.burst(Flake::Fire,ember,honey,2,1.89f,.038f,.143f,.265f);
                m.add(Flake::Smoke,ember,up*.86f,{.12f,.135f,.151f},.204f,.327f);
            }
            break;
        }
        spot(p,size*2.29f,tint(coral,.65f));
        spot(p,size,tint(coral,meteor?.569f:.94f,meteor?.465f:.99f),Marble);
        spot(p,.41f*size,tint(honey,1.15f),Star);
        if(grains) m.burst(Flake::Fire,p,honey,meteor?8:2,2.15f,size,.136f,.41f);
        break;
    }
    case Bolt::Crater:
        lamp(floor+up*.281f,r*1.58f,coral,.257f*bright*scale);
        disk(floor,r,tint({.27f,.032f,.009f},bright*.6f,.37f*bright),Quake);
        for(int k=0;k<8;++k) {
            auto phi=a+k*circle/8;
            arc(floor,r*(.75f+.16f*std::sin(phi*13)),.109f,tint(coral,.47f*bright),phi,.38f,1,.04f,0,12,true);
        }
        if(grains) for(int j=0;j<3;++j) {
            auto q=floor+radial(m.dice.angle(),m.dice(.1f,r));
            m.add(Flake::Fire,q,{.596f,m.dice(.94f,2.14f),.074f},coral,.17f,.54f);
        }
        break;
    case Bolt::Arrow:
        arc(floor,float(s.reach)*.54f,.047f,tint(honey,.72f),0,circle);
        spot(p,.36f,tint(honey,.9f),Star);
        beam(p,p+up*2.63f,.124f,tint(honey,1.13f),Streak,.116f);
        beam(p,p+up*1.66f,.035f,tint(snow,1.68f));
        tri(p-up*.14f,p-facing*.086f+up*.38f,p+facing*.086f+up*.38f,tint(honey,1.43f,.66f));
        break;
    case Bolt::Fragment: case Bolt::Reflected:
        beam(p,p-z*1.62f,.136f,tint(s.kind==Bolt::Fragment?honey:turquoise,1.13f),Streak,0);
        spot(p,.27f,tint(snow,1.34f),Star);
        break;
    case Bolt::Vortex:
        for(int j=0;j<5;++j) {
            float t=std::fmod(life*2.19f+j*.19f,1.f);
            arc(floor+up*(t*.53f),float(s.reach)*(1-t),.061f,tint(honey,.58f*bright),time*4+j*2.11f,2.63f,1,.21f,.57f,32,true);
        }
        disk(floor,1.66f,tint(honey,.61f*bright),Sigil);
        wheel(floor+up*.124f,1.79f,time*1.34f,7,honey,bright*.86f);
        for(int i=0;i<5;++i) {
            float t=std::fmod(life*1.64f+i*.21f,1.f);
            float dz=t*2.33f;
            float size=1.6f+t*1.63f;
            arc(floor+up*dz,size,.171f,tint(honey,bright*(1-t)*.711f),time*7.7f+i*2.23f,4.52f,.83f,.18f,.81f,34);
            arc(floor+up*dz,size+.162f,.061f,tint(snow,bright*(1-t)),time*7.7f+i*2.23f,2.46f,1,.18f,.81f,28);
        }
        break;
    case Bolt::Pulse: case Bolt::Cyclone: {
        bool cyclone=s.kind==Bolt::Cyclone;
        if(!cyclone) {
            arc(floor,r,.23f,tint(green,bright*.91f),0,circle,0,0,0,94,true);
            arc(floor,r*.96f,.063f,tint(snow,bright*.89f),0,circle,0,0,0,94,true);
            disk(floor,r,tint(green,bright*.091f),Veil);
            if(s.evolved && r>1.3f) wheel(floor+up*.071f,r*.961f,time*1.29f,14,green,.88f*bright);
        } else {
            for(int i=0;i<4;++i) {
                float yaw=a+i*circle/4;
                arc(floor,r*(1+.052f*std::sin(time*4)),.087f,tint(green,.52f),yaw,1.24f,.94f,.11f,.47f,21,true);
                arc(floor+up*.432f,r*.93f,.077f,tint(snow,.56f),yaw+.08f,.96f,1,.19f,.47f,14,true);
                arc(floor+up*.18f,r*.884f,.53f,tint(green,.184f,.067f),yaw-.39f,1.46f,1,.28f,.89f,25,true);
                arc(floor+up*.14f,r*.841f,.077f,tint(turquoise,.684f),yaw-.31f,.962f,1,.28f,.81f,22,true);
            }
            if(grains) {
                auto z0=radial(m.dice.angle());
                m.add(Flake::Leaf,floor+z0*r,side(z0)*4.7f+up*1.83f,{.4f,1.73f,.34f},.12f,.58f);
            }
        }
        break;
    }
    case Bolt::Malice: {
        auto aim=radial(a);
        float size=std::max(.206f,r*.86f);
        auto tail=p-aim*(.98f+size);
        lamp(p,2.41f,coral,.827f);
        disk(floor,size*1.73f,tint(red,.53f));
        beam(p,tail,size*.83f,tint(red,.52f),Streak,0);
        for(int j=1;j<=4;++j) {
            float k=j*.24f;
            spot(p-aim*k, (.114f-.08f*k),tint(coral,.87f-k*.65f),Marble);
        }
        spot(p,size*1.64f,tint(coral,.43f));
        spot(p,size*1.18f,{1,1,1,1},Corrupt);
        auto edge=unit(eye-p)*.014f;
        ellipse(p+edge,facing*size*1.26f,vertical*size*.73f,.031f,tint(honey,.86f),time*8+s.id,4.21f,20);
        spot(p+edge,.138f,tint(snow,1.14f),Star);
        if(grains) m.add(Flake::Fire,p,up*.83f,red,.072f,.21f);
        break;
    }
    }
}
} // namespace wild::gfx
