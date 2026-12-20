const fs=require('fs'),sharp=require('sharp'),{chromium}=require('playwright');
process.chdir(__dirname);
const read=f=>fs.readFileSync(f,'utf8');
const src=f=>'data:image/png;base64,'+fs.readFileSync(f+'.png','base64');
const temp=fs.existsSync('template.html')?read('template.html'):'<!doctype html><meta charset="utf-8"><canvas width=360 height=360 id=screen></canvas>';
const html=temp+'<img hidden id=art src="'+src('fuji')+'"><img hidden id=digits src="'+src('digits')+'"><script>'+read('dial.js')+'\n'+read('magma.js')+'\n'+read('slope.js')+'\n'+read('pages.js')+'\n'+read('attitude.js')+'\n'+(fs.existsSync('ui.js')?read('ui.js'):'')+'</script>';
fs.writeFileSync('index.html',html);
fs.writeFileSync('vent-preview.html',html.replace('location.hash==="#vent"','true'));
(async()=>{
 const b=await chromium.launch({channel:'msedge',headless:true});
 try{
 const p=await b.newPage();p.on('pageerror',e=>{throw e});
 await p.addInitScript(()=>window.testing=true);
 await p.goto(require('url').pathToFileURL(__dirname+'/index.html').href);
 await p.evaluate(async()=>{await Promise.all([art.decode(),letters.decode()]);window.testing=true;});
 const terrain=await p.evaluate(()=>{
  const paper=document.createElement('canvas');paper.width=paper.height=sceneSide;
  paper.getContext('2d').drawImage(mountainScene(),0,0,sceneSide,sceneSide);
  return paper.toDataURL().split(',')[1]
 });
 fs.writeFileSync('terrain.png',Buffer.from(terrain,'base64'));
 const capture=async(patch,t=1.8)=>Buffer.from(await p.evaluate(([patch,t])=>{Object.assign(s,base,patch);draw(t);return canvas.toDataURL().split(',')[1]},[patch,t]),'base64');
 const grid=async (fname,shots,n=3)=>{
  const w=360,g=14;
  fs.writeFileSync(fname+'.png',await sharp({create:{width:n*(w+g)+g,height:Math.ceil(shots.length/n)*(w+g)+g,channels:3,background:'#101923'}}).composite(shots.map((input,i)=>({input,left:g+i%n*(w+g),top:g+Math.floor(i/n)*(w+g)}))).png().toBuffer())
 };
 const states=[{v:36},{v:68},{v:96},{v:128,soc:true,pct:100,amps:-118.4,right:true,left:false},{v:0,gear:'P',left:false,beam:false,amps:0,fd:1},{v:null,gear:'--',fd:2,bms:0,left:false,beam:false}];
 const samples=await Promise.all(states.map(x=>capture(x)));await grid('states',samples);
 if(!fs.existsSync('template.html'))return;
 const pages=await Promise.all([0,1,2,3,4,5,7,6].map(page=>capture({page,v:96})));
 pages.forEach((a,i)=>fs.writeFileSync('page'+(i+1)+'.png',a));
 await grid('overview',pages.slice(0,6));
 await grid('secondary',pages.slice(1));
 await grid('operations',await Promise.all([{page:1,cell:17},{page:1,bms:0},{page:2,dialog:'search'},{page:3,dialog:'remove'},{page:4,fd:0},{page:6}].map(item=>capture(item))));
 await grid('details',[pages[6],await capture({page:6,moving:true}),await capture({page:4,alert:true}),await capture({page:2,bms:2}),await capture({page:3,fd:0}),await capture({page:5,soc:true})]);
 const links=await Promise.all([[1,1],[0,1],[1,0],[0,0],[2,1],[1,2]].map(([fd,bms])=>capture({fd,bms,...(fd===1?{}:{v:null,gear:'--'})})));
 await grid('links',links);
 await grid('volcano',samples.slice(0,3));
 await grid('inside',await Promise.all([0,26,48,66,78,108].map(v=>capture({v,gear:v===0?'P':2}))));
 if(process.argv.includes('--gif')){
 const {spawnSync}=require('child_process');
 const ffmpeg=process.env.FFMPEG_PATH||'ffmpeg';
 const logo='../../code/tools/theme_compiler/ndsl95.png';
 const encode=(args,input)=>{
  const result=spawnSync(ffmpeg,['-y','-loglevel','error','-filter_complex_threads','1',...args],{input,windowsHide:true,maxBuffer:1e8});
  if(result.status!==0)throw Error(result.stderr?.toString()||result.error)
 };
 await p.evaluate(()=>{
  const sample={level:0,latched:false},output=document.createElement('canvas');
  output.width=1440;output.height=720;
  const g=output.getContext('2d');
  window.recordScene=img=>g.drawImage(img,0,0);
  window.renderStep=i=>{
   const t=i/25;
   g.fillStyle='#101923';g.fillRect(0,0,1440,720);
   const v=cycle(t);advanceMagma(sample,v,base.threshold,.04);
   Object.assign(s,base,{v,level:sample.level,trail:sample.trail,gear:v===0?'P':2,blink:i%26<14});
   draw(t);g.drawImage(sheet,720,0);return output.toDataURL('image/jpeg',.98).split(',')[1]
  }
 });
 const frames=[];
 for(let i=0;i<350;i++)frames.push(Buffer.from(await p.evaluate(n=>window.renderStep(n),i),'base64'));
 encode(['-f','image2pipe','-framerate','25','-vcodec','mjpeg','-i','pipe:0','-an','-c:v','libx264','-preset','fast','-pix_fmt','yuv420p','-crf','14','-movflags','+faststart','fuji.mp4'],Buffer.concat(frames));
 for(const [name,x] of [['inside',0],['eruption',720]]){
  encode(['-i','fuji.mp4','-i',logo,'-filter_complex','[0:v]crop=720:720:'+x+':0,scale=360:360:flags=lanczos[base];[base][1:v]overlay=(W-w)/2:276:format=rgb,split[a][b];[a]palettegen=reserve_transparent=0[p];[b][p]paletteuse=dither=none:diff_mode=rectangle','-loop','0',name+'.gif'])
 }
 const m=await sharp('eruption.gif',{animated:true}).metadata();console.log('GIF',m.pages,m.pageHeight,m.delay.reduce((a,b)=>a+b));
  }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
