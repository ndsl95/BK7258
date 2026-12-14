const {spawn}=require('child_process'),{once}=require('events')
module.exports=async p=>{
 const single=process.env.ZODIAC_ONLY?[6,'zodiac-group']:process.env.HARBOR_ONLY?[5,'harbor-group']:
              process.env.HORSE_ONLY?[1,'horse-group']:process.env.INTRO_ONLY?[0,'intro']:null
 const encoder=spawn(process.env.FFMPEG||'ffmpeg',['-v','error','-y','-f','mjpeg','-framerate','24','-i','pipe:0','-c:v','libx264','-crf','15','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart',(single?single[1]:'gallery')+'.mp4'],{stdio:['pipe','inherit','inherit'],windowsHide:true})
 const complete=once(encoder,'exit')
 await p.evaluate(()=>{
  let out=makeCanvas(1280,560),g=out.getContext('2d'),work=makeCanvas()
  g.imageSmoothingQuality='high'
  let stride=0,wind=0
  window.shot=(k,frame)=>{
   let v=cycle(frame/144,75),pr=track(v,75)
   if(k===1){
    stride=(stride+horseRate(pr)/24)%1
    wind=(wind+windRate(pr)/24)%1
   }
   g.fillStyle='#0d1019';g.fillRect(0,0,1280,560)
   function label(tx,x,y,size,col='#f7f4ed',anchor='center'){
    g.textAlign=anchor;g.fillStyle=col;g.font='500 '+size+'px "Microsoft YaHei",sans-serif';g.fillText(tx,x,y)
   }
   label('BK7258    /    '+pad(k+1)+'  ·  '+sets[k][0],52,46,23,'#f4ce8d','left')
   label('模拟车速   '+Math.round(v)+' km/h',1228,46,22,'#fcf4e2','right')
   g.fillStyle='#3a4355';g.fillRect(447,33,386,6);g.fillStyle='#efbc6e';g.fillRect(447,33,386*pr,6)
   sets[k].slice(1).forEach((id,j)=>{
    const x=232+408*j
    render(work,id,v,75,'dial',2,null,frame/144,stride,wind)
    g.drawImage(work,x-180,84,360,360)
    g.beginPath();g.arc(x,264,181,0,tau);g.lineWidth=2;g.strokeStyle='#545e71';g.stroke()
    label(pad(id)+'   '+names[id],x,492,24)
    label(meta[id][2],x,527,16,'#b1bacc')
   })
   return out.toDataURL('image/jpeg',.94).split(',')[1]
  }
 })
 try{
  for(let k=single?single[0]:0;k<(single?single[0]+1:12);k++){
   let frames=[],count=(k<=1||k===5)?144:73
   for(let start=0;start<count;start+=8){
    let data=await p.evaluate(([k,start,count])=>Array.from({length:Math.min(8,count-start)},(_,i)=>shot(k,start+i)),[k,start,count])
    for(let item of data)frames.push(Buffer.from(item,'base64'))
   }
   for(let image of ((k<=1||k===5)?frames:[...frames,...frames.slice(1,-1).reverse()]))if(!encoder.stdin.write(image))await once(encoder.stdin,'drain')
   console.log(k+1,'/12')
  }
 }finally{encoder.stdin.end()}
 const [code]=await complete;if(code!==0)throw Error('video '+code)
}
