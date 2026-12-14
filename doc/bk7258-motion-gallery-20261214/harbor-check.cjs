const fs=require('fs')
module.exports=async p=>{
 let images=await p.evaluate(()=>{
  const o=makeCanvas(),out=makeCanvas(1080,720),g=out.getContext('2d'),result={}
  g.imageSmoothingQuality='high'
  for(let i=0;i<6;i++){
   let v=[0,38,75][i%3]
   render(o,4,v,75,i<3?'sky':'dial',2,null,.37)
   if(i===2)result['harbor-detail']=o.toDataURL('image/png')
   g.drawImage(o,(i%3)*360,i<3?0:360,360,360)
  }
  result['harbor-stages']=out.toDataURL('image/png')
  return result
 })
 for(let [id,u] of Object.entries(images))fs.writeFileSync(id+'.png',Buffer.from(u.split(',')[1],'base64'))
}
