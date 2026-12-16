// These are crops from the LVGL framebuffer, including its actual background.
const sharp=require('sharp'),path=require('node:path')
const {styles,layout}=require('../../code/scripts/round66_signals.cjs')
const titles=new Map(styles.map(([id,style])=>[+id,style]))
for(const [id,style] of [[47,'像素阶梯'],[72,'竞速折角'],[79,'花瓣与叶片'],[85,'金属细线']])titles.set(id,style)
const range=(start,n)=>Array.from({length:n},(_,i)=>start+i)
async function board(ids,cols,file){
 const w=468,h=155,layers=[],rows=Math.ceil(ids.length/cols)
 for(const [k,id] of ids.entries()){
  const {lamp,devices,name}=require('./assets/'+id+'/theme.json')
  const [dx,dy]=layout(id),car=id>=61&&id<=78
  const [fd,ant,y]=id===85?[142,218,devices[2]-19]:devices
  const x=k%cols*w,top=Math.floor(k/cols)*h
  const line='<svg width="468" height="155" xmlns="http://www.w3.org/2000/svg"><path d="M18 0H448" stroke="#364052"/><g font-family="Microsoft YaHei"><text x="18" y="38" font-size="21" font-weight="bold" fill="#fff"><tspan fill="#e9c18a">'+id+'</tspan>　'+name+'</text><text x="446" y="37" text-anchor="end" fill="#a9bbd1" font-size="17">'+titles.get(id)+'</text></g></svg>'
  layers.push({input:Buffer.from(line),left:x,top})
  for(const [cx,cy,width,left] of [[lamp[0]+dx+(car?0:14),lamp[1]+dy,116,18],[fd+4,y+1,46,262],[ant+4,y+1,46,362]]){
   const input=await sharp(path.join(__dirname,'preview',String(id),'25.png')).extract({left:cx-width/2,top:cy-20,width,height:40}).resize(width*2,80).png().toBuffer()
   layers.push({input,left:x+left,top:top+55})
  }
 }
 await sharp({create:{width:w*cols,height:h*rows,channels:3,background:'#101620'}}).composite(layers).png().toFile(path.join(__dirname,'signals-'+file+'.png'))
}
async function run(){
 await board([48,57,61,68,70,77,83,92,108],3,'featured')
 for(const [start,n] of [[43,18],[61,18],[79,30]])await board(range(start,n),3,start+'-'+(start+n-1))
}
run().catch(e=>{console.error(e);process.exitCode=1})
