#include "Actors.h"
#include "game/Animation.h"
namespace wild::gfx {
namespace {
struct SkinVertex { F3 pos,normal; F2 uv; uint32_t rgba,data,bones,weights; };
static_assert(sizeof(SkinVertex)==48 && sizeof(Bone)==48);
float pigment(uint32_t key) {
    auto noise=[](uint32_t id) {
        uint32_t m=(id^(id>>16))*0x21f0aaad;
        m=(m^(m>>15))*0x735a2d97;
        return float((m^(m>>15))*(1./4294967296.));
    };
    float n=noise(key);
    return (n<.53f?0.f:n<.84f?1.f:2.f)+noise(key^0x996c)*.9999f;
}
using motion::Pt;
Pt mapPoint(const Bone& joint,Pt v) {
    auto product=[&](F4 r){ return v.x*r.x+v.y*r.y+v.z*r.z+r.w; };
    return {product(joint.row[0]),product(joint.row[1]),product(joint.row[2])};
}
void flutter(motion::Ribbon& tail,std::vector<Bone>& bones,float heading,const View& v,
             const Player& hero,float dt,int ribbon) {
    if(tail.base<0 || size_t(tail.base+tail.rows)>bones.size()) fail("Scarf palette outside the hero rig.");
    motion::Ribbon::Chain before;
    for(int i=0;i<tail.rows;++i)
        before[i]=mapPoint(bones[tail.base+i],tail.bind[i]);
    auto posed=before;
    Pt movement{};
    bool studio=v.stage==Stage::Studio;
    if(v.stage==Stage::Field) movement={float(hero.vel.x),0,float(hero.vel.z)};
    if(studio) dt*=v.studio.paused?0:v.studio.speed;
    float wind=v.settings.calm?.209f:v.stage==Stage::Title?1.193f:.848f;
    tail.move(posed,std::sin(heading),std::cos(heading),movement,dt,
              studio?v.studio.time:v.time,ribbon,wind,v.cut);
    for(int i=1;i<tail.rows;++i) {
        int f=std::min(i+1,tail.rows-1),b=i-1;
        motion::Bend turn((before[f]-before[b]).normal(),(posed[f]-posed[b]).normal());
        auto& m=bones[tail.base+i].row;
        auto x=turn.apply({m[0].x,m[1].x,m[2].x});
        auto y=turn.apply({m[0].y,m[1].y,m[2].y});
        auto z=turn.apply({m[0].z,m[1].z,m[2].z});
        auto o=posed[i]+turn.apply(Pt{m[0].w,m[1].w,m[2].w}-before[i]);
        m[0]={x.x,y.x,z.x,o.x}; m[1]={x.y,y.y,z.y,o.y}; m[2]={x.z,y.z,z.z,o.z};
    }
}
F3 transform(F3 v,const Instance& i) {
    auto t=i.turns,p=i.point;
    return {p.x+(v.x*t.y+v.z*t.x)*p.w,p.y+v.y*p.w,p.z+(v.z*t.y-v.x*t.x)*p.w};
}
}
void Clip::sample(float time,bool loop,int count,Bone* dest,F3* markers,float recovery) const {
    auto key=motion::keys(time,length,samples,loop,recovery);
    auto stride=count*12+9;
    auto a=data.data()+stride*key.first,b=data.data()+stride*key.second;
    float mix=key.blend;
    auto out=(float*)dest;
    for(int j=0;j<count*12;++j) out[j]=a[j]+(b[j]-a[j])*mix;
    if(markers) for(int j=0;j<9;++j) {
        auto i=count*12+j;
        ((float*)markers)[j]=a[i]+(b[i]-a[i])*mix;
    }
}
void Actors::load() {
    image(atlas,L"assets/surfaces.png");
    std::ifstream in("assets/wanderers.wsrig",std::ios::binary);
    auto get=[&](void* ptr,size_t len) {
        if(!in.read((char*)ptr,len)) fail("Could not read the animation pack.");
    };
    auto u32=[&](){ uint32_t x; get(&x,4); return x; };
    if(u32()!=0x33525357 || u32()!=rigs.size()) fail("Missing or incompatible animation pack.");
    for(auto& m:rigs) {
        auto size=u32();
        m.count=u32(); m.joints=u32();
        auto n=u32();
        if(!size || size>200000 || m.count>1000000 || !m.joints || m.joints>255 || !n || n>32) fail("Damaged rig data.");
        std::vector<SkinVertex> verts(size);
        std::vector<uint32_t> indices(m.count);
        get(verts.data(),size*sizeof(SkinVertex));
        get(indices.data(),m.count*4);
        if(&m==rigs.data()) {
            // The final two chains contain 23 doubled rows of seven
            // vertices. Use the centroids so the woven width stays intact.
            constexpr int rows=motion::Ribbon::rows;
            if(m.joints<rows*2) fail("Missing scarf joints.");
            for(int j=0;j<2;++j) {
                auto& tail=tails[j];
                tail.base=int(m.joints)-rows*(2-j);
                std::array<int,rows> points{};
                for(auto& v:verts) {
                    int i=int(v.bones&255)-tail.base;
                    if(i>=0 && i<rows) {
                        ++points[i];
                        tail.bind[i]=tail.bind[i]+Pt{v.pos.x,v.pos.y,v.pos.z}*(1.f/14);
                    }
                }
                for(int n:points) if(n!=14) fail("Invalid scarf weights.");
            }
        }
        buffer(m.vertices,verts.data(),size*sizeof(SkinVertex),BindFlag::VERTEX_BUFFER);
        buffer(m.indices,indices.data(),indices.size()*4,BindFlag::INDEX_BUFFER);
        m.clips.resize(n);
        for(auto& clip:m.clips) {
            clip.samples=u32();
            get(&clip.length,4);
            if(clip.samples<2 || clip.samples>600 || clip.length<=0) fail("Damaged pose track.");
            clip.data.resize(clip.samples*(m.joints*12+9));
            get(clip.data.data(),clip.data.size()*4);
        }
    }
    solid.input.elements={
        {"POSITION",0,Format::R32G32B32_FLOAT},{"NORMAL",0,Format::R32G32B32_FLOAT},
        {"TEXCOORD",0,Format::R32G32_FLOAT},{"COLOR",0,Format::R8G8B8A8_UNORM},
        {"META",0,Format::R8G8B8A8_UINT},{"BLENDINDICES",0,Format::R8G8B8A8_UINT},
        {"BLENDWEIGHT",0,Format::R8G8B8A8_UNORM}};
    solid.create("actorVS","actorPS",Depth::Write);
    liquid.input=solid.input;
    liquid.create("actorVS","gelPS",Depth::Write);
    shadow.input=solid.input;
    shadow.raster.slope_scaled_depth_bias=.9f;
    shadow.create("actorDepthVS",nullptr,Depth::Write);
    bones.reserve(8192); previous.reserve(8192); instances.reserve(200);
    history.reserve(200);
}
F3 Actors::lens(uint32_t id,F3 fallback) const {
    auto entry=std::lower_bound(history.begin(),history.end(),id,[](const auto& m,uint32_t v){return m.identity<v;});
    if(entry==history.end() || entry->identity!=id) return fallback;
    return transform(entry->lens,{entry->root,entry->turn});
}
void Actors::pose(const View& v,const World& w) {
    previous.swap(bones);
    instances.clear(); bones.clear();
    bool field=v.stage==Stage::Field,studio=v.stage==Stage::Studio;
    bool stopped=field && (w.stopFrames>0 || w.phase==Phase::Paused || w.phase==Phase::Draft);
    float dt=stopped?0.f:v.dt;
    auto remember=[&](uint32_t key,Instance a,uint32_t count,int action=0,F3 lens={}) {
        float remaining=0;
        a.prior=a.turns;
        a.prior.w=pigment(key);
        const auto& prev=history;
        auto found=std::lower_bound(prev.begin(),prev.end(),key,[](const auto& m,uint32_t v){return m.identity<v;});
        if(!v.cut && found!=prev.end() && found->identity==key) {
            a.before=found->root;
            a.prior.x=found->turn.x;
            a.prior.y=found->turn.y;
            a.prior.z=found->turn.z;
            if(key) {
                // Inertial recovery after a slam or lunge. The telegraph and
                // the monster's feet always stay on the simulation target.
                remaining=action!=found->action?(action?.104f:.146f):found->crossfade;
                if(remaining>0) {
                    float blend=std::min(1.f,dt*(1.63f/remaining));
                    if(a.turns.w>=5) lens=gfx::blend(found->lens,lens,blend);
                    auto* dst=(float*)(bones.data()+uint32_t(a.turns.z));
                    auto* src=(const float*)(previous.data()+uint32_t(a.prior.z));
                    for(unsigned k=0;k<count*12;++k) dst[k]=src[k]+(dst[k]-src[k])*blend;
                    remaining=std::max(0.f,remaining-dt);
                }
                float yaw=std::atan2(a.turns.x,a.turns.y);
                float from=std::atan2(a.prior.x,a.prior.y);
                yaw=from+std::remainder(yaw-from,float(tau))*(1-std::exp(-dt*(action?42.f:24.f)));
                a.turns.x=std::sin(yaw); a.turns.y=std::cos(yaw);
            }
        } else {
            // A newly visible character has no motion history.
            a.before=a.point;
            a.prior.z=float(previous.size());
            previous.insert(previous.end(),bones.end()-count,bones.end());
        }
        instances.push_back(a);
        samples.push_back({key,a.point,a.turns,action,remaining,lens});
    };
    samples.clear();
    samples.reserve(w.foes.size()+1);
    auto& p=w.hero;
    int next=field?int(p.motion):studio?v.studio.clip:0;
    if(v.stage==Stage::Title || (studio && next==0 && v.studio.preset<4)) next=13;
    auto& hero=rigs[0];
    hero.start=0;
    hero.instances=1;
    if(v.cut || next!=current || (sequence!=p.sequence && field && next>=5 && next<=8 && clock>.384f)) {
        held=last; holds=markers;
        current=next;
        clock=0;
        fade=v.cut || held.empty()?1.f:0.f;
        sequence=p.sequence;
    }
    float target=field?float(p.yaw):studio?0.f:.077f;
    heading=v.cut?target:heading+std::remainder(target-heading,float(tau))*(1-std::exp(-dt*(p.dashing?52.f:20.f)));
    fade=std::min(1.f,fade+dt*(p.dashing?32.f:13.f));
    float rate=current==7?2.45f:current==5 || current==6?1.96f:current==8?1.82f:1;
    clock+=dt*rate;
    float t=field?clock:studio?v.studio.time:v.time;
    if(field && p.dashing) t=float(p.dashProgress)*.69f;
    if(field && (current==1 || current==2)) t=v.time;
    bool loop=!field || current<4 || current==11;
    bones.resize(hero.joints);
    hero.clips[current].sample(t,loop,hero.joints,bones.data(),markers.data(),studio?motion::recovery(current):0.f);
    if(fade<1) {
        auto dst=(float*)bones.data(),src=(float*)held.data();
        float k=fade*fade*(3-2*fade);
        for(int j=0;j<3;++j) markers[j]=blend(holds[j],markers[j],k);
        for(unsigned j=0;j<hero.joints*12;++j) dst[j]=src[j]+(dst[j]-src[j])*k;
    }
    last=bones;
    for(int k=0;k<2;++k) flutter(tails[k],bones,heading,v,p,dt,k);
    auto root=mix(p.last,p.pos,v.alpha);
    auto pos=field?at(root,.012+.061*sat((6.3-root.length())*2.5)):F3{0,.074f,0};
    F4 point=color(pos,field?1.1f:1);
    float flare=0;
    if(current>=4 && current<=7) {
        float length=hero.clips[current].length;
        float age=studio?std::fmod(t,length+motion::recovery(current)):t;
        flare=std::sin(float(pi)*std::min(1.f,age/length));
    }
    remember(0,{point,{std::sin(heading),std::cos(heading),0,0},
        {float(sat(p.hurt*3))*.75f,0,flare,p.shield?1.f:0.f}},hero.joints);
    for(int k=0;k<2;++k) sword[k]=transform(markers[k],instances.back());
    head=transform(markers[2],instances.back());
    for(int id=1;id<=6;++id) {
        auto& m=rigs[id];
        m.start=uint32_t(instances.size());
        m.instances=0;
        if(!field) continue;
        for(auto& e:w.foes) {
            if(int(e.kind)+1!=id || e.hp<=0) continue;
            auto origin=mix(e.last,e.pos,v.alpha);
            if(dist(origin,p.pos)>38) continue;
            float lift=e.lift>0?float(std::sin(sat(e.lift/.42)*pi))*1.34f:0;
            F3 base=at(origin,lift+.038);
            auto first=uint32_t(bones.size());
            bones.resize(first+m.joints);
            int i=e.attack==Attack::None?0:e.attack==Attack::Volley?2:1;
            i=std::min(i,int(m.clips.size())-1);
            auto& clip=m.clips[i];
            float time=i?float(e.progress)*clip.length:float(e.walk)*(id==3?.125f:.25f)+e.id*.37f;
            F3 anchors[3]{};
            clip.sample(time,i==0,m.joints,bones.data()+first,e.boss()?anchors:nullptr);
            float scale=e.elite && !e.boss()?1.23f:id==6?1.088f:1.f;
            scale*=1-.04f*float(e.flash);
            float angle=float(e.yaw);
            remember(e.id,{color(base,scale),{std::sin(angle),std::cos(angle),float(first),float(id)},
                 {float(e.flash)*(v.settings.lowFlash?.38f:1.f),e.amber>0?2.f:e.frozen()?1.f:0.f,
                  e.enraged?2.f:e.elite?1.f:0.f,e.marked?1.f:0.f}},m.joints,i,anchors[2]);
            ++m.instances;
        }
    }
    std::sort(samples.begin(),samples.end(),[](auto& a,auto& b){return a.identity<b.identity;});
    history.swap(samples);
}
void Actors::upload(Cmd cmd) {
    gpu()->BindResource(&atlas,0,cmd);
    objects.bind(cmd,instances,1);
    palette.bind(cmd,bones,2);
    oldPalette.bind(cmd,previous,11);
}
void Actors::shells(Cmd cmd,const Texture& scene,const Texture& info,const Texture& depth,Texture& backdrop) const {
    // The first pass drew the opaque cores and eyes. Refract that image
    // through the nearest visible surface of each animated jelly.
    const auto& m=rigs[1];
    if(!m.instances) return;
    snapshot(cmd,scene,backdrop,"Refracted meadow");
    auto g=gpu();
    g->BindResource(&backdrop,8,cmd);
    RenderPassImage pass[]={RenderPassImage::RenderTarget(&scene,Load::LOAD),
        RenderPassImage::RenderTarget(&info,Load::LOAD),depthTarget(depth,Load::LOAD)};
    g->RenderPassBegin(pass,3,cmd);
    viewport(cmd,scene.desc.width,scene.desc.height);
    liquid.use(cmd);
    uint32_t push[]={m.start,0u};
    g->PushConstants(push,sizeof(push),cmd);
    vertex(cmd,m.vertices,sizeof(SkinVertex));
    g->BindIndexBuffer(&m.indices,IndexBufferFormat::UINT32,0,cmd);
    g->DrawIndexedInstanced(m.count,m.instances,0,0,0,cmd);
    g->RenderPassEnd(cmd);
}
void Actors::draw(Cmd cmd,const Pipeline& pipeline,int pass) const {
    pipeline.use(cmd);
    for(const auto& m:rigs) {
        if(!m.instances) continue;
        uint32_t push[]={m.start,uint32_t(pass)};
        gpu()->PushConstants(push,sizeof(push),cmd);
        vertex(cmd,m.vertices,sizeof(SkinVertex));
        gpu()->BindIndexBuffer(&m.indices,IndexBufferFormat::UINT32,0,cmd);
        gpu()->DrawIndexedInstanced(m.count,m.instances,0,0,0,cmd);
    }
}
} // namespace wild::gfx
