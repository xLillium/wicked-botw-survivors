#include "Simulation.h"

namespace wild {
namespace {
// Keep gameplay targeting independent of render interpolation and camera shake.
bool visible(const World& world,const Enemy& e,double aspect) {
    double zoom=1+sat((int(world.foes.size())-12)/85.)*.14+(world.bossId?.13:0)+(aspect<.78?.15:0);
    V d=e.pos-world.hero.pos;
    const V forward=V{-8.9,-10.9}.unit();
    V delta={-.5-8.9*zoom,d.z-10.9*zoom};
    double depth=delta.dot(forward),half=depth*std::tan(21*pi/180);
    return depth>.6 && depth<28*zoom &&
        std::abs(d.x)<=.96*half*aspect+e.radius*.45 &&
        std::abs(delta.dot(forward.side()))<=.94*half+e.radius*.45;
}
}

bool Shot::admit(int object,double gap) {
    for(auto& c:contacts) if(c.id==object) {
        if(age<c.until) return false;
        c.until=age+gap;
        return true;
    }
    contacts.push_back({object,age+gap});
    return true;
}
Enemy* Simulation::nearest(V at,double range,int except,bool eliteOnly) {
    Enemy* result=nullptr;
    for(auto& e:w.foes) if(e.hp>0 && e.id!=except && (!eliteOnly||e.elite||e.boss())) {
        double d=dist(at,e.pos);
        if(d<range) { range=d; result=&e; }
    }
    return result;
}
Enemy* Simulation::cluster(double r,const V* excluded) {
    int most=0;
    double nearDist=1e6;
    Enemy* best=nullptr;
    for(auto& e:w.foes) {
        double d=dist(w.hero.pos,e.pos);
        if(!e.hp || d>=19 || (excluded && dist(e.pos,*excluded)<r*1.05)) continue;
        int n=0;
        grid.visit(e.pos,r,[&](int i) {
            if(w.foes[i].hp>0 && (e.pos-w.foes[i].pos).sq()<=r*r) ++n;
        });
        if(n>most || (n==most && d<nearDist)) { most=n; best=&e; nearDist=d; }
    }
    return best;
}
Shot& Simulation::shot(Bolt kind,Relic id,V at,V target,double duration,double radius,double damage,
                       double yaw,double reach,double phase) {
    auto& s=(updatingShots?children:w.shots).emplace_back();
    s.id=nextId++; s.kind=kind; s.relic=id;
    s.last=s.pos=s.origin=at; s.target=target;
    s.duration=duration;
    s.radius=radius; s.damage=damage;
    s.heading=s.yaw=yaw; s.reach=reach; s.phase=phase;
    if(id!=Relic::None) { s.evolved=w.slot(id).evolved; s.level=w.slot(id).level; }
    return s;
}
int Simulation::active(Bolt kind) const {
    int count=0;
    for(auto& s:w.shots) if(s.kind==kind && !s.done()) ++count;
    for(auto& s:children) if(s.kind==kind && !s.done()) ++count;
    return count;
}

void Simulation::arsenal() {
    persistent();
    for(Relic r:w.order) {
        Slot& slot=w.slots[int(r)];
        double interval=relics[int(r)].interval*(1-.07*w.rank(Blessing::Amber))*(1-.055*(slot.level-1));
        slot.remaining-=step;
        if(slot.remaining<=0) {
            cast(r,interval);
            slot.remaining+=interval;
        }
        slot.cooldown=sat(slot.remaining/interval);
    }
    // Append spawned flights only between generations. This keeps references
    // stable during an impact and lets fragments move on their creation tick.
    updatingShots=true;
    size_t i=0;
    do {
        for(;i<w.shots.size();++i) if(w.shots[i].kind!=Bolt::Malice && !w.shots[i].done()) flight(w.shots[i]);
        for(auto& s:children) w.shots.emplace_back(std::move(s));
        children.clear();
    } while(i<w.shots.size());
    updatingShots=false;
    connections();
}

void Simulation::persistent() {
    Player& p=w.hero;
    double scale=1+.09*w.rank(Blessing::Prism);
    bool began=p.dashing && !dashingLast;
    auto& pulseSlot=w.slot(Relic::Pulse);
    if(echoTime>0 && (echoTime=decay(echoTime))==0) {
        shot(Bolt::Pulse,Relic::Pulse,p.pos,p.pos,.42,0,echoDamage,0,echoReach).echo=true;
        emit(Effect::Echo,p.pos,Relic::Pulse,echoReach);
    }
    if(pulseSlot.evolved) {
        double r=3.15*(1+std::max(0.,(p.maxHp-100)*.00147))*scale;
        if(!active(Bolt::Cyclone))
            shot(Bolt::Cyclone,Relic::Pulse,p.pos,p.pos,1e12,r,pulseSlot.power(17)*.28).y=.5;
        for(auto& s:w.shots) if(s.kind==Bolt::Cyclone) s.radius=s.reach=r;
    }
    if(w.slot(Relic::Arrow).level>=2) {
        Enemy* mark=nullptr;
        double best=-1;
        for(auto& e:w.foes) {
            e.marked=false;
            if(!e.hp || !visible(w,e,aspect)) continue;
            double score=(e.boss()?100000:e.elite?10000:0)+e.hp-.5*dist(e.pos,p.pos);
            if(score>best) { best=score; mark=&e; }
        }
        if(mark) {
            mark->marked=true;
            if(lastMark!=mark->id) emit(Effect::Mark,mark->pos,Relic::Arrow,mark->radius).id=mark->id;
        }
        lastMark=mark?mark->id:0;
    }
    auto& runeSlot=w.slot(Relic::Rune);
    if(runeSlot.evolved) {
        if(active(Bolt::Chakram)!=2) {
            // Pre-evolution throws can still land. The catch checks the live slot.
            for(auto& s:w.shots) if(s.kind==Bolt::Chakram) s.age=s.duration;
            for(int i=0;i<2;++i) {
                double a=chakraAngle+pi*i;
                V from=p.pos+dir(a)*chakraRadius;
                shot(Bolt::Chakram,Relic::Rune,from,from,1e12,1.35*scale,runeSlot.power(18),a,chakraRadius,i*pi).index=i;
            }
        }
        if(began) {
            recall=.28;
            recallHits.clear();
            for(auto& s:w.shots) if(s.kind==Bolt::Chakram) { s.origin=s.pos; s.used=false; }
        }
        if(recall>0) recall=decay(recall);
        else {
            chakraRadius=approach(chakraRadius,(3.15+std::min(p.speed/5.8,1.4)*3.85)*scale,3.4);
            chakraAngle+=step*(4.1+p.speed*.48);
        }
    }
    const Slot& gale=w.slot(Relic::Blade);
    if(p.dashing && gale.level>=5) {
        double r=2.15*scale,dmg=20*(1+.16*(gale.level-1))*(gale.evolved?1.4:1);
        if(began) {
            dashHits.clear();
            shot(Bolt::DashCut,Relic::Blade,p.pos,p.pos,.25,r,dmg,p.yaw,r).y=.85;
            emit(Effect::DashCut,p.pos,Relic::Blade,r,p.yaw);
        }
        // The first sweep starts at the dash position itself. Resolve all
        // contacts in a sample before consuming randomness for the gusts.
        for(V center:{began?p.pos:(p.last+p.pos)*.5,p.pos}) {
            std::array<V,6> crits{};
            int count=0;
            area(center,r,dmg,Relic::Blade,12,[&](V,int id,double){
                for(auto& h:dashHits) if(h.id==id) return false;
                dashHits.push_back({id,0});
                return true;
            },[&](Enemy& e,Result result){
                if(gale.evolved && result.crit && count<6) crits[count++]=e.pos;
            },gale.evolved?.15:.09);
            for(int k=0;k<count;++k) gust(crits[k],dmg*.36);
        }
    }
    dashingLast=p.dashing;
}

void Simulation::cast(Relic id,double interval) {
    auto& p=w.hero;
    const auto& slot=w.slot(id);
    int level=slot.level;
    bool evo=slot.evolved;
    Enemy *first=nearest(p.pos,19), *second=first?nearest(p.pos,19,first->id):nullptr;
    Enemy *strong=nullptr, *mark=nullptr;
    for(auto& e:w.foes) if(e.hp>0) {
        if(e.marked) mark=&e;
        double d=dist(e.pos,p.pos);
        if(d<19 && (!strong || e.hp>strong->hp || (e.hp==strong->hp && d<dist(strong->pos,p.pos)))) strong=&e;
    }
    const Pot* pot=nullptr;
    double nearPot=15;
    for(auto& a:w.pots) if(!a.broken() && dist(p.pos,a.pos)<nearPot) { nearPot=dist(p.pos,a.pos); pot=&a; }
    bool targetPot=pot && (!first || (id==Relic::Blade && nearPot+1<dist(p.pos,first->pos)));
    V target=targetPot?pot->pos:first?first->pos:p.pos+dir(p.yaw)*7;
    double yaw=angle(target-p.pos),scale=1+.09*w.rank(Blessing::Prism),reach=1;
    auto cue=[&](Effect effect,double r) { emit(effect,p.pos,id,r,yaw); };
    switch(id) {
    case Relic::Blade: {
        ++swings;
        bool third=swings%3==0,spin=third && level>=3;
        double sign=(swings%2)?1.:-1.;
        reach=(3.6+.24*level+(evo?1.6:0))*scale;
        if(evo || spin) {
            double r=evo?reach:reach*1.22;
            shot(evo?Bolt::Tempest:Bolt::Spin,id,p.pos,target,evo?.26:.28,r,slot.power(evo?17:21),yaw,r,sign);
            p.attack=Motion::Spin;
            if(!evo) cue(Effect::ThirdBeat,r);
        } else {
            shot(Bolt::Slash,id,p.pos,target,.23,reach,slot.power(16),yaw,reach,sign);
            p.attack=sign>0?Motion::Left:Motion::Right;
            if(level>=2) {
                shot(Bolt::Slash,id,p.pos,target,.22,reach*.78,slot.power(12.5),yaw+pi,reach*.78,-sign);
                emit(Effect::Backcut,p.pos,id,reach*.78,yaw+pi);
            }
        }
        if(evo && third) {
            for(int i=0;i<4;++i)
                shot(Bolt::WindEdge,id,p.pos,target,1.05,1.45*scale,slot.power(14),yaw+i*pi*.5,6.8*scale,1).returning=true;
            cue(Effect::Cross,6.8*scale);
        } else if(level>=4) {
            double r=(evo?4.8:4.6)*scale;
            shot(Bolt::WindEdge,id,p.pos,target,.48,(evo?1.35:1.3)*scale,slot.power(12),yaw,r,1);
            cue(Effect::Edge,r);
        }
        if(!p.dashing) p.yaw=yaw;
        break;
    }
    case Relic::Rune: {
        reach=(8+.65*level)*scale;
        if(evo) cue(Effect::Surge,chakraRadius);
        else {
            for(int i=level>=4?active(Bolt::Boomerang):0;i<(level>=3?2:1);++i) {
                shot(Bolt::Boomerang,id,p.pos,target,1.05,.9*scale,slot.power(15),yaw,reach,i?-1:1);
                if(i==1) cue(Effect::Twins,reach);
            }
        }
        break;
    }
    case Relic::Spirit: {
        reach=(evo?3.55:2.75+.14*level)*scale;
        int n=evo?5:std::min(level,3);
        if(active(Bolt::Spirit)==n) {
            for(auto& s:w.shots) if(s.kind==Bolt::Spirit) {
                s.age=0; s.duration=interval+.2; s.level=level; s.reach=reach;
                s.damage=slot.power(12); s.contacts.clear();
            }
        } else {
            for(auto& s:w.shots) if(s.kind==Bolt::Spirit) s.age=s.duration;
            for(int i=0;i<n;++i)
                shot(Bolt::Spirit,id,p.pos,target,interval+.2,.72*scale,slot.power(12),yaw,reach,i*tau/n).index=i;
        }
        if(!evo && level>=2) cue(level==2?Effect::Breathe:Effect::Threads,reach);
        break;
    }
    case Relic::Ember: {
        reach=(2.7+.2*level+(evo?2:0))*scale;
        Enemy* group=cluster(reach);
        V at=group?group->pos:target;
        if(evo) {
            for(auto& e:w.foes) if(e.hp>0 && dist(e.pos,at)<=reach+e.radius) e.amber=std::max(.65,e.amber);
            emit(Effect::Freeze,at,id,reach);
            shot(Bolt::Meteor,id,at-V{3.6,2.4},at,.6,.72,slot.power(36),yaw,reach).lastY=13.5;
        } else {
            shot(Bolt::Bomb,id,p.pos,at,.7,.5,slot.power(32),yaw,reach);
            if(level>=5) {
                auto* group2=cluster(reach,&at);
                V to=group2?group2->pos:p.pos+dir(angle(at-p.pos)+pi*.72)*5.2;
                shot(Bolt::Bomb,id,p.pos,to,.82,.5,slot.power(30),angle(to-p.pos),reach);
                emit(Effect::TwinLob,p.pos,id,reach,yaw,to);
            }
        }
        break;
    }
    case Relic::Arrow: {
        ++rains;
        reach=(1.65+.14*level+(evo?.9:0))*scale;
        if(evo) {
            Enemy* group=mark?mark:cluster(6.5*scale);
            V at=group?group->pos:target;
            shot(Bolt::Vortex,id,at,at,1,7.4*scale,slot.power(21),yaw,7.4*scale);
            emit(Effect::Vortex,at,id,7.4*scale);
        } else if(level>=3 && rains%3==0) {
            double a=p.vel.length()>.35?angle(p.vel):p.yaw;
            for(int i=0;i<5;++i) {
                V at=p.pos+dir(a)*((2.8+2.05*i)*scale);
                shot(Bolt::Arrow,id,at,at,.28+.085*i,.35,slot.power(22),a,reach).lastY=10;
            }
            emit(Effect::Rain,p.pos,id,11*scale,a);
        } else {
            for(int i=0;i<1+level/2;++i) {
                auto* victim=i==0?(mark?mark:first):i==1?strong:second;
                V at=victim?victim->pos:target;
                shot(Bolt::Arrow,id,at,at,.36+.1*i,.35,slot.power(22),yaw,reach).lastY=10;
            }
        }
        break;
    }
    case Relic::Pulse: {
        reach=(5+.43*level+(evo?2.4:0))*scale*(evo?1+std::max(0.,(p.maxHp-100)*.0038):1.);
        shot(Bolt::Pulse,id,p.pos,p.pos,.52,0,slot.power(17),yaw,reach);
        if(level>=2) { echoTime=.4; echoReach=reach*.68; echoDamage=slot.power(17)*.72; }
        if(evo) { p.shield=true; cue(Effect::Shield,1.5); }
        break;
    }
    default: return;
    }
    if(id!=Relic::Blade && attackTime<=0) p.attack=Motion::Cast;
    ++p.sequence;
    attackTime=.23;
    emit(Effect::Cast,p.pos,id,reach,yaw,target).amount=level;
}
} // namespace wild
