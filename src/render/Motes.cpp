#include "Motes.h"

namespace wild::gfx {
void Motes::load() {
    GPUBufferDesc desc;
    desc.size=capacity*sizeof(Particle);
    desc.stride=sizeof(Particle);
    desc.misc_flags=ResourceMiscFlag::BUFFER_STRUCTURED;
    desc.bind_flags=BindFlag::SHADER_RESOURCE|BindFlag::UNORDERED_ACCESS;
    if(!gpu()->CreateBufferZeroed(&desc,&alive)) fail("Could not allocate the particle pool.");
    shader(compute,"moveCS",ShaderStage::CS);
    billboards.create("moteVS","motePS",Depth::Test,Alpha::Premul);
    newborn.reserve(2048);
}
void Motes::add(Flake type,F3 pos,F3 vel,F3 rgb,float size,float life,float gravity) {
    if(newborn.size()>=capacity) return;
    float floor=gravity>0?float(ground(xz(pos)))+.025f:-999.f;
    newborn.push_back({color(pos,life),color(vel,gravity),color(rgb,life),{size,float(int(type)),dice.angle(),floor}});
}
void Motes::burst(Flake type,F3 pos,F3 rgb,int n,float speed,float radius,float size,float life,float gravity) {
    for(int k=0;k<n;++k) {
        float a=dice.angle();
        auto dir=radial(a);
        float h=gravity>0?dice(.35f,1.31f):dice(-.34f,.74f);
        add(type,pos+dir*dice(0,radius)+up*dice(-.12f,.18f),
            (dir*dice(.51f,1.45f)+up*h)*speed,rgb*dice(.68f,1.37f),size*dice(.54f,1.38f),life*dice(.66f,1.3f),gravity);
    }
}
void Motes::air(const View& v,const World& w) {
    bool field=v.stage==Stage::Field,title=v.stage==Stage::Title;
    bool crimson=field && w.elapsed()>232;
    if(v.cut) { dice={0x19bca6}; fraction=0; }
    float rate=crimson?92.f:field?17.f:37.f;
    fraction+=v.dt*rate*(v.settings.calm?.32:1);
    int count=int(fraction);
    fraction-=count;
    if(v.cut) count+=int(rate*3);
    for(int k=0;k<count;++k) {
        V p=field?w.hero.pos:V{};
        F3 pos;
        if(field) pos=at(p+V{dice(-14,12),dice(-11,9)},dice(.28f,4.76f));
        else if(title) pos={dice(-5.4f,5.04f),dice(.13f,3.54f),dice(-7.12f,2.38f)};
        else pos={dice(-2.87f,2.25f),dice(.38f,2.95f),dice(-3.33f,1.35f)};
        auto vel=F3{dice(.18f,.72f),dice(-.26f,.11f),dice(.06f,.25f)};
        float life=dice(2.4f,6.f);
        if(crimson) {
            vel.y=dice(.43f,1.38f);
            vel.x+=.66f;
            add(dice()<.71f?Flake::Fire:Flake::Ash,pos,vel,{2.9f,.38f,.072f},dice(.025f,.123f),life);
        } else if(dice()<(title?.21f:field?.3f:.08f)) {
            vel.x+=.39f; vel.y-=.13f;
            add(Flake::Leaf,pos,vel,blend({.22f,.33f,.027f},{1.63f,.83f,.11f},dice()),dice(.065f,.164f),life);
        } else {
            add(Flake::Glint,pos,vel,{1.9f,1.46f,.54f},dice(.02f,.086f)*(field?2.1f:.79f),life);
        }
    }
}
void Motes::simulate(Cmd cmd,const View& v) {
    auto g=gpu();
    uint32_t count=uint32_t(newborn.size());
    upload.bind(cmd,newborn,10);
    auto barrier=GPUBarrier::Buffer(&alive,read,writable);
    g->Barrier(&barrier,1,cmd);
    g->BindComputeShader(&compute,cmd);
    g->BindUAV(&alive,0,cmd);
    uint32_t push[]={head,count,capacity,v.cut?1u:0u};
    g->PushConstants(push,sizeof(push),cmd);
    g->Dispatch(capacity/64,1,1,cmd);
    barrier=GPUBarrier::Buffer(&alive,writable,read);
    g->Barrier(&barrier,1,cmd);
    GPUBuffer empty;
    g->BindUAV(&empty,0,cmd);
    head=(head+count)%capacity;
    newborn.clear();
}
void Motes::draw(Cmd cmd) {
    auto g=gpu();
    g->BindResource(&alive,10,cmd);
    billboards.use(cmd);
    g->DrawInstanced(6,capacity,0,0,cmd);
}
} // namespace wild::gfx
