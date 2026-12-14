const fs=require('fs')
module.exports=async p=>{
 await p.evaluate(()=>{
  pause();let work=makeCanvas(),canvas=makeCanvas(1080,720),g=canvas.getContext('2d')
  g.imageSmoothingQuality='high'
  window.frameToJPEG=i=>{
   let value=cycle(i/240,75)
   for(let j=0;j<3;j++)for(let row=0;row<2;row++){
    render(work,scenes[j],value,75,row?'sky':'dial',2)
    g.drawImage(work,j*360,row*360,360,360)
   }
   return canvas.toDataURL('image/jpeg',.975).split(',')[1]
  }
 })
 let dest=fs.createWriteStream('frames.mjpg')
 for(let i=0;i<240;i++){
  let data=await p.evaluate(i=>frameToJPEG(i),i)
  if(!dest.write(Buffer.from(data,'base64')))await new Promise(ok=>dest.once('drain',ok))
 }
 await new Promise(ok=>dest.end(ok))
}
