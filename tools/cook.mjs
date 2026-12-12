// Offline conversion of the supplied procedural art. No game code or JS
// runtime is copied into the Windows package.
import { createCanvas, loadImage, Path2D, DOMMatrix } from '@napi-rs/canvas'
globalThis.DOMMatrix=DOMMatrix
globalThis.Path2D=Path2D
import {source,read} from './Source.mjs'
import { resolve, dirname } from 'node:path'
import { fileURLToPath, pathToFileURL } from 'node:url'
import { mkdirSync, writeFileSync } from 'node:fs'

const here=dirname(fileURLToPath(import.meta.url))
const dest=resolve(here,'../assets')
mkdirSync(dest,{recursive:true})
globalThis.document={createElement(type){
    if(type==='canvas') return createCanvas(1,1)
    throw Error('Unexpected image source '+type)
}}
const T=await import(pathToFileURL(resolve(source,'node_modules/three/build/three.module.js')).href)
const {AelionRig}=await read('character/AelionRig')
const {AelionAnimator}=await read('character/AelionAnimator')
const {createEnemyRig,EnemyGeometryBank,animateEnemyRig,enemyNoise}=await read('world/EnemyRigs')
const {ICONS,heartIcon,weaponIcon,blessingIcon,enemyIcon,metaUpgradeIcon}=await read('ui/icons')
const {weaponIds,blessingIds}=await read('gameplay/upgrades')
const kinds=['chuchu','boko','keese','lizal','stalker','warden']
const bank=new EnemyGeometryBank()
const actors=[new AelionRig({detail:'showcase'}),...kinds.map(k=>createEnemyRig(k,bank))]
actors[0].setStudioShading(true)
actors[0].setScabbardTuck(1)
const animator=new AelionAnimator(actors[0])
const clips=['idle','walk','run','sprint_turn','dash','slash_left','slash_right','spin_attack','cast','hurt','levelup','victory','defeat','idle']
const lengths=[5.2,Math.PI*4/6.4,Math.PI*6/11.2,Math.PI*2/2.4,1.05,.68,.68,.92,1.15,.9,1.35,2.2,2.4,5.2]
// Solve the two-link leg against a fixed ankle target. The original
// portrait leaves the lower body out of frame. Keep the heel as well
// as the ball of the foot on the plinth while the pelvis breathes.
function plantFoot(hip,knee,ankle,at,yaw) {
    const length=.4
    hip.updateWorldMatrix(true,false)
    const start=hip.getWorldPosition(new T.Vector3())
    const to=at.clone().sub(start),d=Math.min(to.length(),length*2-.0001)
    to.normalize()
    const out=new T.Vector3(Math.sin(yaw),0,Math.cos(yaw))
    out.addScaledVector(to,-out.dot(to)).normalize()
    const midpoint=start.clone().addScaledVector(to,d*.5)
    midpoint.addScaledVector(out,Math.sqrt(length*length-d*d*.25))
    // Preserve the twist authored in the rig's local joints.
    for(const [bone,target] of [[hip,midpoint],[knee,at]]) {
        const parent=bone.parent.getWorldQuaternion(new T.Quaternion()).invert()
        const actual=new T.Vector3(0,-1,0).applyQuaternion(bone.quaternion)
        const dest=target.clone().sub(bone.getWorldPosition(new T.Vector3())).normalize().applyQuaternion(parent)
        bone.quaternion.premultiply(new T.Quaternion().setFromUnitVectors(actual,dest))
        bone.updateWorldMatrix(false,false)
    }
    const parent=ankle.parent.getWorldQuaternion(new T.Quaternion()).invert()
    ankle.quaternion.copy(parent).multiply(new T.Quaternion().setFromAxisAngle(new T.Vector3(0,1,0),yaw))
}
function pose(actor,index,clip,t,dt,progress) {
    if(!index){
        animator.update(dt,t,{speed:0,maxSpeed:6.2,facingAngle:0,isDashing:false,dashProgress:0,hurtTimer:0,
          animState:'idle',attackSequence:0,attackKind:'slash_left',forcedClip:clips[clip],forcedClipTime:t,
          portraitPose:clip===13?1:0,portraitFocus:clip===13?1:0,windStrength:.68,windDirX:.9,windDirZ:.3})
        actor.setScabbardTuck(clip===13?1:0)
        if(clip===13) {
            // Complete the original bust pose below the waist for the title
            // camera. Lift the gaze, open the free hand and load the rear foot.
            const b=actor.bones, breathe=Math.sin(t*Math.PI*4/5.2)
            const blink=Math.exp(-(((t-3.68)/.058)**2))
            actor.setFaceExpression("determined",blink,-.437+.084*Math.sin(t*2.412),.048+.025*breathe,.57)
            b.head.rotation.x-=.171-.016*breathe
            b.head.rotation.y+=.067+.061*Math.sin(t*Math.PI*2/5.2)
            b.head.rotation.z-=.105
            b.hipL.rotation.set(.099,.45,.127)
            b.shinL.rotation.x=.158
            b.footL.rotation.set(-.248,.153,-.165)
            b.hipR.rotation.set(-.622,-.54,-.307)
            b.shinR.rotation.x=.641
            b.footR.rotation.set(-.035,-.086,.242)
            b.pelvis.position.y=.862+.005*breathe
            plantFoot(b.hipL,b.shinL,b.footL,new T.Vector3(.257,.08,-.14),.403)
            plantFoot(b.hipR,b.shinR,b.footR,new T.Vector3(-.238,.08,.134),-.48)
            b.handR.rotation.z+=.033*breathe
            b.upperArmR.rotation.x+=.028*breathe
            b.upperArmL.rotation.set(.256+breathe*.021,.16,.34)
            b.forearmL.rotation.set(-.685,-.25,.126)
            b.handL.rotation.set(.021,.078,.073)
        }
    }else{
        // Sample an integer number of strides. The original routines mix
        // local time and travel phase, so these must be synchronized separately.
        const phi=progress*Math.PI*2
        const rate=.86+enemyNoise(~47)*.3
        const gait=[0,2/1.4,2/1.8,1,3/2.1,5/2.2,3/1.25][index]
        const windup=clip===0?'none':clip===2?'volley':index===4?'lunge':index===5?'laser':'slam'
        animateEnemyRig(actor,{id:47,kind:kinds[index-1],isElite:false,isBoss:index>4,
          x:0,z:0,facingAngle:0,hitFlash:0,walkPhase:clip?t*4:phi*gait/rate,vx:0,vz:clip?0:2.6,
          telegraphProgress:clip?progress:0,telegraphKind:windup,telegraphTargetX:0,telegraphTargetZ:9},t,0,0,false)
        if(!clip) {
            const wave=(count,offset=0)=>Math.sin(phi*count+offset)
            if(index===1 && actor.coreMesh)actor.coreMesh.rotation.y=phi+47
            if(index===3){
                const flap=wave(5,47*1.7)
                actor.leftWing.rotation.z=flap*.72+.12
                actor.rightWing.rotation.z=-flap*.72-.12
                actor.bodyPivot.position.y=1.55+wave(2,47)*.14
                actor.bodyPivot.rotation.z=wave(1,47)*.14
            }
            if(index===4) {
                actor.tailBase.rotation.y=wave(3,47)*.32
                actor.tailTip.rotation.y=wave(3,46.2)*.38
            }
            if(index===5) {
                actor.headPivot.rotation.y=wave(1,.38)*.35
                actor.bodyPivot.position.y=.93+wave(2,.76)*.05
                // Keep all six feet grounded after retiming the torso bob.
                for (const leg of actor.stalkerLegs) {
                    const hip=leg.femurPivot.rotation.z, knee=leg.tibiaPivot.rotation.z
                    const kneeY=actor.bodyPivot.position.y+.24+1.02*Math.sin(hip)
                    leg.tibiaPivot.scale.y=(kneeY-(hip-.34)*.72)/(1.05*Math.cos(hip+knee))
                }
            }
            if(index===6) {
                actor.bodyPivot.position.y+=wave(1,1.3)*.025-Math.sin((t*rate+enemyNoise(47)*Math.PI*2)*2.2)*.025
                actor.headPivot.rotation.y=wave(1,.71)*.11
                actor.pauldronL.position.y=1.58+wave(2)*.045
                actor.pauldronR.position.y=1.58-wave(2)*.045
                actor.pauldronL.rotation.y=wave(1)*.15
                actor.pauldronR.rotation.y=-actor.pauldronL.rotation.y
                actor.coreMesh.rotation.set(phi,phi,0)
                actor.coreRing.rotation.z=-phi
            }
        }
    }
    actor.root.updateMatrixWorld(true)
}
const keep=node=>node.isMesh && (!node.parent?.isMesh || node.visible) && node.material.side!==T.BackSide && node.renderOrder>=0 && (!node.isSkinnedMesh?node.visible || !node.parent?.isGroup || node.parent.userData.noSkinBatch:true)
if(process.argv.includes('--inspect')) {
    for(const [i,actor] of actors.entries()) {
        pose(actor,i,0,0,.016,0)
        let n=0,v=0,t=0
        actor.root.traverse(node=>{
            if(!keep(node))return
            const m=node.material, geo=node.geometry
            n++; v+=geo.attributes.position.count; t+=(geo.index?.count||geo.attributes.position.count)/3
            if(!i)console.log(n,node.isSkinnedMesh?'skin':'rigid',geo.attributes.position.count,m.color?.getHexString(),m.emissiveIntensity,m.map?.image?.width,m.map?.image?.height,Object.keys(m.userData).join(','))
        })
        console.log('actor',i,n,v,t,'bones',actor.bodySkeleton?.bones.length||actor.skeleton?.bones.length)
    }
    process.exit()
}

