#include "Weather.h"
using namespace DirectX;
namespace wild::gfx {
namespace {
uint32_t scramble(uint32_t x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);
}
float value(int x,int y,int z,int wrap) {
    auto h=scramble((x&wrap) + 733u*(y&wrap) + 3313u*(z&wrap));
    return (h&65535)/65535.f;
}
float interp(float a,float b,float f) { return a+(b-a)*f; }
float lattice(int x,int y,int z,int size,int period) {
    float scale=float(period)/size;
    int a=int(x*scale),b=int(y*scale),c=int(z*scale);
    float u=float(smooth(x*scale-a)),v=float(smooth(y*scale-b)),w=float(smooth(z*scale-c));
    auto layer=[&](int k) {
        auto row=[&](int j){ return interp(value(a,j,k,period-1),value(a+1,j,k,period-1),u); };
        return interp(row(b),row(b+1),v);
    };
    return interp(layer(c),layer(c+1),w);
}
// Distance to the nearest billow centre in a tileable 3D lattice.
// Only generated once. Sampling two advected scales of this volume keeps
// the whole sky coherent while the viewer orbits the character.
float billow(int x,int y,int z,int size,int period) {
    const float s=float(period)/size;
    int a=int(x*s),b=int(y*s),c=int(z*s);
    float best=1;
    for(int k=c-1;k<=c+1;++k) for(int j=b-1;j<=b+1;++j) for(int i=a-1;i<=a+1;++i) {
        auto m=period-1;
        uint32_t h=scramble((i&m)+733u*(j&m)+3313u*(k&m));
        float dx=i+.131f+.738f*((h&1023)/1023.f)-x*s;
        float dy=j+.131f+.738f*(((h>>10)&1023)/1023.f)-y*s;
        float dz=k+.131f+.738f*(((h>>20)&1023)/1023.f)-z*s;
        best=std::min(best,dx*dx+dy*dy+dz*dz);
    }
    return 1-std::sqrt(best);
}
uint8_t channel(float v) { return uint8_t(std::clamp(v,0.f,1.f)*255+.5f); }
}
void Weather::load() {
    constexpr int n=256;
    std::vector<uint8_t> pixels(n*n*4);
    for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
        auto i=(y*n+x)*4;
        auto f=[&](int k,int layer=0){ return lattice(x,y,layer,n,k); };
        pixels[i]=channel((f(4)*.42f+f(8)*.29f+f(16)*.155f+f(32)*.085f+f(64)*.05f-.5f)*1.44f+.5f);
        pixels[i+1]=channel(f(16,87)*.65f+f(32,87)*.23f+f(64,87)*.12f);
        pixels[i+2]=channel(f(32,42)*.44f+f(64,42)*.32f+f(128,42)*.24f);
        pixels[i+3]=uint8_t(scramble(x+y*n)>>24);
    }
    rgba(fields,pixels.data(),n,n,false,8);
    constexpr int m=64;
    pixels.resize(m*m*m*2);
    for(int z=0;z<m;++z) for(int y=0;y<m;++y) for(int x=0;x<m;++x) {
        auto i=(z*m*m+y*m+x)*2;
        auto f=[&](int k){ return lattice(x,y,z,m,k); };
        pixels[i]=channel((f(4)*.55f+f(8)*.26f+f(16)*.13f+f(32)*.06f-.5f)*1.58f+.5f);
        pixels[i+1]=channel(billow(x,y,z,m,8)*.83f+.17f*f(32));
    }
    TextureDesc d;
    d.type=TextureDesc::Type::TEXTURE_3D;
    d.width=d.height=d.depth=m;
    d.bind_flags=BindFlag::SHADER_RESOURCE;
    d.format=Format::R8G8_UNORM;
    SubresourceData data{pixels.data(),2*m,2*m*m};
    if(!gpu()->CreateTexture(&d,&data,&volume)) fail("Could not create cloud field.");
    scatter.create("screenVS","cloudPS");
    background.create("farVS","skyPS",Depth::Test);
}
void Weather::begin(Cmd cmd,Camera& cam,const View& v) {
    auto& frame=cam.frame;
    auto q=v.settings.quality;
    const bool field=v.stage==Stage::Field;
    const uint32_t sizes[2]={q==2?2048u:q==1?1536u:1024u,q==2?1536u:q==1?1024u:768u};
    XMVECTOR light=XMVector3Normalize(XMLoadFloat4(&frame.sun));
    XMVECTOR up=XMVectorSet(0,1,0,0);
    for(int k=0;k<2;++k) {
        auto& t=cascades[k];
        unsigned n=sizes[k];
        if(!t.IsValid() || t.desc.width!=n) texture(t,k?"Hillside shadows":"Near shadows",n,n,Format::D32_FLOAT,BindFlag::DEPTH_STENCIL);
        float extent=field?(k?62.f:23.f):(k?78.f:7.f);
        // Align the centre in light space to a whole shadow texel, so that
        // small camera movements never swim through the stonework.
        XMVECTOR center=XMLoadFloat3(&cam.center);
        if(!field) center=XMVectorSet(0,1,k?-14.f:0.f,0);
        auto rotation=XMMatrixLookAtRH(light*86.f,XMVectorZero(),up);
        XMVECTOR offset=XMVector3TransformCoord(center,rotation);
        float x=std::round(XMVectorGetX(offset)*n/extent)*extent/n;
        float y=std::round(XMVectorGetY(offset)*n/extent)*extent/n;
        XMMATRIX ortho=XMMatrixOrthographicOffCenterRH(x-extent*.5f,x+extent*.5f,y-extent*.5f,y+extent*.5f,1,190);
        XMStoreFloat4x4(&frame.light[k],rotation*ortho);
    }
    frame.shadow={1.f/sizes[0],1.f/sizes[1],field?.022f:.008f,field?.062f:.083f};
    gpu()->BindDynamicConstantBuffer(frame,0,cmd);
    gpu()->BindResource(&fields,5,cmd);
    gpu()->BindResource(&volume,6,cmd);
    if(!field) {
        uint32_t div=q==2?2:3;
        uint32_t width=(v.width+div-1)/div,height=(v.height+div-1)/div;
        if(!clouds.IsValid() || clouds.desc.width!=width || clouds.desc.height!=height)
            texture(clouds,"Volumetric sky",width,height,Format::R11G11B10_FLOAT);
        target(cmd,clouds);
        scatter.fullscreen(cmd);
        gpu()->RenderPassEnd(cmd);
    }
}
void Weather::skyPass(Cmd cmd,const View& v) {
    if(v.stage==Stage::Field) return;
    gpu()->BindResource(&clouds,7,cmd);
    background.fullscreen(cmd);
}
void Weather::shadowPass(Cmd cmd,int pass) {
    auto t=depthTarget(cascades[pass]);
    gpu()->RenderPassBegin(&t,1,cmd);
    unsigned n=cascades[pass].desc.width;
    viewport(cmd,n,n);
}
void Weather::light(Cmd cmd) {
    gpu()->BindResource(&cascades[0],3,cmd);
    gpu()->BindResource(&cascades[1],4,cmd);
}
} // namespace wild::gfx
