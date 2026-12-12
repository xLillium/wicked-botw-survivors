#ifndef WILDSONG_SPILL
#define WILDSONG_SPILL
// Point illumination from attacks, glyphs and projectiles. Material shaders
// sample at the surface and, for solids, just outside the surface normal.
Texture2D<float3> irradiance:register(t7);
float3 glowAt(float3 p) {
    float2 uv=(p.xz-round(hero.xz*4)*.25)/40+.5;
    float r=max(abs(uv.x-.5),abs(uv.y-.5));
    float slice=(p.y+1.5)/.75;
    [branch] if(r>=.495 || slice<=-1 || slice>=8) return 0;
    float k=clamp(floor(slice),0,6);
    float2 low=float2(uv.x,(uv.y+k)*.125);
    float3 x=irradiance.SampleLevel(linearClamp,low,0).rgb;
    float3 y=irradiance.SampleLevel(linearClamp,low+float2(0,.125),0).rgb;
    float3 col=lerp(x,y,saturate(slice-k));
    float f=saturate(min(8-slice,slice+1))*saturate((.495-r)*24);
    return col*f*(1-.37*wind.w);
}
float3 bounceLight(float3 p,float3 normal) {
    float3 a=glowAt(p),b=glowAt(p+.396*normal);
    float3 light=max(0,b*1.25-a*.43)+a*.14;
    return light/(1+light*.57);
}
#endif
