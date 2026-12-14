const {chromium}=require('playwright')
;(async()=>{
let b=await chromium.launch({channel:'msedge',headless:true,args:['--disable-accelerated-2d-canvas']})
try{
let p=await b.newPage()
await p.goto(require('url').pathToFileURL(require('path').resolve('index.html')).href)
await p.evaluate(()=>window.ready)
let collisions=await p.evaluate(()=>{
 const cv=document.createElement('canvas')
 cv.getContext('2d',{willReadFrequently:true})
 let out=[]
 for(let id of ids){
  let keepScale=speedScale,keepGround=ground
  ground=()=>{};speedScale=()=>{}
  let collision=[]
  for(let speed of [0,68,88,100,108,118,128,138,148,158,...Array.from({length:([7,9,28].includes(id)?48:20)},(_,i)=>(i+1)*160/([7,9,28].includes(id)?48:20))]){
   draw(cv,id,0,{speed:Math.floor(speed),soc:false,current:-128.6,right:true,alert:true},1)
   let a=new Uint32Array(c.getImageData(0,0,360,360).data.buffer)
   c.clearRect(0,0,360,360);keepScale()
   let m=new Uint32Array(c.getImageData(0,0,360,360).data.buffer),h=[]
   for(let i=0;i<m.length;i++)if((m[i]>>>24)>64&&(a[i]>>>24)>64)h.push([i%360,Math.floor(i/360)])
   if(h.length)collision.push([speed,h.length,...h[Math.floor(h.length/2)]])
  }
  speedScale=keepScale;ground=keepGround
  if(collision.length)out.push([id,collision.length,collision.sort((a,b)=>b[1]-a[1])[0]])
 }
 return out
})
console.log(JSON.stringify(collisions));if(collisions.length)process.exitCode=1
}finally{await b.close()}
})()
