#include "Light.hlsli"
struct Wing {
    float4 h:SV_Position;
    float3 p:WORLD;
    float4 old:PREVIOUS;
    float3 n:NORMAL;
    float3 pigment:COLOR;
    float insect:BLEND;
};
Wing wingVS(float3 p:POSITION,float3 old:PREVIOUS,float3 n:NORMAL,float3 col:COLOR,float insect:BLEND) {
    Wing o;
    o.p=p;
    o.h=mul(float4(p,1),vp);
    o.old=mul(float4(old,1),prev);
    o.n=n;
    o.pigment=col;
    o.insect=insect;
    return o;
}
Surface wingPS(Wing i) {
    float3 N=normalize(i.n);
    float3 lit;
    if(i.insect>.5) {
        float t=abs(dot(N,normalize(sun.xyz)))*.65+.35;
        float back=saturate(dot(normalize(i.p-eye.xyz),normalize(sun.xyz)));
        float light=visibility(i.p,N*sign(N.y));
        lit=i.pigment*(float3(.697,.783,.875)+sunTint.rgb*(t+.583*back)*(.61+light*.61));
        lit=air(lit,i.p);
    } else {
        float t=.4+.53*abs(dot(N,normalize(sun.xyz)));
        float3 c=i.pigment*t+.079*pow(saturate(N.y),5);
        lit=air(c,i.p,.331);
    }
    return paint(lit,1/i.h.w,1.375,i.h.xy*resolution.zw-project(i.old));
}
