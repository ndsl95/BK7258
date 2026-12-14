const fs=require('fs'),sharp=require('sharp'),{chromium}=require('playwright'),{pathToFileURL}=require('url'),path=require('path')
process.chdir(__dirname)
const read=p=>fs.readFileSync(p,'utf8')
const all=Object.fromEntries(fs.readdirSync('assets').map(f=>[f,'data:image/'+f.split('.')[1]+';base64,'+fs.readFileSync('assets/'+f).toString('base64')]))
const panel=fs.existsSync('viewer.html')?read('viewer.html'):'<!doctype html><meta charset="utf-8"><body><!--JS-->'
fs.writeFileSync('index.html',panel.replace('<!--JS-->',()=>'<script>const embedded='+JSON.stringify(all)+';\n'+read('names.js')+'\n'+read('draw.js')+'\n'+read('dials.js')+'\n</script>'))
const file=f=>pathToFileURL(path.resolve(f)).href
const homeOnly=process.argv.includes('--home'),sample=process.argv.includes('--sample')
;(async()=>{
 let browser=await chromium.launch({channel:'msedge',headless:true,args:['--disable-accelerated-2d-canvas']})
 try{
 let p=await browser.newPage({viewport:{width:1450,height:940}}),errors=[]
 p.on('pageerror',e=>errors.push(e.toString()))
 await p.goto(file('index.html'));await p.evaluate(async()=>{if(window.ready)await window.ready;else await init()})
 let list=await p.evaluate(()=>ids)
 if(list.length!==40||list.includes(32)||list.includes(40))throw Error('scope')
 let layout=homeOnly?5:7,rows=[],big=[]
 for(let [idx,id] of list.entries()){
  if(sample&&![1,2,3,6,13,14,19,22,34,35].includes(id))continue
  const dest='pages/'+String(id).padStart(2,'0')
  fs.mkdirSync(dest,{recursive:true})
  let frames=await p.evaluate(([id,homeOnly])=>{
   let canvas=document.createElement('canvas'),out=document.createElement('canvas');out.width=out.height=360
   let g=out.getContext('2d');g.imageSmoothingQuality='high'
   return (homeOnly?titles.slice(0,1):titles).map((name,i)=>{draw(canvas,id,i);g.clearRect(0,0,360,360);g.drawImage(canvas,0,0,360,360);return out.toDataURL().split(',')[1]})
  },[id,homeOnly])
  for(let [i,data] of frames.entries()){
   let input=Buffer.from(data,'base64')
   fs.writeFileSync(dest+'/'+(i===6?'05a':'0'+(i+1))+'.png',input)
   if(i===0)big.push({input,left:(idx%5)*368+4,top:Math.floor(idx/5)*368+4})
   if(sample)rows.push({input,left:i*368,top:Math.floor(rows.length/7)*368})
  }
 }
 const sheet=(arr,w,h,f)=>sharp({create:{width:w,height:h,channels:3,background:'#12151c'}}).composite(arr).jpeg({quality:93,chromaSubsampling:'4:4:4'}).toFile(f)
 if(sample)await sheet(rows,2576,rows.length/7*368,'sample.jpg')
 else await sheet(big,1840,2944,'homes.jpg')
 console.log('warnings',await p.evaluate(()=>report.slice(0,25)),errors)
 if(fs.existsSync('checks.cjs')&&!sample&&!homeOnly)await require('./checks.cjs')(p,errors)
 if(errors.length)throw Error(errors.join(','))
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
