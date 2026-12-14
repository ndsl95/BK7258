const assert=require('node:assert/strict')
module.exports=async p=>{
 await p.emulateMedia({reducedMotion:'reduce'})
 await p.goto(p.url().split('#')[0]+'#autumn')
 await p.reload();await p.evaluate(()=>window.ready)
 await p.waitForSelector('#d33:visible',{timeout:5000})
 assert.equal(await p.locator('figure:visible').count(),1)
 const stats=await p.evaluate(()=>{
  const out=makeCanvas(360),g=out.getContext('2d',{alpha:false,willReadFrequently:true})
  function shot(speed,t,limit=75){
   render(out,33,speed,limit,'sky',1,null,0,0,t)
   return new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  }
  function diff(a,b,x=0,y=0,w=360,h=360){
   let sum=0
   for(let j=y;j<h+y;j++)for(let i=x;i<x+w;i++)sum+=a[360*j+i]!==b[360*j+i]?1:0
   return sum
  }
  let base=shot(75,0),a=shot(75,.33),b=shot(75,.50),mountains=0,house=0
  for(let i=0;i<40;i++){
   const f=shot(75,i/40)
   mountains+=diff(base,f,0,0,360,76)
   house+=diff(base,f,177,298,95,26)
  }
  return {mountains,house,willow:diff(a,b,30,176,75,63),nearBank:diff(a,b,268,230,56,41),farBank:diff(a,b,268,138,50,37),leaves:diff(a,b,173,164,92,64),
   still:diff(shot(0,.82),shot(0,.2)),missing:diff(shot(null,.63),shot(null,.17)),
   loop:diff(base,shot(75,1)),cap:diff(base,shot(160,0)),limits:diff(base,shot(30,0,30))+diff(base,shot(140,0,140)),
   rates:[0,15,30,75,160].map(v=>windRate(track(v,75)))}
 })
 console.log(stats)
 assert(stats.willow>400&&stats.nearBank>120&&stats.farBank>120&&stats.leaves>120)
 for(let k of ['mountains','house','still','missing','loop','cap','limits'])assert.equal(stats[k],0,k)
 assert(stats.rates[0]===0&&stats.rates[1]<stats.rates[2]&&stats.rates[2]<stats.rates[3]&&stats.rates[3]===stats.rates[4])
 await p.emulateMedia({reducedMotion:'no-preference'})
 await p.click('#peak')
 await p.waitForFunction(()=>windOnly&&wind>.025)
 assert.equal(await p.inputValue('#speed'),'75')
 await p.click('#currentWind')
 const still=await p.evaluate(()=>wind)
 await p.waitForTimeout(240)
 assert.equal(await p.evaluate(()=>wind),still)
 await p.click('#play')
 await p.waitForFunction(()=>playing&&wind!==0)
 await p.click('#currentWind')
 const fixed=await p.evaluate(()=>[velocity,wind,windOnly,playing])
 await p.waitForTimeout(270)
 assert.deepEqual(fixed.slice(2),[true,false])
 assert.equal(await p.evaluate(()=>velocity),fixed[0])
 assert.notEqual(await p.evaluate(()=>wind),fixed[1])
 await p.click('#missing')
 assert.ok(await p.evaluate(()=>!playing&&!windOnly&&missing))
 await p.click('#missing')
 await p.getByRole('button',{name:'0',exact:true}).click()
 assert.ok(await p.evaluate(()=>velocity===0&&!windOnly&&!playing))
 await p.click('#peak')
 await p.setViewportSize({width:360,height:800})
 assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=360))
 await p.screenshot({path:'autumn-mobile.jpg'})
 await p.setViewportSize({width:1366,height:810})
 await p.click('#d33');await p.click('#peak')
 assert.ok(await p.evaluate(()=>windOnly&&horseOnly))
 await p.screenshot({path:'autumn-screen.jpg'})
 await p.click('#currentWind')
 assert.ok(await p.evaluate(()=>!windOnly&&horseOnly))
 await p.click('#currentWind');await p.click('#currentHorse')
 assert.ok(await p.evaluate(()=>windOnly&&!horseOnly))
 await p.click('#next')
 assert.ok(await p.evaluate(()=>!windOnly&&!playing&&!horseOnly))
 console.log('Fixed speed, pause, zero, missing input, shared controls, navigation and mobile layout OK')
}
