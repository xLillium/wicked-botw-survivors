#include "Frame.hlsli"
// Eight horizontal slices, snapped to world coordinates. Rasterizing each
// sphere into only its footprint keeps a screen of orbs in a single draw.
struct Beam {
    float4 clip:SV_Position;
    float3 delta:LOCAL;
    nointerpolation float3 col:COLOR;
    float trim:SV_ClipDistance;
};
Beam glowVS(float4 pos:POSITION,float3 power:COLOR,uint id:SV_VertexID) {
    Beam o;
    uint k=id%6,layer=id/6;
    float2 dir=k==0?float2(-1,-1):k==1 || k==3?float2(1,-1):k==2 || k==5?float2(-1,1):float2(1,1);
    float h=(float(layer)*.75-1.5-pos.y)/pos.w;
    float2 side=dir*sqrt(saturate(1-h*h));
    float2 base=round(hero.xz*4)*.25;
    float2 world=(pos.xz+side*pos.w-base)/40+.5;
    o.clip=float4(world.x*2-1,1-(world.y+layer)*.25,0,1);
    o.trim=.5-abs(world.y-.5);
    o.delta=float3(side,h);
    o.col=power;
    return o;
}
float4 glowPS(Beam i):SV_Target {
    float rr=dot(i.delta,i.delta);
    float t=saturate(1-rr);
    return float4(i.col*t*t/(1+5*rr),1);
}
