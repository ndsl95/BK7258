const fs=require('fs')
module.exports=async p=>{
 let data=await p.evaluate(()=>{
  const work=makeCanvas(),out=makeCanvas(1280,960),g=out.getContext('2d'),result={}
  g.imageSmoothingQuality='high'
  for(let mode of ['sky','dial']){
   for(let i=0;i<12;i++){
    render(work,35,75,75,mode,2,null,0,i/12)
    if(i===1&&mode==='sky')result['horse-art']=work.toDataURL('image/png')
    g.drawImage(work,320*(i%4),320*(i/4|0),320,320)
   }
   result['horse-'+mode]=out.toDataURL('image/jpeg',.94)
  }
  render(work,35,0,75,'sky')
  result['horse-zero']=work.toDataURL('image/png')
  return result
 })
 for(let [name,image] of Object.entries(data))fs.writeFileSync(name+(image.startsWith('data:image/png')?'.png':'.jpg'),Buffer.from(image.split(',')[1],'base64'))
}
