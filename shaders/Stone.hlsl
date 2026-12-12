#include "Light.hlsli"
#include "Spill.hlsli"
struct Stone {
    float3 pos:POSITION;
    float3 n:NORMAL;
    float4 color:COLOR;
    uint mat:META;
    float2 uv:TEXCOORD;
};
struct Stratum {
    float4 pos:SV_Position;
    float3 p:WORLD;
    float3 n:NORMAL;
    float3 albedo:COLOR;
    float2 uv:TEXCOORD;
    float4 previous:PREVIOUS;
    float3 rest:LOCAL;
    nointerpolation uint mat:META;
};
float3 sway(Stone i,float time) {
    float3 p=i.pos;
    if(i.mat==13 || i.mat==20 || i.mat==15 || i.mat==18) p.y*=.61;
    if(i.mat==18) {
        float t=i.uv.x;
        float a=t*7.61+time*3.804+i.pos.z*1.721;
        p.z+=wind.z*t*(.453*sin(a)+.21*cos(a*1.73));
        p.y+=wind.z*t*(.16*cos(a-i.uv.y*.563)+.074*sin(a*2.36));
    }
    if(i.mat==10 || i.mat==12 || i.mat==11) {
        float2 h=p.xz*float2(.33,.56)+time*wind.xy*1.65;
        float wave=sin(h.x+sin(h.y))*.58+.35*sin(h.y*1.63+h.x*2.7)+.21*cos(h.x*3.1-h.y*.7);
        float flex=i.mat==10?i.uv.x:i.uv.y*.075;
        p.xz+=wind.xy*(wave+.42)*flex*wind.z;
        p.y+=wave*.26*flex*wind.z;
    }
    return p;
}
float4 stoneDepthVS(Stone v):SV_Position { return mul(float4(sway(v,eye.w),1),light[passIndex]); }
Stratum stoneVS(Stone v) {
    Stratum o;
    o.p=sway(v,eye.w);
    o.pos=mul(float4(o.p,1),vp);
    o.previous=mul(float4(sway(v,eye.w-focus.w),1),prev);
    o.rest=v.pos;
    o.n=v.n;
    o.albedo=linearize(v.color.bgr);
    o.uv=v.uv;
    o.mat=v.mat;
    return o;
}
float3 earth(float3 p,float2 info,float4 a,float4 b,float4 c) {
    float road=smoothstep(.57,1.56,info.x+(a.y-.5)*.84+(b.z-.5)*.45);
    float d=length(p.xz);
    float g=saturate(info.y*.61+.46*a.x+.27*b.x-.13);
    float3 green=lerp(float3(.061,.144,.078),float3(.24,.34,.075),smoothstep(.07,.69,g));
    green=lerp(green,float3(.45,.44,.114),smoothstep(.52,.96,g));
    green=lerp(green,float3(.11,.24,.137),smoothstep(.45,.8,a.r)*smoothstep(.35,.8,b.g));
    float3 dust=lerp(float3(.176,.099,.048),float3(.584,.387,.157),smoothstep(.162,.836,a.b*.534+b.r*.544));
    float patch=smoothstep(.561,.643,a.r*.62+b.b*.49+c.g*.21);
    dust*=.868+.155*patch+.183*c.r;
    float ribbon=(1-smoothstep(.041,.15,abs(info.x-.31-.26*b.x)))*.624;
    dust=lerp(dust,dust*float3(.693,.767,.72),ribbon);
    green=lerp(green,green*float3(1.69,.889,.735),mood.x*mood.z);
    float3 base=lerp(dust,green,road);
    base*=.69+.38*b.b+.24*c.x+.1*c.z;
    base*=lerp(.71,1,smoothstep(5.9,7,d));
    base*=1-.14*smoothstep(.62,.95,c.w);
    return base;
}
float3 terrainColor(Stratum i,float3 n,float3 view,float depth,float lightAmount) {
    float3 p=i.p;
    float2 uv=p.xz+p.y*float2(.38,.47);
    float2 xy=float2(p.x+p.z*.55,p.y+p.z*.36);
    float4 a=brush.Sample(linearWrap,uv*.035);
    float4 b=brush.Sample(linearWrap,uv*.221+float2(.51,.68)*a.r*.053);
    float4 c=brush.Sample(linearWrap,(uv+xy*.06)*.83);
    float3 base=i.albedo;
    uint m=i.mat;
    float skyScatter=0,highlight=0;
    if(m==0) base=earth(p,i.uv,a,b,c);
    else if(m<=3 || m==21) {
        float4 grain=brush.Sample(linearWrap,xy*.5+uv*.061);
        float edge=smoothstep(.65,.78,b.r+.2*grain.y);
        float dirt=smoothstep(.51,.82,a.g*.4+b.x*.56+c.b*.24);
        float value=.689+.242*b.g+.24*grain.y+.188*c.z;
        float fleck=smoothstep(.53,.69,c.g*.634+grain.b*.411);
        float strata=grain.g*.472+c.x*.291+b.x*.291;
        base*=value*(.912+.143*fleck+.117*smoothstep(.266,.713,strata));
        base=lerp(base,base*float3(.732,.882,.92),1-smoothstep(.37,.58,strata));
        if(m==21) base=lerp(base,base*float3(1.22,1.14,.91),smoothstep(.4,.72,strata));
        base=lerp(base,base*float3(.76,.67,.61),dirt*.73);
        base=lerp(base,base*float3(.68,.75,.49),edge*lerp(.82,.24,m==2));
        if(m==1) {
            float old=smoothstep(3,6.6,length(p.xz));
            float moss=saturate((b.x+b.y*.31+a.z*.43-.8)*3.9);
            base=lerp(base,float3(.114,.193,.083),moss*old*.83);
            float pore=smoothstep(.606,.648,grain.z*.77+b.b*.284);
            base*=1-.138*pore;
            base=lerp(base,base*float3(.63,.759,.47),smoothstep(.566,.642,c.x*.35+a.g*.29+b.g*.416)*.52);
        }
        if(m==2) highlight=.14;
    }
    if(m==4 || m==9) {
        float grain=brush.Sample(linearWrap,xy*float2(.63,.078)+.11*a.g).y;
        base*=.66+.78*grain;
    }
    if(m==5 || m==6 || m==7 || m==23) {
        base*=.84+c.x*.24;
        highlight=m==7?.54:m==5?.1:.25;
    }
    if(m==8 || m==10 || m==11 || m==12) {
        float4 foliage=brush.Sample(linearWrap,xy*.08+uv*.15);
        base*=.76+.18*b.y+.33*foliage.x+.17*foliage.z;
        skyScatter=.17;
    }
    if(m==10 || m==8) {
        float2 local=i.rest.xz+float2(-.37,.79)*i.rest.y;
        float2 pattern=brush.Sample(linearWrap,local*float2(.151,.236)).gb;
        float tips=pattern.x*.41+pattern.y*.33+a.g*.287;
        float leaf=smoothstep(.394,.48,tips)+.42*smoothstep(.571,.671,tips);
        float shade=saturate(i.uv.y*.73+.236*n.y+.54*(tips-.38));
        float3 deep=float3(.567,.716,.861),lime=float3(1.365,1.265,.713);
        base*=lerp(deep,lime,shade)*(.681+.347*leaf);
        n=normalize(n+float3(pattern.x-.5,.49*(tips-.364),pattern.y-.5)*1.69);
        if(mood.z>.5) base=lerp(base,base*float3(1.328,.841,.663),mood.x*.621);
    }
    float3 L=normalize(sun.xyz);
    float nl=dot(n,L);
    float3 sunColor=sunTint.rgb;
    float soft=smoothstep(-.17,.23,nl)*(.38+.62*saturate(nl));
    if(m==11 || m==12) soft=.58+.42*abs(nl);
    float3 hemi=lerp(groundTint.rgb,sky.rgb,saturate(.48+.52*n.y));
    if(m==10) soft=(.312+.447*soft+.177*saturate(n.y))*(.674+.269*i.uv.y);
    float3 lit=hemi*.611+float3(.042,.041,.036)+sunColor*soft*lightAmount;
    float3 result=base*lit;
    if(m==10 || m==11 || m==12) {
        float trans=pow(saturate(-dot(L,view)),3);
        result+=sunColor*base*lightAmount*(trans*.47+skyScatter);
    }
    if(highlight>0) {
        float spec=pow(saturate(dot(n,normalize(view+L))),32);
        result+=sunColor*lightAmount*(spec*.58+step(.42,spec)*.45)*highlight;
    }
    if(m==16 || m==17 || m==20 || m==15) {
        float k=m==16?2.16:m==20?3.5:2.62;
        result=base*k;
    }
    if(m!=16 && m!=17 && m!=20 && m!=15) {
        float3 night=float3(.024,.012,.046)+result*float3(.24,.34,.61);
        night+=float3(.02,.015,.066)*a.y;
        result=lerp(result,night,mood.y);
        result+=bounceLight(p,n)*(.112+.821*base);
    }
    return result;
}
float3 summit(Stratum i,float3 N,float3 V,float3 L) {
    float3 p=i.p;
    float2 footprint=float2(p.x+p.z*.8,p.y+p.z*.33);
    float4 grain=brush.Sample(linearWrap,footprint*.046);
    float4 snowField=brush.Sample(linearWrap,footprint*.138);
    float snowline=36+(grain.y-.5)*15+(snowField.z-.5)*7-N.y*7;
    float ice=smoothstep(snowline,snowline+2,p.y);
    float warmed=smoothstep(.03,.25,dot(N,normalize(float3(-.72,.42,-.19))));
    float3 dayRock=lerp(float3(.063,.147,.259),float3(.243,.363,.421),warmed);
    float3 duskRock=lerp(float3(.14,.08,.23),float3(.34,.213,.32),warmed);
    float3 stone=lerp(dayRock,duskRock,mood.x)*(.68+i.albedo.b*.8+.287*grain.b);
    float3 frost=lerp(float3(.359,.568,.791),float3(.589,.349,.482),mood.x);
    float3 snow=lerp(frost,float3(1.115,1.044,.871)*sunTint.rgb,warmed*.92+.08);
    float3 pigment=lerp(stone,snow,ice*(.82+.181*snowField.r));
    float haze=pow(saturate(-dot(V,L)),9);
    float3 veil=lerp(float3(.259,.536,.761),float3(.627,.322,.413),mood.x);
    veil+=sunTint.rgb*(.296*haze);
    float far=1-smoothstep(13,62,p.y);
    return lerp(pigment,veil,.19+.556*far+.086*haze);
}
Surface stonePS(Stratum i) {
    float3 p=i.p,N=normalize(i.n),V=normalize(eye.xyz-p),L=normalize(sun.xyz);
    float depth=1/i.pos.w;
    float3 rgb;
    uint m=i.mat;
    if(m==10) {
        float2 uv=i.rest.xz+float2(-.37,.79)*i.rest.y;
        float2 leafy=brush.Sample(linearWrap,uv*float2(.151,.236)).gb;
        float outside=saturate(dot(N,V));
        float hole=dot(leafy,float2(.584,.416));
        if(depth<32) clip(hole-.217+.126*outside);
    }
    if(m==3 || m==21) {
        float3 facet=normalize(cross(ddy(p),ddx(p)));
        if(dot(facet,N)<0) facet=-facet;
        N=normalize(lerp(N,facet,.774));
    }
    if(m==24) {
        rgb=summit(i,N,V,L);
    } else if(m==18) {
        float motion=.84+.26*sin(i.uv.x*7.61+eye.w*3.804+p.z*1.721);
        rgb=air(i.albedo*motion*1.17,p,.39);
    } else if(m==13 || m==20) {
        float nl=dot(N,L);
        float3 col=i.albedo*(.48*sky.rgb+sunTint.rgb*(.18+.65*smoothstep(.1,.45,nl)));
        if(m==20) col=i.albedo*3.6;
        rgb=air(col,p,.64);
    } else {
        float shade=visibility(p,N)*sunBreak(p.xz);
        rgb=terrainColor(i,N,V,depth,shade);
        rgb=air(rgb,p);
    }
    float2 motion=i.pos.xy*resolution.zw-project(i.previous);
    return paint(rgb,depth,1,motion);
}
Texture2D<float4> backdrop:register(t0);
Texture2D<float4> beneath:register(t1);
Surface canopyPS(Stratum i) {
    Surface tree=stonePS(i);
    float3 p=i.p;
    float2 uv=i.pos.xy*resolution.zw;
    int3 texel=int3(i.pos.xy,0);
    float4 f=beneath.Load(texel);
    float3 source=backdrop.Load(texel).rgb;
    // Keep the hero and the danger zone immediately around the hero
    // legible. The tree opens as a whole as its trunk comes into view.
    float3 a=hero.xyz+float3(0,1.02,0);
    float3 dir=normalize(eye.xyz-a);
    float front=dot(dir,p-a);
    float distance=length(p-a-dir*front);
    float opacity=1;
    if(i.mat==10 || i.mat==9) {
        float fringe=smoothstep(.331,.526,abs(uv.x-.5));
        float crown=smoothstep(-3.336,-.027,data0.z-hero.z)*smoothstep(.877,1.97,p.y-hero.y);
        float nearEye=smoothstep(.566,.84,uv.y)*smoothstep(.85,2.38,p.y-hero.y);
        float open=max(crown*(1-.867*fringe),nearEye);
        opacity=1-smoothstep(.084,.996,open);
    }
    float cut=(1-smoothstep(.681,2.17,distance))*smoothstep(-.216,.32,front);
    opacity*=1-.953*cut;
    if(f.w>=2) opacity=min(opacity,f.w<2.8?.052:.272);
    if(opacity<.012) discard;
    tree.color.rgb=lerp(source,tree.color.rgb,opacity);
    if(opacity<.49) tree.info=f;
    return tree;
}
