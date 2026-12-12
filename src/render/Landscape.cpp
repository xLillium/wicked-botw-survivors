#include "Landscape.h"

namespace wild::gfx {
void Landscape::load() {
    solid.input.elements={{"POSITION",0,Format::R32G32B32_FLOAT},{"NORMAL",0,Format::R32G32B32_FLOAT},
        {"COLOR",0,Format::R8G8B8A8_UNORM},{"META",0,Format::R32_UINT},{"TEXCOORD",0,Format::R32G32_FLOAT}};
    solid.create("stoneVS","stonePS",Depth::Write);
    canopy.input=solid.input;
    canopy.create("stoneVS","canopyPS",Depth::Write);
    shadow.input=solid.input;
    shadow.raster.slope_scaled_depth_bias=.95f;
    shadow.create("stoneDepthVS",nullptr,Depth::Write);
    {
        Sculpt s;
        s.vertices.reserve(135000); s.indices.reserve(670000);
        groundMesh(s);
        plaza(s);
        arena.upload(s);
    }
    {
        Sculpt s;
        mountains(s);
        castle(s);
        distant.upload(s);
    }
    {
        Sculpt s;
        treeLine(s);
        grove.upload(s);
    }
    grow();
}
void Landscape::refresh(const World& world) {
    // Geometry is immutable during combat. Pots are individually culled, while
    // a change in shrine status or world layout rebuilds only this small set.
    uint32_t hash=0xcad09;
    auto fold=[&](uint32_t x){ hash=(hash^x)*16777619u; };
    for(auto& o:world.ruins) { fold(uint32_t((o.pos.x+64)*4096)); fold(uint32_t(o.radius*4096)); }
    for(auto& p:world.pots) fold(uint32_t((p.pos.z+64)*4096));
    for(auto& a:world.shrines) fold(a.status==Shrine::Charging?Shrine::Active:a.status);
    if(hash==layoutHash && objects.count) return;
    layoutHash=hash;
    batches.clear();
    Sculpt s;
    Dice dice{0x1183ac};
    uint32_t first=0;
    auto end=[&](F3 p,float r,int kind,int index) {
        batches.push_back({first,s.count()-first,p,r,kind,index});
        first=s.count();
    };
    for(auto& o:world.ruins) {
        pillars(s,o,dice);
        end(at(o.pos,1.37),2.65f,0,0);
    }
    int index=0;
    for(auto& p:world.pots) {
        pottery(s,at(p.pos),dice);
        end(at(p.pos,.41),.72f,1,index++);
    }
    for(auto& a:world.shrines) {
        sanctuary(s,a);
        end(at(a.pos,1.25),2.52f,2,0);
    }
    objects.upload(s);
}
namespace {
bool occluder(const Landscape::Batch& b,const Camera& camera) {
    if(b.kind==5) return true;
    if(b.kind==1 || b.kind==4) return false;
    auto h=camera.frame.hero;
    return std::abs(b.pos.x-h.x)<b.radius+1.3f && b.pos.z>h.z-.34f && b.pos.z<h.z+6.f;
}
}
// Read the unobstructed scene once, so multiple overlapping branches do
// not accumulate opacity. Foreground pieces retain their actual depth.
void Landscape::foreground(Cmd cmd,const View& v,const World& w,const Camera& cam,
                           const Texture& scene,const Texture& info,const Texture& depth) {
    if(v.stage!=Stage::Field) return;
    snapshot(cmd,scene,behind,"Under canopy color");
    snapshot(cmd,info,under,"Under canopy motion");
    auto g=gpu();
    g->BindResource(&behind,0,cmd);
    g->BindResource(&under,1,cmd);
    RenderPassImage pass[]={RenderPassImage::RenderTarget(&scene,Load::LOAD),
        RenderPassImage::RenderTarget(&info,Load::LOAD),depthTarget(depth,Load::LOAD)};
    g->RenderPassBegin(pass,3,cmd);
    viewport(cmd,v.width,v.height);
    canopy.use(cmd);
    auto render=[&](Geometry& mesh,const std::vector<Batch>& group) {
        mesh.bind(cmd);
        for(auto& b:group) {
            if(!occluder(b,cam) || !cam.nearScreen(b.pos,b.radius)) continue;
            if(b.kind==1 && w.pots[b.index].broken()) continue;
            F4 push[]={{},color(b.pos,b.radius)};
            g->PushConstants(push,sizeof(push),cmd);
            mesh.draw(cmd,b.first,b.count);
        }
    };
    render(woodland,clusters);
    render(objects,batches);
    g->RenderPassEnd(cmd);
}
void Landscape::draw(Cmd cmd,const View& v,const World& w,const Camera& cam,int cascade) const {
    bool depth=cascade>=0;
    (depth?shadow:solid).use(cmd);
    uint32_t push[]={0u,depth?uint32_t(cascade):0u};
    gpu()->PushConstants(push,sizeof(push),cmd);
    if(!depth) {
        arena.bind(cmd);
        arena.draw(cmd);
        if(v.stage!=Stage::Field) {
            distant.bind(cmd);
            distant.draw(cmd);
        }
    }
    if(v.stage!=Stage::Field && cascade!=0) {
        grove.bind(cmd);
        grove.draw(cmd);
    }
    if(v.stage==Stage::Field) {
        woodland.bind(cmd);
        for(auto& b:clusters) {
            if(depth) {
                if(b.kind==4 && cascade==1) continue;
                if(length(b.pos-cam.center)>b.radius+(cascade==0?19.f:46.f)) continue;
            } else if(occluder(b,cam) || !cam.nearScreen(b.pos,b.radius)) continue;
            woodland.draw(cmd,b.first,b.count);
        }
    }
    if(v.stage==Stage::Studio) return;
    objects.bind(cmd);
    for(auto& b:batches) {
        if(b.kind==1 && w.pots[b.index].broken()) continue;
        if(!depth && (!cam.nearScreen(b.pos,b.radius) || (v.stage==Stage::Field && occluder(b,cam)))) continue;
        if(depth && length(b.pos-cam.center)>b.radius+(cascade==0?17.f:48.f)) continue;
        objects.draw(cmd,b.first,b.count);
    }
}
} // namespace wild::gfx
