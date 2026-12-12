#include "Device.h"
#include <wincodec.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

namespace wild::gfx {
void viewport(Cmd cmd,uint32_t w,uint32_t h) {
    Viewport vp{0,0,float(w),float(h),0,1};
    gpu()->BindViewports(1,&vp,cmd);
    Rect rect{0,0,int(w),int(h)};
    gpu()->BindScissorRects(1,&rect,cmd);
}
void shader(Shader& dest,const char* file,ShaderStage stage) {
    auto path=std::string("shaders/wild/")+file+".cso";
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()<=0) fail("Missing shader "+path);
    std::vector<uint8_t> data(static_cast<size_t>(in.tellg()));
    in.seekg(0);
    if(!in.read((char*)data.data(),data.size()) ||
       !gpu()->CreateShader(stage,data.data(),data.size(),&dest,file)) fail("Bad shader "+path);
    gpu()->SetName(&dest,file);
}
void Pipeline::create(const char* v,const char* p,Depth z,Alpha a) {
    shader(vs,v,ShaderStage::VS);
    if(p) shader(ps,p,ShaderStage::PS);
    raster.depth_clip_enable=true;
    depth.depth_enable=z!=Depth::Off;
    depth.depth_write_mask=z==Depth::Write?DepthWriteMask::ALL:DepthWriteMask::ZERO;
    depth.depth_func=ComparisonFunc::LESS_EQUAL;
    auto& rt=blend.render_target[0];
    rt.blend_enable=a!=Alpha::Solid;
    if(a==Alpha::Light || a==Alpha::Premul) rt.src_blend=Blend::ONE;
    if(a==Alpha::Light) rt.dest_blend=Blend::ONE;
    rt.dest_blend_alpha=Blend::INV_SRC_ALPHA;
    PipelineStateDesc desc;
    desc.vs=&vs;
    desc.ps=p?&ps:nullptr;
    desc.rs=&raster;
    desc.dss=&depth;
    desc.bs=&blend;
    desc.il=input.elements.empty()?nullptr:&input;
    if(!gpu()->CreatePipelineState(&desc,&state)) fail(std::string("Could not create pipeline for ")+v);
}
void texture(Texture& t,const char* label,uint32_t w,uint32_t h,Format format,BindFlag flags) {
    TextureDesc desc;
    desc.width=w;
    desc.height=h;
    desc.format=format;
    desc.bind_flags=flags|BindFlag::SHADER_RESOURCE;
    if(format==Format::D32_FLOAT) desc.clear.depth_stencil.depth=1.f;
    if(!gpu()->CreateTexture(&desc,nullptr,&t)) fail(std::string("Could not allocate ")+label);
    gpu()->SetName(&t,label);
}
void snapshot(Cmd cmd,const Texture& src,Texture& dest,const char* label) {
    auto& d=src.desc;
    if(!dest.IsValid() || dest.desc.width!=d.width || dest.desc.height!=d.height || dest.desc.format!=d.format)
        texture(dest,label,d.width,d.height,d.format,BindFlag::SHADER_RESOURCE);
    transition(cmd,src,read,ResourceState::COPY_SRC);
    transition(cmd,dest,read,ResourceState::COPY_DST);
    gpu()->CopyResource(&dest,&src,cmd);
    transition(cmd,dest,ResourceState::COPY_DST,read);
    transition(cmd,src,ResourceState::COPY_SRC,read);
}
void rgba(Texture& t,const uint8_t* src,uint32_t w,uint32_t h,bool srgb,uint32_t mips) {
    TextureDesc desc;
    desc.width=w;
    desc.height=h;
    desc.format=srgb?Format::R8G8B8A8_UNORM_SRGB:Format::R8G8B8A8_UNORM;
    desc.bind_flags=BindFlag::SHADER_RESOURCE;
    desc.mip_levels=mips;
    std::vector<SubresourceData> initial(mips);
    initial[0]={src,w*4,h*w*4};
    std::vector<std::vector<uint8_t>> levels(mips);
    for(uint32_t mip=1;mip<mips;++mip) {
        w/=2; h/=2;
        auto& dst=levels[mip];
        dst.resize(w*h*4);
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x) {
            auto* p=src+(y*2*w+x)*8;
            for(int k=0;k<4;++k) dst[(y*w+x)*4+k]=uint8_t((p[k]+p[k+4]+p[k+8*w]+p[k+8*w+4]+2)/4);
        }
        src=dst.data();
        initial[mip]={src,w*4,h*w*4};
    }
    if(!gpu()->CreateTexture(&desc,initial.data(),&t)) fail("Unable to upload atlas.");
}
void image(Texture& t,const wchar_t* path,bool srgb) {
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> convert;
    auto error="Missing or invalid image "+std::filesystem::path(path).generic_string();
    UINT w=0,h=0;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) ||
       FAILED(factory->CreateDecoderFromFilename(path,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder)) ||
       FAILED(decoder->GetFrame(0,&frame)) || FAILED(factory->CreateFormatConverter(&convert)) ||
       FAILED(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)) ||
       FAILED(convert->GetSize(&w,&h)) || !w || !h || w>8192 || h>8192) fail(error);
    std::vector<uint8_t> pixels(w*h*4);
    if(FAILED(convert->CopyPixels(nullptr,w*4,w*h*4,pixels.data()))) fail(error);
    rgba(t,pixels.data(),w,h,srgb,6);
}
void buffer(GPUBuffer& b,const void* bytes,size_t length,BindFlag flags,uint32_t stride) {
    GPUBufferDesc desc;
    desc.size=length;
    desc.bind_flags=flags;
    if(stride) {
        desc.stride=stride;
        desc.misc_flags=ResourceMiscFlag::BUFFER_STRUCTURED;
    }
    if(!gpu()->CreateBuffer(&desc,bytes,&b)) fail("Could not upload a mesh.");
}
} // namespace wild::gfx
