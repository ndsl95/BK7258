const {chromium}=require('playwright'),assert=require('node:assert/strict'),sharp=require('sharp'),fs=require('fs');
process.chdir(__dirname);
(async()=>{
 const b=await chromium.launch({channel:'msedge',headless:true});
 try{
 const p=await b.newPage({viewport:{width:1100,height:768}}),errors=[];
 p.on('pageerror',e=>errors.push(e.message));
 await p.goto(require('url').pathToFileURL(__dirname+'/index.html').href);
 await p.waitForSelector('#auto');
 const press=async t=>p.getByRole('button',{name:t,exact:true}).click();
 const set=async(id,v)=>p.locator('#'+id).evaluate((e,v)=>{e.value=v;e.dispatchEvent(new Event('input'))},v);
 const expectPhase=async t=>p.waitForFunction(t=>document.getElementById('phase').textContent===t,t,{timeout:1800});
 const speed=async(v,t)=>{await set('speedRange',v);await expectPhase(t)};
 assert.equal(await p.evaluate(()=>auto),true);
 await press('静止');await expectPhase('静默');await press('急加速');
 for(const label of ['山腹微亮','沿裂隙上升','逼近山口','向外喷发'])await expectPhase(label);
 await speed(72,'向外喷发');await speed(71,'逼近山口');await speed(48,'沿裂隙上升');
 await speed(25,'山腹微亮');await speed(0,'静默');
 await set('startRange',100);await speed(52,'沿裂隙上升');await speed(95,'逼近山口');await speed(100,'向外喷发');
 await press('复位');await press('自动演示');await expectPhase('静默');await expectPhase('山腹微亮');await expectPhase('沿裂隙上升');await press('暂停演示');
 const tests=await p.evaluate(()=>{
  const q={level:0,latched:false};let rise=0,previous=0;
  for(let i=1;i<=250;i++){
   advanceMagma(q,130,75,.02);
   if(q.level>=1&&!rise)rise=i*.02;
   if(q.level<previous||q.level-previous>.008)throw Error('discontinuous ascent');
   previous=q.level
  }
  if(!rise||rise<2.5)throw Error('no buildup');
  advanceMagma(q,null,75,.03);
  if(q.level)throw Error('stale reading');
  for(let i=0;i<100;i++)advanceMagma(q,i<50?120:20,75,.02);
  if(q.level>=1)throw Error('aborted climb');
  return {directStepSecondsToVent:rise,interrupted:true,missing:true}
 });
 await p.locator('canvas').click({position:{x:144,y:313}});assert.equal(await p.evaluate(()=>s.page),3);
 await press('未绑定');await press('回首页');await expectPhase('无数据');await press('复位');
 await p.locator('canvas').click({position:{x:212,y:313}});assert.equal(await p.evaluate(()=>s.page),2);
 await press('未绑定');await press('回首页');assert.equal(await p.evaluate(()=>s.bms),0);await press('复位');
 await press('显示设置');await press('剩余电量');await press('保存并返回');assert.equal(await p.evaluate(()=>s.soc),true);
 await press('温度与故障');await p.locator('canvas').click();assert.equal(await p.evaluate(()=>s.page),0);
 await press('驻车姿态');
 await press('行驶中');assert.equal(await p.evaluate(()=>sample().moving),true);
 const screen=p.locator('canvas');
 const go=async n=>p.locator('nav button').nth(n===7?6:n===6?7:n).click();
 const tap=async(x,y,delay=0)=>screen.click({position:{x,y},delay});
 const read=key=>p.evaluate(k=>s[k],key);
 await press('传感异常');assert.deepEqual(await p.evaluate(()=>sample().vals),[null,null,null]);
 await p.evaluate(()=>setPose('manual',-25,20));
 const before=await p.evaluate(()=>sample());
 assert.equal(before.roll,-25);assert.equal(before.pitch,20);
 await tap(180,150,800);
 const after=await p.evaluate(()=>sample());
 assert.equal(await read('page'),6);assert.equal(after.roll,0);assert.equal(after.pitch,0);
 assert(after.vals.every((v,i)=>Math.abs(v-before.vals[i])<7));
 await tap(170,157);assert.equal(await read('page'),0);await go(4);
 await press('模拟故障');assert.equal(await read('alert'),true);
 await go(1);
 for(let j=0;j<32;j++){
   await tap(89+68*(j%4),Math.round(141+19.5*Math.floor(j/4)));
   assert.equal(await read('cell'),j);
   await tap(180,310);assert.equal(await read('cell'),-1)
 }
 await press('最低电压');assert.equal(await read('cell'),17);
 await tap(255,309);assert.equal(await read('cell'),18);
 await tap(180,309);await press('最高电压');assert.equal(await read('cell'),27);
 await press('回总览');await press('未绑定');await tap(180,259);assert.equal(await read('page'),2);
 for(const [n,k] of [[2,'bms'],[3,'fd']]){
   await go(n);
   await tap(118,255);assert.equal(await read('dialog'),'search');
   await tap(155,244);assert.equal(await read(k+'Choice'),1);assert.equal(await read(k),2);
   await p.waitForFunction(k=>s[k]===1,k,{timeout:5000});
   await tap(253,256);assert.equal(await read('dialog'),'remove');
   await tap(118,255);assert.equal(await read(k),1);
   await tap(253,256);await tap(243,255);assert.equal(await read(k),0);
   await press('已连接')
 }
 await go(5);await tap(129,90);assert.equal(await read('soc'),false);
 await tap(210,310);assert.equal(await read('soc'),true);
 await go(5);await tap(210,186);await screen.hover();await p.mouse.wheel(0,100);
 await p.waitForFunction(()=>!s.soc,null,{timeout:1500});
 await tap(141,312);assert.equal(await read('soc'),false);assert.equal(await read('page'),0);
 await go(2);await tap(150,140,820);assert.equal(await read('page'),0);
 Object.assign(tests,{cellsTapped:32,links:['bms','fd'],retryAndUnbind:true,saveAndCancel:true,wheel:true,holdZero:true,holdHome:true});
 assert.equal(await read('threshold'),75);
 await screen.hover();await p.mouse.wheel(0,-100);await p.waitForFunction(()=>s.page===6);await p.keyboard.press("ArrowLeft");assert.equal(await read("page"),7);
 await tap(302,230);assert.equal(await read('ventDraft'),80);assert.equal(await read('threshold'),75);
 await tap(220,308);assert.equal(await read('threshold'),75);assert.equal(await read('ventDraft'),null);
 await tap(204,230);assert.equal(await read('ventDraft'),100);await tap(140,307);
 assert.equal(await read('threshold'),100);
 await tap(124,129);await p.keyboard.press('ArrowLeft');assert.equal(await read('ventDraft'),95);
 await tap(130,120,810);assert.equal(await read('ventDraft'),null);assert.equal(await read('threshold'),100);
 await press('默认 75');await press('保存');assert.equal(await read('threshold'),75);
 await press('回首页试跑');assert.equal(await read('page'),0);assert.equal(await p.evaluate(()=>auto),true);
 tests.ventPage=true;
 await p.setViewportSize({width:360,height:800});
 for(let i=0;i<8;i++){
  await go(i);assert.equal(await p.evaluate(()=>s.page),i);
  assert.equal(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true)
 }
 const m=await sharp('eruption.gif',{animated:true}).metadata(),ms=m.delay.reduce((a,b)=>a+b);
 assert.deepEqual([m.width,m.pageHeight,ms,m.loop],[360,360,14000,0]);assert(m.delay.every(x=>x>=40));assert.deepEqual(errors,[]);
 for(let i=1;i<=8;i++){const pic=await sharp('page'+i+'.png').metadata();assert.deepEqual([pic.width,pic.height],[360,360])}
 const zoom=await sharp('inside.gif',{animated:true}).metadata();
 assert.equal(zoom.delay.reduce((a,b)=>a+b),ms);
 const report={tests,browser:'Edge',pages:8,sizes:['1100x768','360x800'],speedTests:[0,101,72,71,48,25,0,52,95,100],customThreshold:100,autoplay:true,deviceTargets:true,settings:true,attitude:true,gif:{frames:m.pages,ms},errors};
 fs.writeFileSync('checks.json',JSON.stringify(report,null,2));console.log(report)
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
