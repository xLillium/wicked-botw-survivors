#include "Frame.hlsli"
struct Mote { float4 p,v,color,shape; };
StructuredBuffer<Mote> motes:register(t10);
RWStructuredBuffer<Mote> alive:register(u0);
[numthreads(64,1,1)]
void moveCS(uint3 index:SV_DispatchThreadID) {
    uint id=index.x;
    uint i=(id+tag-start)&(tag-1);
    if(i<passIndex) {
        alive[id]=motes[i];
        return;
    }
    Mote s=alive[id];
    if(aux) { s.p.w=0; alive[id]=s; return; }
    if(s.p.w<=0) return;
    float dt=focus.w;
    float t=eye.w;
    uint style=uint(s.shape.y);
    s.p.w-=dt;
    s.v.y-=s.v.w*dt;
    if(style==2 || style==5 || style==6 || style==7 || style==8) {
        float phase=s.shape.z+dot(s.p.xz,float2(.48,.33));
        s.v.xz+=float2(sin(phase+t*2.39),cos(phase*1.7+t))*.42*dt;
        s.p.y+=sin(phase*3+t*4.2)*.13*dt;
    } else s.v.xyz*=max(0,1-dt*(style==0?3.7:1.75));
    s.p.xyz+=s.v.xyz*dt;
    if(s.p.y<s.shape.w && s.v.y<0) {
        s.p.y=s.shape.w;
        s.v.y=-s.v.y*.39;
        s.v.xz*=.58;
    }
    s.shape.z+=dt*(style==2?3.24:style==4?11.8:1.29);
    alive[id]=s;
}
struct Sprite {
    float4 h:SV_Position;
    float2 uv:TEXCOORD;
    float4 color:COLOR;
    nointerpolation float2 shape:SHAPE;
};
float2 corner(uint id) {
    return id==0?float2(-1,-1):id==1 || id==3?float2(1,-1):id==2 || id==5?float2(-1,1):float2(1,1);
}
Sprite moteVS(uint vertex:SV_VertexID,uint id:SV_InstanceID) {
    Mote s=motes[id];
    Sprite o=(Sprite)0;
    if(s.p.w<=0) { o.h=float4(-2,-2,0,1); return o; }
    float life=saturate(s.p.w/s.color.w);
    uint type=uint(s.shape.y);
    float4 clip=mul(float4(s.p.xyz,1),vp);
    float2 uv=corner(vertex);
    float2 scale=uv*s.shape.x;
    float angle=s.shape.z;
    float fade=smoothstep(0,.37,life);
    if(type==0 || type==5) {
        float2 v=mul(float4(s.v.xyz,0),vp).xy*float2(lens.x,1);
        float speed=length(v);
        float2 d=v/max(.001,speed);
        scale*=float2(.33+.048*min(speed,18),.164);
        scale=scale.x*d+scale.y*float2(-d.y,d.x);
    } else {
        if(type==1) scale*=1.24;
        if(type==2 || type==4 || type==7 || type==10) scale*=float2(.6,.11+.22*abs(cos(angle*2.4)));
        if(type==3 || type==8) scale*=1.62-life;
        if(type==6) scale*=.74+.42*sin(eye.w*2.37+angle);
        float2 sc;
        sincos(angle,sc.x,sc.y);
        scale=scale*sc.y+scale.yx*float2(-sc.x,sc.x);
    }
    clip.xy+=scale*float2(lens.y/lens.x,lens.y)*.65;
    o.h=clip;
    o.uv=uv;
    o.color=float4(s.color.rgb,fade);
    o.shape=float2(type,life);
    return o;
}
float4 motePS(Sprite i):SV_Target {
    float2 uv=i.uv;
    float d=dot(uv,uv),t=i.shape.y;
    uint type=uint(i.shape.x);
    float a=0;
    float energy=1-smoothstep(.22,1,d);
    float3 c=i.color.rgb;
    if(type==0 || type==5) energy=saturate(1-abs(uv.y)-abs(uv.x)*.93);
    if(type==1) {
        float2 q=abs(uv);
        energy=saturate(1-(q.x*q.y*32+length(q)))+.31*saturate(1-d);
    }
    if(type==2 || type==4 || type==7 || type==10) {
        a=saturate((1-abs(uv.x)*.91-abs(uv.y)*.81)*7);
        c*=type==7?float3(.017,.018,.036):lerp(.55,1.31,step(0,uv.y));
        energy=a;
    }
    if(type==3 || type==8) {
        float detail=noise(uv*3+t*.46);
        a=saturate(1-d*1.28+detail*.58-.31);
        a*=type==3?.31:.63;
        energy=a;
    }
    if(type==6) energy=.83*exp(-19*d)+.23*saturate(1-d);
    if(type==9) energy=saturate(1-d)*.75;
    return float4(c*energy,a)*i.color.a;
}
