// Compile the game's vector emblem into native Windows icon resources.
// ICO directories support unmodified PNG entries up to 256 px.
import { createCanvas, loadImage } from '@napi-rs/canvas'
import { readFileSync, writeFileSync } from 'node:fs'
const assets = new URL('../assets/',import.meta.url)
const emblem = readFileSync(new URL('icon.svg',assets),'utf8')
const sizes=[16,20,24,32,40,48,64,96,128,256]
const directory=Buffer.alloc(6+16*sizes.length)
directory.writeUInt16LE(1,2)
directory.writeUInt16LE(sizes.length,4)
const payload=[]
let offset=directory.length
for(const [k,size] of sizes.entries()){
    const src=emblem.replace('width="256" height="256"','width="'+size+'" height="'+size+'"')
    const canvas=createCanvas(size,size)
    canvas.getContext('2d').drawImage(await loadImage(Buffer.from(src)),0,0,size,size)
    const png=canvas.toBuffer('image/png')
    const i=6+16*k
    directory[i]=directory[i+1]=size===256?0:size
    directory.writeUInt16LE(1,i+4)
    directory.writeUInt16LE(32,i+6)
    directory.writeUInt32LE(png.length,i+8)
    directory.writeUInt32LE(offset,i+12)
    payload.push(png)
    offset+=png.length
}
writeFileSync(new URL('wildsong.ico',assets),Buffer.concat([directory,...payload]))
