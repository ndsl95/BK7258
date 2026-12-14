// Bake only artwork, digits and text masks. Sensor values and animation are live.
const fs=require('fs'),sharp=require('sharp'),{chromium}=require('playwright');
process.chdir(__dirname);
let out=[],size=0;
function emit(name,b,type='uint8_t'){
 size+=b.length*(type==='uint16_t'?2:1);
 out.push('static const '+type+' '+name+'[]={');
 for(let i=0;i<b.length;i+=36)out.push(b.slice(i,i+36).join(',')+',');
 out.push('};')
}
function nibble(a){let b=[];for(let i=0;i<a.length;i+=2)b.push(a[i]|((a[i+1]||0)<<4));return b}
const rgb=(r,g,b)=>((r&248)<<8)|((g&252)<<3)|(b>>3);
(async()=>{
 const browser=await chromium.launch({channel:'msedge',headless:true});
 try{
 const p=await browser.newPage();
 await p.addInitScript(()=>window.testing=true);
 await p.goto(require('url').pathToFileURL(__dirname+'/index.html').href);
 const [paint,atlas,fonts,paths]=await p.evaluate(async()=>{
  await Promise.all([letters.decode(),art.decode()]);
  c.save();c.beginPath();c.arc(180,180,179,0,TAU);c.clip();skyline();
  circle(180,180,178,null,ink,3.5);circle(180,180,175.6,null,'#e7ba79',1.2);
  c.restore();ctx.drawImage(sheet,0,0,360,360);
  const a=document.createElement('canvas');a.width=820;a.height=100;
  const d=a.getContext('2d',{willReadFrequently:true});
  for(let i=0;i<10;i++)d.drawImage(outlinedDigit(String(i),83,102),82*i-6,-7,95,114);
  const digits=a.toDataURL().split(',')[1];
  const chars='喷发速度默认每格调节位作储并挡操效暂有正读转速首电池保护板连接控制器温度与故障显示设置驻车姿态总压量流单体在线离搜索取消绑定确认选择返回上下一页长短按滚动切换保存中开机自动重试未已等待秒后失败蓝牙忙请稍再服务不可用地址尾号设备无数据最高低第串详情总览剩余主左倾右水平前俯仰传感异常稳定行驶时静归零压差仅本次内存写入停止附近找到断刷新继续更改无法断开重新扫描当前进入电芯前后清除载解绑用第主℃°·？！，';
  const ascii=Array.from({length:95},(_,i)=>String.fromCharCode(32+i)).join('');
  const groups=[[16,chars+ascii+'横角恢复'],[22,'喷发速度电池保护板连接控制器温度与故障显示设置驻车姿态远驱已未绑定离在线重中无数据确认取消失败静止时左右倾水平第串0123456789°C.-V% +'],[30,'0123456789.-+PAV% °C']];
  const sets=[];
  for(const [sz,all] of groups){
   let records=[];
   for(const ch of new Set(all)){
    a.width=56;a.height=sz+6;
    d.font='bold '+sz+'px Arial,"Microsoft YaHei"';d.fillStyle='white';d.strokeStyle='black';d.lineJoin='round';
    d.lineWidth=sz===16?3:3.6;
    const m=d.measureText(ch),adv=Math.ceil(m.width),w=adv+4,h=a.height;
    const y=Math.round(h/2+(m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)/2);
    const yy=ch==='.'?h*.81:ch===','?h*.8:ch==='°'?y-sz*.19:y;
    d.strokeText(ch,2,yy);d.fillText(ch,2,yy);
    const b=d.getImageData(0,0,w,h).data,pix=[];
    for(let i=0;i<b.length;i+=4){
     pix.push(b[i+3]<15?0:b[i+3]<230&&b[i]<18?Math.round(b[i+3]*6/255):6+Math.round(b[i]*9/255))
    }
    records.push([ch.charCodeAt(0),adv,pix])
   }
   // Append new masks without moving existing bitmaps. Lookup stays sorted by code point.
   const tail=sz===16?'横角恢复':sz===22?'+':'';
   const key=n=>n+(tail.includes(String.fromCharCode(n))?65536:0);
   sets.push([sz,records.sort((a,b)=>key(a[0])-key(b[0]))])
  }
  return [canvas.toDataURL().split(',')[1],digits,sets,gullies]
 });
 const bitmap=await sharp(Buffer.from(paint,'base64')).flatten({background:'#000'}).png({palette:true,colours:256,dither:0}).toBuffer();
 const data=await sharp(bitmap).removeAlpha().raw().toBuffer();
 const map=new Map(),pixels=[];
 for(let i=0;i<data.length;i+=3){let v=rgb(data[i],data[i+1],data[i+2]);if(!map.has(v))map.set(v,map.size);pixels.push(map.get(v))}
 emit('kf_palette',[...map.keys()],'uint16_t');emit('kf_art',pixels);
 const dig=await sharp(Buffer.from(atlas,'base64')).ensureAlpha().raw().toBuffer();
 const colors=[0x092642,0x143e68,0x427ca9,0xa83117,0xffffff,0xe8d3ae,0x8ba9c0,0x702522,0x456483,0xd26b56,0x244e76,0x101f30,0x97a4af,0xefad91,0x7892a4].map(n=>[n>>16,n>>8&255,n&255]);
 emit('kf_colors',[0,...colors.map(v=>rgb(...v))],'uint16_t');
 const bits=[];
 for(let i=0;i<dig.length;i+=4){
  let v=0,dist=1e9;
  if(dig[i+3]>104)colors.forEach(([r,g,b],j)=>{const ds=(r-dig[i])**2+(g-dig[i+1])**2+(b-dig[i+2])**2;if(ds<dist){dist=ds;v=j+1}});
  bits.push(v)
 }
 emit('kf_digits',nibble(bits));
 for(const [sz,records] of fonts){
  const info=[],bytes=[];
  for(const [ch,w,pix] of records){info.push([ch,w,bytes.length]);bytes.push(...nibble(pix))}
  emit('kf_bits'+sz,bytes);
  out.push('static const kf_glyph_t kf_glyphs'+sz+'[]={'+info.sort((a,b)=>a[0]-b[0]).map(g=>'{'+g.join(',')+'}').join(',')+'};')
 }
 out.push('static const int8_t gullies[6][14][2]={'+paths.map(pts=>'{'+pts.map(v=>'{'+v.join(',')+'}').join(',')+',{0,-1}}').join(',')+'};');
 fs.writeFileSync('kaifeng_assets.inc',out.join('\n')+'\n');console.log('packed',size,'bytes');
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
