#include "Frame.hlsli"
Texture2D<float> letters:register(t0);
Texture2D<float4> icons:register(t1);
cbuffer UI:register(b1) { float4 ui; }
struct Pixel {
    float4 p:SV_Position;
    float2 uv:TEXCOORD;
    float4 c:COLOR;
    nointerpolation uint style:MODE;
};
Pixel uiVS(float2 p:POSITION,float2 tex:TEXCOORD,float4 color:COLOR,uint mode:MODE) {
    Pixel o;
    o.p=float4((p/ui.xy)*float2(2,-2)+float2(-1,1),0,1);
    o.uv=tex;
    o.c=color.bgra;
    o.style=mode;
    return o;
}
float4 uiPS(Pixel i):SV_Target {
    float4 c=i.c;
    if(i.style==1 || i.style==5) {
        float amount=letters.SampleBias(linearClamp,i.uv,-.41);
        c.a*=saturate((amount-.43)*1.23+.46);
        if(i.style==5) {
            float patina=noise(i.p.xy*.32)+.41*noise(i.p.xy*.04);
            float scratch=noise(i.p.xy*float2(.075,.58));
            c.rgb*=.88+.12*patina;
            c.rgb+=float3(.025,.034,.072)*step(.77,patina);
            c.a*=.72+.28*smoothstep(.04,.31,scratch+.25*patina);
        }
    }
    if(i.style==2) c*=icons.SampleBias(linearClamp,i.uv,-.4);
    if(i.style==3 || i.style==4) {
        float r=length(i.uv*2-1);
        c.a*=i.style==3?saturate((1-r)/max(.001,fwidth(r))):pow(saturate(1-r*r),2.6);
    }
    return c;
}
