// Render at 3x for antialiasing. All design coordinates are 360 px.
const tau=2*Math.PI, rad=a=>a*Math.PI/180, S=3;
const ivory='#fff1c5', gold='#ffda86', dim='#c1d0de', blue='#81edff', green='#68f8a5';
const canvas=(w=360,h=w)=>Object.assign(document.createElement('canvas'),{width:w,height:h});
let c;
function sheet(draw){
  const b=canvas(360*S),prev=c;c=b.getContext('2d');c.scale(S,S);
  c.lineJoin='round';c.lineCap='round';draw();c=prev;return b;
}
function paint(b){c.drawImage(b,0,0,360,360)}
function gradient(g,colors){
  colors.forEach((v,i)=>g.addColorStop(i/(colors.length-1),v));return g;
}
function path(fill,stroke,w=1){
  if(fill){c.fillStyle=fill;c.fill()}
  if(stroke){c.strokeStyle=stroke;c.lineWidth=w;c.stroke()}
}
function arc(x,y,r,color,w=1,a=0,b=360){
  c.beginPath();c.arc(x,y,r,rad(a),rad(b));path(null,color,w)
}
function dot(x,y,r,col){
  c.beginPath();c.arc(x,y,r,0,tau);path(col)
}
function line(points,color,w=1){
  c.beginPath();points.forEach(([x,y],i)=>i?c.lineTo(x,y):c.moveTo(x,y));path(null,color,w)
}
function rect(x,y,w,h,r,fill,stroke,lw){
  c.beginPath();c.roundRect(x,y,w,h,r);path(fill,stroke,lw)
}
function glow(color,blur,fn){
  c.save();c.shadowColor=color;c.shadowBlur=blur*S;fn();c.restore()
}
function text(str,x,y,size=14,col=ivory,weight=600,align='center',font='Arial, Microsoft YaHei',outline=0){
  c.font=weight+' '+size+'px '+font;c.textBaseline='middle';c.textAlign=align;
  if(outline){c.strokeStyle='#051024';c.lineWidth=outline;c.strokeText(str,x,y)}
  c.fillStyle=col;c.fillText(str,x,y)
}
function panel(x,y,w,h,focus=false,r=9){
  const back=gradient(c.createLinearGradient(x,y,x+w*.3,y+h),focus?['#5d4829f5','#192c44f2','#102239ed']:['#1d3452c6','#081830c8','#0e2442ca']);
  glow('#000c',4,()=>rect(x,y,w,h,r,back,focus?gold:'#cda45e',focus?2:.9));
  rect(x+2.4,y+2.4,w-4.8,h-4.8,r-2,null,'#ffe4a22d',.7)
}
function point(r,a){return [177+r*Math.cos(rad(a)),170+r*Math.sin(rad(a))]}
function band(r,color,w=1,a=150,b=390){arc(177,170,r,color,w,a,b)}
function metal(angle){
  return gradient(c.createConicGradient(angle,180,180),['#311f13','#795228','#eec175','#fff3c4','#94612b','#372114','#b98a45','#fee1a0','#80542b','#271917','#af7c3d','#ffe4a0','#946124','#311f13'])
}
function sky(image){
  c.fillStyle='#000';c.fillRect(0,0,360,360);c.save();
  c.beginPath();c.arc(180,180,170,0,tau);c.clip();
  // Fit moon and cypress into the circular crop. Reflect the painting at the frame.
  const tile=canvas(image.width*3,image.height*3),ctx=tile.getContext('2d');
  for(let i=-1;i<=1;i++)for(let j=-1;j<=1;j++){
    ctx.save();ctx.translate((i<0?1:i>0?3:1)*image.width,(j<0?1:j>0?3:1)*image.height);
    ctx.scale(i?-1:1,j?-1:1);ctx.drawImage(image,0,0);ctx.restore()
  }
  // Fade into the blue sky beyond the right edge, keeping just one crescent.
  const side=canvas(220,image.height),u=side.getContext('2d');
  u.drawImage(image,375,0,220,image.height,0,0,220,image.height);
  u.globalCompositeOperation='destination-in';
  const fade=u.createLinearGradient(0,0,0,image.height);
  fade.addColorStop(0,'white');fade.addColorStop(.29,'white');fade.addColorStop(.44,'transparent');
  u.fillStyle=fade;u.fillRect(0,0,220,image.height);
  u.fillStyle=gradient(u.createLinearGradient(0,0,85,0),['transparent','white']);u.fillRect(0,0,220,image.height);
  ctx.drawImage(side,2*image.width-20,image.height);
  const temp=canvas(360*S),t=temp.getContext('2d');t.imageSmoothingQuality='high';
  for(let i=0;i<temp.height;i++){
    const y=i/S,f=Math.min(1,Math.max(0,(y-86)/160)),w=299+126*f*f*(3-2*f);
    t.drawImage(tile,(1.575+.057*(1-f)-180/w)*image.width,(1+(y-35)/310)*image.height,360/w*image.width,image.height/(310*S),0,i,360*S,1)
  }
  paint(temp);c.fillStyle='#041a4830';c.fillRect(0,0,360,360);
  const shade=c.createRadialGradient(180,170,64,180,180,174);
  shade.addColorStop(0,'#020c2644');shade.addColorStop(.62,'#02102b08');shade.addColorStop(1,'#000616a9');
  dot(180,180,178,shade);c.restore();
  for(const [r,width,angle] of [[174,10,.6],[176.8,2.2,2.9],[174,3.7,.1],[171.7,1,2],[169.5,2.6,1.6],[167.4,1,.1]])
    arc(180,180,r,metal(angle),width);
  for(let i=0;i<240;i++)arc(180,180,174,i%5?'#2b130d70':'#fff4bd8a',2.7,i*1.5,i*1.5+.14);
  arc(180,180,173,'#1e100d50',11);arc(180,180,178.9,'#fdd28080',.6);arc(180,180,166,'#241706aa',1.4)
}
function dial(lit){
  paint(base);
  dot(177,170,96,'#0215346e');
  band(151,'#03153c75',16);band(126,'#04152d26',35);
  if(lit){
    for(const [r,width,col] of [[143,25,'#f58a1630'],[147,16,'#ffae3050'],[151,5,'#ffbd4480'],[154,2,'#ffeeb0']])
      glow('#ffad23',4,()=>band(r,col,width))
  }
  c.save();c.globalCompositeOperation='screen';
  for(const [x,y,r] of [[263,89,29],[176,60,15],[213,106,12],[58,89,15],[91,202,19]]){
    const g=c.createRadialGradient(x,y,0,x,y,r);g.addColorStop(0,'#ffc141a0');g.addColorStop(1,'#ffcb3300');dot(x,y,r,g)
  }
  c.restore();
  for(const [r,w] of [[156,1],[141,.65],[99,.75],[96,1.2]])band(r,lit?'#ffdb81':metal(.6),w);
  c.save();c.lineCap='butt';
  for(let i=0;i<=80;i++){
    const a=150+i*3,major=i%10===0,mid=i%5===0;
    line([point(155,a),point(major?140:mid?144:148,a)],major?'#fff8d7':lit?'#fff0b1':'#ffd678',major?3.8:mid?1.8:1)
  }
  c.restore();
  for(let i=0;i<=8;i++){
    const [x,y]=point(121,150+i*30);c.save();c.translate(x,y);c.transform(1.18,0,-.23,.92,0,0);
    text(i*20,0,1,16,lit?'#fff8d6':gold,700,'center','Arial',3.4);c.restore()
  }
  arc(177,170,96,'#e4b46780',.8,30,150);
  const shadow=gradient(c.createLinearGradient(0,247,0,332),['#000c2100','#00091be3','#04112530']);
  c.save();c.beginPath();c.arc(180,180,165,0,tau);c.clip();c.fillStyle=shadow;c.fillRect(0,247,360,90);c.restore();
  c.save();c.translate(177,235);c.transform(1.18,0,-.23,1,0,0);
  text('km/h',0,0,16,gold,600,'center','Arial',3);c.restore();
  glow('#ffb431',5,()=>line([[128,216],[226,216]],gradient(c.createLinearGradient(128,0,226,0),['#ffb62e00','#fff2b2','#ffb62e00']),1.6));
  line([[177,284],[177,298]],'#ffdd917f');
}
function bluetooth(x,y,col){
  line([[x-5,y-5],[x+5,y+4],[x,y+9],[x,y-9],[x+5,y-4],[x-5,y+5]],col,1.55)
}
function device(x,motor,online){
  const col=online?green:'#a1aebd',bg='#091832';
  dot(x,235,13,bg);arc(x,235,13,col);
  const a=x-1,b=234;
  if(motor){
    for(let i=-4;i<=4;i+=4){
      line([[a+i,b-9],[a+i,b+9]],col,2);line([[a-9,b+i],[a+9,b+i]],col,2)
    }
    rect(a-6,b-6,13,13,2,col);
    line([[a+2,b-4],[a-2,b],[a+2,b],[a-2,b+4]],bg,2)
  }else{
    rect(a-8,b-5,15,10,2,bg,col,1.3);
    line([[a+9,b-2],[a+9,b+2]],col,2);
    for(let i=-4;i<=4;i+=4)line([[a+i,b-2],[a+i,b+2]],col,2)
  }
  if(online){dot(x+10,244,5,col);line([[x+8,244],[x+10,246],[x+13,242]],'#082330',1.4)}
}
function speedo(speed,soc,live,fd){
  paint(dark);const a=150+speed*1.5;
  if(speed>0){
    c.save();c.beginPath();c.arc(177,170,157,rad(150),rad(a));c.arc(177,170,95,rad(a),rad(150),true);c.closePath();c.clip();paint(light);c.restore()
  }
  const needle=(r,z,w,col)=>line([point(r,a),point(z,a)],col,w);
  glow('#ffb326',8,()=>needle(96,153,7,'#ff9c21b0'));glow('#ffdf68',4,()=>needle(96,154,4,'#ffd763'));needle(96,154,1.9,'#ffffef');
  for(const d of [-1,1]){
    const x=177+d*59,col=d<0&&speed>0?green:'#526276';
    glow(col,d<0&&speed>0?6:0,()=>{c.beginPath();for(const [u,v] of [[12,0],[0,-9],[0,-4],[-10,-4],[-10,4],[0,4],[0,9]])c.lineTo(x+u*d,130+v);path(col)})
  }
  glow(green,3,()=>{arc(160,130,9,green,2,-90,90);line([[160,121],[160,139]],green,2);
    for(let j=-5;j<=5;j+=5)line([[155,130+j],[144,134+j]],green,1.7)});
  text(speed===0?'P':speed<45?'1':speed<90?'2':'3',197,131,20);
  const parts=Array.from(String(speed),n=>digits[n]);let x=177-Math.floor((parts.reduce((w,p)=>w+p.width+2,-2))/2);
  for(const p of parts){
    glow('#030819',5,()=>c.drawImage(p,x,157));x+=p.width+2
  }
  device(123,true,fd);device(232,false,live);
  for(const [x,v] of [[130,soc?(live?'76 %':'-- %'):'76.2 V'],[224,live?(speed?'18.4 A':'0.0 A'):'-- A']])
    text(v,x,292,20,ivory,500,'center','Arial',3)
}
function title(cn,en,y=42){
  paint(base);
  const shade=gradient(c.createLinearGradient(0,12,0,125),['#000a2100','#04132e85','#06102700']);
  c.save();c.beginPath();c.arc(180,180,166,0,tau);c.clip();c.fillStyle=shade;c.fillRect(0,12,360,113);c.restore();
  text(cn,180,y,20,ivory,700,'center','Microsoft YaHei, Arial',3);
  const r=Math.max(49,en.length*3.55+6);
  for(let d of [-1,1]){
    line([[180+d*r,y+19],[180+d*(r+16),y+19]],gold,.9);dot(180+d*(r+16),y+19,1.5,gold)
  }
  text(en,180,y+20,11,gold,700,'center','Arial',2.6)
}
const centered=(s,x,y,size=13,col=ivory)=>text(s,x,y,size,col,500,'center','Microsoft YaHei',3);
function cellsBase(){
  title('电池保护板','BMS  /  ANT',35);
  for(const [x,k] of [[106,'总压  V'],[180,'SOC  %'],[254,'电流  A']]){
    panel(x-35,64,70,42,false,6);text(k,x,76,12,gold,500)
  }
  centered('单体电压  /  V',92,118,12);centered('01 – 32',274,118,12);
  panel(88,290,184,25,false,6);text('压差',110,303,12,gold,400);text('mV',179,303,12,gold,400);
  line([[198,296],[198,309]],'#d4ae6a88');
  centered('最低',107,279,12,blue);centered('最高',212,279,12,gold)
}
const cells=[3287,3290,3285,3294,3288,3291,3283,3292,3286,3288,3295,3284,3289,3291,3287,3293,3285,3282,3290,3287,3294,3288,3292,3289,3291,3286,3288,3300,3284,3293,3287,3291];
function bms(live){
  paint(grid);
  const lo=Math.min(...cells),hi=Math.max(...cells),total=cells.reduce((a,b)=>a+b);
  for(const [x,v] of [[106,(total/1000).toFixed(2)],[180,'76'],[254,'+18.4']])text(live?v:'--',x,94,17);
  cells.forEach((mv,i)=>{
    let x=49+i%4*66,y=128+Math.floor(i/4)*18,low=live&&mv===lo,high=live&&mv===hi;
    const color=low?blue:high?gold:dim;
    rect(x,y,64,16,3,low?'#08445e':high?'#633909':'#061831ef',low||high?color:'#6d8399',.7);
    text(String(i+1).padStart(2,'0'),x+10,y+9,12,color,500);
    line([[x+20,y+4],[x+20,y+12]],'#ffe5ac68',.75);
    text(live?(mv/1000).toFixed(3):'--',x+42,y+9,13,low||high?color:'#fff7dd',600)
  });
  centered(live?cells.indexOf(lo)+1:'--',140,279,14,blue);centered(live?cells.indexOf(hi)+1:'--',254,279,14,gold);
  text(live?hi-lo:'--',148,304,18);text(live?'LINK':'OFF',239,304,14,live?green:dim)
}
function setup(fd,live){
  title(fd?'FARDRIVER':'蓝牙设置',fd?'BLUETOOTH':'BMS / BLUETOOTH');
  panel(64,77,232,111);rect(78,91,32,32,7,'#b07b322e','#e3bd7a');
  glow('#ffc653',6,()=>bluetooth(94,107,gold));
  text('当前绑定',121,96,12,dim,400,'left');
  text(live?(fd?'YuanQu · 02':'ANT · 01'):(fd?'未绑定':'暂无保护板'),120,118,18,ivory,700,'left');
  line([[79,134],[281,134]],'#e8bd715a');dot(82,151,3.4,live?green:gold);
  text(live?'已连接':'未连接',93,152,14,live?green:ivory,600,'left');
  text(fd?'远驱控制器':'ANT 保护板',281,152,12,dim,400,'right');
  text(live?'模拟连接，仅用于预览':'短按波轮选择搜索',79,173,12,dim,400,'left');
  panel(64,198,232,45);arc(137,218,5.3,gold,2);line([[141,222],[146,227]],gold,2);
  text(fd?'搜索设备':'搜索保护板',195,221,15);
  if(live){panel(114,251,132,39);text('取消绑定',180,271,14)}
  centered('长按返回',180,305,14)
}
function status(live){
  title('温度与故障','DIAGNOSTICS');
  panel(59,89,242,125);
  ['控制器','电机','主板'].forEach((k,i)=>{
    const y=111+41*i;if(i)line([[75,y-21],[285,y-21]],'#e8bd715a');
    text(k,109,y,15);text(live||i===2?[42,51,38][i]:'--',233,y,20,gold);text('°C',269,y,15,dim,400)
  });
  panel(69,227,222,54);text('故障状态',118,254,14);text(live?'0x0000':'等待数据',228,254,14,live?green:dim);
  centered('短按返回首页',180,303)
}
function settings(soc,live){
  title('显示设置','DISPLAY');centered('首页左下角显示',180,97,14);
  for(let i=0;i<2;i++){
    const y=117+60*i,on=i===Number(soc);
    panel(59,y,242,51,on);arc(81,y+25,7,on?gold:dim,1.2);
    if(on)dot(81,y+25,3.6,gold);
    text(i?'剩余电量':'电池电压',137,y+26,15,on?ivory:dim);
    text(i?(live?'76 %':'-- %'):'76.2 V',246,y+26,18,on?gold:dim)
  }
  centered('转动选择，短按保存',180,255);centered('长按返回',180,280)
}
function digit(mask){
  const b=canvas(mask.length/49,49),ctx=b.getContext('2d'),img=ctx.createImageData(b.width,49);
  for(let i=0;i<mask.length;i++){
    const y=Math.floor(i/b.width),edge=Math.min(mask[i-b.width]||0,mask[i+b.width]||0,mask[i-1]||0,mask[i+1]||0);
    img.data.set(edge<110?[243,190,92,mask[i]]:[255,Math.round(254-y*.24),Math.round(232-y*.79),mask[i]],i*4)
  }
  ctx.putImageData(img,0,0);return b
}
let base,dark,light,grid,digits;
function render(i,v=68,soc=false,live=true,fd=live){
  return sheet(()=>[()=>speedo(v,soc,live,fd),()=>bms(live),()=>setup(false,live),()=>setup(true,fd),()=>status(fd),()=>settings(soc,live)][i]())
}
function size(b,w=360,h=w,x=0,y=0){
  const result=canvas(w,h),ctx=result.getContext('2d');ctx.imageSmoothingQuality='high';
  ctx.drawImage(b,x*S,y*S,w*S,h*S,0,0,w,h);return result
}
async function init(url,masks){
  const img=new Image();img.src=url;await img.decode();
  digits=masks.map(a=>digit(Uint8Array.from(atob(a),p=>p.charCodeAt(0))));
  base=sheet(()=>sky(img));dark=sheet(()=>dial(false));light=sheet(()=>dial(true));grid=sheet(cellsBase)
}
