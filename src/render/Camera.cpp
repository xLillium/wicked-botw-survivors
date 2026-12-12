#include "Camera.h"
using namespace DirectX;
namespace wild::gfx {
F3 Camera::project(F3 p) const {
    F4 h;
    XMStoreFloat4(&h,XMVector3Transform(XMLoadFloat3(&p),XMLoadFloat4x4(&stable)));
    float w=std::max(.0001f,h.w);
    return {.5f+.5f*h.x/w,.5f-.5f*h.y/w,h.w};
}
bool Camera::nearScreen(F3 p,float radius) const {
    F3 ndc=project(p);
    float extra=radius*frame.lens.y/std::max(.1f,ndc.z-radius);
    return ndc.z>-radius && std::abs(ndc.x-.5f)<.5f+extra/frame.lens.x && std::abs(ndc.y-.5f)<.5f+extra;
}
void Camera::update(const View& v,const World& w,uint32_t width,uint32_t height,F3 head) {
    auto& p=w.hero;
    bool snap=v.cut||!age;
    float aspect=float(width)/height,dt=snap?10.f:v.dt;
    F3 eye{},focus{},h=at(mix(p.last,p.pos,v.alpha));
    float fov=38,shift=0,time=v.time;
    bool field=v.stage==Stage::Field,title=v.stage==Stage::Title;
    if(field) {
        V vel=p.dashing?V{}:p.vel;
        V offset=vel*std::min(.28,2.25/std::max(.01,vel.length()));
        lead=mix(lead,offset,1-std::exp(-4.5*dt));
        F3 target={h.x+float(lead.x),h.y+.95f,h.z+float(lead.z)};
        auto boss=w.boss();
        float b=boss?float(smooth((23-dist(boss->pos,p.pos))/10)):0;
        bias=relax(bias,b,b>bias?9.5f:6.2f,dt);
        float fit=0;
        float portrait=std::min(1.48f,std::max(1.f,1.f/std::sqrt(aspect)));
        if(boss) {
            F3 e=at(mix(boss->last,boss->pos,v.alpha));
            bool warden=boss->kind==Foe::Warden;
            float dx=e.x-h.x,dz=e.z-h.z;
            // The camera is above and south of the player. A boss to the
            // south occupies much more of the frame than one to the north.
            float ex=std::clamp(dx*(aspect<1?.543f:.476f),-5.67f,5.67f);
            float ez=std::clamp(dz*(dz>0?.613f:.446f),-5.22f,7.2f);
            target.x+=(ex-float(lead.x)*.821f)*bias;
            target.z+=(ez-float(lead.z)*.821f)*bias;
            target.y+=((warden?.981f:.56f)+(e.y-h.y)*.45f)*bias;

            // Solve the perspective bounds for each actor. Leave room for
            // the boss nameplate, the player's inventory and a ground tell.
            // Avoid zoom pumping from gait, idle bob or attack poses.
            auto include=[&](F3 q,float height,float halfSpan) {
                float vertical=q.z-target.z;
                for(float y:{q.y,q.y+height}) {
                    float depth=.632f*(y-target.y)+.775f*vertical;
                    float rise=.775f*(y-target.y)-.632f*vertical;
                    float width=std::abs(q.x-target.x)+halfSpan;
                    float need=depth+std::max(width/(.33f*aspect),std::abs(rise)/(rise>0?.252f:.287f));
                    fit=std::max(fit,need/(14.074f*portrait)-1);
                }
            };
            include(h,1.86f,.69f);
            include(e,warden?4.94f:3.57f,warden?2.36f:2.63f);
        }
        center=blend(center,target,1-std::exp(-10.2f*dt));
        float zoom0=float(sat(w.foes.size()/75.))*.115f+.145f*bias;
        float extra=std::min(aspect<1?.65f:.425f,fit)*bias;
        float wanted=std::max(zoom0,extra);
        zoom=relax(zoom,wanted,wanted>zoom?5.79f:2.71f,dt);
        expand=relax(expand,p.dashing && !v.settings.calm?1.f:0.f,10,dt);
        focus=center;
        float back=(1+zoom)*portrait;
        eye={focus.x,focus.y+8.9f*back,focus.z+10.9f*back};
        float shake=v.settings.calm?0.f:.105f*float(w.trauma*w.trauma)*v.settings.shake*.01f;
        eye.x+=shake*std::sin(time*128);
        eye.y+=shake*std::cos(time*171);
        fov=42+expand*3.5f;
    } else if(title) {
        float a=-.247f+.044f*std::sin(time*.18f);
        float d=4.37f+std::sin(time*.19f)*.053f;
        focus={0,1.083f,0};
        eye={std::sin(a)*d,.836f+.018f*std::sin(time*.32f),std::cos(a)*d};
        shift=aspect>=1.14f?.391f:0;
        fov=aspect<1.14f?52.f:35.2f;
    } else {
        const auto& s=v.studio;
        const auto& c=lenses[s.preset];
        float a=c.yaw+s.yaw+(s.preset==6?time*.46f:0);
        // Track the real skull pivot in the tight lenses. Wider lenses
        // reserve headroom for airborne poses and the victory salute.
        F3 anchor={0,c.height,0};
        float dist=c.distance;
        if(s.preset<3) {
            anchor=head;
            anchor.y+=.018f;
            if(s.clip) dist+=.165f;
            if(!s.clip && s.preset==0) anchor.x-=.036f;
            if(s.clip==0 && s.preset==2) anchor.z+=.038f;
        } else if(s.preset==3) {
            if(s.clip) { anchor=blend(anchor,head,.84f); anchor.y-=.223f; dist+=.256f; }
        } else {
            if(s.clip==10) { anchor.y=1.493f; dist=6.446f; }
            if(s.clip==11) { anchor.y=1.201f; dist=5.411f; }
            if(s.clip==12) { anchor.y=.764f; dist=3.63f; }
            if(s.clip==4 || s.clip==9) dist+=.33f;
            if(s.clip==5 || s.clip==6) { anchor.y=1.072f; dist=4.895f; }
            if(s.preset==6) dist+=.29f;
        }
        float follow=s.preset<4?47.f:10.8f;
        framing=blend(framing,anchor,1-std::exp(-dt*follow));
        distance=relax(distance,dist,follow,dt);
        focus=framing;
        float d=distance*s.zoom;
        if(aspect<1) d*=1+(1-aspect)*(s.preset<3?1.06f:.56f);
        eye={focus.x+std::sin(a)*d*std::cos(s.tilt),focus.y+(c.elevation-c.height)*s.zoom+d*std::sin(s.tilt),focus.z+std::cos(a)*d*std::cos(s.tilt)};
        fov=c.fov;
    }
    const auto up=XMVectorSet(0,1,0,0);
    auto view=XMMatrixLookAtRH(XMLoadFloat3(&eye),XMLoadFloat3(&focus),up);
    auto proj=XMMatrixPerspectiveFovRH(fov*rad,aspect,.045f,500.f);
    proj.r[2]=XMVectorSetX(proj.r[2],-shift);
    auto matrix=view*proj;
    XMStoreFloat4x4(&stable,matrix);
    // Eight sub-pixel Halton positions. UI projection uses the unjittered
    // transform above, while every opaque surface reports its last clip UV.
    static constexpr F2 halton[]={{0,-.16667f},{-.25f,.16667f},{.25f,-.38889f},{-.375f,-.05556f},
        {.125f,.27778f},{-.125f,-.27778f},{.375f,.05556f},{-.4375f,.38889f}};
    auto jitter=halton[(snap?0:age)&7];
    proj.r[2]=XMVectorSetX(proj.r[2],-shift-(jitter.x+.0546875f)*2/width);
    proj.r[2]=XMVectorSetY(proj.r[2],jitter.y*2/height);
    matrix=view*proj;
    frame.prev=frame.vp;
    XMStoreFloat4x4(&frame.vp,matrix);
    if(snap) { frame.prev=frame.vp; age=0; }
    XMStoreFloat4x4(&frame.inv,XMMatrixInverse(nullptr,matrix));
    float dusk=field?float(smooth((w.elapsed()-22)/145)):(title?.68f:.07f);
    float danger=field?float(smooth((w.elapsed()-229)/41)):0;
    if(w.endless && !w.boss()) danger=.72f;
    auto tint=[&](F3 a,F3 b,F3 c){ return color(blend(blend(a,b,dusk),c,danger)); };
    frame.eye=color(eye,time);
    frame.focus=color(focus,v.dt);
    frame.sun=tint({-.59f,.605f,-.526f},{-.817f,.318f,-.397f},{-.792f,.234f,-.517f});
    if(!field) frame.sun=title?F4{.376f,.204f,-.904f,1}:F4{.169f,.175f,-.969f,1};
    frame.sunTint=tint({1.142f,.988f,.667f},{1.61f,.736f,.247f},{1.16f,.132f,.069f});
    frame.sky=tint({.338f,.50f,.813f},{.353f,.337f,.613f},{.14f,.104f,.29f});
    frame.groundTint=tint({.28f,.27f,.15f},{.31f,.19f,.17f},{.10f,.048f,.15f});
    frame.resolution={float(width),float(height),1.f/width,1.f/height};
    frame.wind={.79f,.38f,v.settings.calm?.21f:1,field?float(smooth((double(w.foes.size())-32)/82)):0};
    frame.mood={dusk,danger,field?1.f:0.f,float(v.settings.quality)};
    frame.hero=color(h,float(p.speed));
    frame.lens={aspect,1.f/std::tan(fov*rad*.5f),float(age),title?1.f:0.f};
    age++;
}
} // namespace wild::gfx
