const fs=require('fs')
module.exports=async p=>{
 const img=await p.evaluate(()=>{
  const o=makeCanvas(),out=makeCanvas(1080,720),g=out.getContext('2d')
  g.imageSmoothingQuality='high'
  for(let [i,v] of [0,40,80,120,160,null].entries()){
   render(o,23,v,75,'dial',2)
   g.drawImage(o,i%3*360,Math.floor(i/3)*360,360,360)
  }
  return out.toDataURL('image/png')
 })
 fs.writeFileSync('zodiac-stages.png',Buffer.from(img.split(',')[1],'base64'))
}
