const fs=require('fs'), wasm=fs.readFileSync('generators.wasm')
const w=new WebAssembly.Instance(new WebAssembly.Module(wasm),{wasi_snapshot_preview1:{fd_close:()=>8,fd_write:()=>8,fd_seek:()=>8}}).exports
w._initialize()
function str(p){const a=Buffer.from(w.memory.buffer);return p?a.toString('utf8',p,a.indexOf(0,p)):''}
const list=[]
for(let id=1;id<=w.lastProtocol();id++){
 const name=str(w.protocol(id))
 if(!name)continue
 const variants={'-1':'Domyślny'}
 for(let m=1;m<=15;m++){let s=str(w.variant(id,m));if(s)variants[m]=s}
 list.push({id,name,variants})
 for(const m of Object.keys(variants))for(const power of [1,0]){
 const n=w.generate(id,m,power,1,22,0,-1,0,0,!power)
 if(!n||!(n&1)||w.carrier()<36000||w.carrier()>40000) throw Error(name)
 }
}
console.log(list.length,list.map(x=>x.name).join(' '))
const brands={}
for(const row of fs.readFileSync(process.argv[2],'utf8').split('\n')){
 const [,family,brand,models,,yes]=row.split('|').map(v=>v.replace(/\]\(https?:[^)]+\)/g,'').replace(/[\[*]/g,'').replace(/<br>/ig,' · ').trim())
 if(yes!='Yes')continue
 const ids=list.filter(({name})=>{
 const key=name.replaceAll('_','')
 if(key.startsWith('MITSUBISHIHEAVY'))return family=='MitsubishiHeavy'
 if(brand=='Teknopoint')return name=='TEKNOPOINT'
 return key.startsWith(family.toUpperCase())
 }).map(x=>x.id)
 if(!ids.length)throw Error(row)
 ;(brands[brand]??=[]).push({ids,models})
}
for(const {id,name} of list)if(!Object.values(brands).flat().some(b=>b.ids.includes(id)))throw Error(name)
console.log(Object.keys(brands).length,'brands')
fs.writeFileSync('generators.json',JSON.stringify({brands,list,wasm:wasm.toString('base64')}))
