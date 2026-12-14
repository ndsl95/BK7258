const TAU=Math.PI*2,ink='#0a2944',red='#aa301d',green='#006848',cream='#fff2d5',gold='#ffd08a';
const canvas=document.querySelector('#screen'),ctx=canvas.getContext('2d');
const sheet=document.createElement('canvas');sheet.width=sheet.height=720;
const c=sheet.getContext('2d');c.scale(2,2);c.imageSmoothingQuality='high';
const art=document.querySelector('#art'),letters=document.querySelector('#digits');
const names=['行车首页','电池保护板','保护板连接','控制器连接','温度与故障','显示设置','驻车姿态','喷发速度'];
const base={level:undefined,trail:null,cell:-1,dialog:'',fdChoice:0,bmsChoice:0,zeroed:false,retry:3,page:0,v:68,threshold:75,ventDraft:null,ventSaved:false,amps:18.4,soc:false,pct:76,fd:1,bms:1,left:true,right:false,beam:true,blink:true,gear:2,alert:false,tilt:-12,moving:false};
const s={...base};
function paint(p,col,edge,w=1){
 if(col){c.fillStyle=col;c.fill(p)}
 if(edge){c.strokeStyle=edge;c.lineWidth=w;c.stroke(p)}
}
function path(d,...args){paint(new Path2D(d),...args)}
function circle(x,y,r,...args){let p=new Path2D();p.arc(x,y,r,0,TAU);paint(p,...args)}
function line(x1,y1,x2,y2,color,w=1){path('M'+x1+' '+y1+'L'+x2+' '+y2,null,color,w)}
function box(x,y,w,h,color,r=0,edge,lw){let p=new Path2D();p.roundRect(x,y,w,h,r);paint(p,color,edge,lw)}
function grad(y1,y2,...stops){return stops.reduce((g,[i,v])=>{g.addColorStop(i,v);return g},c.createLinearGradient(0,y1,0,y2))}
function haze(x,y,rx,ry,stops){
 c.save();c.translate(x,y);c.scale(rx,ry);let g=c.createRadialGradient(0,0,0,0,0,1);
 for(let [k,col] of stops)g.addColorStop(k,col);box(-1,-1,2,2,g);c.restore()
}
function txt(t,x,y,size,color=ink,f='Arial,"Microsoft YaHei"',weight=700,align='center',stroke='',w=2){
 c.save();c.font=weight+' '+size+'px '+f;c.textAlign=align;
 let m=c.measureText(t);y+=(m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)/2;
 if(stroke){c.lineWidth=w;c.strokeStyle=stroke;c.strokeText(t,x,y)}
 c.fillStyle=color;c.fillText(t,x,y);c.restore()
}
function at(x,y,fn,a=0,z=1){c.save();c.translate(x,y);c.rotate(a);c.scale(z,z);fn();c.restore()}
const clamp=v=>Math.max(0,Math.min(1,v)),smooth=v=>clamp(v)**2*(3-2*clamp(v));
const rand=n=>(Math.sin(321.31*n+15.72)*13873.485%1+1)%1;
function summit(x,y,size=1,clr=red){
 at(x,y,()=>{path('M-15 8 Q-4 -2 -4 -7 L4 -7 Q4 -3 15 8 L6 7 L2 5 L-6 8Z',clr);
 path('M-4 -6 L4 -6 L7 1 L2 -3 L1 1 L-1 -3 L-6 0Z',red)},0,size)
}
let landscapeLayer;
function skyline(){
 if(!landscapeLayer){
  const paper=document.createElement('canvas');paper.width=paper.height=720;
  const g=paper.getContext('2d');g.scale(2,2);g.imageSmoothingQuality='high';
  g.fillStyle='#0b4472';g.fillRect(0,0,360,360);
  g.drawImage(art,83,73,200,82,0,0,360,187);
  const ground=document.createElement('canvas');ground.width=ground.height=720;
  const gl=ground.getContext('2d');gl.scale(2,2);
  gl.save();gl.translate(-72,41);gl.scale(441/506,348/512);
  gl.clip(new Path2D('M62 349 L62 104 L96 65 L318 65 L355 97 L359 96 L369 98 L377 100 L391 95 L400 99 L425 130 L451 159 L488 191 L499 204 L502 282 L486 374 L432 450 L306 494 L160 479 L60 410Z'));
  gl.drawImage(art,0,0);gl.restore();
  gl.globalCompositeOperation='destination-in';
  const mist=gl.createLinearGradient(0,100,0,175);
  mist.addColorStop(0,'#0000');mist.addColorStop(1,'#000');
  gl.fillStyle=mist;gl.fillRect(0,0,360,360);
  g.drawImage(ground,0,0,360,360);
  g.save();g.translate(-72,41);g.scale(441/506,348/512);
  g.clip(new Path2D('M65 345 L65 329 L155 266 L216 221 L255 187 L300 152 L326 128 L359 97 L369 99 L377 101 L391 97 L400 100 L425 131 L451 160 L488 191 L499 204 L502 282 L486 374 L432 450 L306 494 L160 479 L60 410Z'));
  g.drawImage(art,0,0);g.restore();
  landscapeLayer=paper
 }
 c.drawImage(landscapeLayer,0,0,360,360)
}
function eruption(t,v,threshold){
 if(v===null)return;
 const level=s.level??pressureFor(v,threshold);
 at(254,110,()=>volcano(t,level,s.trail))
}
const glyphCache=new Map();
function outlinedDigit(ch,w,h){
 const id=ch+':'+w;
 if(glyphCache.has(id))return glyphCache.get(id);
 const glyph=document.createElement('canvas');glyph.width=w*2+24;glyph.height=h*2+24;
 const g=glyph.getContext('2d');g.imageSmoothingQuality='high';
 const mask=document.createElement('canvas');mask.width=w*2;mask.height=h*2;
 const m=mask.getContext('2d');m.imageSmoothingQuality='high';
 m.drawImage(letters,+ch*152,0,152,168,0,0,w*2,h*2);
 m.globalCompositeOperation='source-in';m.fillStyle='white';m.fillRect(0,0,w*2,h*2);
 for(const [r,clr] of [[6,ink],[4,'#ffffff']]){
  m.fillStyle=clr;m.fillRect(0,0,w*2,h*2);
  for(let j=0;j<36;j++){const a=j*TAU/36;g.drawImage(mask,12+Math.round(Math.cos(a)*r),12+Math.round(Math.sin(a)*r))}
  g.drawImage(mask,12,12)
 }
 g.drawImage(letters,+ch*152,0,152,168,12,12,w*2,h*2);
 glyphCache.set(id,glyph);return glyph
}
function speed(v){
 const digits=v===null?'--':String(v),w=digits.length===3?60:83,h=digits.length===3?88:102;
 const center=digits.length===3?132:126;
 if(v===null)txt('--',126,115,98,ink,undefined,900,'center','white',4);
 else [...digits].forEach((d,j)=>c.drawImage(outlinedDigit(d,w,h),center+(j-digits.length/2)*w-6,115-h/2-6,w+12,h+12));
 txt('km/h',center,181,22,'white',undefined,800,'center',ink,4)
}
function device(x,state,fd){
 at(x,313,()=>{
  // Only outline the individual strokes that cross the treeline.
  for(const [col,w] of [['#071f37',4.3],['#fffef4',2.3]]){
   if(fd){
    box(-12,-10,23,20,null,2,col,w);
    for(let i=-6;i<9;i+=6){line(i,-13,i,-10,col,w-.4);line(i,10,i,13,col,w-.4)}
    path('M2 -8 L-6 1 H-1 L-3 8 5 -1 H0Z',col,w>3?col:null,1.8)
   }else{
    box(-15,-9,26,18,null,3,col,w);line(14,-3,14,3,col,w+.5);
    for(let i=-9;i<9;i+=6)line(i,-4,i,4,col,w+1)
   }
  }
  at(14,8,()=>{
   circle(0,0,9,state===1?'#44eab0':'#ff795d','#062037',1.7);
   if(state===1)path('M-4 0L-1 3 4 -3',null,ink,2.4);
   else if(state===0)path('M-3 -3L3 3M3 -3L-3 3',null,ink,2.2);
   else circle(0,0,2.6,ink)
  })
 })
}
function signals(){
 function arrow(x,dir){at(x,222,()=>{path('M-16 0 L-3 -11 V-5 H13 V5 H-3 V11Z','#63fbb6',ink,1.6)},dir)}
 if(s.left&&s.blink)arrow(114,0);if(s.right&&s.blink)arrow(246,Math.PI);
 if(s.beam)at(158,222,()=>{
  const d='M0 -10V10 C17 10 17 -10 0 -10ZM-16 -5L-5 -9 M-16 2L-5 -2 M-16 9L-5 5';
  path(d,null,ink,4.6);path(d,null,'#8ef5ff',2.6)
 });
 txt(s.gear,202,222,26,'#ffffff',undefined,700,'center',ink,2.3)
}
function power(x,val,unit){
 c.font='bold 30px Arial';let a=c.measureText(val).width,b=unit==='%'?19:14;
 const pigment='#061e37',edge='#fff2da';
 txt(val,x-(b+4)/2,263,30,pigment,undefined,700,'center',edge,1.9);
 txt(unit,x+(a+4)/2,267,18,pigment,undefined,700,'center',edge,1.9)
}
function home(t){
 skyline();eruption(t,s.v,s.threshold);
 if(window.recordScene){c.save();circle(180,180,178,null,ink,3.5);circle(180,180,175.6,null,'#e7ba79',1.2);window.recordScene(sheet);c.restore()}
 speed(s.v);signals();
 line(180,251,180,275,'#102943aa',1.4);
 power(112,s.bms===1?(s.soc?String(s.pct):'105.3'):'--',s.soc?'%':'V');
 power(249,s.bms===1?s.amps.toFixed(1):'--','A');
 device(145,s.fd,true);device(211,s.bms,false)
}
function draw(t=0){
 c.clearRect(0,0,360,360);c.save();c.lineCap='round';c.lineJoin='round';
 c.beginPath();c.arc(180,180,179.5,0,TAU);c.clip();c.fillStyle=cream;c.fillRect(0,0,360,360);
 if(!s.page)home(t);else secondary();
 circle(180,180,178,null,ink,3.5);circle(180,180,175.6,null,'#e7ba79',1.2);
 c.restore();ctx.clearRect(0,0,360,360);ctx.drawImage(sheet,0,0,360,360)
}
