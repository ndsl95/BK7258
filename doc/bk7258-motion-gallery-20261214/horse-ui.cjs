const assert=require('assert/strict')
module.exports=async p=>{
 await p.goto(p.url().split('#')[0]+'#horse')
 await p.reload();await p.evaluate(()=>window.ready)
 await p.waitForSelector('#d35:visible',{timeout:5000})
 assert.equal(await p.locator('figure:visible').count(),1)
 const stats=await p.evaluate(()=>{
  const out=makeCanvas(360),g=out.getContext('2d',{alpha:false,willReadFrequently:true})
  function shot(speed,t,limit=75){
   render(out,35,speed,limit,'sky',1,null,0,t)
   return new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  }
  function diff(a,b,x=0,y=0,w=360,h=360){
   let sum=0
   for(let j=y;j<h+y;j++)for(let i=x;i<x+w;i++)sum+=a[360*j+i]!==b[360*j+i]?1:0
   return sum
  }
  let ref=shot(75,0),next=shot(75,.39)
  // Check the airborne and ground layers separately from the animated legs.
  function wake(v,t){
   const p=track(v,75)
   g.fillStyle='#fff';g.fillRect(0,0,360,360)
   g.save()
   g.beginPath();g.arc(180,180,180,0,Math.PI*2);g.clip()
   g.translate(180,160);g.scale(.81,.81);g.translate(-210,-199)
   hoofWake(deck[35].horse,t,p,ease(p/.13))
   g.restore()
   return new Uint32Array(g.getImageData(0,0,360,360).data.buffer)
  }
  function density(f,y0,y1){
   let total=0
   for(let i=360*y0;i<360*y1;i++)if((f[i]&255)<210)total++
   return total
  }
  let dust=0,air=0,idle=0,slow=0,margin=0
  for(let i=0;i<40;i++){
   const t=i/40,f=wake(75,t)
   dust+=density(f,264,300);air+=density(f,200,264)
   slow+=density(wake(15,t),200,300)
   idle+=density(wake(0,t),0,360)
   margin+=density(f,301,360)+density(f,0,190)
  }
  return {dust,air,idle,slow,margin,wakeMotion:diff(wake(75,.2),wake(75,.7)),head:diff(ref,next,30,50,90,90),legs:diff(ref,next,30,180,280,98),
   tail:diff(ref,next,275,75,70,120),stand:diff(shot(0,.6),shot(0,.1)),missing:diff(shot(null,.3),shot(null,.9)),
   loop:diff(ref,shot(75,1)),cap:diff(ref,shot(160,0)),limits:diff(ref,shot(30,0,30))+diff(ref,shot(140,0,140)),
   rates:[0,15,30,75,160].map(v=>horseRate(track(v,75)))}
 })
 console.log(stats)
 assert(stats.head>400&&stats.legs>1500&&stats.tail>500)
 assert(stats.dust>3000&&stats.air>500&&stats.slow>0&&stats.slow<stats.air+stats.dust&&stats.wakeMotion>1000)
 for(let k of ['idle','margin','stand','missing','loop','cap','limits'])assert.equal(stats[k],0,k)
 assert(stats.rates[0]===0&&stats.rates[1]<stats.rates[2]&&stats.rates[2]<stats.rates[3]&&stats.rates[3]===stats.rates[4])
 await p.emulateMedia({reducedMotion:'no-preference'})
 await p.click('#peak')
 await p.waitForFunction(()=>horseOnly&&stride>.08)
 assert.equal(await p.inputValue('#speed'),'75')
 await p.click('#currentHorse')
 const still=await p.evaluate(()=>stride)
 await p.waitForTimeout(240)
 assert.equal(await p.evaluate(()=>stride),still)
 await p.click('#play')
 await p.waitForFunction(()=>playing&&stride!==0)
 await p.click('#currentHorse')
 const fixed=await p.evaluate(()=>[velocity,stride,horseOnly,playing])
 await p.waitForTimeout(270)
 assert.deepEqual(fixed.slice(2),[true,false])
 assert.equal(await p.evaluate(()=>velocity),fixed[0])
 assert.notEqual(await p.evaluate(()=>stride),fixed[1])
 await p.click('#missing')
 assert.ok(await p.evaluate(()=>!playing&&!horseOnly&&missing))
 await p.click('#missing')
 await p.getByRole('button',{name:'0',exact:true}).click()
 assert.ok(await p.evaluate(()=>velocity===0&&!horseOnly&&!playing))
 await p.click('#peak')
 await p.setViewportSize({width:360,height:800})
 assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=360))
 await p.screenshot({path:'horse-mobile.jpg'})
 await p.setViewportSize({width:1366,height:810})
 await p.click('#d35')
 await p.screenshot({path:'horse-screen.jpg'})
 await p.click('#next')
 assert.ok(await p.evaluate(()=>!horseOnly&&!playing))
 console.log('Fixed speed, pause, zero, missing, navigation and mobile layout OK')
}
