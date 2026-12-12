const fs=require('node:fs'),{chromium}=require('playwright'),{pathToFileURL}=require('node:url'),path=require('node:path');
process.chdir(__dirname);
const read=f=>fs.readFileSync(f),write=(f,d)=>fs.writeFileSync(f,d);
const pack=read('../../firmware/hyperx_dashboard_assets.bin');
let pos=32+360*360*2+Math.ceil(314*314*2/32)*32;
const masks=Array.from({length:10},(_,i)=>{
  const n=(i===1?42:61)*49,a=pack.subarray(pos+2*n,pos+3*n);pos+=Math.ceil(3*n/32)*32;
  return a.toString('base64')
});
if(pos!==pack.length||pack.toString('ascii',0,4)!=='HXPI')throw Error('Unexpected dashboard pack');
const html=read('preview.template.html').toString().replace('/* RENDERER */',()=>read('theme.js').toString()).replace('/* DATA */',()=>JSON.stringify('data:image/webp;base64,'+read('painting.webp').toString('base64'))+','+JSON.stringify(masks));
write('preview.html',html);
(async()=>{
 const browser=await chromium.launch({channel:'msedge',headless:true});
 try{
 const page=await browser.newPage({viewport:{width:1200,height:1010}});page.on('pageerror',e=>console.error(e));
 await page.goto(pathToFileURL(path.resolve('preview.html')).href);await page.waitForFunction(()=>window.ready,null,{timeout:5000});
 const images=await page.evaluate(()=>{
   const result={},save=(k,b)=>result[k]=b.toDataURL().split(',')[1];
   const list=[render(0),render(1),render(2,68,false,false),render(3,68,false,false),render(4),render(5)];
   const all=canvas(1128,752),ctx=all.getContext('2d');ctx.fillStyle='#000';ctx.fillRect(0,0,1128,752);
   list.forEach((b,i)=>{
     const frame=size(b);save(['dashboard','battery','bluetooth','controller','diagnostics','settings'][i],frame);
     ctx.drawImage(frame,8+376*(i%3),8+376*Math.floor(i/3))
   });
   save('overview',all);save('backplate',size(dark));save('illuminated',size(light,314,314,20,13));save('shared',size(base));save('bms',size(grid));
   digits.forEach((p,i)=>save('digit'+i,p));
   return result
 });
 fs.mkdirSync('layers',{recursive:true});
 for(const [k,v] of Object.entries(images))write((/^(backplate|illuminated|shared|digit|bms)/.test(k)?'layers/':'')+k+'.png',Buffer.from(v,'base64'));
 const snapshot=()=>page.evaluate(()=>views.map(b=>b.toDataURL()));
 const before=await snapshot();await page.locator('#speed').fill('128');const after=await snapshot();
 if(before[0]===after[0]||before[1]!==after[1])throw Error('speed control');
 await page.locator('#soc').check();const changed=await snapshot();if(changed[5]===after[5]||changed[0]===after[0])throw Error('SOC control');
 const icons=()=>page.evaluate(()=>[123,232].map(x=>Array.from(views[0].getContext('2d').getImageData(x-14,221,30,29).data).join(',')));
 const on=await icons();
 for(const [fd,bms] of [[false,true],[false,false],[true,false],[true,true]]){
   await page.locator('#fd').setChecked(fd);await page.locator('#live').setChecked(bms);
   const states=await icons(),pages=await snapshot();
   if((states[0]===on[0])!==fd||(states[1]===on[1])!==bms)throw Error('device indicator mismatch');
   for(const i of [1,2,3,4,5])if((pages[i]===changed[i])!==([3,4].includes(i)?fd:bms))throw Error('connection page '+i)
 }
 await page.setViewportSize({width:375,height:800});if(!await page.evaluate(()=>document.documentElement.scrollWidth<=375))throw Error('mobile overflow');
 console.log('Six pages, speed, SOC, four FD/BMS combinations and narrow viewport verified');
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
