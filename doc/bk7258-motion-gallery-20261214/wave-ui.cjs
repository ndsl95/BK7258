const assert=require('assert/strict')
module.exports=async p=>{
 await p.goto(p.url().split('#')[0]+'#wave')
 await p.reload();await p.evaluate(()=>window.ready)
 await p.waitForSelector('#breakers:visible',{timeout:3000})
 for(let [i,cap] of [75,30,140].entries()){
  if(i){
   await p.click('#open');await p.fill('#settingRange',String(cap));await p.click('#save')
  }
  for(let [j,f] of [0,.4,.6,.8,1].entries()){
   await p.locator('#breakers button').nth(j).click()
   assert.equal(await p.inputValue('#speed'),String(Math.round(f*cap)))
  }
 }
 await p.click('#open');await p.click('#reset');await p.click('#save')
 await p.setViewportSize({width:360,height:800})
 assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
 await p.click('#d2')
 assert.ok(await p.isVisible('nav')&&!await p.isVisible('#breakers'))
 console.log('Five wave stages at 30,75,140 verified')
}
