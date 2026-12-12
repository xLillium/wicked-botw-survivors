#include "Light.hlsli"
#include "Spill.hlsli"
struct Root { float3 p; float h,seed,hue,light,tilt; };
StructuredBuffer<Root> roots:register(t8);
Texture2D tracks:register(t9);
struct Step { float4 pos:SV_Position; float2 uv:TEXCOORD; float amount:AMOUNT; };
Step bendVS(float2 at:POSITION,float2 info:RADIUS,uint k:SV_VertexID) {
    Step o;
    // Two triangles covering the footprint.
    float2 uv=k==0?float2(-1,-1):k==1 || k==3?float2(1,-1):k==2 || k==5?float2(-1,1):float2(1,1);
    o.pos=float4((at+uv*info.x)/52*float2(1,-1),0,1);
    o.uv=uv;
    o.amount=info.y;
    return o;
}
float4 bendPS(Step i):SV_Target {
    float hit=1-smoothstep(.04,1,length(i.uv));
    return float4(i.uv*2,1,1)*hit*i.amount*(1-exp(-focus.w*20));
}
float4 relaxPS(float4 p:SV_Position,float2 uv:TEXCOORD):SV_Target {
    return tracks.SampleLevel(linearClamp,uv,0)*exp(-focus.w*8.15);
}
struct Shoot {
    float4 h:SV_Position;
    float3 col:COLOR;
    float3 p:WORLD;
    float4 old:PREVIOUS;
    float4 light:TEXCOORD;
};
float2 gust(float2 p,float t) {
    float2 v=p*float2(.58,.42)+wind.xy*t*1.93;
    float s=sin(v.x+sin(v.y*1.37))+.48*sin(v.x*1.74+v.y*2.35);
    return float2(.23+.25*s,.07+.18*sin(v.y+s))*wind.z;
}
float3 tint(Root r,float blade,float f) {
    float3 cold=float3(.026,.142,.118);
    float3 mid=float3(.118,.266,.073);
    float3 warm=float3(.418,.436,.091);
    float3 col=lerp(cold,mid,smoothstep(.16,.562,r.hue));
    col=lerp(col,warm,smoothstep(.478,.937,r.hue));
    float3 dried=lerp(float3(.126,.229,.127),float3(.547,.278,.043),smoothstep(.19,.616,r.hue));
    dried=lerp(dried,float3(.82,.574,.091),smoothstep(.547,.936,r.hue));
    col=lerp(col,dried,smoothstep(.18,.84,mood.x)*mood.z);
    float variety=.784+frac(blade*2.719+r.tilt)*.36;
    float3 root=col*float3(.315,.43,.484);
    float3 tip=col*float3(1.45,1.32,1.19)+float3(.039,.042,.016);
    return lerp(root,tip,f)*r.light*variety;
}
Shoot grassVS(uint vid:SV_VertexID,uint instance:SV_InstanceID) {
    Root r=roots[start+instance];
    uint blade=vid/7,k=vid%7;
    float t=k>=6?1:k>=4?.74:k>=2?.4:0;
    float signum=k==6?0:(k&1)?1:-1;
    float angle=6.283*r.seed+blade*2.419;
    float x,y;
    sincos(angle,x,y);
    float2 outwards=float2(x,y);
    float height=r.h*(.68+.46*frac(blade*1.49+r.tilt*3.1));
    float width=height*(.046+.041*frac(r.tilt+blade*1.27));
    float2 dir=float2(y,-x);
    float3 root=r.p;
    root.xz+=outwards*(.047+.056*frac(r.seed*7+blade*.61));
    float3 influence=tracks.SampleLevel(linearClamp,root.xz/104+.5,0).xyz;
    float trample=saturate(influence.z);
    float bend=t*t;
    float2 flex=gust(root.xz,eye.w);
    float2 spread=outwards*(.17+.46*frac(blade*.381+r.tilt));
    float2 displaced=spread+clamp(influence.xy,-1.34,1.34);
    float3 p=root;
    p.xz+=height*bend*(displaced+flex);
    p.xz+=(dir+t*.46*outwards)*width*signum*(1-.59*bend);
    p.y+=height*t*(1-trample*.74);
    float3 prior=p;
    prior.xz+=height*bend*(gust(root.xz,eye.w-focus.w)-flex);
    Shoot o;
    o.h=mul(float4(p,1),vp);
    o.old=mul(float4(prior,1),prev);
    o.col=tint(r,blade,t);
    o.p=p;
    o.light=float4(.63+.27*dot(outwards,normalize(sun.xz)),t,flex.x,0);
    return o;
}
struct Plant {
    float3 pos:POSITION;
    float3 n:NORMAL;
    float4 color:COLOR;
    uint mat:META;
    float2 uv:TEXCOORD;
    uint instance:SV_InstanceID;
};
float2 rotate(float2 p,float2 sc) { return p*sc.y+p.yx*float2(sc.x,-sc.x); }
Shoot plantVS(Plant v) {
    Root r=roots[start+v.instance];
    float2 sc;
    sincos(r.seed*6.283,sc.x,sc.y);
    float3 p=v.pos*r.h;
    p.xz=rotate(p.xz,sc);
    float3 n=v.n;
    n.xz=rotate(n.xz,sc);
    bool stone=v.mat==3 || v.mat==8;
    bool flower=v.mat==11;
    float t=saturate(v.pos.y*1.54);
    float2 flex=gust(r.p.xz,eye.w);
    float3 influence=tracks.SampleLevel(linearClamp,r.p.xz/104+.5,0).xyz;
    float bend=stone?0:p.y*t;
    p.xz+=(flex*.65+clamp(influence.xy,-.74,.74))*bend;
    if(!stone) p.y*=1-saturate(influence.z)*.39;
    p+=r.p;
    float3 old=p;
    old.xz+=bend*.65*(gust(r.p.xz,eye.w-focus.w)-flex);
    Shoot o;
    o.h=mul(float4(p,1),vp);
    o.old=mul(float4(old,1),prev);
    o.col=linearize(v.color.bgr)*r.light;
    o.p=p;
    float nl=dot(n,normalize(sun.xyz));
    o.light=float4(stone?saturate(nl):.49+.44*abs(nl),t,flex.x,stone?1:flower?2:0);
    return o;
}
Surface grassPS(Shoot i) {
    float3 p=i.p;
    float3 uv=shadowCoord(p+float3(0,.026,0),0);
    float light=1;
    [branch] if(max(abs(uv.x-.5),abs(uv.y-.5))<.493)
        light=nearShadow.SampleCmpLevelZero(cmp,uv.xy,uv.z);
    else {
        float3 far=shadowCoord(p+float3(0,.066,0),1);
        light=farShadow.SampleCmpLevelZero(cmp,far.xy,far.z);
    }
    light*=sunBreak(p.xz);
    float3 shade=sky.rgb*float3(.546,.74,.895)+float3(.028,.052,.044);
    float3 direct=sunTint.rgb*light*(i.light.x+.143);
    float3 rgb=i.col*(shade+direct);
    float tip=saturate(i.light.y);
    float glow=tip*tip*saturate(i.light.z+.49);
    float2 rush=p.xz*float2(.115,.049)-wind.xy*eye.w*.139;
    float2 field=brush.SampleLevel(linearWrap,rush*.297,0).rg;
    float gust=smoothstep(.476,.727,field.x*.714+field.y*.286);
    rgb+=sunTint.rgb*glow*light*i.col*float3(.198,.138,.049);
    rgb+=sunTint.rgb*gust*glow*light*(i.col*.284+.032);
    rgb+=float3(.005,.025,.052)*tip*(1-light);
    if(i.light.w>1.5) rgb+=i.col*.284;
    rgb=lerp(rgb,rgb*float3(.168,.189,.335)+float3(.011,.005,.024)+float3(.024,.012,.058)*i.light.y,mood.y);
    float3 lamp=glowAt(p);
    rgb+=(lamp/(1+lamp*.58))*(i.col*.63+.071+.142*tip);
    if(mood.z<.5) {
        float back=pow(saturate(dot(normalize(p-eye.xyz),normalize(sun.xyz))),5);
        rgb+=sunTint.rgb*i.col*back*light*.71;
        rgb=air(rgb,p);
    }
    return paint(rgb,1/i.h.w,1,i.h.xy*resolution.zw-project(i.old));
}
