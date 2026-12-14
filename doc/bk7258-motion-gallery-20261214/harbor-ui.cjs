const assert=require('assert/strict')
module.exports=async p=>{
 await p.goto(p.url().split('#')[0]+'#harbor')
 await p.reload();await p.evaluate(()=>window.ready)
 await p.waitForSelector('#d4:visible',{timeout:5000})
 assert.equal(await p.locator('figure:visible').count(),1)
 let check=await p.evaluate(()=>{
  const o=makeCanvas(360),g=o.getContext('2d',{alpha:false,willReadFrequently:true})
  const image=(v,t,max=75)=>{
   render(o,4,v,max,'sky',1,null,t)
   return new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  }
  const diff=(a,b,start=0,end=360)=>a.slice(start*360,end*360).reduce((sum,v,i)=>sum+Number(b[i+start*360]!==v),0)
  const base=image(75,0),later=image(75,.14),end=image(75,1),sunrise=image(0,0)
  const metrics=pix=>{
   let moon=0,stars=0,beam=0
   for(let y=30;y<223;y++)for(let x=50;x<322;x++){
    const rgb=pix[y*360+x],r=rgb&255,g=(rgb>>8)&255,b=(rgb>>16)&255
    if((x-267)**2+(y-81)**2<20**2)moon+=r+g+b
    if(x>=70&&x<137&&y>44&&y<103)stars+=r+g+b
    if(x>=100&&y>114&&r>145&&g>130&&g>b+10)beam++
   }
   return {moon,stars,beam}
  }
  return {speed:[sunrise,image(38,0),base].map(metrics),water:diff(base,later,252),sweep:diff(base,later,114,223),
   loop:diff(base,end),over:diff(base,image(160,0)),null:diff(image(null,0),image(null,.4)),
   limits:diff(base,image(30,0,30))+diff(base,image(140,0,140))}
 })
 console.log(check)
 for(let key of ['moon','stars','beam']){
  const [a,b,c]=check.speed.map(entry=>entry[key])
  assert(b>a&&c>b)
 }
 assert(check.water>1000&&check.sweep>2200)
 for(let key of ['loop','over','null','limits'])assert.equal(check[key],0)
 await p.emulateMedia({reducedMotion:'no-preference'})
 await p.click('#peak')
 await p.waitForFunction(()=>waterOnly&&waterPhase>.012)
 assert.equal(await p.inputValue('#speed'),'75')
 await p.click('#currentHarbor')
 let paused=await p.evaluate(()=>waterPhase)
 await p.waitForTimeout(250)
 assert.equal(await p.evaluate(()=>waterPhase),paused)
 await p.click('#play')
 await p.waitForFunction(()=>playing&&waterPhase!==0)
 await p.click('#currentHarbor')
 let fixed=await p.evaluate(()=>[velocity,waterPhase,waterOnly,playing])
 await p.waitForTimeout(260)
 assert.deepEqual(fixed.slice(2),[true,false])
 assert.equal(await p.evaluate(()=>velocity),fixed[0])
 assert.notEqual(await p.evaluate(()=>waterPhase),fixed[1])
 await p.click('#missing')
 assert.ok(await p.evaluate(()=>!playing&&!waterOnly&&missing))
 await p.click('#missing')
 await p.click('#peak')
 await p.setViewportSize({width:360,height:800})
 assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=360))
 await p.screenshot({path:'harbor-mobile.jpg'})
 await p.setViewportSize({width:1366,height:810})
 await p.click('#d4')
 await p.screenshot({path:'harbor-screen.jpg'})
 await p.click('#next')
 assert.ok(await p.evaluate(()=>!waterOnly&&!playing))
 console.log('Fixed speed, pause, missing signal, scene change and mobile width OK')
}
