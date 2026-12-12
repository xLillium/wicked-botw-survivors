#include "Landscape.h"

namespace wild::gfx {
namespace {
void leaf(Sculpt& s,F3 stem,F3 axis,F3 across,uint32_t rgb) {
    auto m=stem+axis*.46f;
    F3 n=unit(cross(axis,across));
    if(n.y<0) n=-n;
    F3 crest=m+n*length(across)*.4f;
    F3 tip=stem+axis;
    s.panel(stem,m+across,tip,crest,rgb,Lichen,n);
    s.panel(stem,m-across,tip,crest,tone(rgb,.86f),Lichen,n);
}
void ivy(Sculpt& s,Dice& d,F3 start,F3 forward,float distance) {
    F3 x=side(forward),p=start;
    for(int k=0;k<int(distance*11);++k) {
        float a=float(k%2)*2-1;
        auto q=p+x*d(-.05f,.05f)-up*.093f+forward*d(-.014f,.014f);
        s.pole(p,q,.013f,.009f,4,0x485322,Bark,0,false);
        auto stem=q+forward*.016f;
        leaf(s,stem,forward*.039f+F3{0,-.157f,0}+x*(a*.092f),x*.083f+up*(a*.052f),tone(0x899e33,d(.71f,1.3f)));
        p=q;
    }
}
void column(Sculpt& s,Dice& d,F3 p,float h,float r,float a,bool ruined) {
    uint32_t base=tone(0x9e977d,d(.88f,1.08f));
    auto layer=[&](float lo,float hi,float radius,float top,uint32_t c,int n=10) {
        s.pole(p+up*lo,p+up*hi,radius*r,top*r,n,c,Stone,a);
    };
    s.box(p,{1.44f*r,.16f,1.44f*r},tone(base,.85f),Stone,a);
    s.box(p+up*.18f,{1.26f*r,.076f,1.26f*r},base,Stone,a);
    layer(.24f,.36f,1.22f,1.07f,base);
    layer(.36f,.42f,1.14f,1.14f,tone(base,.7f));
    layer(.42f,h,1,.91f,tone(base,.78f));
    int n=std::max(2,int(h/.56f));
    for(int i=0;i<n;++i) {
        float lo=.42f+(h-.42f)*i/n,hi=.42f+(h-.42f)*(i+1)/n-.017f;
        float w=1.008f-i*.018f;
        float t=ruined && i==n-1?d(-.072f,.072f):d(-.013f,.013f);
        auto l=p+radial(a+.88f,t)+up*lo;
        auto top=l+up*(hi-lo);
        s.pole(l,top,w*r,w*r*.99f,10,tone(base,d(.94f,1.09f)),Stone,a);
        for(int k=0;k<10;++k) {
            F3 z=radial(a+circle*(k+.5f)/10),x=side(z);
            auto end=top+z*(.947f*r*w)-up*.036f;
            auto start=l+z*(.958f*r*w)+up*.033f;
            s.panel(start-x*.095f*r,start+x*.095f*r,end+x*.065f*r,end-x*.065f*r,tone(base,.68f),Relief,z);
        }
    }
    layer(h-.22f,h-.145f,1.05f,1.05f,tone(base,.73f));
    layer(h-.125f,h-.024f,.97f,1.16f,tone(base,1.06f));
    if(!ruined) s.box(p+up*h,{1.18f*r,.076f,1.18f*r},base,Stone,a);
    if(ruined) for(int i=0;i<6;++i) {
        auto q=p+radial(d.angle(),r*d(.32f,.92f))+up*(h+d(-.054f,.034f));
        s.rock(q,{r*.5f,d(.082f,.228f),r*.47f},6,3,base,Stone,d,.4f);
    }
    for(int i=0;i<(ruined?13:5);++i) {
        auto q=p+radial(d.angle(),r*d(.07f,1.1f))+up*(h+(ruined?.082f:.061f));
        s.rock(q,{r*.56f,d(.069f,.116f),r*.39f},6,3,tone(0x6a8a31,d(.84f,1.28f)),Lichen,d,.42f);
        if(i%4==0) ivy(s,d,p+radial(a+i,r*1.09f)+up*h,radial(a+i),std::min(h,d(.48f,1.21f)));
    }
}
}
void pillars(Sculpt& s,const Obstacle& o,Dice& d) {
    auto p=at(o.pos);
    float a=d(-.64f,.64f);
    if(o.arch) {
        auto x=side(radial(a)),z=radial(a);
        float span=float(o.radius)*.736f;
        float h=d(1.63f,2.1f);
        for(float k:{-1.f,1.f}) column(s,d,p+x*(span*k),h,.238f,a,false);
        for(int i=0;i<13;++i) {
            auto f=[&](float t){ return std::cos(t)*x+std::sin(t)*up; };
            auto r=f(circle*.5f*(i+.022f)/13),l=f(circle*.5f*(i+.978f)/13);
            auto at=p+up*h;
            float w=d(.208f,.24f);
            auto A=at+r*(span-w),B=at+l*(span-w),C=at+l*(span+w),D=at+r*(span+w);
            auto z0=z*(i==6?.3f:d(.236f,.26f));
            auto c=tone(0xafa38a,d(.83f,1.1f));
            s.panel(A+z0,B+z0,C+z0,D+z0,c,Stone,z);
            s.panel(A-z0,B-z0,C-z0,D-z0,c,Stone,-z);
            s.panel(A+z0,B+z0,B-z0,A-z0,c,Stone,-r);
            s.panel(D+z0,C+z0,C-z0,D-z0,c,Stone,r);
            s.panel(A-z0,D-z0,D+z0,A+z0,c,Stone,-l+r);
            s.panel(B-z0,C-z0,C+z0,B+z0,c,Stone,l-r);
            if(i%3==0) ancientMark(s,at+unit(r+l)*span+z0*1.01f,x*.12f,up*.215f,0xd4c395,Enamel,i);
            if(i>2 && i<11 && d()<.83f) {
                auto center=(C+D)*.5f;
                s.rock(center,{.246f,.113f,.311f},7,3,tone(0x718a2c,d(.76f,1.19f)),Lichen,d,.25f);
                if(d()<.4f) ivy(s,d,center+z*.28f,z,d(.3f,1.04f));
            }
        }
    } else {
        float radius=float(o.radius)*.437f;
        column(s,d,p,d(1.68f,3.54f),radius,a,true);
        auto q=p+radial(a+2.18f,radius*1.52f);
        column(s,d,q,d(.58f,1.16f),radius*.59f,a+.28f,true);
    }
    for(int i=0;i<13;++i) {
        auto q=p+radial(d.angle(),d(.81f,1.56f));
        q.y=elevation(q.x,q.z)+d(-.08f,.021f);
        float r=d(.098f,.288f);
        s.rock(q,{r,r*d(.3f,1.45f),r*d(.62f,1.37f)},6,3,tone(0x89876c,d(.72f,1.31f)),Stone,d,.28f);
    }
}
void pottery(Sculpt& s,F3 p,Dice& d) {
    // Fired orange slip, a dark hollow rim, triangular gold inlay and foot.
    const auto clay=tone(0xcb5030,d(.89f,1.11f)),lip=0xf08c52u;
    auto band=[&](float a,float b,float x,float y,uint32_t c,uint32_t mat=Clay) {
        s.pole(p+up*a,p+up*b,x,y,18,c,mat,0,false);
    };
    band(-.06f,.06f,.21f,.256f,0x762d23);
    band(.06f,.22f,.254f,.356f,clay);
    band(.22f,.39f,.356f,.394f,clay);
    band(.39f,.425f,.394f,.387f,0xffc347,Enamel);
    band(.425f,.641f,.387f,.239f,0x321f33,Enamel);
    band(.641f,.66f,.239f,.214f,0xfabe39,Enamel);
    band(.66f,.752f,.212f,.21f,clay);
    band(.752f,.79f,.21f,.27f,lip);
    band(.79f,.835f,.27f,.262f,clay);
    band(.835f,.84f,.262f,.194f,lip);
    band(.84f,.76f,.194f,.173f,0x713033);
    s.pole(p+up*.47f,p+up*.768f,.28f,.176f,18,0x221926,Enamel);
    for(int i=0;i<9;++i) {
        float a=circle*i/9;
        auto z=radial(a);
        auto A=p+up*.45f+radial(a-.255f,.381f),B=p+up*.45f+radial(a+.255f,.381f);
        auto tip=p+up*.623f+z*.26f;
        F3 mid=p+up*.45f+z*.379f;
        s.face(A,mid,tip,0xf8c84b,Enamel,z);
        s.face(B,mid,tip,0xe29b2e,Enamel,z);
    }
}
void sanctuary(Sculpt& s,const Shrine& shrine) {
    auto p=at(shrine.pos);
    bool active=shrine.status==Shrine::Active || shrine.status==Shrine::Charging;
    bool purified=shrine.status==Shrine::Purified;
    uint32_t glow=active?0x4bf4ff:purified?0xf9bd57:0x626e64;
    uint32_t mat=active?Azure:purified?Amber:Relief;
    auto rise=[&](float h,float H,float r,float R,uint32_t c,uint32_t m=Stone,int cuts=8) {
        s.pole(p+up*h,p+up*H,r,R,cuts,c,m,circle/16);
    };
    rise(-.19f,.095f,1.59f,1.446f,0x57616a);
    rise(.095f,.138f,1.417f,1.39f,0xbc954e,Copper);
    rise(.138f,.211f,1.36f,1.317f,0x3e4b59);
    rise(.211f,.42f,1.08f,.827f,0x313a49);
    rise(.422f,.478f,.83f,.85f,glow,mat);
    rise(.478f,.673f,.88f,.766f,0x455158);
    rise(.673f,.72f,.764f,.75f,0xce9944,Copper);
    rise(.72f,2.52f,.702f,.434f,0x334052);
    rise(2.52f,2.638f,.502f,.492f,0x192b35);
    rise(2.638f,2.676f,.491f,.481f,glow,mat);
    rise(2.676f,2.78f,.48f,.328f,0xb88945,Copper);
    rise(2.78f,2.91f,.324f,.178f,0x1a3249);
    for(int i=0;i<8;++i) {
        F3 z=radial(i*circle/8),x=side(z);
        auto A=p+up*.23f+z*1.15f,B=p+up*.79f+z*.617f;
        s.pole(A,B,.173f,.115f,5,0x354858,Stone);
        auto lower=p+up*.75f+z*.658f,top=p+up*2.445f+z*.42f;
        s.pole(lower,top,.061f,.029f,5,glow,mat);
        auto q=lower+x*.163f-z*.013f;
        s.pole(q,top+x*.106f,.039f,.028f,5,0x9e833c,Copper);
        s.pole(q+up*.1f+z*.011f,blend(q,top+x*.106f,.4f),.015f,.012f,5,glow,mat);
        auto V=unit(top-lower);
        for(int j=0;j<3;++j) ancientMark(s,lower+V*(.31f+j*.421f)-x*.13f+z*.006f,x*.128f,V*.18f,glow,mat,i+j);
    }
    for(int i=0;i<24;++i) {
        auto z=radial(i*circle/24),x=side(z);
        s.ring(p,1.81f,1.88f,.02f,.034f,5,glow,mat,i*circle/24+.009f,(i+1)*circle/24-.009f);
        if(i%2==0) ancientMark(s,p+z*1.64f+up*.041f,x*.22f,z*.22f,glow,mat,i+1);
    }
}
} // namespace wild::gfx
