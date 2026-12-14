const fs=require('fs'),assert=require('assert/strict')
module.exports=async(p,errors)=>{
 let result=await p.evaluate(()=>{
  const check=(pred,msg)=>{if(!pred)throw Error(msg)}
  let canvas=makeCanvas(360),g=canvas.getContext('2d',{alpha:false,willReadFrequently:true})
  function sum(id,v,m='sky',max=75){
   render(canvas,id,v,max,m,1)
   let data=new Uint32Array(g.getImageData(0,0,360,360).data.buffer),hash=17
   for(let pix of data)hash=Math.imul(hash^pix,16777619)
   return hash
  }
  check(sets.flatMap(row=>row.slice(1)).sort((a,b)=>a-b).join()==ids.join()&&ids.length===40,'groups')
  for(let id of ids){
   const verify=(pred,msg)=>check(pred,id+' '+msg)
   let [a,b,d,e,f,h]=[0,37.5,75,160,37.5,0].map(x=>sum(id,x))
   verify(a!==b&&b!==d&&a!==d,'progress')
   if(id===23){
    // The ring is a speed scale. Only its light intensity saturates.
    verify(d!==e&&sum(id,160,'sky',140)===e,'scale and light saturation')
    verify(sum(id,75,'sky',30)===d&&sum(id,75,'sky',140)!==d,'light threshold')
   }else{
    verify(d===e,'saturation')
    verify(sum(id,30,'sky',30)===d&&sum(id,70,'sky',140)===b,'threshold')
   }
   verify(b===f&&a===h,'reverse')
   verify(sum(id,null,'dial')!==sum(id,0,'dial'),'missing')
   verify(sum(id,75,'dial')!==sum(id,160,'dial'),'speed')
   verify(sum(id,75,'dial')===sum(id,75,'dial',30),'same dial')
   sum(id,100,'config',140)
  }
  for(let i=0;i<sets.length;i++){
   $('set').value=i;$('set').dispatchEvent(new Event('change'))
   check(Array.from(document.querySelectorAll('figure:not([hidden]) canvas')).map(x=>+x.id.slice(1)).join()===sets[i].slice(1).join(),'nav')
  }
  $('next').click()
  check(group===0,'wrap')
  return ids.length
 })
 console.log(result,'themes validated')
 await p.selectOption('#scene','29');await p.click('#d29')
 assert.equal(await p.locator('figure:visible').count(),3)
 await p.click('#mode');await p.click('#missing');assert.equal(await p.inputValue('#speed'),'38')
 assert.equal(await p.evaluate(()=>$('readout').value),'--')
 await p.click('#missing');await p.click('#mode')
 await p.click('#open');await p.keyboard.press('Enter');await p.keyboard.press('ArrowUp')
 assert.equal(await p.innerText('#candidate'),'80')
 await p.keyboard.press('Escape');assert.equal(await p.innerText('#candidate'),'75')
 await p.click('#less');await p.click('#save')
 await p.reload();await p.evaluate(()=>window.ready)
 assert.equal(await p.innerText('#peak'),'70')
 await p.click('#open');await p.click('#reset');await p.click('#save')
 await p.click('#play');await p.waitForTimeout(520);await p.click('#play')
 assert.ok(await p.evaluate(()=>!playing&&velocity!==38))
 await p.setViewportSize({width:390,height:844})
 for(let i of ['0','12']){
  await p.selectOption('#set',i)
  assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=390))
 }
 await p.setViewportSize({width:1380,height:866})
 await p.selectOption('#set','0')
 await p.evaluate(()=>manual(38))
 console.log('Navigation, missing input, save, cancel, autoplay, mobile width OK')
}
