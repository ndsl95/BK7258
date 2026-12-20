// Run with node build.cjs apng. THEME_IDS=35,04 selects individual previews.
// Node 22.2+, sharp and the existing Edge/Playwright gallery renderer.
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib'),sharp=require('sharp')
const size=360,output=path.resolve('../showcase/themes/gallery')
const u32=n=>{const b=Buffer.alloc(4);b.writeUInt32BE(n);return b}
function chunk(tag,...parts){
 const data=Buffer.concat([Buffer.from(tag),...parts])
 return Buffer.concat([u32(data.length-4),data,u32(zlib.crc32(data))])
}
// Use one stable palette across the animation. Reserve index 0 for unmodified
// pixels and the next seven entries for the antialiased outer edge.
async function paletteFor(frames){
 const samples=Array.from({length:6},(_,i)=>frames[Math.floor(frames.length*i/6)])
 const png=await sharp(Buffer.concat(samples),{raw:{width:size,height:size*samples.length,channels:3}})
  .png({palette:true,colours:248,dither:0,effort:3}).toBuffer()
 for(let pos=8;pos<png.length;pos+=12+png.readUInt32BE(pos)){
  if(png.toString('ascii',pos+4,pos+8)==='PLTE'){
   const colors=png.subarray(pos+8,pos+8+png.readUInt32BE(pos))
   // Some sharp versions round the requested palette up to 256 entries.
   const keep=Array.from({length:colors.length/3},(_,i)=>[...colors.subarray(3*i,3*i+3)])
   while(keep.length>248){
    let distance=Infinity,remove
    for(let i=1;i<keep.length;i++)for(let j=0;j<i;j++){
     const d=keep[i].reduce((sum,v,k)=>sum+(v-keep[j][k])**2,0)
     if(d<distance){distance=d;remove=i}
    }
    keep.splice(remove,1)
   }
   return Buffer.concat([Buffer.from(Array(8).fill([80,85,92]).flat()),Buffer.from(keep.flat())])
  }
 }
 throw Error('No indexed palette')
}
function quantizer(colors){
 const memo=new Uint8Array(1<<24)
 const mask=Uint8Array.from({length:size*size},(_,i)=>{
  const d=Math.hypot(i%size+.5-size/2,Math.floor(i/size)+.5-size/2)
  return Math.max(0,Math.min(8,Math.round((size/2-d)*8)))
 })
 return rgb=>{
  const indices=Buffer.alloc(size*size)
  for(let i=0,k=0;i<indices.length;i++,k+=3){
   if(mask[i]<8){indices[i]=mask[i];continue}
   const r=rgb[k],g=rgb[k+1],b=rgb[k+2],key=(r<<16)|(g<<8)|b
   if(!memo[key]){
    let best=1e9
    for(let j=24;j<colors.length;j+=3){
     const d=2*(r-colors[j])**2+3*(g-colors[j+1])**2+2*(b-colors[j+2])**2
     if(d<best){best=d;memo[key]=j/3;if(!d)break}
    }
   }
   indices[i]=memo[key]
  }
  return indices
 }
}
// The first frame is a standalone PNG. Each following frame overlays only
// changed pixels, cropped to their bounding box. No frame disposal is needed.
function encode(frames,palette,fps){
 const records=[],last=Buffer.alloc(size*size)
 for(const pixels of frames){
  let x=size,y=size,X=-1,Y=-1
  const first=records.length===0
  if(first){x=y=0;X=Y=size-1}
  else for(let i=0;i<last.length;i++){
   if(last[i]===pixels[i])continue
   const col=i%size,row=Math.floor(i/size)
   if(x>col)x=col;if(X<col)X=col
   if(y>row)y=row;if(Y<row)Y=row
  }
  if(X<0){records.at(-1).ticks++;continue}
  const w=X+1-x,h=Y+1-y,scan=Buffer.alloc((w+1)*h)
  for(let j=0;j<h;j++){
   for(let col=0;col<w;col++){
    const i=(y+j)*size+x+col
    if(first||last[i]!==pixels[i])scan[j*(w+1)+1+col]=last[i]=pixels[i]
   }
  }
  records.push({x,y,w,h,ticks:1,data:zlib.deflateSync(scan,{level:6})})
 }
 const png=[Buffer.from('89504e470d0a1a0a','hex'),
  chunk('IHDR',u32(size),u32(size),Buffer.from([8,3,0,0,0])),
  chunk('PLTE',palette),chunk('tRNS',Buffer.from([0,32,64,96,128,160,192,224])),
  chunk('acTL',u32(records.length),u32(0))]
 let seq=0
 for(const {x,y,w,h,ticks,data} of records){
  const first=seq===0
  png.push(chunk('fcTL',u32(seq++),u32(w),u32(h),u32(x),u32(y),Buffer.from([0,ticks,0,fps,0,first?0:1])))
  png.push(first?chunk('IDAT',data):chunk('fdAT',u32(seq++),data))
 }
 png.push(chunk('IEND'))
 return Buffer.concat(png)
}
// Sign RGB preview copies before choosing the shared palette. Never mark raw captures.
const logo=path.join(__dirname,'../../code/tools/theme_compiler/ndsl95.png')
async function preview(frames,layout='home'){
 const [y,width]={home:[310,74],starry:[289,74],landscape:[286,66],page:[325,65]}[layout]
 const {data,info}=await sharp(logo).resize(width).ensureAlpha().raw().toBuffer({resolveWithObject:true})
 const left=Math.floor((size-width)/2),top=y-Math.floor(info.height/2)
 const signed=frames.map(frame=>{
  const rgb=Buffer.from(frame)
  for(let j=0,k=0;j<info.height;j++)for(let i=0;i<width;i++,k+=4){
   const a=data[k+3],pos=((top+j)*size+left+i)*3
   if(a)for(let c=0;c<3;c++)rgb[pos+c]=Math.round((rgb[pos+c]*(255-a)+data[k+c]*a)/255)
  }
  return rgb
 })
 const colors=await paletteFor(signed)
 return {colors,indices:signed.map(quantizer(colors))}
}
async function exportTheme(page,id){
 const fps=id===35?20:id===33||id===2?15:12,count=4*fps
 const moving=[4,14,33,35].includes(id)
 const unique=moving?count:count/2+1
 const frames=[]
 for(let start=0;start<unique;start+=8){
  const batch=Math.min(8,unique-start)
  const data=await page.evaluate(({id,count,fps,start,batch,size})=>{
   const work=makeCanvas(),out=makeCanvas(size,size*batch),g=out.getContext('2d')
   g.imageSmoothingQuality='high'
   let stride=0,wind=0
   for(let i=0;i<start+batch;i++){
    const t=i/count,v=cycle(t,id===23?160:75),pr=track(v,75)
    stride=(stride+horseRate(pr)/fps)%1
    wind=(wind+windRate(pr)/fps)%1
    if(i<start)continue
    render(work,id,v,75,'dial',2,null,t,stride,wind)
    g.save();g.translate(0,(i-start)*size)
    g.drawImage(work,2,2,size-4,size-4)
    g.beginPath();g.arc(size/2,size/2,size/2-1.5,0,tau);g.strokeStyle='#50555c';g.lineWidth=3;g.stroke()
    g.restore()
   }
   return out.toDataURL('image/png').split(',')[1]
  },{id,count,fps,start,batch,size})
  const raw=await sharp(Buffer.from(data,'base64')).removeAlpha().raw().toBuffer()
  const bytes=size*size*3
  for(let i=0;i<batch;i++)frames.push(raw.subarray(bytes*i,bytes*(i+1)))
 }
 const {colors,indices}=await preview(frames)
 if(!moving)indices.push(...indices.slice(1,-1).reverse())
 // A moving, non-zero reading doubles as the fallback still image.
 const start=Math.floor(count*.31)
 const png=encode([...indices.slice(start),...indices.slice(0,start)],colors,fps)
 const name=String(id).padStart(2,'0')+'.png'
 fs.writeFileSync(path.join(output,name),png)
 console.log(name,png.length,'bytes',fps,'fps')
}
module.exports=async page=>{
 const all=await page.evaluate(()=>ids.filter(id=>id!==1))
 const chosen=process.env.THEME_IDS?process.env.THEME_IDS.split(',').map(Number):all
 if(all.length!==39||chosen.some(id=>!all.includes(id)))throw Error('Unexpected theme IDs')
 for(const id of chosen)await exportTheme(page,id)
}
// The 43–108 LVGL preview exporter supplies RGB frames instead of a canvas.
module.exports.codec={paletteFor,quantizer,encode,preview}
