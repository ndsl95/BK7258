const fs=require('fs')
module.exports=async p=>{
 let data=await p.evaluate(()=>{
  const work=makeCanvas(),out=makeCanvas(1080,720),g=out.getContext('2d'),result={}
  g.imageSmoothingQuality='high'
  for(let mode of ['sky','dial']){
   for(let [i,[v,time]] of [[0,0],[30,.16],[52,.29],[75,.33],[75,.5],[75,.63]].entries()){
    render(work,33,v,75,mode,2,null,0,0,time)
    if(i===4&&mode==='sky')result['autumn-art']=work.toDataURL('image/png')
    g.drawImage(work,360*(i%3),360*(i/3|0),360,360)
   }
   result['autumn-'+mode]=out.toDataURL('image/jpeg',.94)
  }
  return result
 })
 for(let [name,image] of Object.entries(data))fs.writeFileSync(name+(image.startsWith('data:image/png')?'.png':'.jpg'),Buffer.from(image.split(',')[1],'base64'))
}
