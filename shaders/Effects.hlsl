#include "Frame.hlsli"
struct Stroke {
    float4 h:SV_Position;
    float4 c:COLOR;
    float2 uv:TEXCOORD;
    nointerpolation uint kind:BRUSH;
};
Stroke flareVS(float3 p:POSITION,float4 c:COLOR,float2 t:TEXCOORD,uint k:BRUSH) {
    Stroke o;
    // A small camera-depth bias carries danger markings over grass.
    // The projected footprint stays fixed on the actual collision lane.
    if(k==13) p+=normalize(eye.xyz-p)*.67;
    o.h=mul(float4(p,1),vp); o.c=c; o.uv=t; o.kind=k;
    return o;
}
float4 flarePS(Stroke f):SV_Target {
    float2 v=f.uv;
    float r=length(v);
    float t=eye.w;
    float2 a=abs(v);
    float4 c=f.c;
    switch(f.kind) {
    case 1: // decaying light
        c*=saturate(1-r)*saturate(1-r);
        break;
    case 2: // four-point sparkle
        c*=saturate(1.09-r-a.x*a.y*39)+.23*saturate(1-r);
        break;
    case 3: // blade or beam
        c*=1-smoothstep(.15,1,a.x);
        break;
    case 4: { // spirit flame
        float z=sqrt(saturate(1-r*r));
        float hot=smoothstep(.78,.93,z);
        float glint=smoothstep(.24,.02,length(v-float2(-.34,.4)));
        c.rgb*=.57+.41*z+.36*max(v.y,0);
        c.rgb+=glint*2+hot*.19+pow(1-z,3)*.65;
        c*=saturate((1-r)*24);
        break;
    }
    case 5: { // heart of malice
        float x=atan2(v.x,v.y);
        float waves=sin(x*4+t*8+r*10)*.06+sin(x*6-t*5)*.032;
        float3 core=lerp(float3(4,1.28,.16),float3(3.82,2.4,.84),smoothstep(.59,.03,r));
        c.rgb=lerp(core,float3(.82,.008,.078),smoothstep(.49,.65,r+waves));
        c.rgb=lerp(c.rgb,float3(.066,.008,.081),smoothstep(.67,.75,r+waves));
        c.rgb+=float3(1.76,.036,.13)*smoothstep(.1,.0,abs(r+waves-.81));
        c*=saturate((1-r-waves)*21);
        break;
    }
    case 6:
        c*=.052+.62*smoothstep(.37,.84,r)*(1-smoothstep(.84,1,r));
        c*=r<1;
        break;
    case 7: {
        float b=noise(v*6.8+.11*t);
        c*=saturate((1-r)*7)*(1-smoothstep(.79,1,r))*(.21+.57*b);
        break;
    }
    case 8: {
        float f=noise(v*4+t*.245)*.42+noise(v*9+t*.52)*.22;
        c*=smoothstep(.93,.13,r-f*.47);
        break;
    }
    case 9: {
        float ring=abs(r-.76);
        float cross0=abs(min(a.x,a.y)-.018);
        float pattern=min(abs(a.x+a.y-.64),abs(r-.29));
        c*=max(smoothstep(.063,.008,min(ring,pattern)),smoothstep(.034,0,cross0)*step(.36,r))*saturate((.985-r)*17);
        break;
    }
    case 10: {
        float h=1-abs(v.x);
        c*=saturate(h*h*(.8+.2*sin(t*4.2+v.y*9)));
        break;
    }
    case 11: {
        float2 p=float2(abs(v.x),v.y*.94-.09);
        float d=min(length(p-float2(.36,.2))-.43,max(p.y-.08,p.x-p.y*.91-.71));
        c*=saturate(.5-24*d);
        c.rgb+=smoothstep(.17,.032,length(v-float2(-.49,.42)));
        break;
    }
    case 12:
        c*=1-smoothstep(.07,.96,r);
        break;
    case 13: {
        float laser=c.x, charge=c.y, locked=c.z;
        float contact=charge*charge;
        float2 aa=clamp(fwidth(v),.001,.15);
        float edge=1-smoothstep(.048,.065+aa.x,abs(a.x-.904));
        float halfWidth=.32+aa.x;
        float notch=abs(frac((v.y+.52*a.x)*.654-.58*t)-.5);
        float arrows=(1-smoothstep(.025,.037+aa.y,notch))*(1-smoothstep(halfWidth,.54+aa.x,a.x));
        float thinEdge=1-smoothstep(.013,.029+aa.x,a.x);
        float3 rgb=lerp(float3(.659,.021,.073),float3(1.11,.012,.048),locked);
        rgb*=(.73+.18*contact)*(.68+.32*laser);
        rgb+=float3(1.02,.216,.041)*edge*(.66+.48*contact);
        rgb+=float3(1.25,.84,.334)*arrows*(.57+.32*charge);
        rgb+=float3(.561,.161,.018)*thinEdge*locked;
        c=float4(rgb*c.a,.52+.23*edge+.11*arrows);
        break;
    }
    case 14: {
        // A broken sun disc set behind the Colossus. Slow, asymmetric
        // motion at the silhouette, a dark core behind the glowing mask.
        float angle=atan2(v.x,v.y);
        float crown=smoothstep(-.51,.35,v.y);
        float wave=noise(3*v+float2(-t*.21,t*.16));
        float tongues=noise(normalize(v+float2(.003,.005))*7+float2(.13*t,-t*.47));
        float ring=abs(r-.625-.006*sin(4*angle+2*t));
        float body=(1-smoothstep(.46,.93,r+.129*wave))*(.33+.67*crown);
        float flame=smoothstep(.72,.18,r-.38*tongues)*crown;
        float rays=abs(frac(angle*13/(2*pi)+.5)-.5);
        float spoke=(1-smoothstep(.003,.122,saturate(r-.62)*.66+rays))*
            smoothstep(.54,.638,r)*crown;
        float light=(1-smoothstep(.006,.026,ring))*crown;
        float shells=(1-smoothstep(.003,.016,abs(r-.703)))*crown*step(.179,rays);
        c.rgb*=.14*flame+.22*body+.48*spoke+.64*light+.38*shells;
        c.rgb+=float3(.83,.19,.014)*(light+spoke)*.66;
        c.a*=saturate(body+flame*.7+light+.48*shells+.46*spoke);
        break;
    }
    case 15: {
        float z=sqrt(saturate(1-r*r));
        float cab=dot(float3(v,z),float3(-.44,.69,.52));
        float3 clay=lerp(float3(.012,.024,.044),float3(.025,.146,.196),smoothstep(.24,.4,cab));
        float band=abs(v.y+.095*z+.076*v.x);
        float3 gold=lerp(float3(.51,.172,.019),float3(2.1,1.05,.142),saturate(cab+.4));
        float2 medallion=abs(v-float2(-.076,-.084));
        float rune=medallion.x+.854*medallion.y;
        clay=lerp(clay,gold,1-smoothstep(.096,.14,band));
        clay=lerp(clay,gold,1-smoothstep(.38,.47,rune));
        clay=lerp(clay,float3(.033,.064,.069),1-smoothstep(.286,.336,rune));
        clay+=float3(.143,1.73,1.37)*(1-smoothstep(.095,.21,rune));
        clay=lerp(clay,float3(.59,.16,.026),smoothstep(.865,.941,r));
        clay+=float3(.45,.639,.526)*smoothstep(.17,.02,length(v-float2(-.36,.52)));
        c=float4(clay,1)*saturate((1-r)*23);
        break;
    }
    }
    return c;
}
Texture2D<float4> radiance:register(t8);
Texture2D<float4> surfaces:register(t1);
float4 washPS(float4 p:SV_Position,float2 uv:TEXCOORD):SV_Target {
    int3 at=int3(p.xy,0);
    float4 ink=radiance.Load(at);
    float peak=max(ink.r,max(ink.g,ink.b));
    if(peak+ink.a<=0) return 0;
    float mat=surfaces.Load(at).w;
    float heroMask=(mat>=2 && mat<2.8);
    float body=(mat>=2.8);
    float pressure=wind.w;
    float gain=1-.43*pressure;
    float lowFlash=start?1:0;
    float limit=lerp(2.21,1.58,pressure)*(1-.32*lowFlash);
    float response=.663+(limit-.663)*(1-exp(-max(0,peak-.663)/(limit-.663)));
    float adjusted=peak<.663?peak:response;
    float translucent=1-ink.a*.49;
    ink.rgb*=gain*adjusted/max(.0001,peak);
    ink.rgb*=1-.29*lowFlash*translucent;
    // Preserve the hero's blue and the shape of the sword even in a
    // column of light. Keep all hostile telegraphs on their own pass.
    float protection=.776+.146*smoothstep(.35,2.4,peak);
    ink.rgb*=1-protection*heroMask-body*(.189+.239*pressure);
    ink.a*=1-.818*heroMask-body*(.151+.23*pressure);
    return ink;
}
