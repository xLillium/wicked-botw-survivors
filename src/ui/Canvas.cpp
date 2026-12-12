#include "Canvas.h"
namespace wild::ui {
void Canvas::begin(int width,int height,float seconds) {
    vertices.clear();
    float aspect=float(width)/height;
    narrow=aspect<1.14f;
    dpi=narrow?std::min(width/425.f,height/665.f):std::min(height/720.f,width/1080.f);
    w=width/dpi; h=height/dpi;
    t=seconds; opacity=1;
}
void Canvas::flush(gfx::Cmd cmd,const gfx::Texture& rt) {
    if(vertices.empty()) return;
    auto g=gfx::gpu();
    gfx::target(cmd,rt,gfx::Load::LOAD);
    g->BindResource(&letters,0,cmd);
    g->BindResource(&icons,1,cmd);
    pipeline.use(cmd);
    g->BindDynamicConstantBuffer(gfx::F4{w,h,dpi,t},1,cmd);
    gfx::stream(cmd,vertices);
    g->Draw(uint32_t(vertices.size()),0,cmd);
    g->RenderPassEnd(cmd);
}
void Canvas::face(F2 a,F2 b,F2 c,C aColor,C bColor,C cColor) {
    vertices.push_back({a,{},alpha(aColor,opacity),0});
    vertices.push_back({b,{},alpha(bColor,opacity),0});
    vertices.push_back({c,{},alpha(cColor,opacity),0});
}
void Canvas::quad(Box box,C ca,C cb,C cc,C cd,uint32_t mode,F2 start,F2 stop) {
    auto x=box.x,y=box.y,r=x+box.w,b=y+box.h;
    Vertex A{{x,y},start,alpha(ca,opacity),mode};
    Vertex B{{r,y},{stop.x,start.y},alpha(cb,opacity),mode};
    Vertex C0{{r,b},stop,alpha(cc,opacity),mode};
    Vertex D{{x,b},{start.x,stop.y},alpha(cd,opacity),mode};
    vertices.push_back(A); vertices.push_back(B); vertices.push_back(C0);
    vertices.push_back(A); vertices.push_back(C0); vertices.push_back(D);
}
void Canvas::wash(Box box,C a,C b,bool vertical) {
    if(vertical) quad(box,a,a,b,b); else quad(box,a,b,b,a);
}
void Canvas::stroke(F2 a,F2 b,float width,C c,C end) {
    F2 v=b-a;
    float len=std::sqrt(v.x*v.x+v.y*v.y);
    if(len<.001f || width<=0) return;
    if(!end) end=c;
    F2 n={-v.y/len,v.x/len};
    float fringe=.57f/dpi;
    float r=std::max(0.f,width*.5f-fringe*.72f);
    F2 p=n*r,q=n*(width*.5f+fringe);
    float intensity=std::min(1.f,width*dpi*1.07f);
    c=alpha(c,intensity); end=alpha(end,intensity);
    if(r>0) {
        face(a-p,b-p,b+p,c,end,end); face(b+p,a+p,a-p,end,c,c);
    }
    for(float side:{-1.f,1.f}) {
        F2 i=p*side,o=q*side;
        face(a+i,b+i,b+o,c,end,alpha(end,0));
        face(b+o,a+o,a+i,alpha(end,0),alpha(c,0),c);
    }
}
void Canvas::diamond(float x,float y,float r,C c,float aspect) {
    F2 a={x-r,y},b={x,y-r*aspect},d={x,y+r*aspect},e={x+r,y};
    tri(a,b,e,c);tri(a,e,d,c);
}
void Canvas::disc(float x,float y,float r,C c,bool soft) {
    quad({x-r,y-r,2*r,2*r},c,c,c,c,soft?4:3);
}
void Canvas::arc(float x,float y,float r,float width,C c,float amount,float angle) {
    int n=std::clamp(int(4+std::abs(amount)*r*1.9f),5,168);
    if(amount==0 || width<=0) return;
    F2 first={x+r*std::cos(angle),y+r*std::sin(angle)};
    for(int i=1;i<=n;++i) {
        float a=angle+i*6.2831853f*amount/n;
        F2 end={x+r*std::cos(a),y+r*std::sin(a)};
        stroke(first,end,width,c); first=end;
    }
}
void Canvas::bevel(Box b,float r,C c,C border,float thickness) {
    auto x=b.x,y=b.y,X=x+b.w,Y=y+b.h;
    r=std::min({r,b.w*.5f,b.h*.5f});
    F2 corners[8]={{x+r,y},{X-r,y},{X,y+r},{X,Y-r},{X-r,Y},{x+r,Y},{x,Y-r},{x,y+r}};
    if(c>>24) for(int i=1;i<7;++i) tri(corners[0],corners[i],corners[i+1],c);
    if(border>>24) for(int i=0;i<8;++i) stroke(corners[i],corners[(i+1)%8],thickness,border);
}
void Canvas::rule(float x,float y,float size,C c) {
    stroke({x,y},{x-size*.5f,y},1,c,alpha(c,0));
    stroke({x,y},{x+size*.5f,y},1,c,alpha(c,0));
    diamond(x,y,3.8f,c);
    diamond(x,y,2,ink);
}
void Canvas::icon(int id,float x,float y,float size,C c) {
    float x0=(id%8)/8.f,y0=(id/8)/8.f;
    quad({x-size*.5f,y-size*.5f,size,size},c,c,c,c,2,{x0+.0006f,y0+.0006f},{x0+.1244f,y0+.1244f});
}
} // namespace wild::ui
