#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wild::motion {
struct KeyPair { uint32_t first,second; float blend; };
// Only one-shot actions in the studio get a return to the start pose.
// Live actions always use the exact authored timeline through contact.
constexpr float recovery(int clip) {
    return (clip>=4 && clip<=10) || clip==12 ? (clip==4 || clip==6?.24f:.17f) : 0.f;
}
inline KeyPair keys(float time,float length,uint32_t samples,bool loop,float settle=0) {
    float span=length+settle;
    float t=loop?time-std::floor(time/span)*span:std::clamp(time,0.f,length);
    if(loop && settle>0 && t>=length) {
        float a=std::clamp((t-length)/settle,0.f,1.f);
        return {samples-1,0,a*a*(3-2*a)};
    }
    float u=std::clamp(t/length,0.f,1.f)*(samples-1);
    auto j=std::min(uint32_t(u),samples-2);
    return {j,j+1,u-j};
}
} // namespace wild::motion
