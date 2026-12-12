#include "Simulation.h"

namespace wild {
namespace {
bool has(const std::vector<Contact>& hits,int id) {
    return std::any_of(hits.begin(),hits.end(),[&](auto& h) { return h.id==id; });
}
void expire(std::vector<Contact>& hits,double now) {
    hits.erase(std::remove_if(hits.begin(),hits.end(),[&](auto& h){return h.until<=now;}),hits.end());
}
constexpr auto ignoreHit=[](Enemy&,auto) {};
}
void Simulation::flight(Shot& s) {
    s.age=std::min(s.duration,s.age+step);
    if(s.done()) s.age=s.duration;
    if(s.duration>1e8) expire(s.contacts,s.age);
    switch(s.relic) {
    case Relic::Blade: blade(s); break;
    case Relic::Rune: rune(s); break;
    case Relic::Spirit: spirit(s); break;
    case Relic::Ember: ember(s); break;
    case Relic::Arrow: arrows(s); break;
    case Relic::Pulse: pulse(s); break;
    default: break;
    }
    s.vel=(s.pos-s.last)/step;
}
void Simulation::gust(V at,double power) {
    if(active(Bolt::Gust)>=6) return;
    double r=2.15*(1+.09*w.rank(Blessing::Prism));
    shot(Bolt::Gust,Relic::Blade,at,at,1,r,power,rng()*tau,r).y=.6;
    emit(Effect::Gust,at,Relic::Blade,r);
}
void Simulation::blade(Shot& s) {
    const double t=s.fraction(),scale=1+.09*w.rank(Blessing::Prism);
    V p=w.hero.pos;
    // Do not advance the critical-hit generator for a gust until the
    // whole attack (including any destructible pots) has resolved.
    std::array<V,6> crits{};
    int gustCount=0;
    switch(s.kind) {
    case Bolt::DashCut: s.pos=p; break;
    case Bolt::Gust:
        s.yaw+=step*11;
        area(s.pos,s.radius,s.damage,s.relic,3.5,[&](V,int id,double){return s.admit(id,.22);},ignoreHit,0);
        break;
    case Bolt::WindEdge: {
        V f=dir(s.heading);
        if(s.returning) {
            s.pos=mix(s.origin,p,t)+f*(math::sin(pi*t)*s.reach)+f.side()*(math::sin(tau*t)*1.15*scale);
            if((s.pos-s.last).sq()>1e-6) s.yaw=angle(s.pos-s.last);
        } else s.pos=s.origin+f*(s.reach*(1-std::pow(1-t,1.85)));
        area(s.pos,s.radius,s.damage,s.relic,6,[&](V,int id,double){return s.admit(id,s.returning?.36:1e12);},
            [&](Enemy& e,Result h){if(s.evolved && h.crit && gustCount<6) crits[gustCount++]=e.pos;},s.evolved?.15:.09);
        break;
    }
    default: {
        bool full=s.kind!=Bolt::Slash;
        s.pos=p;
        s.yaw=s.heading+(t-.5)*(full?tau:2.45)*s.phase;
        area(p,s.reach,s.damage,s.relic,s.kind==Bolt::Spin?19:s.evolved?13:9,
            [&](V at,int id,double r) {
                V v=at-p;
                return (full || v.dot(dir(s.heading))>v.length()*.28 || v.length()<r+.8) && s.admit(id);
            },[&](Enemy& e,Result h) {
                if(s.kind==Bolt::Spin && !s.used) {
                    s.used=true;
                    w.stopFrames=std::max(3,w.stopFrames);
                    w.trauma=std::max(w.trauma,.42);
                }
                if(s.evolved && h.crit && gustCount<6) crits[gustCount++]=e.pos;
            },s.evolved?.15:.09);
        break;
    }
    }
    for(int k=0;k<gustCount;++k) gust(crits[k],s.damage*(s.kind==Bolt::WindEdge?.42:.38));
}

void Simulation::trail(Shot& s,double multiple) {
    s.timer+=step;
    if(s.timer<(s.evolved?.15:.1)) return;
    s.timer=0;
    if(active(Bolt::RuneTrail)>=28) return;
    double r=(s.evolved?1.15:1)*(1+.09*w.rank(Blessing::Prism));
    shot(Bolt::RuneTrail,s.relic,s.pos,s.pos,1,r,s.damage*multiple,rng()*tau,r).y=.15;
    emit(Effect::RuneTrail,s.pos,s.relic,r);
}
void Simulation::rune(Shot& s) {
    const double t=s.fraction(),scale=1+.09*w.rank(Blessing::Prism);
    auto& p=w.hero;
    if(s.kind==Bolt::RuneTrail) {
        area(s.pos,s.radius,s.damage,s.relic,0,[&](V,int id,double){return s.admit(id,.34);},ignoreHit);
        return;
    }
    if(s.kind==Bolt::Chakram) {
        if(recall>0) {
            double u=sat(1-recall/.28);
            double f=u<.5?2*u*u:1-2*(1-u)*(1-u);
            double len=std::max(.5,dist(p.pos,s.origin));
            V end=p.pos+(p.pos-s.origin)*(2.4/len);
            s.pos=mix(s.origin,end,f);
            s.yaw+=step*28;
            if(!s.used && f>=len/(len+2.4)) {
                s.used=true;
                emit(Effect::Recall,s.origin,s.relic,1.45*scale,0,end);
            }
            double r=s.radius*1.35;
            grid.visit(mix(s.last,s.pos,.5),dist(s.last,s.pos)*.5+r+2,[&](int i) {
                auto& e=w.foes[i];
                int key=e.id*4+s.index;
                if(e.hp && lineDist(e.pos,s.last,s.pos)<=r+e.radius && !has(recallHits,key)) {
                    recallHits.push_back({key,0});
                    hit(e,s.damage*2.35,s.relic,11,s.pos);
                }
            });
        } else {
            double mul=1+std::min(2.6,p.speed/5.8)*.72;
            s.pos=p.pos+dir(chakraAngle+s.phase)*(chakraRadius*(1+.14*math::sin(secondsPlayed*3.6+s.phase)));
            s.yaw+=step*(18+p.speed*1.8);
            area(s.pos,s.radius,s.damage*mul,s.relic,5,[&](V,int id,double){return s.admit(id,.3);},ignoreHit);
            if(p.speed>1.8) trail(s,.45*mul);
        }
        return;
    }

    // One bank per throw. The return curve targets the hero's live position.
    if(s.level>=2 && s.index==0 && t>=.52) {
        Enemy* next=nullptr;
        double best=7.5;
        for(auto& e:w.foes) if(e.hp>0) {
            double d=dist(s.pos,e.pos);
            if(d>.9 && d<best) { next=&e; best=d; }
        }
        s.origin=s.pos;
        s.turn=0;
        s.reach=std::max(.18,s.duration-s.age);
        s.index=next?1:2;
        if(next) {
            s.targetId=next->id; s.target=next->pos;
            s.duration=std::max(s.duration,s.age+.56);
            emit(Effect::Ricochet,s.pos,s.relic,s.radius,0,s.target);
        }
    }
    if(s.index==1) {
        for(auto& e:w.foes) if(e.id==s.targetId && e.hp) s.target=e.pos;
        s.turn+=step;
        double u=sat(s.turn/.2);
        s.pos=mix(s.origin,s.target,1-std::pow(1-u,1.7));
        if(u>=1) {
            s.index=2; s.turn=0; s.origin=s.pos;
            s.reach=std::max(.24,s.duration-s.age);
            for(auto& c:s.contacts) if(c.id==s.targetId) c.until=0;
        }
    } else if(s.index==2) {
        s.turn+=step;
        double u=sat(s.turn/std::max(.08,s.reach));
        if(u>=1) s.age=s.duration;
        s.pos=s.origin*(1-u)+p.pos*u+dir(angle(p.pos-s.origin)).side()*(math::sin(u*pi)*1.15*s.phase);
    } else {
        V f=dir(s.heading);
        s.pos=s.origin*(1-t)+p.pos*t+f*(math::sin(t*pi)*s.reach)
            +f.side()*(math::sin(t*tau)*(s.level>=3?2.35:1.8)*s.phase);
    }
    s.yaw+=step*(s.returning?19:13);
    area(s.pos,s.radius,s.damage*(s.level>=4 && (s.index || t>=.5)?2:1),s.relic,3.5,
        [&](V,int id,double){return s.admit(id,.38);},ignoreHit);
    if(s.level>=5) trail(s,.42);
    auto& current=w.slot(s.relic);
    if(s.done() && s.level>=4 && !current.evolved) {
        auto* next=nearest(p.pos,19);
        s.age=0; s.duration=.68;
        s.pos=s.origin=p.pos;
        s.yaw=s.heading=next?angle(next->pos-p.pos):s.heading;
        s.level=current.level;
        s.radius=.9*scale*1.08; s.reach=(8+.65*s.level)*scale*1.12;
        s.target=s.origin+dir(s.heading)*s.reach;
        s.phase=-s.phase;
        s.damage=current.power(15)*1.1;
        s.returning=true;
        s.index=s.targetId=0; s.turn=0;
        s.contacts.clear();
        emit(Effect::Catch,s.pos,s.relic,s.radius,s.yaw);
    }
}

void Simulation::spirit(Shot& s) {
    double scale=1+.09*w.rank(Blessing::Prism);
    double a=secondsPlayed*(s.evolved?2.55:2.15)+s.phase;
    double r=s.evolved?s.reach*(.94+.14*math::sin(secondsPlayed*2)):
        s.level>=2?(3.175+1.225*math::sin(secondsPlayed*2.35))*scale:s.reach;
    V home=w.hero.pos+dir(a)*r;
    if(s.targetId) {
        Enemy* victim=nullptr;
        for(auto& e:w.foes) if(e.id==s.targetId && e.hp) { victim=&e; s.target=e.pos; break; }
        s.timer+=step;
        double u=sat(s.timer/s.turn);
        s.pos=mix(s.origin,s.target,smooth(u));
        s.y=1.15+.7*math::sin(u*pi);
        if(u>=1) {
            if(victim) hit(*victim,s.damage*2.6,s.relic,11,w.hero.pos);
            else circle(s.pos,s.radius*1.4,s.damage*2.2,s.relic,9);
            emit(Effect::Seek,s.pos,s.relic,s.radius*1.6,0,s.pos);
            s.returning=true; s.targetId=0;
            s.timer=0; s.origin=s.pos;
        }
    } else {
        if(s.returning) {
            s.timer+=step;
            double u=sat(s.timer/s.turn);
            s.pos=mix(s.origin,home,1-(1-u)*(1-u));
            s.y=1+.45*math::sin(u*pi);
            if(u>=1) { s.returning=false; s.timer=0; }
        } else {
            s.pos=home;
            s.y=1+.22*math::sin(2*a);
        }
        area(s.pos,s.radius,s.damage,s.relic,3,[&](V,int id,double){return s.admit(id,.48);},ignoreHit);
    }
    if(s.level>=4 && !s.evolved) {
        for(auto& b:w.shots) if(b.kind==Bolt::Malice && !b.done() && dist(s.pos,b.pos)<=s.radius+b.radius+.65) {
            b.age=b.duration;
            emit(Effect::Ward,b.pos,s.relic,1.2);
        }
    }
}

void Simulation::connections() {
    const auto id=Relic::Spirit;
    const auto& slot=w.slot(id);
    if(slot.level<3) return;
    std::array<Shot*,5> spirits{};
    int count=0;
    for(auto& s:w.shots) if(s.kind==Bolt::Spirit && !s.done() && count<5) spirits[count++]=&s;
    if(count<2) return;
    V p=w.hero.pos;
    const bool evo=slot.evolved;
    const double scale=1+.09*w.rank(Blessing::Prism);
    expire(threadHits,secondsPlayed);
    grid.visit(p,7.5*scale,[&](int i) {
        Enemy& e=w.foes[i];
        if(!e.hp || has(threadHits,e.id)) return;
        for(int j=0;j<count;++j) {
            V a=spirits[j]->pos,b=spirits[(j+1)%count]->pos;
            if(lineDist(e.pos,a,b)>e.radius+(evo?.38:.26)) continue;
            threadHits.push_back({e.id,secondsPlayed+(evo?.3:.38)});
            hit(e,slot.power(12)*(evo?.92:.62),id,evo?4.5:2.5,p);
            emit(Effect::Threads,e.pos,id,1).id=e.id;
            break;
        }
    });
    if(slot.level>=5 && !evo && (seekerTime=decay(seekerTime))==0) {
        Shot* idle=nullptr;
        for(int j=0;j<count;++j) if(!spirits[j]->targetId && !spirits[j]->returning) { idle=spirits[j]; break; }
        Enemy* target=nearest(p,1e9,0,true);
        if(!target) for(auto& e:w.foes) {
            if(e.hp && (!target || e.maxHp>target->maxHp ||
                (e.maxHp==target->maxHp && dist(e.pos,p)<dist(target->pos,p)))) target=&e;
        }
        if(idle && target) {
            idle->timer=0; idle->turn=std::clamp(dist(idle->pos,target->pos)/32,.24,.56);
            idle->targetId=target->id;
            idle->origin=idle->pos;
            idle->target=target->pos;
            seekerTime=4;
            emit(Effect::Seek,idle->pos,id,1,0,target->pos).id=target->id;
        }
    }
    if(evo && count>=3) {
        double r=dist(p,spirits[0]->pos);
        for(auto& s:w.shots) if(s.kind==Bolt::Malice && !s.done() && dist(s.pos,p)<=r+s.radius+.55) {
            s.age=s.duration;
            if(Enemy* target=nearest(s.pos,1e9)) {
                double dmg=slot.power(12)*3.1;
                hit(*target,dmg,id,10,s.pos);
                area(target->pos,1.5*scale,dmg*.45,id,5,[&](V,int victim,double){return victim!=target->id;},ignoreHit);
                emit(Effect::Refract,s.pos,id,1.5*scale,0,target->pos);
            } else emit(Effect::Ward,s.pos,id,1.4);
        }
    }
}

void Simulation::ember(Shot& s) {
    const double t=s.fraction();
    // Keep a crater fixed at its exact impact point so subsequent burns
    // use the same radial push direction even on a direct hit.
    if(s.kind==Bolt::Spark) s.pos=mix(s.origin,s.target,t);
    else if(s.kind!=Bolt::Crater && s.kind!=Bolt::Fuse) s.pos=s.origin*(1-t)+s.target*t;
    switch(s.kind) {
    case Bolt::Meteor: s.y=std::max(.2,13.5*(1-t*t)); break;
    case Bolt::Bomb: s.y=(1-t)*1.3+20*t*(1-t); break;
    case Bolt::Spark: s.y=t<.6?math::sin(t/.6*pi)*2.1+.15:math::sin((t-.6)/.4*pi)*.95+.12; break;
    case Bolt::Crater:
        area(s.pos,s.radius,s.damage,s.relic,s.evolved?3.:1.5,
            [&](V,int victim,double){return s.admit(victim,s.evolved?.24:.3);},ignoreHit);
        return;
    default: break;
    }
    if(s.done()) explode(s);
}
void Simulation::explode(Shot& s) {
    const bool meteor=s.kind==Bolt::Meteor, spark=s.kind==Bolt::Spark, fuse=s.kind==Bolt::Fuse;
    const double scale=1+.09*w.rank(Blessing::Prism);
    std::array<V,4> kills{};
    int count=0;
    bool shattered=false;
    if(!spark) emit(Effect::Blast,s.pos,s.relic,s.reach);
    if(fuse) emit(Effect::Chain,s.pos,s.relic,s.reach);
    // Frozen targets shatter first. Do not apply both blast and shatter.
    if(meteor) grid.visit(s.pos,s.reach+2.5,[&](int i){
        auto& e=w.foes[i];
        if(e.hp && e.amber>0 && dist(e.pos,s.pos)<=s.reach+e.radius) {
            e.amber=0;
            s.admit(e.id);
            shattered=true;
            if(hit(e,s.damage*1.45,s.relic,18,s.pos).killed && count<4) kills[count++]=e.pos;
        }
    });
    area(s.pos,s.reach,s.damage,s.relic,meteor?15:spark?8:fuse?12:14,
        [&](V,int id,double){return !meteor || !has(s.contacts,id);},
        [&](Enemy& e,Result h){if(h.killed && count<4) kills[count++]=e.pos;});
    if(shattered) emit(Effect::Shatter,s.pos,s.relic,s.reach);
    if(spark) emit(Effect::Scatter,s.pos,s.relic,s.reach);
    if(!spark && !fuse && s.level>=2) {
        double base=rng()*tau;
        for(int i=0;i<3;++i) {
            double a=base+i*tau/3+(rng()-.5)*.3;
            V to=s.pos+dir(a)*((2.6+rng()*1.1)*scale);
            Shot& b=shot(Bolt::Spark,s.relic,s.pos,to,.58+i*.04,.36,s.damage*.48,a,1.7*scale);
            b.index=1; b.lastY=.7;
        }
    }
    if(s.level>=3 && s.index<3) for(int i=0;i<count;++i) {
        double power=s.damage*(spark||fuse?.85:meteor?.72:.75);
        Shot& b=shot(Bolt::Fuse,s.relic,kills[i],kills[i],.14+i*.035,.45,power,0,2.35*scale);
        b.index=s.index+1; b.lastY=b.y=.65;
    }
    if(!spark && !fuse && s.level>=4) {
        double r=s.reach*(meteor?1.05:.96);
        auto& b=shot(Bolt::Crater,s.relic,s.pos,s.pos,meteor?2.6:2.,r,s.damage*(meteor?.36:.32),rng()*tau,r);
        b.y=b.lastY=.1;
        emit(Effect::Burn,s.pos,s.relic,r);
    }
    if(!spark) w.trauma=std::max(w.trauma,meteor?.72:fuse?.32:.4);
}

void Simulation::arrows(Shot& s) {
    double scale=1+.09*w.rank(Blessing::Prism);
    const double t=s.fraction();
    if(s.kind==Bolt::Vortex) {
        grid.visit(s.pos,s.reach+1.5,[&](int i) {
            Enemy& e=w.foes[i];
            double d=dist(e.pos,s.pos);
            if(!e.hp || e.frozen() || d<=.75 || d>s.reach) return;
            e.pos+=(s.pos-e.pos)*(std::min(d-.65,(e.boss()?2.4:9.6)*step)/d);
        });
        if(s.done()) {
            double reach=(1.65+.14*s.level+.9)*scale;
            for(int i=0;i<12;++i) {
                double a=i*tau/12+(i%2)*.25;
                V to=s.pos+dir(a)*(i?(.65+((i%3)+.5)*.62)*scale:0);
                shot(Bolt::Arrow,s.relic,to,to,.24+i*.04,.4,s.damage,0,reach).lastY=10;
            }
            emit(Effect::Barrage,s.pos,s.relic,s.reach);
        }
        return;
    }
    bool fragment=s.kind==Bolt::Fragment;
    if(fragment) { s.pos=mix(s.origin,s.target,t); s.y=.55; }
    else {
        s.y=10*(1-t*t);
        if(!s.done()) return;
        emit(Effect::Strike,s.pos,s.relic,s.reach);
    }
    int kills=0,hits=0,cancels=0;
    for(int pass=0;pass<2;++pass) {
        if(pass==0 && (!lastMark || s.level<2)) continue;
        area(s.pos,fragment?s.radius:s.reach,s.damage*(pass==0?1.5:1.),s.relic,fragment?4:5,
            [&](V,int id,double){
                return ((id==lastMark && s.level>=2)==(pass==0)) && (!fragment || s.admit(id));
            },[&](Enemy& e,Result h) {
                ++hits;
                if(h.killed) ++kills;
                else if(!fragment && s.level>=5) {
                    e.pin=.5;
                    if(e.attack!=Attack::None || e.burst>0) {
                        ++cancels;
                        e.attack=Attack::None;
                        e.progress=e.reach=e.charge=e.burst=0;
                        e.wait=std::max(e.wait,1.4);
                    }
                }
            });
    }
    if(fragment) return;
    if(s.level>=5 && hits) emit(Effect::Pin,s.pos,s.relic,s.reach).amount=cancels;
    if(s.level>=4 && kills && active(Bolt::Fragment)<18) {
        double base=rng()*tau;
        for(int i=0;i<3;++i) {
            double a=base+i*tau/3;
            shot(Bolt::Fragment,s.relic,s.pos,s.pos+dir(a)*(5.2*scale),.42,.65*scale,s.damage*.65,a,5.2*scale).lastY=.55;
        }
        emit(Effect::Splinter,s.pos,s.relic,5.2*scale);
    }
}
void Simulation::reflect(Shot& s) {
    for(auto& orb:w.shots) {
        if(orb.kind!=Bolt::Malice || orb.done() || dist(orb.pos,s.pos)>s.radius+orb.radius) continue;
        orb.age=orb.duration;
        if(s.level<4) continue;
        auto* victim=nearest(orb.pos,20);
        double a=angle(victim?victim->pos-orb.pos:orb.vel*(-1));
        double r=.72*(1+.09*w.rank(Blessing::Prism));
        shot(Bolt::Reflected,s.relic,orb.pos,orb.pos+dir(a)*(18.5*.85),.85,r,
             s.damage*(s.kind==Bolt::Cyclone?4.2:1.8),a,18.5*.85).lastY=.9;
        emit(Effect::Reflect,orb.pos,s.relic,1.4,a);
    }
}
void Simulation::pulse(Shot& s) {
    auto& p=w.hero;
    if(s.kind==Bolt::Reflected) {
        s.pos=mix(s.origin,s.target,s.fraction());
        s.y=.9;
        area(s.pos,s.radius,s.damage,s.relic,10,[&](V,int id,double){return s.admit(id);},ignoreHit);
        return;
    }
    if(s.kind==Bolt::Cyclone) {
        s.pos=p.pos;
        s.yaw+=step*7.5;
        grid.visit(s.pos,s.radius+1.4,[&](int i){
            Enemy& e=w.foes[i];
            double d=dist(p.pos,e.pos);
            if(e.hp && !e.frozen() && d>.01 && d<s.radius+e.radius)
                e.pos+=(e.pos-p.pos)*((e.boss()?1.15:6.4)*step/d);
        });
        area(s.pos,s.radius,s.damage,s.relic,4,[&](V,int id,double){return s.admit(id,.44);},ignoreHit);
    } else {
        s.radius=s.fraction()*s.reach;
        bool lifted=false;
        area(s.pos,s.radius,s.damage,s.relic,s.echo?15:22,[&](V,int id,double){return s.admit(id);},
            [&](Enemy& e,Result h) {
                ++s.count;
                if(!h.killed && s.level>=3 && (dist(s.pos,e.pos)>=s.reach*.48 || s.fraction()>=.48)) {
                    e.lift=.6;
                    lifted=true;
                }
            });
        if(lifted) emit(Effect::Lift,s.pos,s.relic,s.radius);
        if(s.level>=5 && !s.used && s.count>=8) {
            s.used=true;
            int heal=int(std::round(std::max(8.,p.maxHp*.08)));
            p.hp=std::min(p.maxHp,p.hp+heal);
            emit(Effect::Heal,p.pos,s.relic,2.2).amount=heal;
        }
    }
    reflect(s);
}
} // namespace wild
