const assert=require('node:assert/strict'),fs=require('fs')
module.exports=async(p,errors)=>{
 let result=await p.evaluate(()=>{
  let stats=[],diffCount=0
  function pixels(id,v,limit,mode){
   render(work,id,v,limit,mode,1)
   return work.getContext('2d').getImageData(0,0,360,360).data
  }
  function luma(buf,x=0,y=0,w=360,h=360){
   let t=0
   for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++){
    let k=(j*360+i)*4
    t+=.299*buf[k]+.587*buf[k+1]+.114*buf[k+2]
   }
   return +(t/w/h).toFixed(2)
  }
  for(let id of scenes){
   let lum=[],stars=[]
   for(let v of [0,15,30,45,60,75]){
    let frame=pixels(id,v,75,'sky')
    lum.push(luma(frame));stars.push(luma(frame,157,15,16,16))
   }
   stats.push({id,lum,stars:id===21?stars:undefined})
   for(let m of [30,75,140]){
    let a=pixels(id,m,m,'sky'),b=pixels(id,160,m,'sky')
    if(a.some((v,i)=>v!==b[i]))throw Error('cap '+id)
    let d=pixels(id,m,m,'dial'),e=pixels(id,160,m,'dial')
    if(!d.some((v,i)=>v!==e[i]))throw Error('speed capped')
    diffCount++
    for(let v of [0,1,29,30,38,74,75,76,99,100,128,139,140,159,160])pixels(id,v,m,'dial')
    for(let v of [30,75,140])render(work,id,50,m,'config',1,v)
   }
  }
  return {stats,diffCount,warnings:report.slice(0,12)}
 })
 console.log(result,JSON.stringify(result.stats))
 assert.deepEqual(result.warnings,[])
 for(let a of [result.stats[0].lum,result.stats[2].stars])assert(a.every((v,i)=>!i||v>a[i-1]))
 result.widths=[]
 for(let width of [1380,390,360]){
  await p.setViewportSize({width,height:866})
  assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
  result.widths.push(width)
  if(width!==360)await p.screenshot({path:'preview-'+width+'.png',fullPage:true})
 }
 await p.setViewportSize({width:1280,height:820})
 await p.click('#mode');await p.click('#d19')
 assert.deepEqual(await p.evaluate(()=>[current,background]),[19,true])
 await p.click('#open');await p.keyboard.press('Enter');await p.keyboard.press('ArrowUp')
 assert.equal(await p.evaluate(()=>draft),80)
 await p.keyboard.press('Escape');assert.equal(await p.evaluate(()=>draft),null)
 await p.keyboard.press('ArrowDown');await p.keyboard.press('Enter')
 assert.equal(await p.evaluate(()=>limit),70)
 await p.reload();await p.evaluate(()=>window.ready)
 assert.equal(await p.evaluate(()=>limit),70)
 await p.click('#open')
 await p.locator('#settingRange').fill('140');await p.click('#more');assert.equal(await p.evaluate(()=>draft),140)
 await p.click('#cancel');assert.equal(await p.evaluate(()=>limit),70)
 await p.click('#open')
 await p.locator('#settingRange').fill('30');await p.click('#less');assert.equal(await p.evaluate(()=>draft),30)
 await p.click('#reset');await p.screenshot({path:'settings.png'})
 await p.click('#save');assert.equal(await p.evaluate(()=>limit),75)
 await p.click('#play');await p.waitForFunction(()=>velocity>45);await p.click('#play')
 await p.locator('#speed').fill('130');assert.equal(await p.evaluate(()=>velocity),130)
 await p.selectOption('#scene','1');assert.equal(await p.evaluate(()=>current),1)
 result.browserErrors=errors
 result.controls=['solo','background','draft','arrow keys','cancel','save','reload','min','max','default','play','pause','slider','theme']
 fs.writeFileSync('checks.json',JSON.stringify(result,null,2))
}
