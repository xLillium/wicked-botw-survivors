#include "Light.hlsli"
struct Screen { float4 p:SV_Position; float2 uv:TEXCOORD; };
Screen farVS(uint id:SV_VertexID) {
    Screen o;
    o.uv=float2((id<<1)&2,id&2);
    o.p=float4(o.uv*float2(2,-2)+float2(-1,1),1,1);
    return o;
}
float cloud(float3 p,float h) {
    // Billows form in a shallow slab, with eroded edges at two finer scales.
    // The bottom fades quickly to suggest the flat base of cumulus.
    float3 q=p*float3(.0088,.0119,.0088)+float3(.673,.41,.298);
    q.xz+=wind.xy*eye.w*.0034;
    float2 field=vapor.SampleLevel(linearWrap,q*.63,0);
    float2 edge=vapor.SampleLevel(linearWrap,q.zxy*1.41+.36,0);
    float small=vapor.SampleLevel(linearWrap,q.yzx*3.13+.14,0).y;
    float loft=smoothstep(.39,1,h);
    float floorMask=1-smoothstep(.043,.19,h);
    float limit=.602+loft*.246+floorMask*.33;
    float coverage=field.x*.485+field.y*.272+edge.y*.171+small*.072;
    return saturate((coverage-limit)*15.9);
}
float3 atmosphere(float3 V) {
    float3 L=normalize(sun.xyz);
    float lv=dot(V,L);
    float e=saturate(V.y);
    float dusk=smoothstep(.08,.85,mood.x);
    float3 zenith=lerp(float3(.019,.198,.414),float3(.065,.106,.267),dusk);
    float3 mid=lerp(float3(.063,.452,.659),float3(.542,.153,.286),dusk);
    float3 low=lerp(float3(1.04,.859,.47),float3(1.54,.497,.13),dusk);
    float3 color=lerp(low,mid,smoothstep(.048,.205,e));
    color=lerp(color,zenith,smoothstep(.16,.343,e));
    float glow=exp((lv-1)*17);
    float halo=exp((lv-1)*89);
    float3 sunlight=lerp(float3(1,.795,.43),float3(1.41,.532,.16),dusk);
    color+=sunlight*(glow*.113+halo*.43);
    color+=float3(1.5,.713,.39)*exp((lv-1)*592);
    float3 disc=float3(5,3.8,2.4)*smoothstep(.99934,.99942,lv);
    if(e<.022) return color+disc;
    float haze=1-smoothstep(.042,.181,e);
    // March through the cloud layer toward the observer's horizon. Two
    // optical-depth probes toward the sun tint the lower and upper lobes.
    const float base=21,span=12;
    float trans=1;
    float3 volume=0;
    float3 shade=lerp(float3(.246,.415,.586),float3(.234,.119,.265),dusk);
    float3 day=lerp(float3(1.197,1.14,1.005),float3(1.492,.698,.383),dusk);
    int steps=mood.w==2?44:23;
    float ds=span/(e*steps);
    [loop] for(int k=0;k<steps && trans>.01;++k) {
        float h=(k+.5+.72*(hash(floor(V.xy*2417))-.5))/steps;
        float3 p=eye.xyz+V*((base+span*h-eye.y)/e);
        float a=cloud(p,h);
        [branch] if(a>0) {
            float block=cloud(p+L*2.7,h+L.y*2.7/span);
            block+=cloud(p+L*7.9,h+L.y*7.9/span)*.63;
            block+=cloud(p+L*16.1,h+L.y*16.1/span)*.33;
            float nl=saturate(.29+h*.787-block*.43+(1-a)*.153);
            float light=smoothstep(.29,.64,nl)*.558+.442*nl;
            float3 c=lerp(shade,day,light);
            float rim=smoothstep(.32,.888,1-block*.69)*smoothstep(.17,.58,h+.21*(1-a));
            c+=sunlight*(.207+glow*.392)*rim;
            c+=float3(1.72,.947,.388)*rim*pow(1-a,4)*glow;
            c+=sunlight*halo*(.22+.78*light);
            float absorbed=(1-exp(-a*ds*.147));
            volume+=c*absorbed*trans;
            trans*=1-absorbed;
        }
    }
    float3 sky=lerp(color*trans+volume,color,haze*.98);
    float2 uv=float2(atan2(V.x,-V.z)*1.114,V.y*1.04);
    uv.y+=.012*sin(uv.x*16+eye.w*.04)+.051*sin(uv.x*3);
    uv.x+=eye.w*.0031;
    float2 vapour=brush.SampleLevel(linearWrap,uv*float2(.73,3.17),0).rg;
    float cirrus=smoothstep(.431,.687,dot(vapour,float2(.78,.22)));
    sky=lerp(sky,day,cirrus*.119*trans*(1-haze));
    return sky+disc*(.07+.93*trans);
}
float4 cloudPS(Screen i):SV_Target { return float4(atmosphere(ray(i.uv)),1); }
Texture2D cloudLayer:register(t7);
Surface skyPS(Screen i) {
    float3 rgb=cloudLayer.SampleLevel(linearClamp,i.uv,0).rgb;
    float3 V=ray(i.uv);
    float2 motion=i.uv-project(mul(float4(eye.xyz+V*300,1),prev));
    return paint(rgb,450,0,motion);
}
// Integrate light through wind-blown haze along the camera ray, stopping at
// the first solid surface. Shadow visibility carves shafts under tree cover
// and casts the player's silhouette into the near mist.
Texture2D<float4> geometry:register(t1);
float4 shaftPS(Screen i):SV_Target {
    float2 uv=i.uv;
    float d=geometry.SampleLevel(nearestClamp,uv,0).z;
    float3 V=ray(uv),L=normalize(sun.xyz);
    float forward=max(.11,dot(V,normalize(focus.xyz-eye.xyz)));
    float extent=min(44,max(0,d)/forward);
    const float invPi=.3183099;
    float offset=frac(52.982*(frac(.06711*i.p.x+.00584*i.p.y))+.61803*fmod(lens.z,8));
    int n=mood.w==2?28:mood.w==1?16:9;
    float stepSize=extent/n;
    float scattering=0,tau=0;
    float3 start=eye.xyz+V*(offset*stepSize);
    float3 march=V*stepSize;
    float3 c0=shadowCoord(start,0),c1=shadowCoord(start,1);
    float3 dc0=shadowCoord(start+march,0)-c0,dc1=shadowCoord(start+march,1)-c1;
    [loop] for(int k=0;k<n;++k) {
        float3 p=start+march*k;
        float3 a=c0+dc0*k,b=c1+dc1*k;
        float t=stepSize*(k+offset);
        float3 q=p*.029+float3(-wind.x*.009,.002,-wind.y*.009)*eye.w;
        float2 flow=vapor.SampleLevel(linearWrap,q,0);
        float height=exp2(-max(0,p.y-.65)*.326);
        float density=(.006+height*.015)*(.38+flow.x*.83+flow.y*.26);
        density*=.42+.58*smoothstep(.22,.62,flow.x)*height;
        float sunlit=1;
        if(all(abs(a.xy-.5)<.484)) sunlit=nearShadow.SampleCmpLevelZero(cmp,a.xy,a.z-.000021);
        else if(all(abs(b.xy-.5)<.49)) sunlit=farShadow.SampleCmpLevelZero(cmp,b.xy,b.z-.000054);
        float gate=1-smoothstep(18,44,t);
        float st=density*stepSize*gate;
        tau+=st;
        scattering+=sunlit*st*exp2(-tau*1.443);
    }
    // Output optical depth and scattering separately for bilateral resolve.
    return float4(tau,scattering,d,0);
}
