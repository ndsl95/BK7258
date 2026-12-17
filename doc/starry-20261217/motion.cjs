// Encode only the host captures. Preserve the same APNG palette and round mask as 43–108.
const fs=require('node:fs'),zlib=require('node:zlib')
const {paletteFor,quantizer,encode}=require('../bk7258-motion-gallery-20261214/apng.cjs').codec
process.chdir(process.argv[2] || __dirname)
async function run(){
 for(const [name,count,fps] of [['startup',36,24],['attitude',72,18]]){
  const data=zlib.gunzipSync(fs.readFileSync(name+'.raw.gz'))
  const n=360*360
  if(data.length!==2*n*count)throw Error(name)
  const frames=Array.from({length:count},(_,i)=>{
   const rgb=Buffer.alloc(n*3)
   for(let k=0;k<n;k++){
    const c=data.readUInt16LE(2*(i*n+k))
    rgb[3*k]=(c>>11)*255/31
    rgb[3*k+1]=((c>>5)&63)*255/63
    rgb[3*k+2]=(c&31)*255/31
   }
   return rgb
  })
  const palette=await paletteFor(frames)
  fs.writeFileSync(name+'.png',encode(frames.map(quantizer(palette)),palette,fps))
 }
}
run().catch(e=>{console.error(e);process.exitCode=1})
