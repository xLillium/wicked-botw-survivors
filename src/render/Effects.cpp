#include "Effects.h"

namespace wild::gfx {
void Effects::load() {
    flare.input.elements={{"POSITION",0,Format::R32G32B32_FLOAT},{"COLOR",0,Format::R32G32B32A32_FLOAT},
        {"TEXCOORD",0,Format::R32G32_FLOAT},{"BRUSH",0,Format::R32_UINT}};
    flare.create("flareVS","flarePS",Depth::Test,Alpha::Premul);
    resolve.create("screenVS","washPS",Depth::Off,Alpha::Premul);
    scatter.input.elements={{"POSITION",0,Format::R32G32B32A32_FLOAT},{"COLOR",0,Format::R32G32B32_FLOAT}};
    for(auto& elem:scatter.input.elements) elem.input_slot_class=InputClassification::PER_INSTANCE_DATA;
    scatter.create("glowVS","glowPS",Depth::Off,Alpha::Light);
    lamps.reserve(256);
    strokes.reserve(54000);
    memory.reserve(384);
}
void Effects::illuminate(Cmd cmd,const View& v) {
    auto g=gpu();
    uint32_t size=v.settings.quality==2?320u:v.settings.quality==1?240u:160u;
    if(!irradiance.IsValid() || irradiance.desc.width!=size)
        texture(irradiance,"Relic illumination",size,size*8,Format::R11G11B10_FLOAT);
    target(cmd,irradiance,Load::CLEAR);
    if(!lamps.empty()) {
        stream(cmd,lamps);
        scatter.use(cmd);
        g->DrawInstanced(6*8,uint32_t(lamps.size()),0,0,cmd);
    }
    g->RenderPassEnd(cmd);
    g->BindResource(&irradiance,7,cmd);
}
void Effects::draw(Cmd cmd,const View& view,Motes& particles,const Texture& scene,const Texture& info,const Texture& depth) {
    auto g=gpu();
    bool field=view.stage==Stage::Field;
    if(field && (!energy.IsValid() || energy.desc.width!=view.width || energy.desc.height!=view.height))
        texture(energy,"Relic light and particle coverage",view.width,view.height,Format::R16G16B16A16_FLOAT);
    auto layer=[&](const Texture& rt,Load op) {
        RenderPassImage pass[]={RenderPassImage::RenderTarget(&rt,op),depthTarget(depth,Load::LOAD)};
        g->RenderPassBegin(pass,2,cmd);
        viewport(cmd,view.width,view.height);
    };
    layer(field?energy:scene,field?Load::CLEAR:Load::LOAD);
    if(!strokes.empty()) {
        stream(cmd,strokes);
        flare.use(cmd);
        g->Draw(field?dangerFrom:uint32_t(strokes.size()),0,cmd);
    }
    particles.draw(cmd);
    g->RenderPassEnd(cmd);
    if(!field) return;
    // Resolve friendly spells in HDR before drawing hostile tells. Stacking
    // many of the same spark does not turn the whole screen white.
    layer(scene,Load::LOAD);
    g->BindResource(&energy,8,cmd);
    g->BindResource(&info,1,cmd);
    uint32_t flags[]={view.settings.lowFlash?1u:0u};
    g->PushConstants(flags,sizeof(flags),cmd);
    resolve.fullscreen(cmd);
    if(dangerFrom<strokes.size()) {
        flare.use(cmd);
        g->Draw(uint32_t(strokes.size())-dangerFrom,dangerFrom,cmd);
    }
    g->RenderPassEnd(cmd);
}
void Effects::tri(F3 a,F3 b,F3 c,F4 ink) {
    strokes.push_back({a,ink,{},Flat}); strokes.push_back({b,ink,{},Flat}); strokes.push_back({c,ink,{},Flat});
}
void Effects::quad(F3 a,F3 b,F3 c,F3 d,F4 ca,F4 cb,Wash mode,float y0,float y1) {
    Flash A{a,ca,{-1,y0},mode},B{b,ca,{1,y0},mode},C{c,cb,{1,y1},mode},D{d,cb,{-1,y1},mode};
    strokes.push_back(A); strokes.push_back(B); strokes.push_back(C);
    strokes.push_back(A); strokes.push_back(C); strokes.push_back(D);
}
void Effects::panel(F3 p,F3 x,F3 y,F4 ink,Wash mode) {
    quad(p-x-y,p+x-y,p+x+y,p-x+y,ink,ink,mode);
}
void Effects::spot(F3 p,float r,F4 ink,Wash mode,float aspect) {
    panel(p,facing*r,vertical*(r*aspect),ink,mode);
}
void Effects::disk(F3 p,float r,F4 ink,Wash mode) { panel(p,right*r,forward*r,ink,mode); }
void Effects::beam(F3 a,F3 b,float width,F4 ink,Wash mode,float tail) {
    F3 x=unit(cross(b-a,eye-a))*width;
    quad(a-x,a+x,b+x*tail,b-x*tail,ink,fade(ink,std::min(tail,1.f)),mode);
}
void Effects::arc(F3 p,float r,float width,F4 ink,float angle,float sweep,float taper,
                  float pitch,float rise,int n,bool surface) {
    if(r<=.002f) return;
    if(n==0) n=std::clamp(int(7+r*std::abs(sweep)*2.65f),9,108);
    F3 a{},b{};
    F4 last{};
    for(int k=0;k<=n;++k) {
        float t=float(k)/n;
        auto z=radial(angle+t*sweep);
        float shape=std::max(.004f,1-taper+taper*std::sin(t*circle*.5f));
        float w=width*shape*.5f;
        auto o=p+z*r+up*(rise*t+pitch*std::sin(angle+t*sweep));
        if(surface) o.y+=float(ground(xz(o))-ground(xz(p)));
        auto c=o-z*w,d=o+z*w;
        auto col=fade(ink,std::min(1.f,shape*2.7f));
        if(k) quad(a,b,d,c,last,col,Streak);
        a=c; b=d; last=col;
    }
}
void Effects::ellipse(F3 p,F3 x,F3 y,float width,F4 ink,float angle,float sweep,int n) {
    F3 a{},b{};
    for(int k=0;k<=n;++k) {
        float phi=angle+sweep*k/n;
        F3 v=std::cos(phi)*x+std::sin(phi)*y,offset=unit(v)*(width*.5f);
        auto c=p+v-offset,d=p+v+offset;
        if(k) quad(a,b,d,c,ink,ink,Streak);
        a=c; b=d;
    }
}
// Inlaid diamonds and alternating strokes, repeating the pattern on
// the central dais. The gaps leave room to read objects on the ground.
void Effects::wheel(F3 center,float r,float a,int n,F3 dye,float power) {
    auto ink=tint(dye,power,.243f*power);
    if(power<.013f || r<.052f) return;
    float w=std::min(.21f,r*.108f);
    float line=.024f+.014f*clamp(r-.47f);
    for(int k=0;k<n;++k) {
        float phi=a+circle*k/n;
        F3 z=radial(phi),x=side(z);
        F3 c=center+z*r;
        float h=(k%2?1.f:1.55f)*w;
        F3 b=c+z*h,t=c-z*h,l=c+x*(w*.839f),q=c-x*(w*.839f);
        auto sheen=fade(ink,.778f);
        beam(b,l,line,ink); beam(b,q,line,ink);
        beam(t,q,line,sheen); beam(t,l,line,sheen);
        if(k%2==0) {
            tri(b,c+x*(w*.435f),c-x*(w*.435f),sheen);
            beam(c-z*h*1.52f,c-z*h*2.35f,line,ink);
        }
        float arcWidth=circle/n;
        arc(center,r,line*1.88f,ink,phi+.175f*arcWidth,.65f*arcWidth,.58f,0,0,7);
    }
}
void Effects::stone(F3 p,float r,float h,F3 rgb,float yaw) {
    for(int i=0;i<6;++i) {
        auto z=radial(yaw+i*circle/6,r),x=radial(yaw+(i+1)*circle/6,r);
        auto a=p-up*(h*.41f)+z,b=p-up*(h*.41f)+x,c=p+up*(h*.41f)+x,d=p+up*(h*.41f)+z;
        float shade=.56f+.24f*std::cos(yaw+i*3.1f);
        auto base=tint(rgb,shade,.96f);
        tri(p-up*h,a,b,tint(rgb,shade*.62f,.96f));
        quad(a,b,c,d,base,tint(rgb,shade+.48f,.94f));
        tri(p+up*h,d,c,tint(rgb+snow*.24f,shade+.32f,.92f));
    }
}
void Effects::build(Motes& m,const View& v,const World& w,const Actors& actors,const Camera& camera) {
    strokes.clear();
    lamps.clear();
    auto& frame=camera.frame;
    eye={frame.eye.x,frame.eye.y,frame.eye.z};
    F3 dir=unit(eye-F3{frame.focus.x,frame.focus.y,frame.focus.z});
    facing=unit(cross(up,dir)); vertical=unit(cross(dir,facing));
    dt=v.dt; time=v.time;
    scale=v.settings.lowFlash?.46f:1;
    if(v.cut) { memory.clear(); sword.clear(); batch=~uint64_t(0); emissions=0; }
    emissions+=dt*(v.settings.calm?11:35);
    grains=int(emissions);
    emissions-=grains;
    const auto& player=w.hero;
    bool field=v.stage==Stage::Field;
    if(!field) {
        // Thin smoke plumes drift from the caldera through the distance haze.
        for(int i=0;i<24;++i) {
            float u=std::fmod(time*.04f+i/24.f,1.f);
            F3 p={-6+u*7.13f+std::sin(u*8+time*.37f)*1.13f,13.55f+u*11.4f,-117.f};
            float a=.34f*(1-u)*std::min(1.f,u*17);
            spot(p,2.26f+u*4,tint({.25f,.19f,.26f},a,a),Plume,.77f);
        }
        auto tip=actors.sword[1];
        lamp(blend(actors.sword[0],tip,.43f),1.08f,{.025f,.409f,.61f},.47f);
        if(v.stage==Stage::Title) lamp({0,.087f,0},2.12f,turquoise,.079f);
        float f=std::pow(std::max(0.f,std::sin(time*1.35f+.5f)),10.f);
        spot(tip,.16f,tint(snow,.82f*f),Star);
        if(v.stage==Stage::Title) {
            for(int i=0;i<3;++i)
                arc({0,.087f,0},1.57f,.039f,tint(turquoise,.71f),-time*.49f+i*circle/3,1.19f,1);
        }
    }
    for(auto& t:sword) t.age+=dt;
    sword.erase(std::remove_if(sword.begin(),sword.end(),[](auto& t){ return t.age>.16f; }),sword.end());
    int motion=field?int(player.motion):v.studio.clip;
    if(v.stage!=Stage::Title && motion>=4 && motion<=7 && dt>0) {
        Trail current{blend(actors.sword[0],actors.sword[1],.18f),actors.sword[1],0};
        if(sword.empty() || length(current.b-sword.back().b)>.026f) sword.push_back(current);
    }
    for(size_t j=1;j<sword.size();++j) {
        auto& a=sword[j-1]; auto& b=sword[j];
        if(length(a.b-b.b)>2.1f) continue;
        quad(a.a,a.b,b.b,b.a,tint(turquoise,.48f*(1-a.age/.16f)),tint(snow,.6f*(1-b.age/.16f)),Veil);
        beam(a.b,b.b,.018f,tint(turquoise,.84f*(1-b.age/.16f)));
    }
    if(!field) return;
    for(auto& a:memory) a.age+=dt;
    memory.erase(std::remove_if(memory.begin(),memory.end(),[](auto& e){return e.age>=e.total;}),memory.end());
    if(w.batch!=batch) {
        for(auto& e:w.events) remember(e,m,actors);
        batch=w.batch;
    }
    for(auto& a:w.shrines) if(dist(a.pos,player.pos)<31) shrine(a,m);
    // Hundreds of uncollected shards can gather around one route in
    // Endless. Retain every gem and subdue only the overlapping light.
    constexpr int grid=68;
    std::array<uint16_t,grid*grid> density{};
    auto cell=[=](double x) { return std::clamp(int(34+x*.694),1,grid-2); };
    if(w.drops.size()>12) for(auto& d:w.drops) if(d.kind<=Item::Gem && !d.drawn)
        ++density[cell(d.pos.x)+cell(d.pos.z)*grid];
    for(auto& d:w.drops) {
        if((d.pos-player.pos).sq()>28*28 || !camera.nearScreen(at(d.pos,.43f),1.96f)) continue;
        float crowd=0;
        if(w.drops.size()>12 && d.kind<=Item::Gem && !d.drawn) {
            int k=cell(d.pos.x)+cell(d.pos.z)*grid;
            for(int j:{-grid,0,grid}) crowd+=density[k+j-1]+density[k+j]+density[k+j+1];
            crowd=float(smooth((crowd-3)/13.)*smooth((dist(d.pos,player.pos)-2.5)/4.)*smooth(d.age/.81));
        }
        pickup(d,crowd);
    }
    std::array<F3,5> links{};
    int count=0;
    for(auto& s:w.shots) {
        if(s.kind==Bolt::Spirit && count<5) links[count++]=at(mix(s.last,s.pos,v.alpha),s.lastY+(s.y-s.lastY)*v.alpha);
        if(s.kind!=Bolt::Malice) relic(s,v,m);
    }
    if(count>=3 && w.slot(Relic::Spirit).level>=3) {
        for(int k=0;k<count;++k) {
            auto a=links[k],b=links[(k+1)%count];
            float length0=length(a-b);
            if(length0>10) continue;
            auto middle=blend(a,b,.5f)+up*.12f;
            for(auto end:{a,b}) {
                beam(middle,end,.018f,tint(turquoise,.46f));
                beam(middle,end,.076f,tint(turquoise,.075f));
            }
        }
    }
    for(auto& e:memory) if(e.e.type!=Effect::Laser && e.e.type!=Effect::Slam) impact(e);
    auto h=at(mix(player.last,player.pos,v.alpha));
    if(player.dashing || w.foes.size()>33 || w.boss()) {
        auto aim=h+up*.194f;
        for(int j=0;j<3;++j) {
            float t=time*1.39f+j*circle/3;
            arc(aim,.672f,.064f,tint(turquoise,.743f,.21f),t,1.53f,.6f,.054f);
            arc(aim,.794f,.036f,tint(honey,.712f),t+.24f,.46f,.65f,.098f);
        }
    }
    if(player.dashing) {
        lamp(h+up*.7f,2.4f,turquoise,.51f*scale);
        for(int i=0;i<grains*6;++i)
            m.add(Flake::Spark,h+up*m.dice(.1f,1.3f)+radial(m.dice.angle(),m.dice(.06f,.46f)),
                -radial(float(player.yaw),m.dice(2.2f,5.6f))+up*1.18f,turquoise,.23f,.27f);
        beam(h+up*.7f,h+up*.7f-radial(float(player.yaw),3.12f),.51f,tint(turquoise,.65f),Streak,0);
    } else if(player.speed>2.6 && grains && m.dice()<.6f) {
        m.add(Flake::Dust,h+up*.16f,{m.dice(-.32f,.39f),.55f,m.dice(-.41f,.59f)},{.77f,.56f,.29f},.325f,.41f);
    }
    if(player.shield) {
        spot(h+up*.9f,1.11f,tint(turquoise,.19f,.037f),Veil);
        arc(h+up*.51f,.74f,.042f,tint(turquoise,.66f),time*2.6f,circle,0,.35f);
    }
    dangerFrom=uint32_t(strokes.size());
    for(auto& e:w.foes) if(dist(e.pos,player.pos)<28) warning(e,v,actors);
    for(auto& e:memory) if(e.e.type==Effect::Laser || e.e.type==Effect::Slam) impact(e);
    for(auto& s:w.shots) if(s.kind==Bolt::Malice) relic(s,v,m);
    if(player.pos.length()>31) {
        float k=float(clamp(float((player.pos.length()-31)*.1)));
        for(int j=0;j<20;++j) arc({0,.086f,0},float(boundary),.124f,tint(honey,.83f*k),j*circle/20,.29f,.31f,0,0,24,true);
    }
}
} // namespace wild::gfx
