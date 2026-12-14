const fs=require('fs'),path=require('path'),{pathToFileURL}=require('url'),assert=require('assert/strict')
module.exports=async p=>{
 let previous=await p.context().browser().newPage({reducedMotion:'reduce'})
 await previous.goto(pathToFileURL(path.resolve('../bk7258-speed-art-20261214/index.html')).href)
 await previous.evaluate(()=>window.ready)
 function originalFrames(){
  let data=[],o=makeCanvas(360)
  for(let id of [1,3,19,21])for(let v of [0,38,75,123])for(let m of ['sky','dial']){
   render(o,id,v,75,m,1)
   let hash=17
   for(let color of new Uint32Array(o.getContext('2d').getImageData(0,0,360,360).data.buffer))hash=Math.imul(hash^color,16777619)
   data.push([id,v,m,hash])
  }
  return data
 }
 const earlier=await previous.evaluate(originalFrames)
 await previous.close()
 const now=await p.evaluate(originalFrames)
 assert.deepEqual(now,earlier)
 console.log('32 approved frame hashes preserved')
 for(let m of ['sky','dial']){
  const jpg=await p.evaluate(mode=>{
   const out=makeCanvas(1584,3672),g=out.getContext('2d'),o=makeCanvas()
   g.fillStyle='#0d1019';g.fillRect(0,0,out.width,out.height)
   g.imageSmoothingQuality='high';g.textAlign='center'
   g.font='bold 30px "Microsoft YaHei"';g.fillStyle='#f4ce8d'
   g.fillText('BK7258   /   36 套随速动效     ·     '+(mode==='dial'?'完整仪表':'纯背景')+'     ·     左 0    右 75 km/h',792,54)
   sets.slice(0,12).forEach((row,j)=>row.slice(1).forEach((id,i)=>{
    let x=528*i,y=80+j*298
    for(let a=0;a<2;a++){
     render(o,id,a*75,75,mode,2)
     g.drawImage(o,x+16+252*a,y,244,244)
    }
    g.font='22px "Microsoft YaHei"';g.fillStyle='#f2f1e9'
    g.fillText(pad(id)+'   '+names[id],x+264,y+275)
   }))
   return out.toDataURL('image/jpeg',.94).split(',')[1]
  },m)
  fs.writeFileSync(m+'.jpg',Buffer.from(jpg,'base64'))
 }
 console.log('Boundary warnings',await p.evaluate(()=>report.slice(0,10)))
}
