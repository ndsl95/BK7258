const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib'),sharp=require('sharp')
const {pathToFileURL}=require('node:url')
function checkFile(file){
 const png=fs.readFileSync(file)
 assert.equal(png.subarray(0,8).toString('hex'),'89504e470d0a1a0a')
 let pos=8,total=0,frames=0,seconds=0,seq=0,tag
 while(pos<png.length){
  const len=png.readUInt32BE(pos),end=pos+8+len
  tag=png.toString('ascii',pos+4,pos+8)
  const data=png.subarray(pos+8,end)
  assert.equal(zlib.crc32(png.subarray(pos+4,end)),png.readUInt32BE(end),file)
  if(tag==='IHDR'){
   assert.equal(data.readUInt32BE(),360)
   assert.equal(data.readUInt32BE(4),360)
  }
  if(tag==='acTL'){
   total=data.readUInt32BE()
   assert.equal(data.readUInt32BE(4),0)
  }
  if(tag==='fcTL'||tag==='fdAT')assert.equal(data.readUInt32BE(),seq++)
  if(tag==='fcTL'){
   seconds+=data.readUInt16BE(20)/data.readUInt16BE(22)
   frames++
  }
  pos=end+4
 }
 assert.equal(tag,'IEND')
 assert.equal(frames,total)
 assert(frames>1&&Math.abs(seconds-4)<1e-6,file)
 return png.length
}
module.exports=async page=>{
 const base=path.resolve('../..'),md=fs.readFileSync(path.join(base,'README.md'),'utf8')
 const files=[...md.matchAll(/\]\((doc\/showcase\/themes\/gallery\/(\d\d)\.png)\)/g)]
 const expected=await page.evaluate(()=>ids.filter(id=>id!==1))
 assert.deepEqual(files.map(m=>Number(m[2])),expected)
 assert.equal(files.length,39)
 const sources=files.map(m=>path.join(base,m[1]))
 const bytes=sources.reduce((n,file)=>n+checkFile(file),0)
 const p=await page.context().browser().newPage({reducedMotion:'reduce'}),size=180,cols=6
 try{
  await p.setViewportSize({width:size*cols,height:size*7})
  await p.goto(page.url())
  await p.setContent('<style>body{margin:0;display:grid;grid-template-columns:repeat(6,180px)}</style>'+
   sources.map(f=>'<img width="180" height="180" src="'+pathToFileURL(f).href+'">').join(''))
  await p.evaluate(()=>Promise.all([...document.images].map(el=>el.decode())))
  const capture=async()=>sharp(await p.screenshot()).removeAlpha().raw().toBuffer()
  const a=await capture()
  await p.waitForTimeout(840)
  const b=await capture()
  for(let i=0;i<files.length;i++){
   const x=i%cols*size,y=Math.floor(i/cols)*size
   const at=(u,v)=>((y+v)*size*cols+x+u)*3
   assert.equal(a[at(0,0)],255,'Corner should show the white page')
   let changed=0
   for(let v=0;v<size;v++)for(let u=0;u<size;u++){
    const k=at(u,v)
    if(Math.abs(a[k]-b[k])+Math.abs(a[k+1]-b[k+1])+Math.abs(a[k+2]-b[k+2])>42)changed++
   }
   assert(changed>100,'No motion in '+files[i][1])
  }
  console.log(files.length,'animated dashboard PNGs verified in Edge,',bytes,'bytes')
 }finally{await p.close()}
}
