const assert=require('assert/strict')
module.exports=async p=>{
 await p.goto(p.url().split('#')[0]+'#river')
 await p.reload();await p.evaluate(()=>window.ready)
 await p.waitForSelector('#d14:visible',{timeout:5000})
 assert.equal(await p.locator('figure:visible').count(),1)
 let check=await p.evaluate(()=>{
  const o=makeCanvas(360),g=o.getContext('2d',{alpha:false,willReadFrequently:true})
  const image=(v,t,max=75)=>{
   render(o,14,v,max,'sky',1,null,t)
   return new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  }
  const diff=(a,b,start=0,end=360)=>a.slice(start*360,end*360).reduce((sum,v,i)=>sum+Number(b[i+start*360]!==v),0)
  const base=image(75,0),later=image(75,.14),end=image(75,1),sunrise=image(0,0)
  const bright=pix=>{
   let tot=0
   for(let y=50;y<160;y++)for(let x=205;x<332;x++){
    const d=(x-288)**2+(y-105)**2
    if(d>30**2&&d<72**2){
     let rgb=pix[y*360+x]
     tot+=(rgb&255)>195&&((rgb>>8)&255)>148?1:0
    }
   }
   return tot
  }
  return {rays:bright(base),dawn:bright(sunrise),water:diff(base,later,242),sky:diff(base,later,0,242),
   loop:diff(base,end),over:diff(base,image(160,0)),null:diff(image(null,0),image(null,.4)),
   limits:diff(base,image(30,0,30))+diff(base,image(140,0,140))}
 })
 console.log(check)
 assert(check.rays>900&&check.dawn<check.rays&&check.water>1000)
 for(let key of ['sky','loop','over','null','limits'])assert.equal(check[key],0)
 await p.emulateMedia({reducedMotion:'no-preference'})
 await p.click('#peak')
 await p.waitForFunction(()=>waterOnly&&waterPhase>.012)
 assert.equal(await p.inputValue('#speed'),'75')
 await p.click('#currentWater')
 let paused=await p.evaluate(()=>waterPhase)
 await p.waitForTimeout(250)
 assert.equal(await p.evaluate(()=>waterPhase),paused)
 await p.click('#play')
 await p.waitForFunction(()=>playing&&waterPhase!==0)
 await p.click('#currentWater')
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
 await p.screenshot({path:'river-mobile.jpg'})
 await p.setViewportSize({width:1366,height:810})
 await p.click('#d14')
 await p.screenshot({path:'river-screen.jpg'})
 await p.click('#next')
 assert.ok(await p.evaluate(()=>!waterOnly&&!playing))
 console.log('Fixed speed, pause, missing signal, scene change and mobile width OK')
}
