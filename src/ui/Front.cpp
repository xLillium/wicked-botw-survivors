#include "Interface.h"

namespace wild::ui {
void Interface::veil(float a) {
    fill({0,0,w,h},alpha(0xff041419,a));
    wash({0,0,w,h*.48f},0x9b061423,0x00081720,true);
    wash({0,h*.57f,w,h*.43f},0x0003141a,0xc5000c13,true);
    float r=std::min(w,h)*.47f;
    disc(w*.5f,h*.48f,r,0x1616bba0,true);
}
void Interface::hint(float x,float y,Text key,Text text) {
    float span=std::max(26.f,measure(key,13)+15);
    bevel({x,y-11,span,22},4,0xa8051218,0x99ecdfb0);
    print(key,x+span*.5f,y,12,cream,Body);
    print(text,x+span+9,y,14,cream,Body,Left,.15f,0,1.3f);
}
void Interface::button(Box b,Text label,Verb verb,int n,int symbol,int variant) {
    bool active=choose(b,verb,n);
    C text=active?0xff152932:cream;
    C fillColor=active?0xffffe7a9:variant?0xdd0a1c24:0xa40a1f25;
    C line=active?0xfffff8d4:variant?oldgold:0x85789a91;
    float x=b.center(),y=b.middle();
    if(active) {
        disc(x,y,b.h*1.52f,0x3358cab8,true);
        bevel({b.x-3,b.y-3,b.w+6,b.h+6},10,0x12000f17,0xacffdb8d,1.2f);
    }
    bevel(b,7,fillColor,line,1.25f);
    auto color=active?ink:gold;
    float limit=b.w-(symbol>=0?59:27);
    if(symbol>=0) icon(symbol,b.x+23,y,23);
    print(label,x+(symbol>=0?9:0),y-1,variant?20.f:16.f,text,variant?Head:Body,Center,.17f,limit);
    if(active && variant) {
        diamond(b.x+13,y,2.7f,color);
        diamond(b.x+b.w-13,y,2.7f,color);
    }
}
void Interface::roundButton(float x,float y,int symbol,Verb v,float radius,int n,bool active) {
    bool f=choose({x-radius-3,y-radius-3,2*radius+6,2*radius+6},v,n);
    disc(x,y,radius,active?0xe91a5a55:f?0xf137514b:0xcf071922);
    arc(x,y,radius-.6f,f?1.8f:1,active?teal:f?cream:0xc2d8be7b);
    if(f) arc(x,y,radius+2.35f,.86f,0xd4f2dc95);
    icon(symbol,x,y,1.15f*radius);
}
void Interface::back() {
    float x=narrow?w*.5f-72:42,y=narrow?h-47:h-54;
    bool f=choose({x-8,y-18,151,36},Verb::Back);
    if(f) wash({x-16,y-20,174,40},0x393ae8b9,0x003ae8b9);
    hint(x,y,pad?"B":"Esc","Back");
}
void Interface::header(Text name,Text sub) {
    float y=narrow?44:h*.107f;
    print(name,w*.5f,y,narrow?31.f:43.f,cream,Head,Center,1.1f,w-32,2);
    rule(w*.5f,y+33,std::min(w*.77f,487.f));
    if(!sub.empty()) print(sub,w*.5f,y+57,narrow?14.f:16.f,gold,Book,Center,.32f,w-36);
}
void Interface::emblem(float x,float y,float k) {
    // The broken solar ring and two seed leaves repeat the radial pattern in
    // the plaza floor. A suspended turquoise lozenge is its compass needle.
    auto at=[&](float a,float b){ return F2{x+a*k,y+b*k}; };
    auto line=[&](float a,float b,float p,float q,float size,C c) {
        stroke(at(a,b),at(p,q),size*k,c);
    };
    float spin=t*.072f;
    disc(x,y,46*k,0x5355ffe0,true);
    for(int i=0;i<4;++i) {
        arc(x,y,26*k,1.42f*k,0xebffe7a7,.171f,-.51f+i*1.5708f);
        arc(x,y,31*k,.9f*k,0xb0eac268,.123f,spin+i*1.5708f);
        float a=spin+i*1.5708f;
        diamond(x+31*k*std::cos(a),y+31*k*std::sin(a),1.43f*k,cream);
    }
    for(float a:{-1.f,1.f}) {
        line(0,-39,a*12,-2,1.83f,gold);
        line(a*12,-2,0,25,1.62f,gold);
        line(a*6,-4,a*22,7,1,gold);
        tri(at(a*8,12),at(a*37,-7),at(a*23,8),gold);
        tri(at(a*24,9),at(a*54,-6),at(a*32,9),0xfff9df97);
        tri(at(a*21,14),at(a*43,9),at(a*29,16),oldgold);
        line(a*42,-5,a*71,-5,1.3f,gold);
        stroke(at(a*71,-5),at(a*121,-5),.85f,oldgold,alpha(oldgold,0));
        diamond(x+63*a*k,y-5*k,2.25f*k,cream);
        line(a*5,17,0,33,1.23f,gold);
    }
    diamond(x,y-2*k,7.19f*k,0xffffefb8,2.42f);
    diamond(x,y-2*k,5.56f*k,0xff13b89d,2.33f);
    tri(at(0,-14.5f),at(-5,-2),at(0,5),0xffb7fff2);
    tri(at(0,10),at(5,-2),at(0,-6),0xff2b908a);
    diamond(x,y+36*k,2.3f*k,teal);
}
void Interface::titlePage(const Session& s) {
    float x=narrow?w*.5f:std::max(280.f,w*.245f);
    float k=narrow?std::min(1.f,(w-32)/501):std::min(1.13f,w*.404f/493);
    float mid=narrow?99:h*.257f;
    float right=narrow?w:w*.554f;
    if(narrow) {
        wash({0,0,w,259},0xee04171e,0x0007161f,true);
        wash({0,h*.38f,w,h*.56f},0x0006171e,0xfa041620,true);
        fill({0,h*.94f,w,h*.06f},0xfa041620);
    } else {
        wash({0,0,right*.62f,h},0xf0051721,0xc4081e27);
        wash({right*.62f,0,right*.48f,h},0xc4081e27,0x00081924);
        disc(x-98,h*.55f,411,0x6339786e,true);
    }
    wash({0,h*.774f,w,h*.226f},0x00091822,0xae041119,true);
    wash({0,0,w,h*.124f},0x60081218,0x00081218,true);
    emblem(x,mid-78*k,k*.94f);
    // Wordmark in small capitals with extended initials, a worn gilt edge
    // and a little star suspended in the counter of the O.
    constexpr char word[]="WILDSONG";
    float widths[8]{},sizes[8]{},span=0;
    for(int i=0;i<8;++i) {
        sizes[i]=(i==0?92.f:i==4?85.f:i==7?82.f:73.f)*k;
        widths[i]=measure(Text(word+i,1),sizes[i],Logo);
        span+=widths[i]+1.12f*k;
    }
    float p=x-span*.5f;
    for(int i=0;i<8;++i) {
        float cx=p+widths[i]*.5f,y=mid-(i==4?1.6f:0);
        auto glyph=Text(word+i,1);
        print(glyph,cx,y+3*k,sizes[i],0xff040f17,Logo);
        print(glyph,cx,y+1.79f*k,sizes[i],0xff90734a,Logo);
        print(glyph,cx,y,sizes[i],0xfffff4d0,Logo);
        if(i==5) {
            diamond(cx,y,3.8f*k,gold,2.45f);
            diamond(cx,y,7.5f*k,cream,.21f);
        }
        p+=widths[i]+1.12f*k;
    }
    float subtitle=mid+51*k;
    print("ECHOES OF THE RUINS",x,subtitle,19*k,0xffffe0a0,Head,Center,4.52f*k,350*k,1.6f);
    for(float side:{-1.f,1.f}) {
        stroke({x+172*k*side,subtitle},{x+236*k*side,subtitle},1.26f,gold,alpha(gold,0));
        diamond(x+166*k*side,subtitle,2.4f*k,gold,1.35f);
    }
    const char* labels[]={"Begin Journey","Shrine of Blessings","Relic Codex","Hero Studio","Options"};
    const Verb commands[]={Verb::Begin,Verb::Blessings,Verb::Codex,Verb::Studio,Verb::Options};
    float gap=narrow?43.f:50.f;
    float top=narrow?h-290:h*.471f;
    float size=narrow?20.f:23.f;
    for(int i=0;i<5;++i) {
        float y=top+gap*i;
        bool f=choose({x-155,y-gap*.46f,310,gap*.92f},commands[i]);
        if(f) {
            float pulse=.5f+.5f*std::sin(t*3);
            float len=131+(narrow?0:10)+beat*3;
            disc(x,y,116,alpha(0x2d76ebdd,.57f+pulse*.26f),true);
            for(float q:{-1.f,1.f}) {
                float a=x+len*q;
                wash({x,y-gap*.438f,(len+27)*q,gap*.876f},0xfff6d794,0x00fff2bd);
                wash({x,y-gap*.386f,len*q,gap*.772f},0xffffe5b3,0x64fad893);
                for(float r:{-1.f,1.f}) {
                    float d=y+gap*.436f*r;
                    stroke({x,d},{a+q*19,d},1.23f,0xfffff1bd,0x40fbd67b);
                    stroke({a-9*q,d-r*2},{a+q*11,y},1.26f,gold);
                }
                float px=a+q*(14+pulse*3);
                diamond(px,y,6,0xffffe6a3,1.42f);
                diamond(px,y,3,ink,1.42f);
                diamond(px,y,1.85f,teal,1.42f);
            }
        }
        print(labels[i],x,y-1,size+(f?1.26f:0),f?0xff172c30:cream,f?Head:Book,Center,.42f,246,f?0:1.75f);
    }
    if(!narrow) {
        float y=h-48;
        float px=36;
        hint(px,y,pad?"A":"Enter","Select");
        hint(px+128,y,pad?"B":"Esc","Quit");
        bool active=choose({w-190,y-22,164,44},Verb::Guide);
        wash({w-208,y-23,208,46},0x00091618,active?0xde1a5147:0x9a091618);
        icon(35,w-163,y,26);
        print("How to Play",w-139,y-1,17,active?teal:cream,Book,Left,0,0,1.6f);
        roundButton(w-44,44,s.profile.settings.mute?26:25,Verb::Mute,18);
        roundButton(w-91,44,s.profile.settings.fullscreen?44:43,Verb::Fullscreen,18);
        if(s.profile.lifetime || s.profile.runs) {
            auto a=w-171;
            bevel({a-52,26,100,36},12,0xa50a1a1e,0x98c6aa69);
            icon(36,a-28,44,21); print(number(s.profile.rupees),a+9,43,17,cream,Head);
        }
    } else {
        button({x-113,h-75,156,39},"How to Play",Verb::Guide);
        roundButton(x+79,h-55,s.profile.settings.mute?26:25,Verb::Mute,19);
    }
}
} // namespace wild::ui
