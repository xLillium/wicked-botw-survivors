#ifndef WILDSONG_LIGHT
#define WILDSONG_LIGHT
#include "Frame.hlsli"
Texture2D<float> nearShadow:register(t3);
Texture2D<float> farShadow:register(t4);
Texture2D<float4> brush:register(t5);
Texture3D<float2> vapor:register(t6);

float3 horizon() {
    float3 h=lerp(float3(.84,.9,.82),float3(1.12,.51,.23),mood.x);
    return lerp(h,float3(.69,.17,.19),mood.y);
}
float3 air(float3 col,float3 p,float distanceScale=1) {
    float3 r=p-eye.xyz;
    float d=length(r);
    float forward=pow(saturate(dot(r/d,normalize(sun.xyz))),5);
    float high=saturate(p.y*.022);
    float mist=(.006+lerp(.002,.006,mood.x))*(1-high*.29);
    float fraction=1-exp(-max(0,d-lerp(2.6,14,mood.z))*mist*distanceScale);
    float3 color=lerp(lerp(sky.rgb,horizon(),.17+forward*.28),float3(.28,.11,.25),mood.y*.57);
    color+=sunTint.rgb*forward*.075;
    if(mood.z<.5) {
        float3 ridge=lerp(float3(.29,.50,.59),float3(.42,.266,.39),mood.x);
        float3 veil=lerp(float3(.68,.77,.71),float3(1.13,.53,.26),mood.x);
        float height=smoothstep(.01,.17,r.y/d);
        color=lerp(ridge,veil,(.29+.54*forward)*(1-.65*height));
        color+=sunTint.rgb*.17*pow(forward,13);
    }
    return lerp(col,color,fraction);
}
float3 shadowCoord(float3 p,uint cascade) {
    float3 c=mul(float4(p,1),light[cascade]).xyz;
    return float3(c.xy*float2(.5,-.5)+.5,c.z);
}
float edgeFade(float3 c) { return smoothstep(.44,.499,max(abs(c.x-.5),abs(c.y-.5))); }
float pcf(Texture2D<float> map,float3 c,float stepSize) {
    float s=stepSize*.72;
    float f=map.SampleCmpLevelZero(cmp,c.xy+float2(-s,.5*s),c.z);
    f+=map.SampleCmpLevelZero(cmp,c.xy+float2(s,-.5*s),c.z);
    f+=map.SampleCmpLevelZero(cmp,c.xy+float2(.5*s,s),c.z);
    f+=map.SampleCmpLevelZero(cmp,c.xy+float2(-.5*s,-s),c.z);
    return f*.25;
}
float visibility(float3 p,float3 N) {
    float3 L=normalize(sun.xyz);
    float a=1-saturate(dot(N,L));
    float3 bias=N*(.25+.8*a)+L*.46;
    float3 c=shadowCoord(p+bias*shadow.z,0);
    float fade=edgeFade(c);
    float f=1;
    [branch] if(fade<1) f=pcf(nearShadow,c,shadow.x);
    [branch] if(fade>0) {
        float3 c2=shadowCoord(p+bias*shadow.w,1);
        float b=edgeFade(c2);
        [branch] if(b<1) f=lerp(f,lerp(pcf(farShadow,c2,shadow.y),1,b),fade);
        else f=lerp(f,1,fade);
    }
    return f;
}
float sunBreak(float2 p) {
    float2 drift=wind.xy*eye.w*.00432;
    float2 cloud=brush.SampleLevel(linearWrap,p*.011-drift+.152,0).rg;
    float edge=dot(cloud,float2(.848,.152));
    float low=lerp(.63,.258,mood.z);
    return lerp(low,1,smoothstep(.222,.471,edge));
}
#endif
