const fs=require('fs')
module.exports=async p=>{
 for(let [name,speeds] of [['wave-stages',[0,15,30,45,52,60,67,75,120]],['wave-dial',[0,15,30,45,52,60,67,75,160]]]){
 const data=await p.evaluate(([speeds,mode])=>{
 const work=makeCanvas(),out=makeCanvas(1080),g=out.getContext('2d')
 g.imageSmoothingQuality='high'
 speeds.forEach((v,i)=>{
  render(work,2,v,75,mode)
  const x=(i%3)*360,y=360*Math.floor(i/3)
  g.drawImage(work,x,y,360,360)
  g.font='bold 17px Arial';g.fillStyle='#f5d897';g.fillText(v,x+10,y+26)
 })
 return out.toDataURL('image/jpeg',.96).split(',')[1]
 },[speeds,name==='wave-dial'?'dial':'sky'])
 fs.writeFileSync(name+'.jpg',Buffer.from(data,'base64'))
 }
}
