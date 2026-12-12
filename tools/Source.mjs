// Read the supplied source checkout without writing into it. Only used
// by offline verification and asset cooking, never linked into the game.
import { register, createRequire } from 'node:module'
import { resolve, dirname } from 'node:path'
import { fileURLToPath, pathToFileURL } from 'node:url'
const here=dirname(fileURLToPath(import.meta.url))
export const source=resolve(process.argv[2]||resolve(here, '../../t3-botw-survivors'))
const requireSource=createRequire(resolve(source,'package.json'))
const typescript=pathToFileURL(requireSource.resolve('typescript')).href
const loader=`
import ts from '${typescript}'
import {readFile} from 'node:fs/promises'
export async function resolve(name,context,next) {
  if(name.startsWith('.') && context.parentURL?.endsWith('.ts')) {
    if(name.endsWith('.js')) name=name.slice(0,-3)+'.ts'
    else if(!name.endsWith('.ts')) name+='.ts'
  }
  return next(name,context)
}
export async function load(url,context,next) {
  if(!url.endsWith('.ts')) return next(url,context)
  const text=await readFile(new URL(url),'utf8')
  return {format:'module', shortCircuit:true, source:ts.transpileModule(text,{
      compilerOptions:{target:ts.ScriptTarget.ES2022, module:ts.ModuleKind.ESNext, useDefineForClassFields:false}
  }).outputText}
}`
register('data:text/javascript,'+encodeURIComponent(loader))
export const read=name=>import(pathToFileURL(resolve(source,'src',name+'.ts')).href)
