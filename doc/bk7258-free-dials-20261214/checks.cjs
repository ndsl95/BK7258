const fs=require('fs'),sharp=require('sharp'),assert=require('node:assert/strict')
module.exports=async(p,errors)=>{
 await p.screenshot({path:'desktop.png'})
 let result=await p.evaluate(()=>{
  report=[]
  let canvas=document.createElement('canvas'),g=canvas.getContext('2d',{willReadFrequently:true})
  let passes=0,frames=0
  let frame=(id,pg,opt={})=>{
    let cells=draw(canvas,id,pg,opt,1);frames++
    if(!pg&&!(cells[0][4]===3&&cells[1][4]===2))throw Error('hotspot')
    return new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  }
  function sameExcept(a,b,regions){
   let changed=0
   for(let j=0;j<a.length;j++)if(a[j]!==b[j]){
    let x=j%360,y=Math.floor(j/360)
    if(!regions.some(([l,t,r,b])=>x>=l&&x<=r&&y>=t&&y<=b))throw Error('Unexpected pixel '+x+','+y+' theme '+n+' '+a[j].toString(16)+' '+b[j].toString(16)+' '+JSON.stringify(regions))
    changed++
   }
   if(!changed)throw Error('did not change')
   passes++
  }
  for(let id of ids){
    let normal=frame(id,0),left=[93,287,141,333],right=[221,287,269,333]
    for(let [fd,ant] of [[1,0],[0,1],[0,0],[2,1],[1,2],[2,2]]){
     let arr=[];if(fd!==1)arr.push(left);if(ant!==1)arr.push(right)
     sameExcept(normal,frame(id,0,{fd,ant}),arr)
    }
    let [,,,,,x,y]=layouts[id]
    sameExcept(normal,frame(id,0,{turn:false,lamp:false}),[[x-71,y-15,x+4,y+15]])
    for(let state of [...tests,{speed:160,percent:100,current:-199.9},{speed:100,current:0,soc:false},{speed:1,current:123.4}])frame(id,0,state)
    for(let pg of [2,3]){
     for(let phase of ['main','list','bind','unbind'])for(let focus of [0,1])frame(id,pg,{phase,focus})
     for(let s of [2,0])frame(id,pg,{ant:s,fd:s})
    }
    for(let pg of [1,4,5,6])for(let s of [...tests,{focus:0},{focus:1},{moving:true}])frame(id,pg,s)
  }
  return {themes:ids,frames,pixelRegionChecks:passes,edgeWarnings:report.slice(0,50)}
 })
 console.log(JSON.stringify(result))
 result.widths=[]
 for(let w of [1450,390,360]){
  await p.setViewportSize({width:w,height:w===1450?940:844})
  let sw=await p.evaluate(()=>document.documentElement.scrollWidth)
  result.widths.push({viewport:w,content:sw});assert(sw<=w)
  if(w===390)await p.screenshot({path:'mobile.png'})
 }
 await p.setViewportSize({width:1450,height:940})
 let tap=async(x,y)=>{
  let b=await p.locator('#main').boundingBox()
  await p.mouse.click(b.x+x*b.width/360,b.y+y*b.height/360)
 }
 await tap(116,310);assert.equal(await p.evaluate(()=>pg),3)
 await tap(236,266);assert.equal(await p.evaluate(()=>state.phase),'unbind')
 await p.click('#select');assert.equal(await p.evaluate(()=>state.fd),1)
 await tap(236,266);await tap(233,252);assert.equal(await p.evaluate(()=>state.fd),0)
 await tap(180,263);await tap(232,252);assert.equal(await p.evaluate(()=>state.phase),'bind')
 await tap(232,252);assert.equal(await p.evaluate(()=>state.fd),1)
 await p.locator('#tabs button').nth(5).click()
 for(let id of ['select','toggle','select'])await p.click('#'+id)
 assert.equal(await p.evaluate(()=>state.soc),false)
 await p.locator('#tabs button').nth(4).click();await p.click('#select');await p.click('#back')
 assert.deepEqual(await p.evaluate(()=>[pg,state.tilt]),[6,0])
 await p.selectOption('#compare','3');await p.locator('#grid button').last().click()
 assert.deepEqual(await p.evaluate(()=>[id,pg]),[42,3])
 let examples=await p.evaluate(()=>{
  let c=document.createElement('canvas'),d=document.createElement('canvas');d.width=d.height=360
  return [[2,0,tests[2]],[35,0,tests[2]],[14,0,tests[1]],[19,0,tests[3]],[42,0,tests[4]],[26,0,{speed:160,percent:100,current:-199.9}],[1,0,{ant:2}],[11,0,{fd:0}],[35,2,{focus:1}],[21,3,{phase:'unbind',focus:0}],[34,3,{fd:2}],[14,4,{alert:true}],[4,5,{focus:0}],[29,6,{moving:true}],[3,0,{speed:128,alert:true,percent:100,current:-199.9}],[18,0,{speed:160,percent:100,current:-199.9}]].map(([id,pg,s])=>{
   draw(c,id,pg,s);let g=d.getContext('2d');g.clearRect(0,0,360,360);g.drawImage(c,0,0,360,360);return d.toDataURL().split(',')[1]})
 })
 await sharp({create:{width:1472,height:1472,channels:3,background:'#18191c'}}).composite(examples.map((d,i)=>({input:Buffer.from(d,'base64'),left:i%4*368+4,top:Math.floor(i/4)*368+4}))).jpeg({quality:95,chromaSubsampling:'4:4:4'}).toFile('states.jpg')
 result.browserErrors=errors
 result.actions=['open controller','cancel unbind','confirm unbind','search and bind','toggle display mode','open and zero tilt','jump to theme 42']
 fs.writeFileSync('checks.json',JSON.stringify(result,null,2))
 assert.equal(result.edgeWarnings.length,0)
}
