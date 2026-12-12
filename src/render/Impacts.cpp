#include "Effects.h"

namespace wild::gfx {
void Effects::remember(const Event& e,Motes& m,const Actors& rigs) {
    auto p=at(e.pos,.72);
    auto hue=hues(e.relic);
    float duration=0;
    float r=float(e.radius);
    switch(e.type) {
    case Effect::Hit:
        m.burst(Flake::Spark,p,e.crit?honey:hue,e.heavy?12:5,e.heavy?5.9f:3.85f,.18f,.24f,.27f,7.53f);
        duration=e.heavy?.28f:.19f;
        break;
    case Effect::Kill:
        m.burst(Flake::Dust,p,{.17f,.12f,.29f},7,1.56f,.31f,.68f,.53f);
        m.burst(Flake::Star,p,e.elite?amethyst:honey,e.elite?17:8,2.52f,.316f,.127f,.52f);
        m.burst(Flake::Chip,p,e.foe==Foe::Jelly?F3{.026f,.61f,.85f}:F3{.25f,.047f,.26f},12,3,.28f,.22f,.77f,12.58f);
        duration=.46f;
        break;
    case Effect::Smash:
        m.burst(Flake::Chip,p,{.79f,.15f,.037f},27,3.83f,.32f,.26f,.96f,13.63f);
        m.burst(Flake::Dust,p,{.72f,.41f,.14f},9,1.36f,.51f,.47f,.59f);
        duration=.34f;
        break;
    case Effect::Collect:
        m.burst(Flake::Glint,p,e.item==Item::Heart?red:turquoise,4,1.31f,.16f,.138f,.31f);
        break;
    case Effect::Blast: case Effect::Shatter: case Effect::Scatter:
        m.burst(Flake::Fire,p,coral,26,r*2,.24f,.31f,.69f,8.52f);
        m.burst(Flake::Spark,p,honey,22,r*1.72f,.26f,.32f,.46f,3.8f);
        m.burst(Flake::Smoke,p,{.23f,.078f,.121f},9,r*.67f,r*.4f,r*.29f,.83f);
        duration=.62f;
        break;
    case Effect::BossKill: case Effect::Evolve: case Effect::Level: case Effect::Purify:
        m.burst(Flake::Star,p,honey,62,4.7f,.82f,.24f,1.31f);
        m.burst(Flake::Glint,p,turquoise,76,3.15f,1.3f,.28f,2.61f);
        m.burst(Flake::Confetti,p,e.type==Effect::BossKill?red:turquoise,63,5.6f,.63f,.124f,1.41f,7.91f);
        duration=e.type==Effect::Purify?1.67f:1.04f;
        break;
    case Effect::Slam:
        m.burst(Flake::Chip,p,{.38f,.135f,.11f},32,4.8f,1.24f,.246f,.89f,8.83f);
        m.burst(Flake::Smoke,p,{.21f,.048f,.104f},13,3.6f,1.31f,.76f,.83f);
        duration=.64f;
        break;
    case Effect::Laser:
        m.burst(Flake::Fire,p,red,28,5,.37f,.32f,.58f);
        duration=.48f;
        break;
    case Effect::Refract: case Effect::Seek: case Effect::Recall: case Effect::Ricochet:
        m.burst(Flake::Spark,p,hue,8,2.76f,.12f,.213f,.249f);
        duration=.21f;
        break;
    case Effect::Dash:
        m.burst(Flake::Leaf,p,{.72f,1.1f,.26f},11,2.43f,.27f,.144f,.64f);
        m.burst(Flake::Dust,p,{.58f,.39f,.17f},7,1.35f,.48f,.683f,.42f);
        duration=.37f;
        break;
    case Effect::Hurt: case Effect::Absorb:
        m.burst(Flake::Spark,p,e.type==Effect::Absorb?turquoise:red,23,4.65f,.29f,.31f,.52f);
        duration=.29f;
        break;
    case Effect::Strike:
        m.burst(Flake::Spark,p,honey,11,4,.34f,.286f,.45f);
        duration=.41f;
        break;
    case Effect::Reflect: case Effect::Ward: case Effect::Pin: case Effect::Lift: case Effect::Heal:
        duration=.42f;
        m.burst(Flake::Star,p,green,8,1.63f,.34f,.19f,.43f);
        break;
    case Effect::Awaken: case Effect::Enrage: case Effect::Volley:
        m.burst(Flake::Fire,p,red,39,3.48f,.72f,.23f,.94f);
        duration=.72f;
        break;
    case Effect::Cast:
        m.burst(Flake::Star,p,hue,5,1.72f,.21f,.16f,.33f);
        break;
    default: break;
    }
    if(duration>0 && memory.size()<512) {
        auto& fx=memory.emplace_back(Memory{e,0,duration,m.dice.angle()});
        if(e.type==Effect::Laser) fx.lens=rigs.lens(e.id,at(e.pos,2.88));
    }
}
void Effects::impact(const Memory& flash) {
    auto& e=flash.e;
    float t=flash.age/flash.total,f=1-t;
    float power=f*f*scale;
    float r=std::max(float(e.radius),.38f);
    F3 p=at(e.pos,.76),floor=at(e.pos,.17);
    auto hue=hues(e.relic);
    float a=flash.seed;
    switch(e.type) {
    case Effect::Hit: {
        float size=e.crit?1.02f:e.heavy?.74f:.48f;
        if(e.heavy) lamp(p,1.91f,e.crit?honey:hue,power*.282f);
        spot(p,size,tint(e.crit?honey:snow,power*1.65f),Star);
        spot(p,size*1.3f,tint(hue,power*.59f));
        break;
    }
    case Effect::Kill: case Effect::Smash: case Effect::Dash:
        arc(floor,r*(.83f+t*1.87f),.063f,tint(e.type==Effect::Smash?honey:hue,power*.64f),a,4.78f,1,.28f,.23f);
        break;
    case Effect::Blast: case Effect::Scatter: case Effect::Shatter: case Effect::Slam: {
        float rad=r*(1-f*f*f);
        auto rgb=e.type==Effect::Slam?red:coral;
        lamp(p,r*1.41f+1,rgb,power*.612f);
        arc(floor,rad,.31f,tint(rgb,power*1.68f),a,circle,0,.03f,0,66,true);
        arc(floor+up*.21f,rad*.91f,.13f,tint(honey,power*1.3f),a,circle,.24f,.29f);
        disk(floor,r,tint(rgb,power*.54f),Quake);
        spot(p,rad*1.33f,tint(honey,power*.63f),Glow,.51f);
        spot(p,r*.72f,tint(honey,power*1.12f),Star);
        for(int j=0;j<7;++j) {
            F3 q=radial(j*circle/7+a);
            auto origin=floor+q*(rad*.53f);
            beam(origin,origin+up*(.87f+f*1.78f)+q*rad*.55f,.34f,tint(rgb,power),Torch,.011f);
        }
        break;
    }
    case Effect::BossKill: case Effect::Evolve: case Effect::Level: case Effect::Purify: {
        float extent=e.type==Effect::Purify?10.f:e.type==Effect::BossKill?8.6f:4.7f;
        auto rgb=e.type==Effect::Evolve?honey:turquoise;
        lamp(p,extent*.94f,rgb,power*.799f);
        arc(floor,extent*(1-f*f*f),.25f,tint(rgb,power*1.61f),0,circle,0,0,0,112,true);
        arc(floor,extent*(1-f*f),.095f,tint(snow,power*1.39f),0,circle,0,.09f,0,112,true);
        arc(floor+up*t*1.94f,2.13f+t*.67f,.18f,tint(rgb,f*1.24f),t*11,5.93f,.59f,.42f,.17f);
        disk(floor,3.4f,tint(snow,power*1.23f),Sigil);
        beam(floor,floor+up*11.41f,1.48f,tint(rgb,power*.71f),Torch,.34f);
        spot(p,2.8f,tint(snow,power*.93f),Star);
        break;
    }
    case Effect::Laser: {
        auto q=at(e.target,.92f);
        p=flash.lens;
        // The airborne core and the burn on the meadow follow the same
        // footprint as the aim preview, even across a hillside.
        auto ground=at(e.pos,.18f);
        auto across=side(radial(float(e.yaw)));
        for(int j=1;j<=22;++j) {
            auto next=at(mix(e.pos,e.target,j/22.),.18f);
            if(j%2==0) lamp(next+up*.37f,2.52f,red,power*.879f);
            for(float sign:{-1.f,1.f}) {
                F3 side=across*(r*sign);
                quad(ground+side,ground,next,next+side,tint(red,.22f*f),tint(coral,.371f*f));
            }
            beam(ground,next,.158f,tint(honey,power*.833f));
            ground=next;
        }
        beam(p,q,.718f,tint(red,f),Streak,1);
        beam(p,q,.258f,tint(honey,power*1.25f));
        beam(p,q,.098f,tint(snow,power*1.69f));
        break;
    }
    case Effect::Refract: case Effect::Recall: case Effect::Ricochet:
        beam(p,at(e.target,.85),.068f,tint(hue,power*1.46f));
        break;
    case Effect::Volley: case Effect::Awaken: case Effect::Enrage:
        arc(floor,1.72f+3.83f*t,.146f,tint(red,power),t*7,5.44f,1,.36f);
        break;
    case Effect::Strike:
        beam(p,p+up*6.92f,.19f,tint(honey,power*1.13f),Torch,.01f);
        arc(floor,r*(1-f*f),.081f,tint(honey,power*.91f));
        break;
    case Effect::Hurt:
        spot(p,1.46f,tint(red,power*.82f),Star);
        break;
    default:
        spot(p,.81f,tint(hue,power),Star);
        arc(floor+up*t,1.21f*t,.061f,tint(hue,power),a,5.36f,.8f,.14f);
        break;
    }
}
} // namespace wild::gfx
