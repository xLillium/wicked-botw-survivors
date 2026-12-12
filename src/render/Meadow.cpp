#include "Meadow.h"
namespace wild::gfx {
void Meadow::load() {
    grass.create("grassVS","grassPS",Depth::Write);
    flowers.input.elements={{"POSITION",0,Format::R32G32B32_FLOAT},{"NORMAL",0,Format::R32G32B32_FLOAT},
        {"COLOR",0,Format::R8G8B8A8_UNORM},{"META",0,Format::R32_UINT},{"TEXCOORD",0,Format::R32G32_FLOAT}};
    flowers.create("plantVS","grassPS",Depth::Write);
    trample.input.elements={{"POSITION",0,Format::R32G32_FLOAT},{"RADIUS",0,Format::R32G32_FLOAT}};
    for(auto& element:trample.input.elements) element.input_slot_class=InputClassification::PER_INSTANCE_DATA;
    trample.create("bendVS","bendPS",Depth::Off,Alpha::Light);
    relax.create("screenVS","relaxPS");
    for(auto& t:tracks) texture(t,"Meadow footsteps",384,384,Format::R16G16B16A16_FLOAT);
    std::vector<uint32_t> indices;
    for(uint32_t blade=0;blade<6;++blade) {
        for(auto index:{0,1,2,2,1,3,2,3,4,4,3,5,4,5,6}) indices.push_back(blade*7+index);
    }
    buffer(blades,indices.data(),indices.size()*4,BindFlag::INDEX_BUFFER);
    // Species geometry lives in one immutable index/vertex pair. Only their
    // transform records are copied for the cells that touch the camera.
    Dice d{0x2a591a7};
    Sculpt model;
    for(int k=0;k<species;++k) {
        auto first=model.count();
        wildPlants(model,d,{},1,k);
        models[k]={first,model.count()-first};
    }
    templates.upload(model);
    std::vector<Root> all;
    all.reserve(280000);
    constexpr int stride=22;
    constexpr float step=4.f/stride;
    for(int j=-13;j<13;++j) for(int i=-13;i<13;++i) {
        float x0=4.f*i,z0=4.f*j;
        if(std::hypot(x0+2,z0+2)>55) continue;
        auto& cell=cells.emplace_back();
        cell.pos={x0+2,elevation(x0+2,z0+2)+.32f,z0+2};
        cell.first=uint32_t(all.size());
        for(int b=0;b<stride;++b) for(int a=0;a<stride;++a) {
            float x=x0+(a+d())*step,z=z0+(b+d())*step;
            float density=meadowDensity(x,z);
            float distance=std::sqrt(x*x+z*z);
            float height=elevation(x,z);
            F3 p={x,height-.023f,z};
            float damp=fieldNoise(x*.23f,z*.23f)*.65f+fieldNoise(x*.69f,z*.69f)*.35f;
            float patch=fieldNoise(x*.37f-7.f,z*.27f+17);
            float small=fieldNoise(x*1.6f,z*1.6f);
            if(distance<6.28f && distance>2.42f && d()<.071f) {
                bool onCrack=false;
                for(float r:{2.52f,3.54f,4.78f,6.36f}) {
                    if(std::abs(distance-r)<.138f) { p=unit(p*F3{1,0,1})*r; onCrack=true; break; }
                }
                if(onCrack) {
                    p.y=.028f;
                    all.push_back({p,d(.073f,.218f),d(),d(.07f,.53f),.61f,d()});
                }
            }
            if(distance>5.85f && d()<.021f && (density<.52f || d()<.27f)) {
                p.y+=.029f;
                cell.patches[9].push_back({p,d(.56f,1.31f),d(),1,d(.8f,1.12f),d()});
            }
            if(density<.016f) continue;
            float lush=float(smooth((damp-.22f)/.6f));
            float coverage=clamp(.27f+density*.87f)*(.66f+.56f*small);
            if(d()<coverage) {
                float h=d(.21f,.54f)*(.81f+.45f*lush)*(.46f+.54f*density);
                float hue=clamp(patch*.66f+(1-damp)*.46f+d(-.095f,.095f));
                all.push_back({p,h,d(),hue,d(.78f,1.14f),d()});
            }
            float petal=fieldNoise(x*.52f-52.1f,z*.62f+24.7f);
            if(d()<.0019f+.176f*std::pow(std::max(0.f,petal-.48f)*2,2.4f)) {
                float band=fieldNoise(x*.16f+7,z*.16f);
                int kind=band<.32f?0:band<.46f?2:band<.63f?1:band<.73f?4:3;
                if(d()<.19f) kind=d.choose(6);
                cell.patches[kind].push_back({p,d(.76f,1.36f),d(),1,d(.82f,1.18f),d()});
            }
            if(d()<.013f*clamp((patch-.39f)*3.1f)) {
                int k=d()<.35f?6:d()<.26f?7:8;
                cell.patches[k].push_back({p,d(.54f,1.29f),d(),.8f,d(.78f,1.14f),d()});
            }
            if(d()<.0015f) cell.patches[10].push_back({p,d(.43f,1.32f),d(),.8f,d(.83f,1.1f),d()});
        }
        // Shuffle within a cell, so thinning a distant one never reveals a seam.
        cell.count=uint32_t(all.size())-cell.first;
        for(uint32_t a=1;a<cell.count;++a) std::swap(all[cell.first+a],all[cell.first+d.choose(a+1)]);
    }
    buffer(roots,all.data(),all.size()*sizeof(Root),BindFlag::SHADER_RESOURCE,sizeof(Root));
    log("Meadow %zu tufts, %zu blades, %zu cells",all.size(),all.size()*6,cells.size());
}
void Meadow::bend(Cmd cmd,const View& v,const World& w) {
    auto g=gpu();
    if(v.cut) latest=-1;
    auto next=latest==0?1:0;
    target(cmd,tracks[next],Load::CLEAR);
    if(latest>=0) {
        g->BindResource(&tracks[latest],9,cmd);
        relax.fullscreen(cmd);
    }
    if(v.stage==Stage::Field) {
        stamps.clear();
        auto push=[&](V p,float r,float force) {
            stamps.push_back({{float(p.x),float(p.z)},r,force});
        };
        auto& p=w.hero;
        push(mix(p.last,p.pos,v.alpha),p.dashing?1.52f:.91f,p.dashing?1.35f:.78f);
        for(auto& e:w.foes) if(e.kind!=Foe::Bat && e.lift<=0 && dist(e.pos,p.pos)<24)
            push(mix(e.last,e.pos,v.alpha),float(e.radius)*1.61f,.41f);
        for(auto& s:w.shots) if(s.kind==Bolt::Spin || s.kind==Bolt::Crater || s.kind==Bolt::DashCut)
            push(s.pos,float(s.radius)*1.2f,.19f);
        stream(cmd,stamps);
        trample.use(cmd);
        g->DrawInstanced(6,uint32_t(stamps.size()),0,0,cmd);
    }
    g->RenderPassEnd(cmd);
    latest=next;
}
void Meadow::draw(Cmd cmd,const View& v,const Camera& cam) {
    auto g=gpu();
    g->BindResource(&tracks[latest],9,cmd);
    g->BindResource(&roots,8,cmd);
    g->BindIndexBuffer(&blades,IndexBufferFormat::UINT32,0,cmd);
    grass.use(cmd);
    auto q=v.settings.quality;
    const auto eye=cam.frame.eye;
    for(auto& batch:visible) batch.clear();
    for(auto& cell:cells) {
        float dist=length(cell.pos-F3{eye.x,eye.y,eye.z});
        if(!cam.nearScreen(cell.pos,3.27f) || dist>48) continue;
        float falloff=clamp((dist-18)/30);
        float fill=(q==2?1.f:q==1?.82f:.56f)*(1-.9f*falloff);
        auto count=uint32_t(std::round(cell.count*fill));
        if(count) {
            grass.use(cmd);
            g->PushConstants(&cell.first,4,cmd);
            g->DrawIndexedInstanced((q==0 || dist>25)?60:90,count,0,0,0,cmd);
        }
        if(dist>34) continue;
        for(int k=0;k<species;++k) {
            auto& plants=cell.patches[k];
            auto& group=visible[k];
            group.insert(group.end(),plants.begin(),plants.end());
        }
    }
    uint32_t first=0;
    wildflowers.clear();
    for(auto& group:visible) wildflowers.insert(wildflowers.end(),group.begin(),group.end());
    if(wildflowers.empty()) return;
    field.bind(cmd,wildflowers,8);
    templates.bind(cmd);
    flowers.use(cmd);
    for(int k=0;k<species;++k) {
        if(visible[k].empty()) continue;
        auto count=uint32_t(visible[k].size());
        g->PushConstants(&first,sizeof(first),cmd);
        g->DrawIndexedInstanced(models[k].count,count,models[k].first,0,0,cmd);
        first+=count;
    }
}
} // namespace wild::gfx
