const fs=require('fs'),path=require('path'),{pathToFileURL}=require('url')
process.chdir(__dirname)
const base='../bk7258-free-dials-20261214/',read=f=>fs.readFileSync(f,'utf8').replace(/^\uFEFF/,'')
let embedded={}
for(let f of fs.readdirSync(base+'assets')){
 if(!/^\d\d\.(webp|png)$/.test(f))continue
 embedded[f]='data:image/'+f.split('.')[1]+';base64,'+fs.readFileSync(base+'assets/'+f).toString('base64')
}
function part(src,a,b){
 let i=src.indexOf(a),j=src.indexOf(b,i)
 if(i<0||j<i)throw Error(a+' .. '+b)
 return src.slice(i,j)
}
let draw=read(base+'draw.js'),dials=read(base+'dials.js'),sun=read('../bk7258-starry-sun-20261214/sun.js')
let code=[read(base+'names.js'),'const embedded='+JSON.stringify(embedded),
 part(draw,'const spec=','function ground('),part(draw,'function numeral(','function marginArt').replace('has(20,22,23,25','has(9,10,11,13,14,15,17,18,20,22,23,25'),
 dials.replace('function speedScale(){','function speedScale(){ if(n===23)return zodiacScale()')
      .replaceAll(',23,f,800,limit,3.4)',',n===23?19:23,f,800,n===23?72:limit,3.4)')
      .replace('let f=has(2,4,5,8','let f=has(2,5,8').replace('art?2.7:0','art||has(9,10,17)?2.7:0').replace(" if(n===19){arc(104,241,41,'#aef6df',1.5)}",""),
 part(sun,'const SX','function ground('),part(sun,'function gauge(','function paint('),read('motion.js'),read('wave.js'),read('river.js'),read('horse.js'),read('autumn.js'),read('harbor.js'),read('zodiac.js'),read('scenes.js')].join('\n')
fs.writeFileSync('index.html',read('view.html').replace('/*SOURCE*/',()=>code))
if(process.argv.length>2)(async()=>{
 const browser=await require('playwright').chromium.launch({channel:'msedge',headless:true,args:['--disable-accelerated-2d-canvas']})
 try{
 let p=await browser.newPage({viewport:{width:1380,height:866},reducedMotion:'reduce'}),errors=[]
 p.on('pageerror',e=>{console.error(e);errors.push(e.message)})
 await p.goto(pathToFileURL(path.resolve('index.html')).href)
 await p.evaluate(()=>window.ready)
 if(errors.length)throw Error(errors.join())
 for(let tool of process.argv.slice(2))await require('./'+tool+'.cjs')(p,errors)
 if(errors.length)throw Error(errors.join())
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