// The native vertex is 48 bytes. Eight-bit palette indices address a
// per-instance set of 3x4 joint transforms. Deduplicate after quantization.
const parts=[],atlas=createCanvas(2048,2048), maps=new Map()
const put=b=>parts.push(b)
function ints(...values){put(Buffer.from(new Uint32Array(values).buffer))}
function floats(...values){put(Buffer.from(new Float32Array(values).buffer))}
const byte=x=>Math.round(Math.max(0,Math.min(x,1))*255)
const pack=(a,b,c,d)=>(a|(b<<8)|(c<<16)|(d<<24))>>>0
function texture(tex) {
    if(!tex?.image) return 0
    if(!maps.has(tex)){
        let id=maps.size
        if(id>=16)throw Error('Surface atlas overflow')
        atlas.getContext('2d').drawImage(tex.image,512*(id%4),512*(id>>2),512,512)
        maps.set(tex,id+1)
    }
    tex.updateMatrix()
    return maps.get(tex)
}
function scarfFrame(attribute,row) {
    const read=i=>new T.Vector3().fromBufferAttribute(attribute,row*7+i)
    const p=read(0),x=read(6).sub(p).normalize(),z=read(161).sub(p).normalize()
    const y=new T.Vector3().crossVectors(z,x).normalize()
    return new T.Matrix4().makeBasis(x,y,z).setPosition(p)
}
function bakeActor(actor,index) {
    const hero=index===0
    if(hero)animator.reset()
    for(let i=0;i<20;i++)pose(actor,index,0,0,1/60,0)
    const vertices=[], indices=[], bones=[], known=new Map()
    const skeleton=actor.bodySkeleton||actor.skeleton
    if(skeleton) {
        for(const [i,b] of skeleton.bones.entries()) {
            bones.push(()=>new T.Matrix4().multiplyMatrices(b.matrixWorld,skeleton.boneInverses[i]))
        }
    }
    actor.root.traverse(node=>{
        if(!keep(node))return
        let mat=node.material, geo=node.geometry
        // The source animates a camera-facing transparent aura. The native
        // renderer shades the actual facets and draws a separate swept trail.
        // Never feed that plane to the opaque or shadow passes.
        if(hero && mat===actor.bladeGlowMat)return
        if(Array.isArray(mat))throw Error('Multi-surface node')
        const attrs=geo.attributes, n=attrs.position.count
        const ribbon=node===actor.scarfRibbonA?.mesh||node===actor.scarfRibbonB?.mesh
        const base=bones.length
        let rest=new T.Matrix4()
        if(ribbon) {
            for(let i=0;i<23;i++){
                let inverse=scarfFrame(attrs.position,i).invert()
                bones.push(()=>scarfFrame(attrs.position,i).multiply(inverse))
            }
        } else if(!node.isSkinnedMesh) {
            rest=node.matrixWorld.clone()
            const inv=rest.clone().invert()
            bones.push(()=>{
                for(let frame=node;frame;frame=frame.parent)
                    if(!frame.visible)return new T.Matrix4().makeScale(0,0,0)
                return node.matrixWorld.clone().multiply(inv)
            })
        }
        const normalMatrix=new T.Matrix3().getNormalMatrix(rest)
        const code=mat.color.getHexString()
        let category=0
        if(hero){
            if(['edb380','f4be8c'].includes(code))category=1
            else if(['dfb24c','c79a3e'].includes(code))category=2
            else if(['d9a944','e2b24a','a8b6c2'].includes(code))category=3
            else if(mat===actor.irisMat)category=6
            else if(mat===actor.bladeMat)category=7
            else if(['5df7e8','2cc6d0'].includes(code))category=5
            else category=mat.map||['1e8ccb','3f4b45','f2f0e8'].includes(code)?4:0
        }else if(mat===actor.glowMat) category=9
        else if(mat===actor.primaryMat) category=index===1?8:10
        else if(mat===actor.secondaryMat)category=11
        else if(mat.emissiveIntensity>1)category=5
        const data=pack(category,texture(mat.map),Math.min(255,Math.round((mat.emissiveIntensity||0)*32)),texture(mat.emissiveMap))
        const ids=[]
        for(let i=0;i<n;++i) {
            const pos=new T.Vector3().fromBufferAttribute(attrs.position,i).applyMatrix4(rest)
            const normal=new T.Vector3().fromBufferAttribute(attrs.normal,i).applyMatrix3(normalMatrix).normalize()
            const uv=new T.Vector2()
            if(mat.map && attrs.uv) {
                uv.fromBufferAttribute(attrs.uv,i).applyMatrix3(mat.map.matrix)
                if(mat.map.flipY)uv.y=1-uv.y
            }
            const color=mat.color.clone()
            if(mat.vertexColors && attrs.color) color.multiply(new T.Color().fromBufferAttribute(attrs.color,i))
            if(node.userData.tint!==undefined)color.multiply(new T.Color(node.userData.tint))
            if(node.userData.pigment!==undefined)color.setHex(node.userData.pigment)
            if(hero && category===1 && node.isSkinnedMesh) {
                // Skinned batches have already merged the two ears. Recover
                // the ear-space vertex from its bind joint, including the
                // sweep of the helix, before applying a warm inner wash.
                const joint=attrs.skinIndex.getX(i)
                const owner=skeleton.bones[joint].parent
                if(owner===actor.bones.earL || owner===actor.bones.earR) {
                    const local=pos.clone().applyMatrix4(skeleton.boneInverses[joint])
                    const t=Math.min(1,Math.abs(local.x)/.10148)
                    const y=local.y-t*.059-Math.sin(t*Math.PI)*.008
                    const z=local.z+t*.04012+t*t*.012
                    const h=.026*(1-.18*t)*Math.pow(1-t*t,.65)+.0022
                    const rise=y/h
                    const edge=Math.exp(-((rise-.43)**2/.052+(t-.345)**2/.068))
                    const bowl=Math.exp(-((t-.404)**2/.068+(rise-.044)**2/.445))
                    const front=z>-.0008?1:.13
                    const blush=(bowl*.88+edge*.32)*front
                    color.multiply(new T.Color(1-blush*.248,1-blush*.591,1-blush*.624))
                    color.multiplyScalar(1+.082*Math.max(0,rise))
                }
            }
            color.convertLinearToSRGB()
            const rgba=pack(byte(color.r),byte(color.g),byte(color.b),255)
            let joints=base+(ribbon?Math.floor(i/7)%23:0),weights=255
            if(node.isSkinnedMesh){
                let j=new T.Vector4().fromBufferAttribute(attrs.skinIndex,i).toArray()
                let wt=new T.Vector4().fromBufferAttribute(attrs.skinWeight,i).toArray().map(byte)
                let largest=wt.indexOf(Math.max(...wt))
                wt[largest]+=255-wt.reduce((a,b)=>a+b)
                // Four-joint chains often start with zero weights on the upper
                // rings. Sort paired lanes so native skinning may stop at zero.
                const order=[0,1,2,3].sort((a,b)=>wt[b]-wt[a])
                weights=pack(...order.map(i=>wt[i]))
                joints=pack(...order.map(i=>j[i]))
            }
            const v=Buffer.allocUnsafe(48)
            const vals=[...pos.toArray(),...normal.toArray(),...uv.toArray()]
            if(!vals.every(Number.isFinite))throw Error('Invalid vertex on '+index)
            vals.forEach((f,j)=>v.writeFloatLE(f,j*4))
            ;[rgba,data,joints,weights].forEach((value,j)=>v.writeUInt32LE(value,32+j*4))
            const key=v.toString('latin1')
            if(!known.has(key)){ known.set(key,vertices.length); vertices.push(v) }
            ids.push(known.get(key))
        }
        if(geo.index) for(const i of geo.index.array) indices.push(ids[i])
        else for(const i of ids) indices.push(i)
    })
    if(bones.length>255)throw Error('Pose palette too large')
    let durations=hero?lengths:index>=5?[3.8,1.2,1.05]:index===4?[2.4,.72]:[2.4]
    console.log(['Aelion',...kinds][index],vertices.length,'vertices',indices.length/3,'triangles',bones.length,'joints',durations.length,'tracks')
    ints(vertices.length,indices.length,bones.length,durations.length)
    put(Buffer.concat(vertices))
    put(Buffer.from(new Uint32Array(indices).buffer))
    // Sample the boot soles at bake time to keep the feet on the dais.
    // The correction follows weighted vertices, leaving jumps airborne.
    const soles=hero?vertices.filter(v=>v.readFloatLE(4)<.115 && Math.abs(v.readFloatLE(0))<.38):[]
    const stride=bones.length*12+9
    for(const [clip,seconds] of durations.entries()) {
        const frames=Math.ceil(seconds*30)+1,dt=seconds/(frames-1)
        if(hero) {
            animator.reset()
            animator.setSeed(487)
            for(let i=0;i<30;i++)pose(actor,index,clip,0,dt,0)
        }
        ints(frames);floats(seconds)
        const samples=new Float32Array(frames*stride)
        let cursor=0
        const write=x=>{if(!Number.isFinite(x))throw Error('invalid pose');samples[cursor++]=x}
        for(let frame=0;frame<frames;++frame) {
            const u=frame/(frames-1)
            pose(actor,index,clip,u*seconds,dt,u)
            // Turn the wrist before a low turn or wind step reaches the
            // paving. The kneel will also get its pelvis correction below.
            if(hero && (clip===3 || clip===4 || clip===12)) {
                const b=actor.bones, palm=b.handR
                const grip=palm.getWorldPosition(new T.Vector3())
                const ray=b.swordTipMarker.getWorldPosition(new T.Vector3()).sub(grip)
                const up=new T.Vector3(0,1,0)
                const floor=clip===12?-.199:.035
                const delta=Math.asin(T.MathUtils.clamp((floor-grip.y)/ray.length(),-1,1))-Math.asin(ray.y/ray.length())
                if(delta>0){
                    const axis=ray.cross(up).normalize()
                    axis.applyQuaternion(palm.parent.getWorldQuaternion(new T.Quaternion()).invert())
                    palm.quaternion.premultiply(new T.Quaternion().setFromAxisAngle(axis,delta))
                    actor.root.updateMatrixWorld(true)
                }
            }
            for(const bone of bones) {
                const m=bone().elements
                for(let r=0;r<3;r++) for(let c=0;c<4;c++) write(m[c*4+r])
            }
            for(const node of [actor.bones?.swordBaseMarker,actor.bones?.swordTipMarker]) {
                const point=new T.Vector3()
                if(node)node.getWorldPosition(point)
                point.toArray().forEach(write)
            }
            const target=new T.Vector3(0,.068,.025)
            if(hero)actor.bones.head.localToWorld(target)
            // Share the third marker slot with the front of the boss lens.
            // Preserve the turret rotation, gait, and the 1.38 Stalker scale.
            if(index>=5)actor.eyeShutter.localToWorld(target.set(0,0,index===5?.178:.094))
            target.toArray().forEach(write)
            if(hero) {
                const start=frame*stride
                let lowest=1
                for(const v of soles) {
                    let y=0
                    for(let i=0;i<4;i++){
                        if(!v[44+i])break
                        const r=start+v[40+i]*12+4
                        y+=(v.readFloatLE(0)*samples[r]+v.readFloatLE(4)*samples[r+1]+v.readFloatLE(8)*samples[r+2]+samples[r+3])*v[44+i]/255
                    }
                    lowest=Math.min(lowest,y)
                }
                // Root motion on the original kneel puts one boot through
                // the plinth. The knee, instead of the ankle, takes the weight.
                const lift=Math.min(clip===12?.238:.133,Math.max(clip===11||clip===13||!clip?-.043:0,-lowest))
                for(let r=0;r<bones.length;r++)samples[start+r*12+7]+=lift
                for(let r=0;r<3;r++)samples[start+bones.length*12+r*3+1]+=lift
            }
        }
        if(hero && (clip<=3 || clip===11 || clip===13)) {
            // Share the residual at the wrap between the two ends of the
            // cycle. The central 70% retains its full measured stride.
            const end=(frames-1)*stride
            const ease=x=>x*x*(3-2*x)
            for(let k=0;k<stride;k++) {
                const gap=samples[end+k]-samples[k]
                for(let j=0;j<frames;j++){
                    const u=j/(frames-1)
                    if(u>.15 && u<.85)continue
                    const gain=.5*(1-ease(Math.min(u,1-u)/.15))
                    samples[j*stride+k]+=(u<.5?1:-1)*gain*gap
                }
                samples[end+k]=samples[k]
            }
        }
        if(hero && clip<=4) {
            // Recheck the interpolated bones after blending stride seams.
            for(let f=0;f<frames;f++) {
                const start=f*stride
                let low=samples[start+bones.length*12+4]-.012
                for(const v of soles) {
                    let y=0
                    for(let i=0;i<4 && v[44+i];i++){
                        const r=start+v[40+i]*12+4
                        y+=(v.readFloatLE(0)*samples[r]+v.readFloatLE(4)*samples[r+1]+v.readFloatLE(8)*samples[r+2]+samples[r+3])*v[44+i]/255
                    }
                    low=Math.min(low,y)
                }
                if(low<0) {
                    for(let r=0;r<bones.length;r++)samples[start+r*12+7]-=low
                    for(let r=0;r<3;r++)samples[start+bones.length*12+r*3+1]-=low
                }
            }
        }
        put(Buffer.from(samples.buffer))
    }
}
ints(0x33525357,actors.length)
actors.forEach(bakeActor)
writeFileSync(resolve(dest,'wanderers.wsrig'),Buffer.concat(parts))
writeFileSync(resolve(dest,'surfaces.png'),atlas.toBuffer('image/png'))

const metaIds=['heart_vessel','ancient_edge','traveler_boots','stamina_vessel','magnet_charm','rupee_blessing']
const art=[...weaponIds.map(weaponIcon),...blessingIds.map(blessingIcon),...kinds.map(enemyIcon),...metaIds.map(metaUpgradeIcon),
    ...['crest','audioOn','audioOff','pause','play','restart','dash','swords','hourglass','spark','heartFull','scroll','rupee','shrine','codex','windDash','veiled','close','studio','fullscreenEnter','fullscreenExit'].map(n=>ICONS[n]),
    heartIcon('half'),heartIcon('empty')]
const icons=createCanvas(1024,1024)
for(const [i,svg] of art.entries()) {
    const img=await loadImage(Buffer.from(svg.replace('<svg ','<svg width="128" height="128" ')))
    icons.getContext('2d').drawImage(img,(i%8)*128,(i>>3)*128,128,128)
}
writeFileSync(resolve(dest,'icons.png'),icons.toBuffer('image/png'))
