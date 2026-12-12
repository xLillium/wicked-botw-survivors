#include "Effects.h"

namespace wild::gfx {
void Effects::warning(const Enemy& e,const View& v,const Actors& rigs) {
    auto root=at(mix(e.last,e.pos,v.alpha),.086);
    float r=float(e.radius),height=e.kind==Foe::Bat?1.82f:e.kind==Foe::Warden?4.47f:e.kind==Foe::Stalker?3.69f:e.kind==Foe::Jelly?1.15f:1.75f;
    if(e.elite) height*=1.22f;
    float charge=float(e.progress);
    // Blobs ground flying silhouettes even when the sun is very low.
    if(e.kind==Foe::Bat) disk(root,r*1.6f,{.002f,.01f,.018f,.41f},Shadow);
    if(e.marked) {
        auto focus=root+up*(height+.24f);
        auto x=facing*.18f;
        auto y=vertical*.14f;
        auto gold=tint(honey,.89f,.18f);
        for(float sign:{-1.f,1.f}) beam(focus+x*sign+y,focus-y,.056f,gold);
        spot(focus,.4f,tint(honey,.2f));
    }
    if(e.elite) {
        for(int i=0;i<4;++i)
            arc(root+up*.048f,r+.09f,.056f,tint(amethyst,.82f),i*circle*.25f-time,.99f,.31f);
    }
    if(e.frozen()) {
        auto ice=e.amber>0?honey:turquoise;
        arc(root+up*.081f,r+.16f,.049f,tint(ice,.52f));
        spot(root+up*(height*.39f),r*1.36f,tint(ice,.108f,.066f),Veil,1.29f);
        for(int k=0;k<4;++k) {
            F3 z=radial(circle*.25f*k+.35f);
            stone(root+z*r+up*.196f,.06f,.23f,ice*.49f,time);
        }
    }
    if(e.boss()) {
        bool warden=e.kind==Foe::Warden;
        float beat=.66f+.18f*std::sin(time*5);
        auto pos=root+up*(warden?1.98f:1.55f);
        lamp(root+up*1.35f,warden?5.83f:4.63f,warden?red:coral,beat*(warden?.86f:.37f));
        disk(root+up*.05f,warden?3.56f:2.39f,tint(warden?red:coral,beat*.17f));
        if(warden) {
            F3 lens=rigs.lens(e.id,root+up*3.54f);
            float eyeHeat=e.enraged?.93f:.61f;
            lamp(lens,1.66f,coral,.533f*eyeHeat);
            spot(lens,.45f,tint(coral,eyeHeat));
            spot(lens,.193f,tint(honey,.95f*eyeHeat),Star);
        }
        if(warden && e.enraged) {
            F3 crown=root+up*2.83f;
            F3 back=unit(crown-eye);
            float pulse=.5f+.5f*std::sin(time*2.6f);
            spot(crown+back*1.77f,2.29f+.074f*pulse,
                tint({1.66f,.058f,.034f},.84f+.18f*pulse,.86f),Corona);
            for(int j=0;j<10;++j) {
                float t=std::fmod(time*.29f+j/10.f,1.f);
                auto q=pos+radial(j*2.39f+time*.33f,1.68f+t*.48f)+up*(t*2.86f-1.47f);
                spot(q,.95f,tint({.085f,.006f,.049f},.74f,.46f*std::sin(t*circle*.5f)),Plume,1.52f);
            }
            for(int k=0;k<8;++k) {
                float a=circle*k/8-time*.36f;
                arc(root+up*.118f,2.31f,.084f,tint(red,.67f),a,.641f,.35f,0,0,12,true);
                auto q=at(e.pos+xz(radial(a-.072f))*2.31,.27f);
                stone(q,.044f,.122f,coral,a);
            }
        }
    }
    if(e.attack==Attack::None) return;
    auto z=radial(float(e.aim)),x=side(z);
    F4 caution=tint(red,.98f,.15f);
    F3 center=at(e.target,.105);
    if(e.attack==Attack::Laser || e.attack==Attack::Lunge) {
        bool laser=e.attack==Attack::Laser;
        float width=laser?float(e.reach):.56f;
        float dist=laser?22:6.7f;
        // Match the footprint on uneven ground. The green channel here
        // encodes charge and the blue channel marks a locked laser.
        bool locked=laser && charge>.58f;
        F4 color{laser?1.f:0.f,charge,locked?1.f:0.f,v.settings.lowFlash?.68f:1.f};
        for(int i=0;i<22;++i) {
            float a=dist*i/22,b=dist*(i+1)/22;
            auto p=at(xz(root+z*a),.16),q=at(xz(root+z*b),.16);
            quad(p-x*width,p+x*width,q+x*width,q-x*width,color,color,Lane,a,b);
            if(laser && i%2==1) lamp(q+up*.18f,1.97f,red,locked?.349f:.171f);
        }
        if(laser) {
            F3 pos=rigs.lens(e.id,root+up*2.83f+z*.91f)+z*.036f;
            lamp(pos+z*.44f,2.77f,coral,.313f+.58f*charge);
            spot(pos,.51f+charge*.41f,tint(red,.78f));
            spot(pos,.87f,tint(honey,.79f),Star);
            if(locked) {
                ellipse(pos,facing*.53f,vertical*.53f,.033f,tint(honey,.95f),0,circle);
                beam(pos-facing*.83f,pos+facing*.83f,.038f,tint(honey,.93f));
            }
            beam(pos,at(e.target,1.08),(locked?.052f:.033f)*charge,tint(coral,.97f));
        }
    } else {
        bool slam=e.attack==Attack::Slam;
        float size=slam?float(e.reach):r*1.46f;
        auto p=slam?center:root+up*.05f;
        disk(p,size,tint(red,.22f,.33f),Quake);
        arc(p,size,.13f,tint(red,.74f),0,circle,0,0,0,72,true);
        arc(p+up*.047f,size*charge,.095f,tint(honey,1),0,circle,0,0,0,72,true);
        if(slam) {
            for(int k=0;k<12;++k) {
                F3 ahead=radial(k*circle/12),along=side(ahead);
                F3 q=at(e.target+xz(ahead)*(size-.37f),.334f);
                for(float sign:{-1.f,1.f})
                    beam(q+along*(.202f*sign),q-ahead*.26f,.061f,tint(honey,.82f));
                if(k%2==0) lamp(q,1.82f,red,.19f+.29f*charge);
            }
        } else {
            int n=e.kind==Foe::Stalker?7:e.enraged?16:14;
            for(int j=0;j<n;++j) {
                F3 ahead=radial(float(e.aim)+(n==7?(j-3)*.19f:circle*(j+(e.volleys%2)*.5f)/n));
                auto q=root+ahead*r+up*.76f;
                spot(q,.094f+.162f*charge,tint(coral),Marble);
                beam(q,q+ahead*(.25f+charge*.57f),.073f,caution,Streak,0);
            }
        }
    }
}
void Effects::pickup(const Drop& d,float abundance) {
    float a=time*2.32f+d.id;
    auto p=at(d.pos,.43f+.089f*std::sin(a*1.42f));
    float size=d.kind==Item::Shard?.118f:d.kind==Item::Crystal?.172f:.21f;
    auto hue=d.kind==Item::Heart?red:d.kind==Item::Chest?honey:d.kind==Item::Magnet?amethyst:
             d.kind==Item::Gem?green:d.kind==Item::Crystal?F3{.52f,.38f,2.64f}:F3{.073f,1.02f,2.06f};
    float cluster=abundance*(d.kind==Item::Shard?1:.73f);
    size*=1-.218f*cluster;
    hue=hue*(1-.38f*cluster);
    lamp(p,size*7.9f,hue,d.kind<=Item::Gem?.217f*(1-.88f*cluster):.431f);
    disk(at(d.pos,.114),size*3.1f,tint(hue,.24f*(1-.87f*cluster)));
    spot(p,size*2.21f,tint(hue,.39f*(1-.73f*cluster)));
    if(d.kind<=Item::Gem) {
        stone(p,size*.81f,size*1.47f,hue,a);
        spot(p+up*size*.99f,.13f,tint(snow,.82f*(1-.68f*cluster)*std::max(0.f,std::sin(a*3))),Star);
    } else if(d.kind==Item::Heart) {
        spot(p,.284f,tint(red,.79f,.96f),Heart);
    } else if(d.kind==Item::Chest) {
        auto o=p-up*.17f;
        for(int i=0;i<5;++i) {
            auto k=o+up*(.078f*i);
            F4 rgb=i==0 || i==4 || i==2?tint(honey,.65f,1):F4{.17f,.036f,.009f,1};
            auto x=right*.37f,z=forward*.238f,y=up*.079f;
            quad(k-x+z,k+x+z,k+x+z+y,k-x+z+y,rgb,rgb);
            for(float q:{1.f,-1.f}) quad(k+x*q-z,k+x*q+z,k+x*q+z+y,k+x*q-z+y,rgb,rgb);
            panel(k+y,x,z,rgb);
        }
        stone(o+forward*.283f+up*.19f,.069f,.126f,turquoise,time);
        beam(o,o+up*3.46f,.34f,tint(honey,.58f),Torch,.04f);
    } else {
        ellipse(p,facing*size,vertical*size,.13f,tint(amethyst,.76f,.7f),-.58f,4.29f);
        spot(p,size*1.12f,tint(snow,.92f),Star);
    }
}
void Effects::shrine(const Shrine& a,Motes& m) {
    bool awake=a.status==Shrine::Active || a.status==Shrine::Charging;
    bool purified=a.status==Shrine::Purified;
    if(!awake && !purified) return;
    F3 p=at(a.pos,.148);
    float t=float(a.progress());
    auto top=p+up*(3.25f+.076f*std::sin(time*1.86f));
    auto hue=awake?turquoise:honey;
    float r=.57f;
    stone(top,.195f,.471f,hue,time*1.42f);
    lamp(top,4.32f,hue,awake?.949f:.21f);
    lamp(p+up*.97f,4.14f,hue,awake?.57f+.31f*t:.16f);
    spot(top,.74f,tint(hue,.52f));
    for(int k=0;k<2;++k) {
        float angle=time*1.31f+k*circle*.5f;
        ellipse(top,facing*r,vertical*r,.096f,tint(honey,.85f,.54f),angle,2.76f);
        stone(top+facing*(std::cos(angle)*r)+vertical*(std::sin(angle)*r),.068f,.131f,honey,time);
    }
    float power=awake?.68f:.31f;
    auto base=at(a.pos,.099f);
    disk(base,3.98f,tint(hue,power*.71f));
    arc(base,2.14f,.049f,tint(hue,power),0,circle,0,0,0,56,true);
    if(awake) {
        arc(p,3,.064f,tint(hue,.88f),0,circle,0,0,0,92,true);
        for(int k=0;k<36;++k) {
            float a0=circle*k/36;
            auto z=radial(a0),x=side(z);
            auto center=at(a.pos+xz(z)*2.63,.213);
            if(k%3==0) {
                tri(center-z*.133f,center+z*.098f+x*.14f,center+z*.098f-x*.14f,tint(hue,.95f,.33f));
            } else beam(center-z*.09f,center+z*.088f,.025f,tint(hue,.86f));
        }
        if(t>0) arc(p+up*.115f,2.934f,.179f,tint(snow,1.16f),circle*.5f,t*circle,0,0,0,92,true);
        float width=.61f+t*.91f;
        auto end=p+up*11.74f;
        quad(p-facing*width,p+facing*width,end+facing*(width*1.34f),end-facing*(width*1.34f),tint(hue,.36f+t*.22f),tint(hue,.015f),Torch);
        for(int j=0;j<12;++j) {
            auto z=radial(circle*j/12+time*.22f,.48f+.26f*std::sin(j*3.8f));
            float h=std::fmod(time*.81f+j*8.46f,3.8f);
            beam(p+z+up*h,p+z*1.05f+up*(h+3.16f),.025f,tint(hue,.39f),Torch,.014f);
        }
        for(int j=0;j<grains*2;++j) {
            auto z=radial(m.dice.angle(),m.dice(.83f,2.94f));
            m.add(Flake::Star,p+z+up*.084f,up*m.dice(.61f,2.31f)-z*.22f,hue,.16f,m.dice(.72f,2.16f));
        }
    }
}
} // namespace wild::gfx
