// Node 22.2+ with sharp. Render with render.sh before encoding.
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib')
const {Worker,isMainThread,workerData}=require('node:worker_threads')
const assert=require('node:assert/strict')
const input=process.env.ROUND_FRAME_DIR||path.join(__dirname,'frames')
const output=process.env.ROUND_APNG_DIR||path.join(__dirname,'../showcase/round66/home')
fs.mkdirSync(output,{recursive:true})
const count=72,fps=18,size=360*360
async function render(ids){
 const {preview,encode}=require('../bk7258-motion-gallery-20261214/apng.cjs').codec
 const lut=new Uint8Array(65536*3)
 for(let v=0;v<65536;v++){
  lut[v*3]=(v>>11)*255/31;lut[v*3+1]=((v>>5)&63)*255/63;lut[v*3+2]=(v&31)*255/31
 }
 for(const id of ids.flatMap(i=>[32,40].includes(i)?[i,i+"-bg"]:[i])){
  const data=zlib.gunzipSync(fs.readFileSync(path.join(input,id+'.raw.gz')))
  assert.equal(data.length,count*size*2)
  const frames=Array.from({length:count},(_,n)=>{
   const rgb=Buffer.allocUnsafe(size*3)
   for(let j=0,k=0,m=n*size*2;j<size;j++,m+=2){
    const i=3*(data[m]+(data[m+1]<<8))
    rgb[k++]=lut[i];rgb[k++]=lut[i+1];rgb[k++]=lut[i+2]
   }
   return rgb
  })
  const layout=id===1?'starry':[32,40].includes(id)?'landscape':'home'
  const {colors:palette,indices}=await preview(frames,layout)
  // Keep the fallback frame moving, with a two-digit speed.
  const offset=18
  const png=encode([...indices.slice(offset),...indices.slice(0,offset)],palette,fps)
  fs.writeFileSync(path.join(output,id+'.png'),png)
  console.log(id,png.length)
 }
}
if(isMainThread){
 const selected=process.argv.slice(2).map(Number)
 const ids=selected.length?selected:Array.from({length:66},(_,i)=>43+i)
 assert(ids.every(id=>Number.isInteger(id)&&([1,32,40].includes(id)||id>=43&&id<=108)))
 const n=Math.min(ids.length,5)
 for(let k=0;k<n;k++)new Worker(__filename,{workerData:ids.filter((_,i)=>i%n===k)})
}else render(workerData).catch(e=>{throw e})
