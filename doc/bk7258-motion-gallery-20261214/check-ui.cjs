const assert=require('assert/strict')
module.exports=async p=>{
 for(let w of [360,390,1024,1366]){
  await p.setViewportSize({width:w,height:800})
  await p.evaluate(()=>{manual(160);selectScene(0)})
  if(process.env.CAPTURE)await p.screenshot({path:'screen'+w+'.jpg',fullPage:w>700,quality:84})
  await p.click('#open')
  await p.fill('#settingRange','140')
  if(process.env.CAPTURE)await p.screenshot({path:'settings'+w+'.jpg',quality:84})
  assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
  await p.click('#cancel')
 }
 await p.evaluate(()=>{selectScene(0);$("rotate").click();phase=.999;last=performance.now()-100})
 await p.waitForFunction(()=>group===1&&rotating&&playing,null,{timeout:3000})
 assert.ok(await p.evaluate(()=>group===1&&rotating&&playing))
 await p.evaluate(()=>{pause();$("rotate").click();selectScene(1)})
 let checks=await p.evaluate(()=>{
  let output=makeCanvas(360),counts=0
  report.length=0
  let before={...defaults}
  try{
   for(let id of ids)for(let state of [{speed:0,current:0,percent:100,soc:true},{speed:115,current:-79.5,soc:false,voltage:112.5},{speed:160,turn:false,right:true,lamp:false},{speed:null,current:null,soc:true,percent:null}]){
    Object.assign(defaults,before,state)
    render(output,id,state.speed,75,'dial',1)
    counts++
   }
  }finally{Object.assign(defaults,before)}
  return {count:counts,warnings:report.slice(0,15)}
 })
 assert.deepEqual(checks.warnings,[])
 console.log(checks)
}
