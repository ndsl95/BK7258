const fs=require('fs'),{chromium}=require('playwright'),sharp=require('sharp')
const {pathToFileURL}=require('url'),path=require('path')
process.chdir(__dirname)
const base='../bk7258-free-dials-20261214/',read=f=>fs.readFileSync(f,'utf8')
const ids=[3,19,21,1]
let embedded={}
for(let id of ids)for(let type of ['png','webp']){
 let f=String(id).padStart(2,'0')+'.'+type
 embedded[f]='data:image/'+type+';base64,'+fs.readFileSync(base+'assets/'+f).toString('base64')
}
const part=(src,a,b)=>src.slice(src.indexOf(a),src.indexOf(b))
let draw=read(base+'draw.js'),dials=read(base+'dials.js'),sun=read('../bk7258-starry-sun-20261214/sun.js')
let code=['const names={1:1,3:3,19:19,21:21},embedded='+JSON.stringify(embedded),
 part(draw,'const spec=','function abstract('),part(draw,'function numeral(','function marginArt'),
 dials.replace(" if(n===19){arc(104,241,41,'#aef6df',1.5)}",""),
 part(sun,'const SX','function ground('),part(sun,'function gauge(','function paint('),read('motion.js')].join('\n')
const view=fs.existsSync('view.html')?read('view.html'):'<!doctype html><meta charset=utf-8><script>/*SOURCE*/\nwindow.ready=prepare()</script>'
fs.writeFileSync('index.html',view.replace('/*SOURCE*/',()=>code))
;(async()=>{
 let browser=await chromium.launch({channel:'msedge',headless:true,args:['--disable-accelerated-2d-canvas']})
 try{
 let p=await browser.newPage({viewport:{width:1380,height:866},reducedMotion:'reduce'}),errors=[]
 p.on('pageerror',e=>{console.error(e);errors.push(e.message)})
 await p.goto(pathToFileURL(path.resolve('index.html')).href)
 await p.evaluate(()=>window.ready)
 if(errors.length)throw Error(errors.join())
 await p.evaluate(()=>{
   window.work=makeCanvas();window.dst=makeCanvas(360)
   window.snapshot=(id,v,mode)=>{
    render(work,id,v,75,mode,2)
    let g=dst.getContext('2d');g.imageSmoothingQuality='high';g.drawImage(work,0,0,360,360)
    return dst.toDataURL().split(',')[1]
   }
 })
 for(let mode of ['sky','dial']){
  let parts=[]
  for(let id of ids)for(let v of [0,38,75]){
   let input=Buffer.from(await p.evaluate(([id,v,m])=>snapshot(id,v,m),[id,v,mode]),'base64')
   if(v===75)fs.writeFileSync(mode+'-'+id+'.png',input)
   parts.push({input,left:parts.length%3*370+5,top:Math.floor(parts.length/3)*370+5})
  }
  await sharp({create:{width:1110,height:1480,channels:3,background:'#0d1019'}}).composite(parts).png().toFile(mode+'.png')
 }
 if(fs.existsSync('verify.cjs'))await require('./verify.cjs')(p,errors)
 if(process.argv.includes('--video'))await require('./video.cjs')(p)
 if(errors.length)throw Error(errors.join())
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
