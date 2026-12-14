const {spawn}=require('child_process'),{once}=require('events')
module.exports=async p=>{
 const encoder=spawn(process.env.FFMPEG||'ffmpeg',['-v','error','-y','-f','mjpeg','-framerate','30','-i','pipe:0','-c:v','libx264','-crf','15','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart','horse.mp4'],{stdio:['pipe','inherit','inherit'],windowsHide:true})
 const done=once(encoder,'exit')
 await p.evaluate(()=>{
  const work=makeCanvas(),out=makeCanvas(1080,540),g=out.getContext('2d')
  g.imageSmoothingQuality='high'
  let stride=0
  window.horseFrame=i=>{
   const t=i/300,v=75*ease((Math.min(t,1-t)-.02)/.345)
   stride=(stride+horseRate(v/75)/30)%1
   for(let j=0;j<2;j++){
    render(work,35,v,75,j?'dial':'sky',2,null,0,stride)
    g.drawImage(work,j*540,0,540,540)
   }
   return out.toDataURL('image/jpeg',.95).split(',')[1]
  }
 })
 try{
  for(let start=0;start<300;start+=10){
   const data=await p.evaluate(start=>Array.from({length:10},(_,i)=>horseFrame(start+i)),start)
   for(let item of data)if(!encoder.stdin.write(Buffer.from(item,'base64')))await once(encoder.stdin,'drain')
  }
 }finally{encoder.stdin.end()}
 const [code]=await done
 if(code)throw Error('encoder '+code)
}
