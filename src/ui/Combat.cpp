#include "Interface.h"
namespace wild::ui {
using gfx::at;
void Interface::combat(const Session& s,const gfx::Camera& cam,const Control& c) {
    auto& world=s.world(); auto& p=world.hero;
    if(hitFade>.001f || heartbeat>0) {
        float stress=std::max(hitFade,heartbeat*.42f);
        C color=alpha(0xa6eb1737,stress*(s.profile.settings.lowFlash?.3f:1));
        wash({0,0,w,h*.16f},color,alpha(color,0),true);
        wash({0,h*.84f,w,h*.16f},alpha(color,0),color,true);
        wash({0,0,w*.098f,h},color,alpha(color,0));
        wash({w*.902f,0,w*.098f,h},alpha(color,0),color);
    }
    wash({0,0,w,narrow?116.f:104.f},0xb3061019,0x0007151b,true);
    wash({0,h-96,w,96},0x0005191c,0x8c051419,true);
    float center=w*.5f;
    float rim=narrow?13.f:28.f;
    float sx=rim+(narrow?17:22),sy=narrow?31.f:38.f;
    float radius=narrow?15.f:20.f;
    // Wind stamina doubles as the cooldown indicator for the burst.
    disc(sx,sy,radius+4,0xb308191d);
    arc(sx,sy,radius,4.24f,0xb63a493e);
    arc(sx,sy,radius,3.54f,p.stamina>=35?0xff94e85a:0xffffac4e,float(p.stamina/p.maxStamina));
    icon(39,sx,sy,radius*1.38f);
    if(p.dashing) arc(sx,sy,radius+3,1.56f,teal,float(p.dashProgress));
    float size=narrow?17.2f:23.f;
    float px=sx+radius+13;
    int maxHearts=(p.maxHp+19)/20;
    for(int k=0;k<maxHearts;++k) {
        auto x=px+size*(k%(narrow?6:10)),y=sy-8+size*(k/(narrow?6:10));
        int life=p.hp-k*20;
        float z=size*(life>0 && !s.profile.settings.calm?1+.11f*heartbeat:1);
        icon(46,x+1,y+1,z+1);
        icon(life>10?34:life>0?45:46,x,y,z);
    }
    auto row=(maxHearts-1)/(narrow?6:10);
    auto ry=sy+17+size*row;
    if(narrow) ry-=5;
    bevel({px-9,ry-10,63,20},5,0xc80a1b22,0x90dbc277);
    print("Lv. "+number(p.level),px+22,ry-1,13,gold,Head,Center,1);
    if(!narrow && p.hp<p.maxHp) print(number(p.hp)+" / "+number(p.maxHp),px+65,ry,13,cream,Body,Left,0,0,1.25f);
    auto boss=world.boss();
    float cy=narrow?82.f:27.f;
    float span=narrow?90.f:134.f;
    for(float side:{-1.f,1.f}) wash({center,cy-24,span*side,52},0xd109171e,0x00081720);
    print(duration(world.ticks/60),center,cy-3,narrow?22.f:25.f,cream,Head,Center,1.36f,0,1.4f);
    std::string wave="WAVE "+number(world.wave)+"   ·   "+world.waveName();
    for(char& ch:wave) if(ch>='a'&&ch<='z') ch=char(ch-32);
    if(!boss) print(wave,center,cy+18,11.4f,cream,Body,Center,1.72f,narrow?202.f:266.f,1.3f);
    float right=w-rim;
    roundButton(right-15,sy,27,Verb::Pause,16.75f);
    roundButton(right-55,sy,s.profile.settings.mute?26:25,Verb::Mute,16.75f);
    bevel({right-151,sy-15.5f,73,31},12,0xc006151a,0x8cc9ad6e);
    icon(31,right-132,sy,18.3f);
    print(number(p.kills),right-102,sy-1,16,cream,Head,Center,.05f,37);
    if(p.streak>=5 && combo>0) {
        opacity=float(sat(combo*5));
        print(number(p.streak)+" chain",right-113,sy+31,16,gold,Italic,Center,.2f,114,1.8f);
        opacity=1;
    }
    // Time and HP use separate strips so the warnings never overlap.
    float mid=cy+(boss?28.f:52.f);
    if(boss) {
        bool ancient=boss->kind==Foe::Warden;
        bool rage=boss->enraged;
        float b=narrow?std::min(w-55,298.f):386.f;
        C hot=rage?0xffff8d67:0xfff0d7a2;
        for(float k:{-1.f,1.f}) diamond(center+51*k,cy-2,2.4f,oldgold);
        Text action=boss->attack==Attack::Laser?(boss->progress<.58?"TRACKING":"LOCKED"):
                    boss->attack==Attack::Slam?"SLAM":boss->attack==Attack::Volley?"VOLLEY":
                    rage?"ENRAGED":world.endless?"ENDLESS":"BOSS";
        print("WAVE "+number(world.wave),center-64,cy-2,11.5f,gold,Body,Right,1.28f,68,1.5f);
        C alert=boss->attack!=Attack::None || rage?0xffffa77d:cream;
        print(action,center+64,cy-2,11.5f,alert,Body,Left,1.21f,narrow?64.f:86.f,1.5f);
        for(float sign:{-1.f,1.f}) wash({center,mid-22,(b*.66f)*sign,44},0xbd090f1d,0x00070a15);
        print(ancient?"ANCIENT WARDEN COLOSSUS":"ANCIENT STALKER",center,mid-8,13.9f,hot,Head,Center,2.1f,b-13,1.55f);
        float rw=center-b*.5f,y=mid+10,progress=float(boss->hp)/boss->maxHp;
        bevel({rw,y-5.3f,b,10.6f},4,0xee0e1420,gold,1);
        float width=(b-5)*progress;
        float delayed=(b-5)*std::max(progress,delayedHealth);
        if(delayed>width) fill({rw+2.5f+width,y-3.1f,delayed-width,6.2f},0xe3ffe9c4);
        wash({rw+2.5f,y-3.1f,width,6.2f},ancient?0xffac1840:0xffcd6b22,ancient?0xffff5654:0xffffd383);
        if(ancient) {
            diamond(center,y,5.15f,0xff3d1929,.59f);
            diamond(center,y,3.54f,rage?0xfff45444:gold,.52f);
        }
        fill({rw+3,y-3,width,1.35f},0xb3ffdba9);
        for(float x:{rw,rw+b}) { diamond(x,y,7.85f,gold); diamond(x,y,5.51f,ink); diamond(x,y,2.74f,ancient?0xffff5252:gold); }
        for(float sign:{-1.f,1.f}) {
            float x=center+sign*b*.5f;
            float offset=s.profile.settings.calm?0.f:float(1-smooth(arrival*1.63))*13;
            for(int k=0;k<(rage?2:1);++k) {
                float j=x+sign*(9+6*k+offset);
                for(float v:{-1.f,1.f}) stroke({j-sign*4,y+v*5},{j,y},1.7f,hot);
            }
        }
        // A newly arrived or distant boss can still sit outside the camera
        // while it pans. Show the creature in the direction of the threat.
        auto target=cam.project(at(boss->pos,ancient?2.36:1.55));
        float outside=std::max(std::abs(target.x-.5f)/.435f,std::abs(target.y-.5f)/.395f);
        if(outside>.934f || target.z<0) {
            V dir=(boss->pos-p.pos);
            float dx=float(dir.x),dy=float(dir.z)*.765f;
            float norm=1/std::max(.01f,std::sqrt(dx*dx+dy*dy));
            dx*=norm; dy*=norm;
            float path=std::min((w*.5f-37)/std::max(.01f,std::abs(dx)),
                                (h*.5f-(dy<0?mid+76:123))/std::max(.01f,std::abs(dy)));
            float x=center+dx*path,y0=h*.5f+dy*path;
            opacity=float(smooth((outside-.934f)/.146f));
            disc(x,y0,27,0xd809121b,true);
            disc(x,y0,18,0xffcf4548);
            disc(x,y0,16.3f,0xff20141e);
            icon(ancient?17:16,x,y0,27);
            for(float q:{1.f,-1.f})
                stroke({x+dx*20+dy*7*q,y0+dy*20-dx*7*q},{x+dx*27,y0+dy*27},3,0xffff9965);
            opacity=1;
        }
        mid+=39;
    }
    if(world.bannerTime>0 && !world.banner.empty() && !(boss && world.bossBanner)) {
        opacity=float(sat(world.bannerTime*4));
        for(float sign:{-1.f,1.f}) wash({center,mid-15,sign*185,31},0xea0a2023,0x00071b21);
        print(world.banner,center,mid-1,16,ice,Head,Center,.71f,std::min(w-46,322.f),1.4f);
        opacity=1;
    } else if(level>0 && !boss) {
        opacity=float(sat(level*4));
        print("Level "+number(p.level),center,mid,22,gold,Italic,Center,.72f,0,2);
        opacity=1;
    }
    // Shard experience and six cooling relic seals.
    float xpWidth=std::min(w-(narrow?122.f:84.f),462.f),y=h-(narrow?76:69);
    float x0=center-xpWidth*.5f;
    float percent=float(sat(double(p.xp)/p.needed));
    bevel({x0,y-3.4f,xpWidth,6.8f},3,0xf00c1a21,0xc6c09850,1);
    wash({x0+2,y-1.6f,(xpWidth-4)*percent,3.2f},0xff2abfad,0xffa0ffef);
    for(auto x:{x0,x0+xpWidth}) { diamond(x,y,5.4f,oldgold); diamond(x,y,3.7f,ink); diamond(x,y,2,teal); }
    print(number(p.xp)+" / "+number(p.needed),x0+xpWidth-4,y-12,11.5f,cream,Body,Right,.69f,67,1.74f);
    float gap=narrow?41.f:48.f;
    int count=int(world.order.size());
    for(int i=0;i<count;++i) {
        float x=center+(i-(count-1)*.5f)*gap,b=y+33;
        auto id=world.order[i]; auto& slot=world.slot(id);
        float radius=narrow?16.f:18.f;
        auto c=slot.evolved?teal:gold;
        if(slot.evolved) disc(x,b,radius*1.55f,0x8879ffba,true);
        bevel({x-radius,b-radius,radius*2,radius*2},7,0xea08161c,alpha(c,.84f),slot.evolved?1.55f:1);
        icon(int(id),x,b-1,radius*1.65f);
        if(slot.evolved) { diamond(x+radius-1,b+radius-2,5,ink); diamond(x+radius-1,b+radius-2,3.2f,teal,1.26f); }
        else {
            disc(x+radius-3,b+radius-3,7.6f,ink);
            print(number(slot.level),x+radius-3,b+radius-3,11.8f,cream,Head);
        }
        float length=(1-float(slot.cooldown))*(radius*2-12);
        stroke({x-radius+6,b+radius-1},{x-radius+6+length,b+radius-1},2.1f,ice);
    }
    std::array<F2,25> labels{};
    int drawn=0;
    for(auto& e:hits) {
        auto n=cam.project(at(e.pos,e.height+e.age*1.63f));
        auto x=w*n.x+e.offset*e.age*33,y0=h*n.y;
        if(n.z<0 || y0<mid+7 || y0>h-68 || x<14 || x>w-14) continue;
        for(int pass=0;pass<3;++pass) {
            bool clash=false;
            for(int j=0;j<drawn;++j) if(std::abs(x-labels[j].x)<44 && std::abs(y0-labels[j].y)<22) {
                clash=true; break;
            }
            if(!clash) break;
            y0-=22;
        }
        if(y0<mid+5 || drawn>=int(labels.size())) continue;
        labels[drawn++]={x,y0};
        auto c=e.good?teal:e.number<0?0xffff8762:e.crit?0xffffdc69:white;
        opacity=float(sat((.68-e.age)*3.1));
        float font=(e.crit?24.f:17.f)+float(std::exp(-e.age*14))*6;
        print((e.good?"+":"")+number(e.number),x,y0,font,c,Head,Center,.5f,0,2.21f);
    }
    opacity=1;
    for(auto& enemy:world.foes) {
        if(enemy.hp>=enemy.maxHp || enemy.boss() || enemy.hp<=0) continue;
        if(world.foes.size()>33 && !enemy.elite && !enemy.marked &&
            (dist(enemy.pos,p.pos)>5.11 || enemy.flash<.29)) continue;
        auto n=cam.project(at(enemy.pos,enemy.kind==Foe::Bat?2.16f:enemy.kind==Foe::Jelly?1.42f:2.05f));
        if(n.z<=0 || n.y>.89 || n.y<.14) continue;
        float x=n.x*w-14,y0=n.y*h;
        fill({x-1,y0-1,30,4},0xdb140d13);
        fill({x,y0,28.f*enemy.hp/enemy.maxHp,2},enemy.elite?0xffee8fff:0xffff9169);
    }
    for(auto& a:world.shrines) if(a.status==Shrine::Active || a.status==Shrine::Charging) {
        double d=dist(a.pos,p.pos);
        auto n=cam.project(at(a.pos,4.31));
        if(a.status==Shrine::Charging) {
            float y0=h-105;
            for(float q:{-1.f,1.f}) wash({center,y0-15,q*152,30},0xeb061e27,0x0000161d);
            print("Purifying shrine   "+number(int(a.progress()*100))+"%",center,y0-2,15,cream,Head,Center,.73f,238,1);
            stroke({center-87,y0+10},{center-87+174*float(a.progress()),y0+10},2,teal);
        } else if(!boss && world.ticks>=5*60 && (n.z<0 || n.x<.06f || n.x>.94f || n.y<.16f || n.y>.86f)) {
            auto delta=a.pos-p.pos;
            float ax=float(delta.x),ay=float(delta.z)*.84f;
            float gain=std::min((w*.5f-45)/std::max(.01f,std::abs(ax)),(h*.5f-118)/std::max(.01f,std::abs(ay)));
            auto x=center+ax*gain,y0=h*.5f+ay*gain;
            disc(x,y0,21,0xc20a1b26,true);
            diamond(x,y0,10,ink,1.21f);
            diamond(x,y0,8.5f,teal,1.21f); diamond(x,y0,5,0xff0a616c,1.21f);
            print(number(int(std::round(d)))+" m",x,y0+23,12,cream,Body,Center,0,0,1.6f);
        }
    }
    if(c.touch || narrow) {
        float x=w-62.f,y0=h-147;
        disc(x,y0,38,0xc8091922); arc(x,y0,35,3.34f,0xff75e770,float(p.stamina/p.maxStamina));
        icon(39,x,y0-4,38); print("DASH",x,y0+17,10,cream,Body,Center,1.24f);
        choose({x-44,y0-44,88,88},Verb::Dash);
        if(c.usingStick) {
            F2 origin={c.originX/dpi,c.originY/dpi};
            V v=c.intent().move;
            disc(origin.x,origin.y,41,0x55031a24); arc(origin.x,origin.y,42,1.63f,0x9cfff2ca);
            disc(origin.x+float(v.x)*34,origin.y+float(v.z)*34,19,0xc8f1efe4);
        }
    } else if(!boss && world.ticks<6*60 && !p.dashing) {
        opacity=float(sat((6-world.elapsed())*1.4));
        hint(26,h-35,pad?"L":"WASD","Move");
        hint(w-168,h-35,pad?"A":"Space","Wind-Dash");
        opacity=1;
    }
}
} // namespace wild::ui
