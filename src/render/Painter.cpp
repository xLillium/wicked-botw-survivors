#include "Painter.h"
#include "wiImage.h"

namespace wild::gfx {
void Painter::load() {
    actors.load();
    weather.load();
    land.load();
    meadow.load();
    wildlife.load();
    post.load();
    meter.init();
    motes.load();
    effects.load();
}
void Painter::render(const View& v,const World& w) {
    auto g=gpu();
    uint32_t width=v.width,height=v.height;
    if(output.desc.width!=width || output.desc.height!=height || !output.IsValid()) {
        texture(scene,"The Wilds",width,height,Format::R16G16B16A16_FLOAT);
        texture(info,"Motion / depth / surface",width,height,Format::R16G16B16A16_FLOAT);
        texture(depth,"Depth",width,height,Format::D32_FLOAT,BindFlag::DEPTH_STENCIL);
        texture(output,"Wildsong",width,height,Format::R8G8B8A8_UNORM);
        post.resize(width,height);
        camera.age=0;
    }
    actors.pose(v,w);
    camera.update(v,w,width,height,actors.head);
    land.refresh(w);
    Cmd cmd=g->BeginCommandList();
    meter.at(cmd,0);
    weather.begin(cmd,camera,v);
    meter.at(cmd,1);
    actors.upload(cmd);
    for(int k=0;k<2;++k) {
        weather.shadowPass(cmd,k);
        actors.draw(cmd,actors.shadow,k);
        land.draw(cmd,v,w,camera,k);
        g->RenderPassEnd(cmd);
    }
    meter.at(cmd,2);
    weather.light(cmd);
    meadow.bend(cmd,v,w);
    motes.air(v,w);
    effects.build(motes,v,w,actors,camera);
    motes.simulate(cmd,v);
    effects.illuminate(cmd,v);
    RenderPassImage pass[]={RenderPassImage::RenderTarget(&scene,Load::CLEAR),RenderPassImage::RenderTarget(&info,Load::CLEAR),depthTarget(depth)};
    g->RenderPassBegin(pass,3,cmd);
    viewport(cmd,width,height);
    actors.draw(cmd,actors.solid);
    land.draw(cmd,v,w,camera);
    meter.at(cmd,3);
    meadow.draw(cmd,v,camera);
    meter.at(cmd,4);
    wildlife.draw(cmd,v,w,camera);
    weather.skyPass(cmd,v);
    g->RenderPassEnd(cmd);
    actors.shells(cmd,scene,info,depth,land.behind);
    effects.draw(cmd,v,motes,scene,info,depth);
    land.foreground(cmd,v,w,camera,scene,info,depth);
    meter.at(cmd,5);
    post.run(cmd,v,scene,info,depth,output);
    meter.at(cmd,6);
    if(overlay) overlay(cmd);
    meter.at(cmd,7);
}
void Painter::compose(Cmd cmd) const {
    viewport(cmd,output.desc.width,output.desc.height);
    wi::image::Params params;
    params.enableFullScreen();
    params.blendFlag=wi::enums::BLENDMODE_OPAQUE;
    wi::image::Draw(&output,params,cmd);
}
} // namespace wild::gfx
