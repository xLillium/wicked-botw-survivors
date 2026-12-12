#include "Frame.hlsli"
Texture2D<float4> scene:register(t0);
Texture2D<float4> features:register(t1);
Texture2D<float> depthMap:register(t2);
Texture2D<float> obscurance:register(t3);
Texture2D<float4> history:register(t4);
Texture2D<float4> shafts:register(t11);
Texture2D<float3> narrow:register(t6);
Texture2D<float3> medium:register(t7);
Texture2D<float3> wide:register(t8);
Texture2D<float3> defocused:register(t9);
struct Screen { float4 p:SV_Position; float2 uv:TEXCOORD; };
Screen screenVS(uint id:SV_VertexID) {
    Screen o;
    o.uv=float2((id<<1)&2,id&2);
    o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);
    return o;
}
float3 viewPoint(float2 uv) {
    float z=depthMap.SampleLevel(nearestClamp,uv,0);
    float d=.045/(1-z*(1-.045/500));
    return float3((uv-.5)*float2(lens.x,1)*(2/lens.y),1)*d;
}
float3 smaller(float3 a,float3 b) { return abs(a.z)<abs(b.z)?a:b; }
float contactPS(Screen i):SV_Target {
    float2 dx=float2(resolution.z,0),dy=float2(0,resolution.w);
    float2 uv=(floor(i.uv*resolution.xy)+.5)*resolution.zw;
    float3 c=viewPoint(uv);
    if(c.z>68) return 1;
    float3 x=smaller(viewPoint(uv+dx)-c,c-viewPoint(uv-dx));
    float3 y=smaller(viewPoint(uv+dy)-c,c-viewPoint(uv-dy));
    float3 normal=-normalize(cross(x,y));
    float r=clamp(c.z*.043,.16,.73);
    float pixels=clamp(.5*lens.y*resolution.y*r/c.z,4,50);
    float a=hash(i.p.xy+fmod(lens.z,8))*6.283185;
    float2 v;
    sincos(a,v.x,v.y);
    float occ=0;
    [unroll] for(int k=0;k<12;++k) {
        float t=(k+.68)/12;
        float3 v0=viewPoint(uv+round(v*(1+t*t*pixels))*resolution.zw)-c;
        float len2=max(1e-6,dot(v0,v0));
        float angle=max(0,dot(normal,v0)*rsqrt(len2)-.112);
        float falloff=saturate(1-len2/(r*r));
        occ+=angle*falloff*falloff;
        v=float2(v.x*-.737369-v.y*.67549,v.x*.67549-v.y*.737369);
    }
    return max(.38,1-occ*.192);
}
float3 fetchScene(float2 uv) { return scene.SampleLevel(linearClamp,uv,0).rgb; }
float2 resolveAir(float2 uv,float d) {
    float2 texels=ceil(resolution.xy/3);
    float2 coord=uv*texels-.5;
    float2 base=floor(coord);
    float2 a=frac(coord);
    float2 optical=0;
    float sum=0;
    [unroll] for(int j=0;j<4;++j) {
        float2 q=float2(j&1,j>>1);
        float3 sample=shafts.SampleLevel(nearestClamp,(base+q+.5)/texels,0).xyz;
        float2 w=1-abs(q-a);
        float dz=abs(sample.z-d)/(.065+.081*d);
        float weight=(w.x*w.y+.021)/(1+dz*dz);
        optical+=sample.xy*weight;
        sum+=weight;
    }
    return optical/max(sum,.065);
}
float3 lightInAir(float3 col,float2 uv,float d,float2 air) {
    float3 L=normalize(sun.xyz);
    float lv=saturate(dot(L,ray(uv)));
    float sunset=mood.x;
    float overcast=mood.y;
    float3 warm=lerp(float3(1,.955,.663),float3(1.33,.618,.264),sunset);
    warm=lerp(warm,float3(1.69,.105,.055),overcast);
    float phase=.271+pow(lv,3)*.466+pow(lv,16)*.69;
    float dense=air.x;
    float halo=air.y*phase;
    float horizon=1-.76*smoothstep(20,103,d);
    float3 inLight=warm*halo*lerp(.83,.795,mood.z);
    float3 scatter=sky.rgb*dense*.089;
    float absorption=.327*dense;
    return col*(1-absorption*horizon)+(inLight+scatter)*horizon;
}
float3 illustratePS(Screen i):SV_Target {
    float2 uv=i.uv;
    float4 f=features.Load(int3(i.p.xy,0));
    float3 center=scene.Load(int3(i.p.xy,0)).rgb;
    float lit=obscurance.SampleLevel(linearClamp,uv,0);
    if(f.w>=2 && f.w<2.8 && mood.z<.5) {
        float shade=lit*3;
        float sum=3;
        [unroll] for(int a=0;a<8;++a) {
            float2 coord=uv+float2(cos(.785398*a),sin(.785398*a))*resolution.zw*2.7;
            float adj=features.SampleLevel(nearestClamp,coord,0).z;
            float weight=1-smoothstep(.002,.021,abs(adj-f.z));
            shade+=obscurance.SampleLevel(linearClamp,coord,0)*weight;
            sum+=weight;
        }
        float weight=f.w==2.125?.086:f.w==2.25?.51:.76;
        lit=lerp(1,shade/sum,weight);
    }
    float2 air=resolveAir(uv,f.z);
    float3 current=lightInAir(center*lit,uv,f.z,air);
    if(f.z<=0) return float3(.36,.47,.23);
    // Ink is part of the temporal resolve. Outlining after the resolve would
    // re-introduce jitter along the outer silhouette and thin hair locks.
    bool portrait=f.w>=2 && f.w<2.8 && mood.z<.5;
    float amount=0;
    float delta=clamp(resolution.y/841.,.958,2.7);
    [unroll] for(int j=0;j<4;++j) {
        float2 offset=float2(j==1?1:j==3?-1:0,j==0?1:j==2?-1:0);
        float4 g=features.SampleLevel(nearestClamp,uv+offset*delta*resolution.zw,0);
        if(g.w>=1.9 && f.z-g.z>max(.036,.012*g.z))
            amount+=g.w<2.8 && mood.z>.5?1.26:.715;
        if(portrait) {
            float dv=(g.z-f.z)/max(.86,f.z);
            amount+=smoothstep(.006,.023,dv)*(f.w==2.125 && g.w==2.125?.102:.529);
            if(f.w==2.25 && g.w==2.125) amount+=.169;
        }
    }
    float3 ink=lerp(float3(.047,.021,.028),float3(.011,.026,.041),mood.z);
    if(portrait) ink=lerp(float3(.024,.012,.021),float3(.148,.051,.011),f.w>=2.12);
    return lerp(current,ink,saturate(amount)*(portrait?.87:.806));
}
float4 temporalPS(Screen i):SV_Target {
    float2 uv=i.uv;
    float4 f=features.Load(int3(i.p.xy,0));
    float3 origin=scene.Load(int3(i.p.xy,0)).rgb;
    float2 previous=uv-f.xy;
    if(lens.z<.5 || any(abs(previous-.5)>=.5)) return float4(origin,f.z);
    // Clip history to the live neighbourhood in an approximate perceptual
    // space so one HDR glint cannot dominate a soft edge for several frames.
    float3 center=sqrt(max(0,origin));
    float3 low=center,high=center,mean=0,square=0;
    [unroll] for(int y=-1;y<=1;++y) [unroll] for(int x=-1;x<=1;++x) {
        float3 v=sqrt(max(0,fetchScene(uv+float2(x,y)*resolution.zw)));
        low=min(low,v);
        high=max(high,v);
        mean+=v;
        square+=v*v;
    }
    mean/=9;
    float3 sigma=sqrt(abs(square/9-mean*mean));
    float motion=length(f.xy*resolution.xy);
    float4 old=history.SampleLevel(linearClamp,previous,0);
    float depthLimit=max(.026,abs(f.z)*.027);
    float valid=1-smoothstep(depthLimit,depthLimit*3.2,abs(old.a-f.z));
    float moving=saturate((motion-.75)*.19);
    float3 spread=(high-low)*.061+.009;
    float3 range=sigma*lerp(2.26,1.533,moving);
    float3 historyColor=clamp(sqrt(max(0,old.rgb)),max(low,mean-range)-spread,min(high,mean+range)+spread);
    float difference=abs(luma(historyColor)-luma(center));
    float actor=step(1.7,f.w);
    float feedback=lerp(.884,.69,moving)-actor*(.052+.224*moving);
    float reactive=smoothstep(.219,.684,difference)*(mood.z>.5?.73:.51);
    float3 result=lerp(center,historyColor,feedback*lerp(.44,1,valid)*(1-reactive));
    return float4(result*result,f.z);
}
float3 lightFilter(float3 color) {
    float energy=max(color.r,max(color.g,color.b));
    float glow=smoothstep(.86,1.76,energy);
    return min(7,color)*glow;
}
float3 brightPS(Screen i):SV_Target {
    float2 p=resolution.zw;
    float3 col=lightFilter(fetchScene(i.uv+p*float2(-1,-1)))+lightFilter(fetchScene(i.uv+p*float2(-1,1)));
    col+=lightFilter(fetchScene(i.uv+p*float2(1,-1)))+lightFilter(fetchScene(i.uv+p*float2(1,1)));
    return col*.25;
}
float3 downPS(Screen i):SV_Target {
    uint w,h; scene.GetDimensions(w,h);
    float2 p=1.46/float2(w,h);
    float3 col=fetchScene(i.uv)*4;
    col+=fetchScene(i.uv+p)+fetchScene(i.uv-p)+fetchScene(i.uv+p*float2(-1,1))+fetchScene(i.uv+p*float2(1,-1));
    return col*.125;
}
float3 softPS(Screen i):SV_Target {
    float2 p=resolution.zw*3.4;
    float3 col=0;
    [unroll] for(int k=0;k<8;++k) {
        float angle=6.283*k/8;
        col+=fetchScene(i.uv+float2(cos(angle),sin(angle))*p);
    }
    return col*.125;
}
float3 spreadGlow(Texture2D<float3> map,float2 uv,float size) {
    float2 r=resolution.zw*size;
    return (map.SampleLevel(linearClamp,uv+r,0)+map.SampleLevel(linearClamp,uv-r,0)
        +map.SampleLevel(linearClamp,uv+float2(-r.x,r.y),0)+map.SampleLevel(linearClamp,uv+float2(r.x,-r.y),0))*.25;
}
float3 finish(float3 x) {
    x=max(0,x);
    float3 y=min(x,.61)+.39*(1-exp(-max(x-.61,0)/.53));
    return saturate(1.055*pow(y,1/2.4)-.055);
}
float4 gradePS(Screen i):SV_Target {
    float2 uv=i.uv;
    float4 pixel=scene.SampleLevel(linearClamp,uv,0);
    float3 rgb=pixel.rgb;
    float d=pixel.a;
    float2 coord=uv-.5;
    float r2=dot(coord,coord);
    float material=features.SampleLevel(nearestClamp,uv,0).w;
    float player=(material>=2 && material<2.8);
    if(mood.z<.5) {
        float focal=length(focus.xyz-eye.xyz);
        float coc=smoothstep(1.35,7,d-focal)*lerp(.91,.557,lens.w);
        if(material==1.375) coc*=.116;
        if(d>178) coc*=.69;
        if(d>420) coc=lerp(.56,.27,lens.w);
        float2 v=resolution.zw*lerp(6.7,3.8,lens.w);
        float3 blur=defocused.SampleLevel(linearClamp,uv,0);
        blur+=defocused.SampleLevel(linearClamp,uv+v,0)+defocused.SampleLevel(linearClamp,uv-v,0);
        blur+=defocused.SampleLevel(linearClamp,uv+float2(-v.x,v.y),0)+defocused.SampleLevel(linearClamp,uv+float2(v.x,-v.y),0);
        rgb=lerp(rgb,blur*.2,coc);
        if(player) {
            float2 dxy=resolution.zw;
            float3 avg=(fetchScene(uv+dxy)+fetchScene(uv-dxy)+fetchScene(uv+dxy*float2(1,-1))+fetchScene(uv+dxy*float2(-1,1)))*.25;
            rgb+=clamp((rgb-avg)*.246,-.052,.052);
        }
    } else {
        float2 dxy=resolution.zw;
        float3 average=(fetchScene(uv+dxy)+fetchScene(uv-dxy)+fetchScene(uv+dxy*float2(1,-1))+fetchScene(uv+dxy*float2(-1,1)))*.25;
        rgb+=clamp((rgb-average)*.16,-.042,.042);
    }
    float3 glow=spreadGlow(narrow,uv,2.34)*.084+spreadGlow(medium,uv,6.31)*.156+spreadGlow(wide,uv,13.21)*.226;
    float retainContrast=1-mood.z*(.762*player+.195*(material>=2.8));
    rgb+=glow*lerp(.684,1,mood.z)*retainContrast;
    float lum=luma(rgb);
    float3 shadows=lerp(float3(.82,.975,1.06),float3(.94,.78,.97),mood.y);
    rgb*=lerp(shadows,float3(1.055,1.018,.96),smoothstep(.046,.64,lum));
    rgb=lerp(lum.xxx,rgb,1.096-.102*player*(1-mood.z));
    rgb*=1-smoothstep(.014,.54,r2)*lerp(.265,.19,mood.z);
    float3 graded=finish(rgb);
    graded=lerp(graded,graded*graded*(3-2*graded),lerp(.26,.143,mood.z));
    graded+=float3(.016,.017,.024)*(1-smoothstep(0,.35,lum));
    float grain=hash(i.p.xy+floor(fmod(eye.w,11)*19))-.5;
    return float4(saturate(graded+grain*.009),1);
}
