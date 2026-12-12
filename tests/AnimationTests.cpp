#include "game/Animation.h"
#include "game/Cloth.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

using namespace wild;
namespace {
int checks=0,errors=0;
#define CHECK(condition) do { ++checks; if(!(condition)){++errors; std::printf("Animation failure at %d: %s\n",__LINE__,#condition);} } while(false)

void testClock() {
    auto before=motion::keys(-.05f,1,11,true);
    auto after=motion::keys(1.05f,1,11,true);
    CHECK(before.first==9 && before.second==10 && std::abs(before.blend-.5)<.00001);
    CHECK(after.first==0 && std::abs(after.blend-.5)<.00001);
    auto held=motion::keys(1.2f,1,11,false);
    CHECK(held.first==9 && held.second==10 && held.blend==1);
    auto rest=motion::keys(1.1f,1,11,true,.2f);
    CHECK(rest.first==10 && rest.second==0 && std::abs(rest.blend-.5)<.00001);
    auto start=motion::keys(1.2f,1,11,true,.2f);
    CHECK(start.first==0 && start.blend==0);
}
void testTails() {
    using namespace motion;
    Ribbon::Chain bind{};
    for(int k=0;k<Ribbon::rows;++k) bind[k]={.03f,1.43f-.022f*k,-.168f-.006f*k};
    auto play=[&](int hz) {
        Ribbon tail{};
        auto p=bind;
        float maxError=0,maxReach=0;
        for(int i=0;i<=hz*4;++i) {
            float t=float(i)/hz,a=2*t;
            Pt velocity={std::sin(a)*6,0,std::cos(a)*6};
            p=bind;
            tail.move(p,std::sin(a),std::cos(a),velocity,1.f/hz,t,0,.96f,!i);
            if((p[0]-bind[0]).norm()>.00001f) { CHECK(false); break; }
            maxReach=std::max(maxReach,(p.back()-bind.back()).norm());
            for(int j=1;j<Ribbon::rows;++j) {
                float error=(p[j]-p[j-1]).norm()-(bind[j]-bind[j-1]).norm();
                if(!std::isfinite(error)) { CHECK(false); return Pt{}; }
                maxError=std::max(maxError,std::abs(error));
            }
        }
        CHECK(maxError<.000003f);
        CHECK(maxReach>.12f && maxReach<.9f);
        auto paused=bind;
        tail.move(paused,std::sin(8.f),std::cos(8.f),{},0,12,0,1,false);
        CHECK((paused.back()-p.back()).norm()<.0001f);
        return p.back();
    };
    auto slow=play(30),at60=play(60),at144=play(144),at240=play(240);
    CHECK((at60-at144).norm()<.013f && (at240-at144).norm()<.007f);
    CHECK((slow-at60).norm()<.021f);
    Bend rotation({0,1,0},{1,0,0});
    CHECK((rotation.apply({0,1,0})-Pt{1,0,0}).norm()<.00001f);
}
struct Vertex {
    float point[8];
    uint32_t color,material;
    uint8_t joints[4],weights[4];
};
static_assert(sizeof(Vertex)==48);
void art() {
    std::ifstream in("assets/wanderers.wsrig",std::ios::binary);
    auto next=[&]() { uint32_t n=0; in.read((char*)&n,4); return n; };
    CHECK(bool(in));
    CHECK(next()==0x33525357);
    CHECK(next()==7);
    int total=0,tracks=0,loops=0;
    for(int id=0;id<7 && in;++id) {
        auto n=next(),indices=next(),joints=next(),clips=next();
        CHECK(n>0 && n<200000 && indices>0 && indices<=1000000 && indices%3==0);
        CHECK(joints>=1 && joints<=255);
        CHECK(clips==(id==0?14u:id>=5?3u:id==4?2u:1u));
        if(errors) return;
        std::vector<Vertex> mesh(n);
        std::vector<uint32_t> elements(indices);
        in.read((char*)mesh.data(),mesh.size()*sizeof(Vertex));
        in.read((char*)elements.data(),indices*4);
        CHECK(bool(in));
        CHECK(*std::max_element(elements.begin(),elements.end())<n);
        for(auto& v:mesh) {
            unsigned sum=0;
            bool valid=true;
            for(float q:v.point) if(!std::isfinite(q)) valid=false;
            for(int i=0;i<4;++i) {
                if(v.weights[i] && v.joints[i]>=joints) valid=false;
                if(i && v.weights[i] && !v.weights[i-1]) valid=false;
                sum+=v.weights[i];
            }
            if(!valid || sum!=255) { CHECK(false); return; }
        }
        if(!id) {
            CHECK(joints>=2*motion::Ribbon::rows);
            std::array<int,2*motion::Ribbon::rows> rows{};
            for(auto& v:mesh) {
                int i=int(v.joints[0])+int(rows.size())-int(joints);
                if(i>=0) ++rows[i];
            }
            CHECK(std::all_of(rows.begin(),rows.end(),[](int count){ return count==14; }));
        }
        total+=int(n);
        unsigned stride=joints*12+9;
        for(unsigned clip=0;clip<clips;++clip) {
            auto frames=next();
            float duration=0;
            in.read((char*)&duration,4);
            CHECK(frames>=2 && frames<600 && duration>0 && std::isfinite(duration));
            if(errors) return;
            std::vector<float> palette(frames*stride);
            in.read((char*)palette.data(),palette.size()*4);
            CHECK(bool(in) && std::all_of(palette.begin(),palette.end(),[](float v){return std::isfinite(v);}));
            bool repeat=id?clip==0:!motion::recovery(clip);
            if(repeat) {
                float gap=0;
                for(unsigned j=0;j<stride;++j)
                    gap=std::max(gap,std::abs(palette[j]-palette[(frames-1)*stride+j]));
                if(gap>.00012f) std::printf("Rig %d clip %u loop gap %f\n",id,clip,gap);
                CHECK(gap<.00012f);
                ++loops;
            }
            if(id==5 || id==6) {
                bool attached=true,aligned=true;
                for(uint32_t f=0;f<frames;++f) {
                    auto lens=palette.data()+(f+1)*stride-3;
                    attached&=std::abs(lens[0])<.36f && lens[1]>2.77f && lens[1]<3.57f &&
                              lens[2]>.18f && lens[2]<1.02f;
                    if(id==5 && clip==1 && f>2)
                        aligned&=std::abs(lens[0])<.001f && lens[2]>.91f;
                }
                CHECK(attached);
                if(id==5 && clip==1) CHECK(aligned);
            }
            if(id==0) {
                float lowestTip=100,lowestBoot=100;
                for(uint32_t f=0;f<frames;++f) {
                    auto* sample=palette.data()+f*stride;
                    lowestTip=std::min(lowestTip,sample[stride-5]);
                    for(auto& v:mesh) if(v.point[1]<.115f && std::abs(v.point[0])<.38f) {
                        float y=0;
                        for(int lane=0;lane<4 && v.weights[lane];++lane) {
                            auto* r=sample+v.joints[lane]*12+4;
                            y+=(r[0]*v.point[0]+r[1]*v.point[1]+r[2]*v.point[2]+r[3])*v.weights[lane]/255.f;
                        }
                        lowestBoot=std::min(lowestBoot,y);
                    }
                }
                CHECK(lowestTip>=0 && lowestTip<4);
                CHECK(lowestBoot>=-.002f && lowestBoot<=.01f);
                // In the studio all actions must return continuously, including
                // the one-shot attacks that are clamped in combat.
                float settle=motion::recovery(clip);
                auto edge=motion::keys(duration+settle-.00001f,duration,frames,true,settle);
                CHECK(edge.first<frames && edge.second<frames);
                float diff=0;
                for(unsigned j=stride-9;j<stride;++j) {
                    auto p=palette[edge.first*stride+j],q=palette[edge.second*stride+j];
                    diff=std::max(diff,std::abs((p+(q-p)*edge.blend)-palette[j]));
                }
                CHECK(diff<.001f);
            }
            ++tracks;
        }
    }
    CHECK(in.peek()==std::char_traits<char>::eof());
    CHECK(loops==12 && tracks==25);
    std::printf("Animation pack   %d vertices, %d tracks, %d seamless loops\n",total,tracks,loops);
}
}
int main() {
    testClock();
    testTails();
    art();
    std::printf("Animation   %d checks, %d failed\n",checks,errors);
    return errors?1:0;
}
