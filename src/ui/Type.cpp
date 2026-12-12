#include "Canvas.h"
#include <sstream>

namespace wild::ui {
namespace {
constexpr int size=2048;
int next(Text s,size_t& pos) {
    unsigned cp=(unsigned char)s[pos++];
    if(cp>=0xc0) {
        int n=cp<0xe0?1:cp<0xf0?2:3;
        cp&=(1u<<(6-n))-1;
        while(n-- && pos<s.size()) cp=cp*64+((unsigned char)s[pos++]&63);
    }
    if(cp>=32 && cp<=126) return cp-32;
    constexpr wchar_t extra[]=L"°×•—–’“”…·♥▲▼→←∞";
    for(int k=0;extra[k];++k) if(cp==extra[k]) return 95+k;
    return '?'-32;
}
void makeTypeface(Canvas& ui) {
    // Windows rasterizes installed system typefaces into one anti-aliased
    // glyph atlas at startup. No redistributable font files are required.
    using namespace wi::graphics;
    struct FontDef { const wchar_t* name; int px,weight; bool italic; };
    static constexpr FontDef defs[FontCount]={
        {L"Segoe UI",58,600,false},{L"Palatino Linotype",68,700,false},{L"Georgia",64,400,true},
        {L"Times New Roman",157,700,false},{L"Georgia",64,400,false}
    };
    constexpr wchar_t extra[]=L"°×•—–’“”…·♥▲▼→←∞";
    HDC dc=CreateCompatibleDC(nullptr);
    MAT2 transform{};
    transform.eM11.value=1; transform.eM22.value=1;
    int x=4,y=4,shelf=0;
    constexpr int pad=6;
    std::array<std::vector<uint8_t>,5> mips;
    mips[0].resize(size*size);
    std::vector<uint8_t> bytes;
    for(int i=0;i<FontCount;++i) {
        auto& f=ui.styles[i];
        auto& def=defs[i];
        HFONT hf=CreateFontW(-def.px,0,0,0,def.weight,def.italic,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,
                              CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,def.name);
        auto old=SelectObject(dc,hf);
        f.height=float(def.px);
        for(int k=0;k<int(95+std::size(extra)-1);++k) {
            wchar_t ch=k<95?wchar_t(k+32):extra[k-95];
            if(i==Logo && (ch<L'A' || ch>L'Z')) continue;
            GLYPHMETRICS gm{};
            auto length=GetGlyphOutlineW(dc,ch,GGO_GRAY8_BITMAP|GGO_UNHINTED,&gm,0,nullptr,&transform);
            if(length==GDI_ERROR) fail("Windows could not create the interface typeface.");
            int width=gm.gmBlackBoxX,height=gm.gmBlackBoxY;
            if(ch==L'H') f.cap=float(height);
            auto& g=f.glyph[k];
            g.advance=float(gm.gmCellIncX);
            if(!length) continue;
            if(x+width+pad>=size) { x=pad; y+=shelf+pad*2; shelf=0; }
            if(y+height+pad>=size) fail("Text atlas capacity exceeded.");
            bytes.resize(length);
            GetGlyphOutlineW(dc,ch,GGO_GRAY8_BITMAP|GGO_UNHINTED,&gm,length,bytes.data(),&transform);
            auto stride=(width+3)&~3;
            for(int j=0;j<height;++j) for(int col=0;col<width;++col)
                mips[0][(y+j)*size+x+col]=uint8_t(std::min(255,bytes[j*stride+col]*4));
            g.offset={float(gm.gmptGlyphOrigin.x-2),-float(gm.gmptGlyphOrigin.y+2)};
            g.size={float(width+4),float(height+4)};
            g.uv0={float(x-2)/size,float(y-2)/size};
            g.uv1={float(x+width+2)/size,float(y+height+2)/size};
            x+=width+pad*2; shelf=std::max(shelf,height);
        }
        SelectObject(dc,old);
        DeleteObject(hf);
    }
    DeleteDC(dc);
    TextureDesc desc;
    desc.format=Format::R8_UNORM;
    desc.width=desc.height=size;
    desc.mip_levels=uint32_t(mips.size());
    desc.bind_flags=BindFlag::SHADER_RESOURCE;
    SubresourceData init[5]{};
    for(int i=0;i<int(mips.size());++i) {
        int w=size>>i;
        if(i) {
            mips[i].resize(w*w);
            for(int j=0;j<w;++j) for(int x0=0;x0<w;++x0) {
                auto p=mips[i-1].data()+(j*w*2+x0)*2;
                mips[i][j*w+x0]=uint8_t((p[0]+p[1]+p[2*w]+p[2*w+1]+2)/4);
            }
        }
        init[i]={mips[i].data(),unsigned(w),unsigned(w*w)};
    }
    if(!gfx::gpu()->CreateTexture(&desc,init,&ui.letters)) fail("Could not upload the glyph atlas.");
}
}
void Canvas::load() {
    using namespace wi::graphics;
    makeTypeface(*this);
    gfx::image(icons,L"assets/icons.png",false);
    pipeline.input.elements={{"POSITION",0,Format::R32G32_FLOAT},{"TEXCOORD",0,Format::R32G32_FLOAT},
        {"COLOR",0,Format::R8G8B8A8_UNORM},{"MODE",0,Format::R32_UINT}};
    pipeline.create("uiVS","uiPS",gfx::Depth::Off,gfx::Alpha::Over);
    vertices.reserve(32000);
}
float Canvas::measure(Text s,float n,Font font,float track) const {
    auto& style=styles[font];
    float scale=n/style.height,w=0;
    for(size_t i=0;i<s.size();) w+=style.glyph[next(s,i)].advance*scale+track;
    return std::max(0.f,w-track);
}
void Canvas::print(Text s,float x,float y,float n,C color,Font font,Align align,float track,float maxWidth,float shadow) {
    auto& style=styles[font];
    float width=measure(s,n,font,track);
    if(maxWidth>0 && width>maxWidth) {
        track*=maxWidth/width; n*=maxWidth/width;
        width=maxWidth;
    }
    if(shadow>0) print(s,x+shadow*.27f,y+shadow,n,alpha(black,.87f*(color>>24)/255.f),font,align,track);
    float px=x-(align==Center?width*.5f:align==Right?width:0);
    float scale=n/style.height;
    float baseline=std::round((y+.47f*style.cap*scale)*dpi)/dpi;
    for(size_t i=0;i<s.size();) {
        auto& g=style.glyph[next(s,i)];
        if(g.size.x) {
            auto pos=F2{px,baseline}+g.offset*scale;
            Box b{pos.x,pos.y,g.size.x*scale,g.size.y*scale};
            quad(b,color,color,color,color,(font==Logo && color!=black && (color&0xffffff)!=0x02090c)?5:1,g.uv0,g.uv1);
        }
        px+=g.advance*scale+track;
    }
}
int Canvas::wrap(Text s,float x,float y,float limit,float n,float gap,C c,Font style,Align align,int maxLines) {
    int lines=0;
    size_t i=0;
    while(i<s.size() && lines<maxLines) {
        size_t end=i;
        for(;;) {
            auto k=s.find(' ',end+1);
            if(k==Text::npos) k=s.size();
            if(end>i && measure(s.substr(i,k-i),n,style)>limit) break;
            end=k;
            if(end>=s.size()) break;
        }
        print(s.substr(i,end-i),x,y+lines*gap,n,c,style,align,0,limit);
        i=end+1; ++lines;
    }
    return lines;
}
std::string number(int n) { return std::to_string(n); }
std::string duration(int s) {
    char text[32]; std::snprintf(text,sizeof(text),"%02d:%02d",s/60,s%60); return text;
}
} // namespace wild::ui
