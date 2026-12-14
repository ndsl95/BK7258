const fs=require('fs'),{chromium}=require('playwright')
;(async()=>{
const browser=await chromium.launch({channel:'msedge',headless:true,args:['--disable-accelerated-2d-canvas']})
try{
 const p=await browser.newPage()
 await p.exposeFunction('screenPNG',(id,file)=>{
  if(!/^\d{2}$/.test(id)||!/^0[1-6]a?$/.test(file))throw Error('path')
  return 'data:image/png;base64,'+fs.readFileSync('pages/'+id+'/'+file+'.png').toString('base64')
 })
 await p.goto(require('url').pathToFileURL(require('path').resolve('index.html')).href)
 await p.evaluate(()=>window.ready)
 for(let sheet=-1;sheet<4;sheet++){
  const jpeg=await p.evaluate(async sheet=>{
   const overview=sheet===-1,W=overview?2050:2790,H=overview?3592:3980
   let canvas=document.createElement('canvas');canvas.width=W;canvas.height=H
   let g=canvas.getContext('2d'),cream='#f4efe9',gold='#f2c989',dim='#acb0b6'
   g.fillStyle='#101214';g.fillRect(0,0,W,H)
   function title(v,x,y,size,col=cream,align='left',weight=600){
    g.fillStyle=col;g.textAlign=align;g.font=weight+' '+size+'px "Microsoft YaHei",Arial';g.fillText(v,x,y)
   }
   function rule(y){g.fillStyle='#383a3d';g.fillRect(44,y,W-88,1)}
   title('BK7258    /    '+(overview?'圆屏图鉴':'全页对照    '+pad(sheet+1)+'   /   04'),46,71,39)
   title('模拟数据     ·     360 × 360      /      保留手调主题 32、40，未收录于本图',W-45,69,24,gold,'right',500)
   rule(110)
   let source=overview?ids:ids.slice(sheet*10,sheet*10+10)
   async function put(id,file,x,y){
     let im=new Image();im.src=await screenPNG(pad(id),file);await im.decode();g.drawImage(im,x,y)
   }
   if(!overview)['行车仪表','电芯电压','保护板连接','控制器连接','温度与故障','显示设置','驻车姿态'].forEach((v,j)=>title(v,360+372*j,165,25,dim,'center'))
   for(let [i,id] of source.entries()){
    if(overview){
     let x=45+i%5*400,y=144+Math.floor(i/5)*430
     await put(id,'01',x,y);title(pad(id)+'   '+names[id],x+180,y+397,26,cream,'center')
    }else{
     let y=195+i*377
     title(pad(id),40,y+143,38,gold)
     let name=names[id]
     title(name,34,y+192,Math.min(24,Math.floor(136/name.length)))
     for(let [j,f] of ['01','02','03','04','05','06','05a'].entries())await put(id,f,180+j*372,y)
     if(i!==9)rule(y+369)
    }
   }
   return canvas.toDataURL('image/jpeg',.94).split(',')[1]
  },sheet)
  fs.writeFileSync((sheet===-1?'overview':'sheet-'+(sheet+1))+'.jpg',Buffer.from(jpeg,'base64'))
 }
}finally{await browser.close()}
})()
