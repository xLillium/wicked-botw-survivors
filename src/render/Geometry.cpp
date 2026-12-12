#include "Geometry.h"
namespace wild::gfx {
void Sculpt::face(F3 a,F3 b,F3 c,uint32_t rgb,uint32_t mat,F3 out) {
    auto n=unit(cross(b-a,c-a));
    if(dot(n,out)<0) n=-n;
    uint32_t i=put(a,n,rgb,mat);
    put(b,n,rgb,mat,{1,0}); put(c,n,rgb,mat,{1,1});
    tri(i,i+1,i+2);
}
void Sculpt::panel(F3 a,F3 b,F3 c,F3 d,uint32_t rgb,uint32_t mat,F3 out) {
    auto n=unit(cross(c-a,d-b));
    if(dot(n,out)<0) n=-n;
    uint32_t i=put(a,n,rgb,mat);
    put(b,n,rgb,mat,{1,0}); put(c,n,rgb,mat,{1,1}); put(d,n,rgb,mat,{0,1});
    tri(i,i+1,i+2); tri(i,i+2,i+3);
}
void Sculpt::box(F3 p,F3 h,uint32_t rgb,uint32_t mat,float a) {
    F3 z=radial(a,h.z),x=side(radial(a,h.x)),y=up*h.y;
    auto pair=[&](F3 i,F3 j,F3 k) {
        for(float s:{-1.f,1.f}) {
            F3 o=p+k*s;
            panel(o-i-j,o+i-j,o+i+j,o-i+j,rgb,mat,k*s);
        }
    };
    pair(x,y,z); pair(x,z,y); pair(y,z,x);
}
void Sculpt::pole(F3 a,F3 b,float ra,float rb,int n,uint32_t rgb,uint32_t mat,float phase,bool caps) {
    F3 y=unit(b-a),x=std::abs(y.y)>.999f?right:unit(cross(y,up)),z=cross(x,y);
    auto step=[&](float i) {
        float t=phase+i*circle/n;
        return x*std::sin(t)+z*std::cos(t);
    };
    auto cur=step(0);
    for(int k=1;k<=n;++k) {
        auto after=step(float(k));
        if(rb<.0001f) face(a+cur*ra,a+after*ra,b,rgb,mat,cur+after);
        else if(ra<.0001f) face(b+cur*rb,b+after*rb,a,rgb,mat,cur+after);
        else panel(a+cur*ra,a+after*ra,b+after*rb,b+cur*rb,rgb,mat,cur+after);
        if(caps && rb>.0001f) face(b,b+cur*rb,b+after*rb,rgb,mat,y);
        if(caps && ra>.0001f) face(a,a+cur*ra,a+after*ra,rgb,mat,-y);
        cur=after;
    }
}
void Sculpt::rock(F3 p,F3 scale,int steps,int layers,uint32_t rgb,uint32_t mat,Dice& rnd,float rough,float wind) {
    // Offset alternating latitude rings and vary each facet. Keep sharp normals
    // on stone, with soft radial normals on the clusters of leaves.
    auto start=uint32_t(vertices.size());
    float origin=rnd.angle();
    for(int j=0;j<=layers;++j) {
        float a=float(j)/layers*circle*.5f;
        for(int i=0;i<steps;++i) {
            F3 v=radial(origin+(i+.36f*(j%2))*circle/steps,std::sin(a))-up*std::cos(a);
            float r=(j==0 || j==layers)?1:rnd(1-rough,1+rough);
            F3 n=unit({v.x/scale.x,v.y/scale.y,v.z/scale.z});
            if(mat==Crown) n=unit(v+up*.48f);
            float value=(mat==Crown || mat==Lichen)?(.89f+.15f*v.y)*rnd(.965f,1.05f):rnd(.925f,1.045f);
            put(p+v*scale*r,n,tone(rgb,value),mat,{wind,clamp(.5f+.5f*v.y)});
            if(j) {
                unsigned k=start+j*steps+i,l=start+j*steps+(i+1)%steps;
                if(j>1) tri(k-steps,l-steps,k);
                if(j<layers) tri(l-steps,l,k);
            }
        }
    }
}
void Sculpt::ring(F3 o,float r,float R,float lo,float hi,int steps,uint32_t rgb,uint32_t mat,float a,float b) {
    float step=(b-a)/steps;
    for(int i=0;i<steps;++i) {
        F3 x=radial(a+i*step),z=radial(a+(i+1)*step);
        F3 A=o+x*r+up*lo,B=o+x*R+up*lo,C=o+z*R+up*lo,D=o+z*r+up*lo;
        F3 h=up*(hi-lo);
        if(r>.001f) panel(A+h,B+h,C+h,D+h,rgb,mat,up);
        else face(A+h,B+h,C+h,rgb,mat,up);
        if(hi>lo) {
            panel(B,C,C+h,B+h,tone(rgb,.82f),mat,x+z);
            if(r>.001f) panel(A,D,D+h,A+h,tone(rgb,.8f),mat,-x-z);
            if(i==0 && b-a<circle-.001f) panel(A,B,B+h,A+h,rgb,mat,-side(x));
            if(i==steps-1 && b-a<circle-.001f) panel(C,D,D+h,C+h,rgb,mat,side(z));
        }
    }
}
void Geometry::upload(const Sculpt& s) {
    count=s.count();
    if(count==0) return;
    buffer(vb,s.vertices.data(),s.vertices.size()*sizeof(RockVertex),BindFlag::VERTEX_BUFFER);
    buffer(ib,s.indices.data(),s.indices.size()*4,BindFlag::INDEX_BUFFER);
}
void Geometry::bind(Cmd cmd) const {
    vertex(cmd,vb,sizeof(RockVertex));
    gpu()->BindIndexBuffer(&ib,IndexBufferFormat::UINT32,0,cmd);
}
void Geometry::draw(Cmd cmd,uint32_t first,uint32_t n) const {
    gpu()->DrawIndexed(n?n:count,first,0,cmd);
}
} // namespace wild::gfx
