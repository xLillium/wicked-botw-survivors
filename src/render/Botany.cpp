#include "Landscape.h"
namespace wild::gfx {
namespace {
void leaf(Sculpt& s,F3 stem,F3 dir,float w,uint32_t rgb,float droop) {
    auto x=unit(side(dir))*w;
    auto tip=stem+dir-up*droop;
    auto root=stem+dir*.54f;
    F3 n=unit(cross(x,dir));
    if(n.y<0) n=-n;
    auto mid=root+n*w*.37f;
    s.panel(stem,root+x,tip,mid,rgb,Herb,n);
    s.panel(stem,root-x,tip,mid,tone(rgb,.77f),Herb,n);
}
void bloom(Sculpt& s,F3 p,F3 axis,int petals,float size,uint32_t tint,bool cup,bool grass=false) {
    F3 tangent=unit(cross(axis,forward));
    F3 binormal=unit(cross(tangent,axis));
    F3 y=axis*size;
    int start=int(s.vertices.size());
    for(int j=0;j<petals;++j) {
        float a=circle*j/petals;
        F3 x=tangent*std::cos(a)+binormal*std::sin(a);
        F3 z=tangent*std::sin(a)-binormal*std::cos(a);
        F3 n=unit(axis-x*(cup?.94f:.23f));
        F3 c=p+x*size*.61f+y*(cup?.38f:.08f);
        F3 span=z*(size*(cup?.48f:.275f));
        F3 tip=p+x*size+y*(cup?.92f:.23f);
        auto k=s.put(p,n,tone(tint,.81f),Petal);
        s.put(c+span,n,tint,Petal);
        s.put(tip+span*.43f,n,tone(tint,1.08f),Petal);
        s.put(tip-span*.43f,n,tone(tint,1.04f),Petal);
        s.put(c-span,n,tint,Petal);
        s.tri(k,k+1,k+2); s.tri(k,k+2,k+3); s.tri(k,k+3,k+4);
    }
    s.pole(p-y*.02f,p+y*.34f,.23f*size,.29f*size,6,cup?0x60262c:0xffb52a,Petal);
}
}
void wildPlants(Sculpt& s,Dice& d,F3 p,float h,int kind,int detail) {
    if(kind==9 || kind==10) {
        if(kind==9) {
            for(int j=0;j<6;++j) {
                F3 root=p+radial(d.angle(),d(.02f,.46f));
                float a=d(.025f,.14f);
                s.rock(root,{a,a*.43f,a*.69f},5,3,tone(0xad9b77,d(.74f,1.3f)),Stone,d,.31f);
            }
        } else {
            s.rock(p,{.41f,.28f,.34f},7,4,0x928d69,Stone,d,.32f);
            s.rock(p+F3{-.12f,.18f,.05f},{.32f,.11f,.26f},7,3,0x7d8c33,Lichen,d);
        }
        return;
    }
    if(kind==6 || kind==7) {
        if(kind==6) for(int j=0;j<11;++j) {
            auto dir=radial(d.angle(),d(.18f,.47f))+up*d(.33f,.92f);
            leaf(s,p,dir,d(.046f,.132f),tone(0x779433,d(.8f,1.38f)),d(.08f,.23f));
        }
        else for(int j=0;j<6;++j) {
            auto z=radial(d.angle()),x=side(z);
            float length=d(.39f,.66f);
            auto stem=p+up*length*.36f;
            for(int k=0;k<8;++k) {
                float t=k/8.f;
                F3 q=p+(z*(.81f*t)+up*(1.71f*t-.88f*t*t))*length;
                if(k) s.pole(stem,q,.006f,.005f,3,0x74952f,Herb,0,false);
                for(float a:{-1.f,1.f}) {
                    float scale=1-.39f*t;
                    auto end=q+(z*.095f+x*(.137f*a)+up*.06f)*scale;
                    s.face(q-z*.02f,end,q+z*.051f+up*.027f,tone(0x7ba63b,d(.85f,1.21f)),Herb);
                }
                stem=q;
            }
        }
        return;
    }
    if(kind==8) {
        for(int i=0;i<8;++i) {
            F3 z=radial(d.angle()),p0=p+z*.057f,m=p0+up*d(.44f,.67f)+z*.102f;
            F3 a=unit(up+z*.61f);
            s.pole(p0,m,.008f,.006f,3,0xacc05b,Herb,0,false);
            for(int k=0;k<5;++k) {
                F3 dir=radial(k*2.39f);
                auto q=m+a*(.032f*k);
                s.face(q-dir*.02f,q+dir*.018f,q+dir*.056f+a*.117f,tone(0xf7de87,d(.86f,1.1f)),Petal,z);
            }
        }
        return;
    }
    constexpr uint32_t petals[]={0xfff7ce,0xffcb29,0xa989ff,0xfb5233,0x73caff,0xff9ec8};
    for(int j=0;j<5;++j) {
        auto z=radial(d.angle());
        leaf(s,p,z*d(.12f,.22f)+up*d(.26f,.45f),d(.024f,.059f),tone(0x6da343,d(.68f,1.14f)),d(.011f,.12f));
    }
    int stems=kind==2?3:kind==3?2:4;
    for(int j=0;j<stems;++j) {
        auto z=radial(j*2.4f);
        float height=d(.38f,.58f)+(kind==2?.21f:0);
        auto end=p+up*height+z*d(.07f,.226f);
        auto middle=blend(p,end,.62f)-z*.044f;
        s.pole(p,middle,.009f,.007f,3,0x509239,Herb,0,false);
        s.pole(middle,end,.007f,.005f,3,0x65a238,Herb,0,false);
        leaf(s,middle,z*.119f+up*.112f,.035f,0x83a03c,.04f);
        auto center=tone(petals[kind],d(.894f,1.12f));
        if(kind==2) {
            for(int k=0;k<7;++k) {
                F3 o=end-up*(.028f*k);
                auto a=radial(k*2.4f);
                float r=.031f+k*.0034f;
                s.pole(o,o+unit(a+up*.74f)*(.041f+k*.003f),.011f,r,5,tone(center,1.31f-k*.095f),Petal,0,true);
            }
        } else bloom(s,end,unit(up+z*.53f),kind==0?8:5,d(.054f,.092f)*(kind==3?1.26f:1),center,kind==3);
    }
}
} // namespace wild::gfx
