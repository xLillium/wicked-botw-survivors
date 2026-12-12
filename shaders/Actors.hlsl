#include "Light.hlsli"
#include "Spill.hlsli"
struct Instance { float4 origin,turn,impact,before,prior; };
struct Bone { float4 r0,r1,r2; };
Texture2D atlas:register(t0);
StructuredBuffer<Instance> actors:register(t1);
StructuredBuffer<Bone> palette:register(t2);
StructuredBuffer<Bone> oldPalette:register(t11);
struct Vertex {
    float3 p:POSITION;
    float3 n:NORMAL;
    float2 uv:TEXCOORD;
    float4 c:COLOR;
    uint4 meta:META;
    uint4 bones:BLENDINDICES;
    float4 weight:BLENDWEIGHT;
    uint id:SV_InstanceID;
};
struct Interpolants {
    float4 clip:SV_Position;
    float3 world:WORLD;
    float3 n:NORMAL;
    float2 uv:TEXCOORD;
    float3 base:COLOR;
    nointerpolation uint4 meta:META;
    nointerpolation float4 values:VALUES;
    nointerpolation float id:ID;
    float4 previous:PREVIOUS;
    float3 rest:LOCAL;
    nointerpolation float pigment:PIGMENT;
};
float3 turn(float3 p,float2 sc) { return float3(dot(p.xz,sc.yx),p.y,p.z*sc.y-p.x*sc.x); }
void skin(Vertex v,Instance actor,out float3 pos,out float3 normal) {
    pos=0; normal=0;
    [unroll] for(int i=0;i<4;i++) {
        if(i>0 && v.weight[i]<=0) break;
        Bone b=palette[uint(actor.turn.z)+v.bones[i]];
        pos+=float3(dot(b.r0,float4(v.p,1)),dot(b.r1,float4(v.p,1)),dot(b.r2,float4(v.p,1)))*v.weight[i];
        normal+=float3(dot(b.r0.xyz,v.n),dot(b.r1.xyz,v.n),dot(b.r2.xyz,v.n))*v.weight[i];
    }
    pos=turn(pos,actor.turn.xy);
    normal=turn(normal,actor.turn.xy);
}
float4 actorDepthVS(Vertex v):SV_Position {
    Instance a=actors[start+v.id];
    float3 p,n;
    skin(v,a,p,n);
    return mul(float4(a.origin.xyz+p*a.origin.w,1),light[passIndex]);
}
Interpolants actorVS(Vertex v) {
    Instance a=actors[start+v.id];
    Interpolants o;
    float3 p,n;
    skin(v,a,p,n);
    o.world=a.origin.xyz+p*a.origin.w;
    o.clip=mul(float4(o.world,1),vp);
    float3 last=0;
    [unroll] for(int i=0;i<4;i++) {
        if(i>0 && v.weight[i]<=0) break;
        Bone b=oldPalette[uint(a.prior.z)+v.bones[i]];
        last+=float3(dot(b.r0,float4(v.p,1)),dot(b.r1,float4(v.p,1)),dot(b.r2,float4(v.p,1)))*v.weight[i];
    }
    o.previous=mul(float4(a.before.xyz+turn(last,a.prior.xy)*a.before.w,1),prev);
    o.pigment=a.prior.w;
    o.n=n;
    o.base=linearize(v.c.rgb);
    o.uv=v.uv;
    o.rest=v.p;
    o.meta=v.meta;
    o.values=a.impact;
    o.id=a.turn.w;
    return o;
}
float3 tile(uint index,float2 uv) {
    float2 ddx0=ddx(uv)*.25,ddy0=ddy(uv)*.25;
    uint i=index-1;
    // Respect long, narrow painted details on the iris, cloth and relic.
    // Keep the filtering footprint inside its tile at minification.
    float2 inset=clamp(.004+1.23*max(abs(ddx0),abs(ddy0)),.004,.187);
    float2 st=clamp(frac(uv),inset,1-inset);
    return atlas.SampleGrad(detailClamp,(float2(i%4,i/4)+st)*.25,ddx0,ddy0).rgb;
}
// The same three pigment ranges per family as the supplied art. The
// fractional part of the seeded clan selects the individual's skin tone.
float3 inkColor(uint c) {
    return linearize(float3((c>>16)&255,(c>>8)&255,c&255)/255);
}
float3 pigment(float kind,float n,float elite) {
    static const uint colors[]={
        0x087d9f,0x149cb3, 0x28a796,0x3fbab4, 0x175c99,0x1b79b2, 0xf09a24,
        0xae4934,0xd66a48, 0x425878,0x597c92, 0x985e37,0xb38754, 0xe69424,
        0x372950,0x574576, 0x43344b,0x4c4460, 0x383052,0x554080, 0x9240eb,
        0x346449,0x537248, 0x366351,0x47806e, 0x52613b,0x707444, 0x2ca388,
    };
    uint first=(uint(kind)-1)*7;
    uint k=first+2*uint(n);
    return elite>0?inkColor(colors[first+6]):lerp(inkColor(colors[k]),inkColor(colors[k+1]),frac(n));
}
Texture2D<float4> backdrop:register(t8);
Surface gelPS(Interpolants i) {
    if(i.meta.x!=8) discard;
    float3 N=normalize(i.n),V=normalize(eye.xyz-i.world),L=normalize(sun.xyz);
    float nv=saturate(dot(N,V));
    float nd=saturate(dot(N,L));
    float3 H=normalize(V+L);
    float top=smoothstep(.441,1.235,i.rest.y);
    float edge=pow(1-nv,1.48);
    float bend=.157*(.49+.51*nv);
    float2 uv=project(mul(float4(i.world-N*bend,1),vp));
    float3 interior=backdrop.SampleLevel(linearClamp,uv,0).rgb;
    float3 hue=pigment(1,i.pigment,i.values.z);
    float sunlit=visibility(i.world,N)*sunBreak(i.world.xz);
    float3 shade=lerp(float3(.29,.486,.72),float3(1.02,1.23,1.052),top);
    float3 col=hue*shade*(.57+.56*sunlit+.39*nd);
    col+=lerp(float3(.011,.033,.074),float3(.039,.24,.221),top);
    float3 glaze=lerp(float3(.085,.729,.88),float3(1.46,.642,.032),step(.5,i.values.z));
    float opacity=saturate(.616+.158*(1-top)+edge*.374);
    float3 rgb=lerp(interior*float3(.53,.821,.86),col,opacity);
    float sparkle=dot(N,H);
    float stroke=smoothstep(.912,.981,sparkle);
    float caustic=smoothstep(.52,.92,N.y-.31*N.x);
    float lower=1-smoothstep(.018,.064,abs(nv-.214+.07*N.x));
    rgb+=glaze*(.571*edge+.211*caustic+.234*lower);
    rgb+=float3(.36,.51,.529)*stroke*sunlit+.597*step(.987,sparkle);
    rgb=lerp(rgb,rgb*float3(.169,.171,.352)+float3(.023,.017,.041)+
        float3(1,.058,.081)*smoothstep(.096,.894,nd)*edge+.19*stroke,mood.y);
    float3 stasis=lerp(float3(.138,.447,.64),float3(.633,.247,.043),step(1.5,i.values.y));
    rgb=lerp(rgb,stasis*(.737+.416*top)+rgb*.42,saturate(i.values.y)*.795);
    float flash=pow(i.values.x,2.88)*(1-.56*wind.w);
    rgb=lerp(rgb,rgb*.79+float3(.599,.517,.273)*(.69+.31*nd),flash);
    rgb+=bounceLight(i.world,N)*(.084+.156*edge);
    return paint(rgb,1/i.clip.w,3,i.clip.xy*resolution.zw-project(i.previous));
}
Surface actorPS(Interpolants i) {
    if(i.meta.x==8) discard;
    float3 N=normalize(i.n),V=normalize(eye.xyz-i.world),L=normalize(sun.xyz);
    float3 H=normalize(V+L);
    float nl=dot(N,L),nv=saturate(dot(N,V));
    uint mat=i.meta.x;
    float3 base=i.base;
    if(i.meta.y) base*=tile(i.meta.y,i.uv);
    if(i.id>=1 && i.id<=4 && mat==10) base=pigment(i.id,i.pigment,i.values.z);
    float shine=i.meta.z/32.;
    bool player=i.id<.5;
    float ao=visibility(i.world,N);
    float shade=smoothstep(.04,.13,nl)*ao;
    float3 fill=lerp(groundTint.rgb,sky.rgb,saturate(N.y*.62+.48));
    float spec=pow(saturate(dot(N,H)),24);
    float rim=pow(1-nv,3.8)*saturate(dot(N,float3(.7,.5,-.35))+.4);
    float3 lit=fill*.82+sunTint.rgb*(shade*(.53+.22*saturate(nl))+.17);
    float3 rgb=base*lit;
    float category=player?2:3;
    if(player) {
        float3 keyLight=normalize(lerp(float3(-.69,.67,.47),L,mood.z*.65));
        float faceLight=dot(N,keyLight);
        float key=smoothstep(-.1,-.04,faceLight)*lerp(1,ao,.29*mood.z);
        float3 tint=lerp(float3(1,.96,.93),sunTint.rgb,.45);
        rgb=base*(lerp(float3(.51,.55,.72),tint*1.14,key)+.14*saturate(N.y));
        // Skin and hair have their own cel ramps. Vertex paint already
        // supplies the fringe and cheek shadows on the face.
        float3 local=i.rest;
        float3 sunEdge=lerp(float3(1.47,.86,.27),float3(1.68,.64,.19),mood.x);
        float highlight=pow(1-nv,2.4)*smoothstep(-.36,.41,nl);
        float fine=saturate(1-nv);
        if(mat==1) {
            category=2.125;
            float plane=faceLight+.105*N.y+.247;
            float w=clamp(fwidth(plane)*.91,.013,.081);
            float s=smoothstep(-w,w,plane);
            float3 pale=float3(1.044,1.003,1.08);
            float3 rosy=float3(.778,.49,.487);
            float neck=(1-smoothstep(1.465,1.509,local.y))*smoothstep(1.39,1.437,local.y);
            float scatter=exp2(-164*(plane+.039)*(plane+.039));
            rgb=base*lerp(lerp(rosy,float3(1,.671,.522),.71*scatter),pale,s);
            rgb*=1-float3(.023,.077,.089)*scatter*s;
            rgb*=1-neck*float3(.136,.295,.33);
            rgb+=float3(.044,.014,.006)*fine;
            rgb+=sunEdge*highlight*.38;
        } else if(mat==2) {
            category=2.25;
            float3 hairLight=normalize(float3(-.72,.79,.38));
            float keyDot=dot(N,hairLight);
            float band=smoothstep(-.05,.045,keyDot);
            float top=smoothstep(1.591,1.745,local.y);
            // Anisotropic flecks are anchored to the bind pose. The broad
            // band follows the reflected view as the lens orbits.
            float2 brushUV=float2(local.x+.21*local.z+.28*local.y,local.y+.23*local.z);
            float streak=brush.Sample(linearWrap,brushUV*float2(6.8,.47)).b;
            float strands=brush.Sample(linearWrap,brushUV*float2(16.7,1.8)+.176).r;
            float latitude=reflect(-V,N).y-.358+.264*(streak-.5)+.113*(strands-.5);
            float glimmer=(1-smoothstep(.031,.153,abs(latitude)))*
                smoothstep(.285,.652,.72*streak+.28*strands)*smoothstep(.085,.479,N.y);
            float3 honey=lerp(float3(.515,.409,.312),float3(1.081,1.015,.973),band);
            rgb=base*honey*lerp(.838,1.095,top)*(.836+.19*streak+.129*strands);
            rgb=lerp(rgb,luma(rgb)*float3(1.511,1.032,.517),.189);
            float fleck=abs(N.y-.418+N.x*.28+streak*.167+local.x*.568+.037*strands);
            float crown=(1-smoothstep(.031,.077,fleck))*smoothstep(1.57,1.686,local.y);
            glimmer=max(glimmer,.446*crown*smoothstep(.169,.537,strands));
            rgb=lerp(rgb,float3(1.287,.994,.507),glimmer*(.39+.365*band));
            rgb+=float3(.129,.106,.043)*smoothstep(.43,.749,keyDot)*smoothstep(.43,.73,strands);
            rgb+=sunEdge*(highlight*.775+.274*smoothstep(.55,.89,nl));
        } else if(mat==6) {
            category=2.125;
            float3 glint=tile(i.meta.w,i.uv);
            rgb=base*float3(.903,1.274,1.167)+glint*float3(.286,.315,.377);
        } else if(mat==4) {
            // Grazing thread sheen, a cooler half-tone on the blue cloth,
            // and amber bounce at leather edges.
            float3 bounce=float3(.36,.489,.72);
            float sheen=pow(max(0,1-nv),3.7);
            float2 st=float2(local.z*.71+local.x,local.y+.39*local.x);
            float bristle=brush.Sample(linearWrap,st*.83).b;
            float axis=faceLight+(bristle-.5)*.216;
            float width=clamp(fwidth(axis),.019,.094);
            float middle=smoothstep(-.119-width,-.119+width,axis);
            float pale=smoothstep(.644-width,.644+width,axis);
            float3 cool=lerp(bounce,tint*1.036,middle);
            rgb=base*(cool+.107*pale+.064*saturate(N.y))*(.942+.113*bristle);
            rgb*=lerp(.86,1,ao);
            if(i.meta.y==7 || i.meta.y==8) rgb*=lerp(float3(.64,.74,.98),float3(.91,.97,.99),key);
            rgb+=base*float3(.264,.352,.411)*sheen;
            rgb+=float3(.066,.038,.012)*fine*step(.5,key);
            rgb+=sunEdge*highlight*.86;
        } else if(mat==7) {
            // Clear silver facets, a cool central groove and a traveling
            // glint across the inlay. The aura peaks during a swing.
            float3 reflected=reflect(-V,N);
            float light=smoothstep(-.12,.061,reflected.y);
            float brushLine=brush.Sample(linearWrap,i.uv*float2(.813,.113)).r;
            float stripe=abs(dot(i.uv,float2(.111,1.0))-1.399*frac(eye.w*.242+.135)+.19);
            float glint=(1-smoothstep(.011,.064,stripe))*(.468+.532*brushLine);
            float3 metal=lerp(float3(.393,.547,.63),float3(.892,.959,.998),light);
            float3 pigment=lerp(base,float3(.915,1.018,1.073)*luma(base),.57);
            rgb=pigment*metal*(.934+.093*brushLine);
            float rune=tile(i.meta.w,i.uv).r;
            float edge=smoothstep(.378,.483,abs(i.uv.x-.5));
            float3 aura=float3(.133,1.058,1.367);
            rgb+=aura*(rune*(1.55+.45*sin(eye.w*2))+.119*edge);
            rgb+=float3(1.33,1.24,1.061)*glint*(.31+.46*edge);
            rgb+=aura*(.618*i.values.z+.223*mood.z);
        } else if(mat==3) {
            float3 reflected=lerp(float3(.592,.43,.26),float3(.82,.92,1.06),step(-.22,N.y));
            rgb=base*(.53*lit+.56*reflected+.26*key);
            float stripe=smoothstep(.866,.92,dot(N,normalize(float3(-.44,.55,.88))));
            rgb+=float3(.93,.768,.423)*stripe*.69;
            rgb+=base*spec+.56*step(.46,spec)+.11*rim;
            rgb+=sunEdge*highlight*.72;
        } else if(mat==5) {
            rgb=base*1.69;
        } else {
            if(local.y>1.49) category=2.125;
            rgb+=float3(.84,.72,.44)*rim*.31;
        }
        if(i.meta.w && mat!=6 && mat!=7) rgb+=tile(i.meta.w,i.uv)*min(shine,.61);
        float back=smoothstep(.05,.46,nl)*pow(saturate(1-nv),1.2)*ao;
        if(mat!=1 && mat!=6) rgb+=lerp(sunEdge,sunTint.rgb,mood.y)*back*.86;
        rgb*=lerp(1,1.225,mood.z);
        rgb+=float3(.043,.032,.019)*pow(1-nv,5)*mood.z;
    } else {
        if(i.id==1 && mat==11) rgb=base*(.79+.86*saturate(N.y));
        if(i.id>=2 && i.id<=4 && (mat==10 || mat==11)) {
            float3 bounce=float3(.218,.269,.427);
            float3 tint=sunTint.rgb*float3(.95,1.04,1.12);
            float low=smoothstep(-.368,-.167,nl);
            float mid=smoothstep(.071,.136,nl);
            float high=smoothstep(.692,.791,nl);
            float3 ramp=lerp(bounce,float3(.638,.691,.792),low);
            ramp=lerp(ramp,1.134*tint,mid);
            ramp+=high*float3(.294,.24,.165);
            rgb=base*ramp*(.593+.414*ao);
            rgb+=float3(.062,.04,.019)*high;
        }
        if(mat==9 || mat==5) {
            float intensity=i.id==5?min(1.943,.897+shine*.514):i.id==6?min(3.192,1.624+shine*.6):1.47;
            rgb=base*intensity;
            if(mat==9) {
                float3 crimson=float3(2.881,.067,.097)*max(base.r,max(base.g,base.b));
                rgb=lerp(rgb,crimson,mood.y*(i.id==6?.593:.926));
            }
        }
        rgb+=float3(1,.748,.416)*rim*.316;
        if(i.id>=5) rgb+=float3(1,.256,.059)*rim*(.383+.377*i.values.z);
        if(mat!=5 && mat!=9) {
            float3 night=rgb*float3(.28,.29,.45)+float3(.012,.006,.014);
            if(i.id>=5) {
                float3 plate=i.rest*float3(.65,.97,.59);
                float2 mapping=float2(plate.x+plate.z*.39,plate.y+plate.z*.52);
                float polish=brush.Sample(linearWrap,mapping*.219).g;
                float age=brush.Sample(linearWrap,mapping*.461).b;
                float stone=.683+.347*smoothstep(.283,.662,polish)+.16*age;
                rgb*=stone;
                float hot=smoothstep(.024,.68,nl)*pow(1-nv,1.629);
                float cool=smoothstep(.46,.79,dot(N,normalize(float3(.68,.67,.34))));
                night=rgb*float3(.484,.384,.536)+float3(.019,.011,.036);
                night+=float3(.124,.031,.129)*cool;
                night+=float3(1.78,.075,.061)*hot;
                night+=float3(.37,.081,.052)*smoothstep(.65,.84,nl)*(.153+.32*age);
                if(i.id==6) {
                    float rage=step(1.5,i.values.z);
                    float silhouette=pow(1-nv,2.25)*smoothstep(-.91,.37,N.y);
                    float thinEdge=smoothstep(.76,.97,1-nv);
                    night*=float3(.67,.63,.74);
                    night+=float3(1.343,.029,.047)*silhouette*(.53+.47*rage);
                    night+=float3(.872,.216,.032)*thinEdge*rage;
                }
            }
            night+=float3(1,.051,.041)*smoothstep(.41,.72,nl)*pow(1-nv,1.58)*.77;
            rgb=lerp(rgb,night,mood.y);
        }
        if(i.values.y>0) {
            float3 crystal=lerp(float3(.059,.382,.529),float3(.787,.321,.035),step(1.5,i.values.y));
            float plane=.28+.459*saturate(N.y)+.418*step(.28,nl);
            rgb=lerp(rgb,crystal*plane+rgb*.49,.864);
            rgb+=crystal*pow(1-nv,2.7)*1.084;
        }
    }
    if(mat!=5 && mat!=9 && mat!=6) {
        float3 lamp=bounceLight(i.world,N);
        float3 response=base*.692+float3(.118,.107,.099)+.213*pow(1-nv,1.73);
        if(player) response*=mat==1?.203:.59;
        if(!player && i.id>=5) response*=i.id==6?.733:1.142;
        rgb+=lamp*response;
    }
    if(player) rgb+=i.values.x*float3(.893,.112,.03);
    else {
        float flash=pow(i.values.x,2.834)*(1-.53*wind.w)*(i.id==6?.312:i.id==5?.511:1);
        float3 burst=lerp(float3(.348,.143,.061),float3(.882,.698,.29),saturate(.51+.49*nl));
        if(i.values.y>0) burst*=.65;
        rgb=lerp(rgb,rgb*.71+burst,flash);
    }
    return paint(rgb,1/i.clip.w,category,i.clip.xy*resolution.zw-project(i.previous));
}
