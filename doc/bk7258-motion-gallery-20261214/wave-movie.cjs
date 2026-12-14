const {spawn}=require('child_process'),{once}=require('events')
module.exports=async p=>{
 const encoder=spawn(process.env.FFMPEG||'ffmpeg',['-v','error','-y','-f','mjpeg','-framerate','30','-i','pipe:0','-c:v','libx264','-crf','15','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart','wave.mp4'],{stdio:['pipe','inherit','inherit'],windowsHide:true})
 const complete=once(encoder,'exit')
 await p.evaluate(()=>{
  const work=makeCanvas(),out=makeCanvas(1200,600),g=out.getContext('2d')
  g.imageSmoothingQuality='high'
  window.waveFrame=i=>{
   let v=cycle(i/300,75)
   g.fillStyle='#0d1019';g.fillRect(0,0,1200,600)
   for(let j=0;j<2;j++){
    render(work,2,v,75,j?'dial':'sky')
    g.drawImage(work,j*600+8,8,584,584)
   }
   return out.toDataURL('image/jpeg',.95).split(',')[1]
  }
 })
 let frames=[]
 try{
  for(let start=0;start<=150;start+=6){
   let list=await p.evaluate(start=>Array.from({length:Math.min(151-start,6)},(_,j)=>waveFrame(start+j)),start)
   for(let data of list)frames.push(Buffer.from(data,'base64'))
  }
  for(let image of [...frames,...frames.slice(1,-1).reverse()])if(!encoder.stdin.write(image))await once(encoder.stdin,'drain')
 }finally{encoder.stdin.end()}
 const [code]=await complete;if(code!==0)throw Error('video '+code)
}
