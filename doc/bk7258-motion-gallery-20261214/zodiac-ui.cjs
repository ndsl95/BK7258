const assert=require('assert/strict')
module.exports=async p=>{
 // Begin paused even when the preceding animation test enabled autoplay.
 await p.emulateMedia({reducedMotion:'reduce'})
 await p.goto(p.url().split('#')[0]+'#zodiac')
 await p.reload();await p.evaluate(()=>window.ready)
 await p.waitForSelector('#d23:visible',{timeout:5000})
 const stats=await p.evaluate(()=>{
  const o=makeCanvas(360),g=o.getContext('2d',{alpha:false,willReadFrequently:true})
  const original=g.arc.bind(g)
  let arcEnd,checks=0,worst=0
  g.arc=(x,y,r,a,b,...rest)=>{
   if(x===180&&y===180&&r===106){
    if(Math.abs(a-Math.PI/2)>1e-6)throw Error('wrong origin')
    arcEnd=b
   }
   original(x,y,r,a,b,...rest)
  }
  for(let max of [30,75,140])for(let v of [0,1,20,30,40,57,75,80,97,110,120,140,159,160,120,80,40,1,0,null]){
   arcEnd=null
   render(o,23,v,max,'dial',1)
   const a=(.5+v/80)*Math.PI
   if(v?Math.abs(arcEnd-a)>1e-6:arcEnd!==null)throw Error('trail at '+v)
   const pix=g.getImageData(0,0,360,360).data
   let n=0,x=0,y=0
   for(let i=0;i<pix.length;i+=4){
    if(pix[i]!==238||pix[i+1]!==48||pix[i+2]!==29)continue
    const dx=i/4%360+.5-180,dy=Math.floor(i/1440)+.5-180
    if(Math.abs(Math.hypot(dx,dy)-106)>12)continue
    n++;x+=dx;y+=dy
   }
   if(v===null){if(n)throw Error('missing pointer');continue}
   if(n<35)throw Error('obscured pointer at '+v+' count '+n)
   const error=Math.abs(Math.atan2(y*Math.cos(a)-x*Math.sin(a),x*Math.cos(a)+y*Math.sin(a)))*180/Math.PI
   worst=Math.max(error,worst);checks++
   if(error>.65)throw Error('pointer at '+v+' error '+error)
  }
  return {checks,worst}
 })
 console.log(stats)
 await p.click('#play')
 await p.evaluate(()=>{phase=.49;last=performance.now()-70})
 await p.waitForFunction(()=>velocity===160,null,{timeout:3000})
 await p.waitForFunction(()=>direction<0&&velocity<155,null,{timeout:3000})
 await p.click('#play')
 await p.click('#missing')
 assert.equal(await p.evaluate(()=>missing&&current===23),true)
 await p.setViewportSize({width:360,height:800})
 assert(await p.evaluate(()=>document.documentElement.scrollWidth<=360))
 console.log('Full auto sweep, reverse, missing input and mobile width OK')
}
