// Optional offline oracle. Only the numeric checkpoints are required by CTest.
// node tools/Reference.mjs <path to supplied game>
import { read } from './Source.mjs'
import { writeFileSync } from 'node:fs'
import { resolve,dirname } from 'node:path'
import { fileURLToPath } from 'node:url'
const {GameplayEngine}=await read('gameplay/GameplayEngine')
const {weaponIds,weaponSlot}=await read('gameplay/upgrades')
const idle={moveX:0,moveZ:0,dashPressed:false}
const here=dirname(fileURLToPath(import.meta.url))
const fixture=[]
const hits=[]
const extended=process.argv.includes('--extended')
const timeline=extended||process.argv.includes('--journey')
const staged=process.argv.includes('--report')||timeline
const record=(...values)=>fixture.push(values.join(' '))

// Use the original test suite's single-relic setup. Healthy targets
// survive the whole trial so an early kill never changes later encounters.
if(!timeline) for(const [id,kind] of weaponIds.entries()) for(let stage=1;stage<=8;stage++){
    const game=new GameplayEngine(103+id*8+stage)
    game.startRun()
    const sim=game.sim,w=sim.world,p=w.player
    w.enemies=[]; w.weapons=[]; w.pots=[]; w.obstacles=[]
    game.waves.spawnIn=1000
    p.invulnTimer=1000; p.xpToNext=99999
    const relic=weaponSlot(kind,Math.min(5,stage))
    relic.evolved=stage===6 || stage===8
    w.weapons=[relic]
    for(let i=0;i<9;i++){
        const enemy=game.waves.spawn(sim,'boko',1.63+.746*i,.14+2.285*i)
        enemy.hp=enemy.maxHp=20000
    }
    // Stages 7 and 8 exercise level five and Evolution while moving.
    const moves=[[.8,.6],[-.6,.8],[-.8,-.6],[.6,-.8]]
    let contacts=0,crits=0,peak=0,hash=2166136261
    const fold=n=>{ hash=Math.imul(hash^n,16777619)>>>0 }
    for(let step=1;step<=360;step++){
        const [moveX,moveZ]=moves[Math.floor((step-1)/90)]
        game.stepLive(1/60,stage<=6?idle:{moveX,moveZ,dashPressed:step%90===9})
        for(const e of w.events) if(e.type==='enemy_hit') {
            contacts++; if(e.crit) crits++
            fold(step); fold(e.enemyId); fold(e.damage); fold(e.crit?1:0)
            fold(Math.round(e.x*1000)); fold(Math.round(e.z*1000))
            if(staged) hits.push([id+'-'+stage,step,e.enemyId,e.damage,e.crit?1:0,e.x.toFixed(3),e.z.toFixed(3)].join(' '))
        }
        peak=Math.max(peak,w.projectiles.length)
        if([30,90,180,360].includes(step))
            record(id,stage,step,Math.round(w.elapsed*60),relic.totalDamage,contacts,crits,peak,hash)
    }
}
const data=fixture.join('\n')+'\n'
if(!staged) {
    writeFileSync(resolve(here,'../tests/reference.txt'),data)
    console.log('Wrote',fixture.length,'combat checkpoints.')
} else if(!timeline) {
    console.log(hits.join('\n'))
}

const game=new GameplayEngine(12)
game.startRun()
const rows=[]
function fingerprint(){
    let hash=2166136261
    return {
        add(...values){for(const v of values) hash=Math.imul(hash^v,16777619)>>>0},
        at(v){this.add(Math.round(v.x*1000),Math.round(v.z*1000))},
        get value(){return hash}
    }
}
const state=fingerprint(),contact=fingerprint(),loot=fingerprint(),shots=fingerprint()
let attacks=0
let world=game.getLiveSnapshot()
for(let turn=0;turn<5500 && world.phase==='playing';turn++){
    const shrine=world.shrines.find(s=>s.status==='active'||s.status==='charging')
    const boss=world.enemies.find(e=>e.isBoss)
    const a=turn*.05
    const target=boss?{x:boss.x+7*Math.sin(a),z:boss.z+7*Math.cos(a)}:
        shrine??{x:12*Math.sin(a*.5),z:12*Math.cos(a*.5)}
    const dx=target.x-world.player.x,dz=target.z-world.player.z
    const dist=Math.max(1,Math.hypot(dx,dz))
    game.stepLive(1/12,{moveX:dx/dist,moveZ:dz/dist,dashPressed:false})
    const p=world.player
    state.add(turn,Math.round(world.elapsed*60),p.hp,p.kills,p.level,p.xp,
        world.enemies.length,world.projectiles.length,world.pickups.length,
        world.weapons.reduce((sum,r)=>sum+r.totalDamage,0))
    state.at(p)
    for(const e of world.enemies){state.add(e.id,e.hp); state.at(e)}
    for(const e of world.events) if(e.type==='enemy_hit'){
        contact.add(turn,e.enemyId,e.damage,e.crit?1:0)
        contact.at(e)
        attacks++
    }
    for(const d of world.pickups){loot.add(d.id,d.value); loot.at(d)}
    for(const b of world.projectiles){shots.add(b.id); shots.at(b)}
    if(turn===5499 || (turn+1)%60===0 || world.phase==='victory' || world.phase==='defeat')
        rows.push([turn,Math.round(world.elapsed*60),state.value,contact.value,loot.value,shots.value,attacks].join(' '))
    if(timeline && turn>=Number(process.argv[4]) && turn<=Number(process.argv[5])){
        for (const e of world.events) if (e.type==='enemy_hit') console.log('hit',e.enemyId,e.x,e.z,e.dirX,e.dirZ,e.damage,e.weaponId)
        for (const e of world.enemies) console.log('foe',e.id,e.x.toFixed(7),e.z.toFixed(7),e.vx.toFixed(6),e.vz.toFixed(6),e.hp)
        for (const b of world.projectiles) console.log('spell',b.kind,b.age.toFixed(6),b.x.toFixed(7),b.z.toFixed(7))
    }
    if(timeline){
        const p=world.player,e=world.enemies
        console.log(turn,Math.round(world.elapsed*60),p.hp,p.kills,p.level,p.xp,
            e.length,world.projectiles.length,world.pickups.length,
            e.reduce((x,v)=>x+v.hp,0),world.weapons.reduce((x,v)=>x+v.totalDamage,0),
            ...[p.x,p.z,e.reduce((x,v)=>x+v.x,0),e.reduce((x,v)=>x+v.z,0)].map(x=>x.toFixed(5)))
    }
    if(world.phase==='victory'){
        console.log('Victory',turn+1,'inputs,',world.elapsed.toFixed(3),'s, HP',p.hp,'level',p.level,'kills',p.kills,attacks,'hits')
        if(timeline && !extended)break
        game.continueEndless()
    }
    if(world.phase==='levelup'){
        const offers=world.upgradeChoices
        const pick=offers.find(c=>c.isEvolution)??offers.find(c=>c.kind==='weapon'&&c.isNew)??
                   offers.find(c=>c.kind==='weapon')??offers[0]
        if(!game.chooseUpgrade(pick.id))throw Error('Draft failed')
    }
}
if(!staged) writeFileSync(resolve(here,'../tests/journey.txt'),rows.join('\n')+'\n')
console.log('Source full run', world.phase, world.elapsed.toFixed(3), world.player.hp,
    world.player.level,world.player.kills,world.shrines.filter(s=>s.status==='completed').length)
