#include "Finishing.h"

namespace wild::gfx {
void Finishing::load() {
    lightshafts.create("screenVS","shaftPS");
    obscurance.create("screenVS","contactPS");
    ink.create("screenVS","illustratePS");
    temporal.create("screenVS","temporalPS");
    extract.create("screenVS","brightPS");
    downsample.create("screenVS","downPS");
    soften.create("screenVS","softPS");
    grade.create("screenVS","gradePS");
}
void Finishing::resize(unsigned w,unsigned h) {
    auto hdr=Format::R11G11B10_FLOAT;
    texture(shafts,"Volumes of sunlit air",(w+2)/3,(h+2)/3,Format::R16G16B16A16_FLOAT);
    texture(ao,"Screen space obscurance",(w+1)/2,(h+1)/2,Format::R8_UNORM);
    texture(painted,"Air and contours",w,h,hdr);
    for(auto& t:history) texture(t,"Temporal history",w,h,Format::R16G16B16A16_FLOAT);
    texture(bright,"Light threshold",(w+3)/4,(h+3)/4,hdr);
    texture(glow[0],"Light spread",(w+7)/8,(h+7)/8,hdr);
    texture(glow[1],"Wide light spread",(w+15)/16,(h+15)/16,hdr);
    texture(blurred,"Portrait focus",(w+3)/4,(h+3)/4,hdr);
}
void Finishing::run(Cmd cmd,const View& v,const Texture& scene,const Texture& info,const Texture& depth,const Texture& out) {
    auto g=gpu();
    auto pass=[&](const Pipeline& p,const Texture& targetRT) {
        target(cmd,targetRT);
        p.fullscreen(cmd);
        g->RenderPassEnd(cmd);
    };
    g->BindResource(&scene,0,cmd);
    g->BindResource(&info,1,cmd);
    g->BindResource(&depth,2,cmd);
    pass(lightshafts,shafts);
    g->BindResource(&shafts,11,cmd);
    pass(obscurance,ao);
    g->BindResource(&ao,3,cmd);
    pass(ink,painted);
    g->BindResource(&painted,0,cmd);
    g->BindResource(&history[which],4,cmd);
    which=1-which;
    pass(temporal,history[which]);
    g->BindResource(&history[which],0,cmd);
    pass(extract,bright);
    if(v.stage!=Stage::Field) pass(soften,blurred);
    g->BindResource(&bright,0,cmd);
    pass(downsample,glow[0]);
    g->BindResource(&glow[0],0,cmd);
    pass(downsample,glow[1]);
    g->BindResource(&history[which],0,cmd);
    g->BindResource(&bright,6,cmd);
    g->BindResource(&glow[0],7,cmd);
    g->BindResource(&glow[1],8,cmd);
    g->BindResource(&blurred,9,cmd);
    pass(grade,out);
}
void GpuMeter::init() {
    if(!enabled) return;
    GPUQueryHeapDesc desc;
    desc.query_count=count;
    desc.type=GpuQueryType::TIMESTAMP;
    if(!gpu()->CreateQueryHeap(&desc,&stamps)) { enabled=false; return; }
    GPUBufferDesc buffer;
    buffer.size=sizeof(uint64_t)*count;
    buffer.usage=Usage::READBACK;
    for(auto& b:readings) if(!gpu()->CreateBuffer(&buffer,nullptr,&b)) enabled=false;
}
void GpuMeter::at(Cmd cmd,int point) {
    if(!enabled) return;
    auto g=gpu();
    auto& buffer=readings[g->GetBufferIndex()];
    if(!point) {
        if(++age>90+frames) {
            auto* values=static_cast<const uint64_t*>(buffer.mapped_data);
            double scale=1000./double(g->GetTimestampFrequency());
            if(values[count-1]>values[0]) {
                for(int k=1;k<count;++k) totals[k]+=double(values[k]-values[k-1])*scale;
                totals[0]+=double(values[count-1]-values[0])*scale;
                recorded++;
            }
        }
        g->QueryReset(&stamps,0,count,cmd);
    }
    g->QueryEnd(&stamps,point,cmd);
    if(point==count-1) g->QueryResolve(&stamps,0,count,&buffer,0,cmd);
}
void GpuMeter::report() {
    if(!recorded) return;
    for(auto& t:totals) t/=recorded;
    log("GPU timestamps %d frames. Mean total %.3f ms | sky %.3f shadows %.3f land %.3f meadow %.3f fx %.3f post %.3f UI %.3f",
        recorded,totals[0],totals[1],totals[2],totals[3],totals[4],totals[5],totals[6],totals[7]);
}
} // namespace wild::gfx
