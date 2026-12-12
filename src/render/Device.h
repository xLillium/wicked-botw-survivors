#pragma once
#include "Desktop.h"

namespace wild {
extern bool scripted;
void log(const char* fmt,...);
[[noreturn]] void fail(const std::string& msg);

namespace gfx {
using namespace wi::graphics;
inline GraphicsDevice* gpu() { return wi::graphics::GetDevice(); }
using F2=DirectX::XMFLOAT2;
using F3=DirectX::XMFLOAT3;
using F4=DirectX::XMFLOAT4;
using Mat=DirectX::XMFLOAT4X4;
using Cmd=CommandList;
using Load=RenderPassImage::LoadOp;
using Store=RenderPassImage::StoreOp;
constexpr auto read=ResourceState::SHADER_RESOURCE;
constexpr auto writable=ResourceState::UNORDERED_ACCESS;
void viewport(Cmd cmd,uint32_t w,uint32_t h);
void shader(Shader& dest,const char* file,ShaderStage stage);
void texture(Texture& t,const char* label,uint32_t w,uint32_t h,Format format,BindFlag flags=BindFlag::RENDER_TARGET);
void image(Texture& t,const wchar_t* path,bool srgb=true);
void rgba(Texture& t,const uint8_t* pixels,uint32_t w,uint32_t h,bool srgb,uint32_t mips=1);
void buffer(GPUBuffer& b,const void* bytes,size_t length,BindFlag flags,uint32_t stride=0);
inline void vertex(Cmd cmd,const GPUBuffer& vb,uint32_t stride,uint64_t offset=0,int slot=0) {
    auto ptr=&vb;
    gpu()->BindVertexBuffers(&ptr,slot,1,&stride,&offset,cmd);
}
template<class T> void stream(Cmd cmd,const std::vector<T>& data,int slot=0) {
    size_t bytes=data.size()*sizeof(T);
    auto a=gpu()->AllocateGPU(bytes,cmd);
    std::memcpy(a.data,data.data(),bytes);
    vertex(cmd,a.buffer,sizeof(T),a.offset,slot);
}
inline void target(Cmd cmd,const Texture& color,Load op=Load::DONTCARE) {
    auto desc=RenderPassImage::RenderTarget(&color,op);
    gpu()->RenderPassBegin(&desc,1,cmd);
    viewport(cmd,color.desc.width,color.desc.height);
}
inline auto depthTarget(const Texture& t,Load op=Load::CLEAR) {
    return RenderPassImage::DepthStencil(&t,op,Store::STORE,read,read);
}
inline void transition(Cmd cmd,const Texture& t,ResourceState a,ResourceState b) {
    auto barrier=GPUBarrier::Image(&t,a,b);
    gpu()->Barrier(&barrier,1,cmd);
}

void snapshot(Cmd cmd,const Texture& source,Texture& destination,const char* label);
enum class Depth { Off, Write, Test };
enum class Alpha { Solid, Over, Light, Premul };
struct Pipeline {
    Shader vs,ps;
    RasterizerState raster;
    DepthStencilState depth;
    BlendState blend;
    InputLayout input;
    PipelineState state;
    void create(const char* vertexShader,const char* pixelShader,
                Depth z=Depth::Off,Alpha alpha=Alpha::Solid);
    void use(Cmd cmd) const { gpu()->BindPipelineState(&state,cmd); }
    void fullscreen(Cmd cmd) const { use(cmd); gpu()->Draw(3,0,cmd); }
};

// CPU data is streamed to disjoint buffers for all in-flight frames.
template<class T> struct Upload {
    std::array<GPUBuffer,GraphicsDevice::GetBufferCount()> buffers;
    void bind(Cmd cmd,const std::vector<T>& items,int slot) {
        auto& b=buffers[gpu()->GetBufferIndex()];
        size_t bytes=items.size()*sizeof(T);
        if(!b.IsValid() || b.desc.size<bytes) {
            GPUBufferDesc desc;
            desc.usage=Usage::UPLOAD;
            desc.bind_flags=BindFlag::SHADER_RESOURCE;
            desc.misc_flags=ResourceMiscFlag::BUFFER_STRUCTURED;
            desc.stride=sizeof(T);
            desc.size=(items.size()+256)*sizeof(T);
            if(!gpu()->CreateBuffer(&desc,nullptr,&b)) fail("Could not allocate a character data stream.");
        }
        if(bytes) std::memcpy(b.mapped_data,items.data(),bytes);
        gpu()->BindResource(&b,slot,cmd);
    }
};
} // namespace gfx
} // namespace wild
