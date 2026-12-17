// Proof sheets are native LVGL captures at 68 km/h, enlarged without changing the artwork.
const designs=require('../../code/scripts/round66_pointers.cjs'),sharp=require('sharp'),path=require('node:path')
process.chdir(__dirname)
const {readFileSync}=require('node:fs')
const assets='../round66/assets/'
function dial(id){return JSON.parse(readFileSync(assets+id+'/theme.json','utf8'))}
function position(id){
 const {points,max_kmh}=dial(id),s=68/(max_kmh||160)
 if(id===66)return [Math.round(41+54*s),Math.round(159-89*s)]
 const u=s*(points.length-1),j=Math.floor(u)
 return points[j].map((v,k)=>Math.round(Math.round(v)*(j+1-u)+Math.round(points[j+1][k])*(u-j)))
}
async function grid(ids,cols,file){
 const layers=[],w=186,h=175
 for(const [k,id] of ids.entries()){
  const [x,y]=position(id),d=designs.find(d=>d.id===id)
  const left=w*(k%cols),top=h*Math.floor(k/cols)
  const input=await sharp(process.env.ROUND_STILLS_DIR ? path.join(process.env.ROUND_STILLS_DIR,id+'.png') : '../round66/preview/'+id+'/1.png').extend({top:32,bottom:32,left:32,right:32,background:'#101721'}).png().toBuffer()
  const zoom=await sharp(input).extract({left:x+9,top:y+15,width:47,height:35}).resize(141,105).png().toBuffer()
  layers.push({input:zoom,left:left+22,top:top+7})
  const svg='<svg xmlns="http://www.w3.org/2000/svg" width="186" height="60"><g font-family="Microsoft YaHei" text-anchor="middle"><text x="93" y="21" font-weight="bold" font-size="17" fill="#f7f8ff"><tspan fill="#ffcf90">'+id+'</tspan>  '+dial(id).name+'</text><text x="93" y="45" font-size="15" fill="#a9c1d8">'+d.name+'</text></g></svg>'
  layers.push({input:Buffer.from(svg),left,top:top+112})
 }
 await sharp({create:{width:w*cols,height:h*Math.ceil(ids.length/cols),channels:3,background:'#101721'}}).composite(layers).png().toFile(file+'.png')
}
async function run(){
 const rows=designs.map(({id,name})=>[id,dial(id).name,name,...position(id)])
 require('node:fs').writeFileSync('pointers.js','const pointers='+JSON.stringify(rows,null,0)+'\n')
 await grid([85,86,87,88,91,92,93,94,95,101,102,106],6,'featured')
 await grid(designs.filter(d=>d.id>=79).map(d=>d.id),6,'women')
 await grid(designs.filter(d=>d.id<79).map(d=>d.id),6,'animation-auto')
}
run().catch(e=>{console.error(e);process.exitCode=1})
