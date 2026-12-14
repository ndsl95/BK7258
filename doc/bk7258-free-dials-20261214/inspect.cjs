const fs=require('fs'),{chromium}=require('playwright'),sharp=require('sharp')
;(async()=>{
let b=await chromium.launch({channel:'msedge',headless:true,args:['--disable-accelerated-2d-canvas']})
try{
let p=await b.newPage()
await p.goto(require('url').pathToFileURL(require('path').resolve('index.html')).href)
await p.evaluate(()=>window.ready)
let data=await p.evaluate(()=>{
 let cv=document.createElement('canvas'),g=cv.getContext('2d',{willReadFrequently:true})
 let shots=ids.map(id=>{draw(cv,id,0,{speed:128,current:-188.8,soc:false,right:true,alert:true},1);return cv.toDataURL().split(',')[1]})
 ground=()=>{}; const wrapped=['numeral','signals','text','device','speedScale']
 let fns={numeral,signals,text,device,speedScale},out=[]
 for(let id of ids)for(let speed of [68,128,100,158]){
 let owner=new Uint8Array(360*360),issues={},layer=0
 function grab(name,fn,args){
  if(layer)return fn(...args)
  layer=1
  c.save();c.resetTransform();c.clearRect(-540,-540,1440,1440);c.restore();fn(...args)
  let values=new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  let tag=wrapped.indexOf(name)+1
  for(let j=0;j<values.length;j++)if(values[j]>>>24>70){
   let x=j%360,y=Math.floor(j/360)
   if(Math.hypot(x-179.5,y-179.5)>178.5)issues[name+' edge']=[x,y]
   if(owner[j])issues[wrapped[owner[j]-1]+'-'+name]=[x,y]
   owner[j]=tag
  }
  layer=0
 }
 numeral=(...a)=>grab('numeral',fns.numeral,a);signals=(...a)=>grab('signals',fns.signals,a)
 text=(...a)=>grab('text',fns.text,a);device=(...a)=>grab('device',fns.device,a);speedScale=(...a)=>grab('speedScale',fns.speedScale,a)
 draw(cv,id,0,{speed,current:-188.8,soc:false,right:true,alert:true},1)
 if(Object.keys(issues).length)out.push([id,speed,issues])
 }
 return {out,shots}
})
console.log(JSON.stringify(data.out))
await sharp({create:{width:1840,height:2944,channels:3,background:'#111314'}}).composite(data.shots.map((v,i)=>({input:Buffer.from(v,'base64'),left:i%5*368+4,top:Math.floor(i/5)*368+4}))).jpeg({quality:94}).toFile('stress.jpg')
await sharp('stress.jpg').resize(1300).toFile('stress-small.jpg')
}finally{await b.close()}
})()
