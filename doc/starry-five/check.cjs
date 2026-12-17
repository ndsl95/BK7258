const {chromium}=require('playwright'),fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url'),assert=require('node:assert/strict')
process.chdir(__dirname)
;(async()=>{
 const browser=await chromium.launch({channel:'msedge',headless:true})
 try{
 const p=await browser.newPage({viewport:{width:1440,height:940}})
 const errors=[]
 p.on('pageerror',e=>{console.log(e.message);errors.push(e.message)})
 await p.goto(pathToFileURL(path.resolve('index.html')).href)
 await p.waitForFunction(()=>window.ready,null,{timeout:5000})
 await p.evaluate(()=>{state.auto=false;state.speed=68;state.time=.35;simControls();paint()})
 await p.screenshot({path:'desktop.png',fullPage:true})
 const exportPNG=(f,url)=>fs.writeFileSync(f,Buffer.from(url.split(',')[1],'base64'))
 fs.mkdirSync('pages',{recursive:true})
 const captures=await p.evaluate(()=>{
  const out={}
  for(const k of gallery)out[k]=capture(sample(k))
  for(const device of ['bms','ctrl']){
   for(const k of connectionStates)out[device+'-'+k]=capture(sample(k,initial(),{device,candidate:device==='bms'?'ANT 03':'FD 05',focus:k==='scan'?1:0}))
  }
  for(const [name,patch] of Object.entries({alert:{page:'status',fault:true},park:{speed:0},max:{speed:160},calibrated:{page:'imu',zero:[-12,9]},confirm:{page:'cal',focus:1},soc:{soc:true},select:{page:'menu',focus:0}}))out[name]=capture({...initial(),...patch})
  out['../overview']=diagramFile()
  out['../connections']=linkFile()
  paint();return out
 })
 for(const [k,png] of Object.entries(captures))exportPNG('pages/'+k+'.png',png)
 const val=expr=>p.evaluate(expr)
 const run=seq=>p.evaluate(seq=>seq.forEach(k=>command(k)),seq)
 const expect=async expr=>assert.ok(await val(expr),expr)
 const page=async id=>assert.equal(await val("state.page"),id)
 for(const step of [1,-1]){
  for(const id of step===1?['cells','status','imu','menu','home']:['menu','imu','status','cells','home']){
   await p.keyboard.press(step===1?'ArrowRight':'ArrowLeft')
   await page(id)
  }
 }
 await run([1,0]);await expect("state.page==='cells'&&hits.length===0&&cellValues.length===32")
 await run([1,0]);await page('fault')
 await p.getByText('模拟温度告警').click();await expect('state.fault')
 await p.getByText('恢复正常').click()
 await run([0,1,0,0]);await expect("state.page==='imu'&&state.zero[0]===0")
 await run([0,1,0]);await expect("state.page==='imu'&&state.zero[0]===state.roll")
 await run([1]);await expect("state.page==='menu'&&state.focus===-1")
 await run([0,-1,0,1]);await page('home')
 await run([-1,0,0,1,1,0,1]);await expect("state.page==='effect'&&state.draft===80")
 await p.keyboard.press('Escape');await expect("state.page==='home'&&state.effect===75")
 await run([0,0,1,1,0,1,0]);await expect("state.page==='display'&&state.effect===80")
 await run([-1,0,-1,0]);await expect("state.light===80")
 await run(['home',0,0,0,1,0,'home']);await expect("state.soc")
 await run([-1,0,1,0,1,0]);await page('ctrl')
 await run(['back','back',1,0]);await page('system')
 await run([0]);await expect("state.page==='menu'&&state.focus===2")
 await run(['home'])
 const box=await p.locator('#watch').boundingBox()
 const touch=(x,y)=>p.mouse.click(box.x+x/360*box.width,box.y+y/360*box.height)
 await touch(243,306);await page('bms')
 await run([1,0]);await expect("state.page==='unbind'&&state.focus===0")
 await run([1,0,'home',1,0]);await expect("state.page==='bms'&&!state.links.bms")
 await run([0,1,0,1,0]);await expect("state.links.bms==='ANT 03'&&state.page==='bms'")
 await run(['home']);await touch(117,306);await page('ctrl')
 await p.mouse.move(box.x+box.width/2,box.y+box.height/2);await p.mouse.down();await p.waitForTimeout(750);await p.mouse.up()
 await page('home')
 await p.mouse.wheel(0,100);await p.waitForTimeout(200);await page('cells')
 await p.click('#reset')
 const ids=await val('gallery');assert.equal(ids.length,15)
 for(const [i,id] of ids.entries()){
  await p.locator('#tree button').nth(i).click()
  await page(id);await expect("historyStack.length===levelOf(state.page)")
  if(i>=5){
   const prev=await val("parent[state.page]")
   await run(['back']);await page(prev)
  }
 }
 for(const selector of ['#zoom','#connections']){
  await p.click(selector)
  await val("document.querySelector('#large').decode()")
  await expect("document.querySelector('dialog').open")
  await p.keyboard.press('Escape')
 }
 await p.click('#reset')
 await p.setViewportSize({width:390,height:844})
 await p.screenshot({path:'mobile.png',fullPage:true})
 for(const id of ids){
  await val("jump('"+id+"')")
  await expect('document.documentElement.scrollWidth<=innerWidth')
  await run(['home']);await page('home')
 }
 const [download]=await Promise.all([p.waitForEvent('download'),p.click('#save')])
 const sharp=require('sharp'),info=await sharp(await download.path()).metadata()
 assert.equal(info.width,360);assert.equal(info.height,360);assert.ok(info.hasAlpha)
 console.log('PASS 5-page loop, 15 map destinations, setting return paths, alerts, calibration, device links, 390 & 1440 px')
 if(process.argv.includes('--motion')){
  const {paletteFor,quantizer,encode}=require('../bk7258-motion-gallery-20261214/apng.cjs').codec
  const frames=[]
  async function add(k,count,extra={}){
   const png=await p.evaluate(([page,extra])=>capture({...initial(),page,time:.35,...extra}),[k,extra])
   const frame=await sharp(Buffer.from(png.split(',')[1],'base64')).removeAlpha().raw().toBuffer()
   for(let i=0;i<count;i++)frames.push(frame)
  }
  for(let i=0;i<30;i++)await add('home',1,{speed:Math.round(68+33*Math.sin(tau(i))),time:i/4})
  function tau(i){return i*Math.PI/15}
  await add('cells',20);await add('status',20)
  for(let i=0;i<24;i++)await add('imu',1,{roll:Math.round(-12*Math.cos(i/23*Math.PI)),pitch:Math.round(9*Math.cos(i/23*Math.PI))})
  await add('menu',18,{focus:-1});await add('menu',14);await add('display',10)
  await add('display',5,{focus:1});await add('display',9,{focus:2});await add('effect',12)
  await add('effect',10,{draft:80});await add('display',15,{effect:80,focus:2})
  const palette=await paletteFor(frames)
  fs.writeFileSync('walkthrough.png',encode(frames.map(quantizer(palette)),palette,12))
 }
 assert.deepEqual(errors,[]);console.log('PASS')
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
