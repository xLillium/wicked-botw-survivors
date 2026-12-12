#ifndef WILDSONG_FRAME
#define WILDSONG_FRAME
#define WICKED_ENGINE_DEFAULT_ROOTSIGNATURE \
    "RootFlags(ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT)," \
    "RootConstants(num32BitConstants=12, b999), CBV(b0), CBV(b1)," \
    "DescriptorTable(SRV(t0, numDescriptors=12, flags=DESCRIPTORS_VOLATILE | DATA_STATIC_WHILE_SET_AT_EXECUTE)," \
    "UAV(u0, numDescriptors=3, flags=DESCRIPTORS_VOLATILE | DATA_STATIC_WHILE_SET_AT_EXECUTE))," \
    "StaticSampler(s100, addressU=TEXTURE_ADDRESS_CLAMP, addressV=TEXTURE_ADDRESS_CLAMP, addressW=TEXTURE_ADDRESS_CLAMP, filter=FILTER_MIN_MAG_MIP_LINEAR)," \
    "StaticSampler(s101, addressU=TEXTURE_ADDRESS_WRAP, addressV=TEXTURE_ADDRESS_WRAP, addressW=TEXTURE_ADDRESS_WRAP, filter=FILTER_MIN_MAG_MIP_LINEAR)," \
    "StaticSampler(s102, addressU=TEXTURE_ADDRESS_CLAMP, addressV=TEXTURE_ADDRESS_CLAMP, addressW=TEXTURE_ADDRESS_CLAMP, filter=FILTER_MIN_MAG_MIP_POINT)," \
    "StaticSampler(s104, addressU=TEXTURE_ADDRESS_CLAMP, addressV=TEXTURE_ADDRESS_CLAMP, addressW=TEXTURE_ADDRESS_CLAMP, filter=FILTER_ANISOTROPIC, maxAnisotropy=8)," \
    "StaticSampler(s103, addressU=TEXTURE_ADDRESS_CLAMP, addressV=TEXTURE_ADDRESS_CLAMP, addressW=TEXTURE_ADDRESS_CLAMP, filter=FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT, comparisonFunc=COMPARISON_LESS_EQUAL)"
cbuffer Frame : register(b0) {
    row_major float4x4 vp,prev,inv,light[2];
    float4 eye,focus,sun,sunTint,sky,groundTint;
    float4 resolution,wind,mood,hero,lens,shadow;
}
cbuffer Push : register(b999) { uint start, passIndex, tag, aux; float4 data0,data1; }
SamplerState linearClamp:register(s100);
SamplerState linearWrap:register(s101);
SamplerState nearestClamp:register(s102);
SamplerComparisonState cmp:register(s103);
SamplerState detailClamp:register(s104);
static const float pi=3.14159265359;
float2 project(float4 p) { return p.xy/p.w*float2(.5,-.5)+.5; }
float3 unproject(float2 uv,float z) {
    float4 w=mul(float4(uv*float2(2,-2)+float2(-1,1),z,1),inv);
    return w.xyz/w.w;
}
float3 ray(float2 uv) { return normalize(unproject(uv,.7)-eye.xyz); }
float hash(float2 p) {
    float3 q=frac(p.xyx*.1031);
    q+=dot(q,q.yzx+33.33);
    return frac((q.x+q.y)*q.z);
}
float noise(float2 p) {
    float2 f=frac(p),i=floor(p);
    f=f*f*(3-2*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
}
float3 linearize(float3 c) { return c*(c*(c*.305306011+.682171111)+.012522878); }
float3 luminance(float x) { return float3(x,x,x); }
float luma(float3 c) { return dot(c,float3(.2126,.7152,.0722)); }
struct Surface {
    float4 color:SV_Target0;
    float4 info:SV_Target1;
};
Surface paint(float3 rgb,float depth,float category,float2 velocity=0) {
    Surface s; s.color=float4(rgb,1); s.info=float4(velocity,depth,category); return s;
}
#endif
