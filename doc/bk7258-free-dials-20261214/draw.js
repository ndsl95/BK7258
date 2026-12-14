// 360 logical pixels. Speed centre, height, indicator centre/top, readout layout,
// motif, start/end angles, radius, paper/ink/accent/active tick.
const spec={
 1:[170,111,99,213,214,0,'星芒',146,39,164,'101f45 ffeec2 ffc748 ffe268'],
 2:[225,115,76,221,204,1,'浪花',147,29,160,'fff0cf 0b3156 aa391d 9cf1fa'],
 3:[180,123,97,180,226,0,'光轨',147,33,157,'181039 fbf5ff ff76d7 52eaff'],
 4:[180,119,87,173,207,0,'像素',218,322,150,'093567 fff8db ffe454 fff04d'],
 5:[179,118,100,179,216,0,'飘带',150,25,159,'fff0cf 311c18 a82e16 af2813'],
 6:[156,111,103,173,211,0,'几何',56,-55,160,'181922 fbf6df ffcb30 ffce25'],
 7:[179,123,100,180,221,0,'刻度',154,386,164,'262729 fcfdf9 ff8a43 f57c32'],
 8:[191,117,94,184,210,0,'色块',150,35,163,'fffbed 12151b b72e23 154eb0'],
 9:[180,125,93,180,220,0,'扇骨',157,383,154,'171519 fff0ca edc281 edc281'],
10:[178,128,94,180,225,0,'点阵',145,35,159,'1d120b ffc677 ffb434 ffb143'],
11:[157,120,96,185,217,0,'电路',61,-57,158,'061630 d6fbff 38efff 20edff'],
12:[177,112,97,175,211,0,'星环',156,37,159,'123b40 fff4cf ffab82 f8d583'],
13:[179,116,87,180,210,0,'莲瓣',149,31,151,'091e30 fff0ce f7c163 f5c26c'],
14:[183,94,89,180,189,1,'山峰',148,32,162,'103e48 fff4ce ffcc70 f4c975'],
15:[196,114,102,190,211,0,'飞白',147,45,156,'151516 fbf7eb ff8d6c fffdec'],
16:[172,117,103,179,217,0,'爆点',145,36,161,'fff1c8 15152c c3284a ffec37'],
17:[180,115,102,180,218,0,'翼纹',150,30,155,'211b18 fbedcd f8cc8d f1c68e'],
18:[181,106,88,180,193,1,'阶梯',214,325,160,'ffebd8 163550 a82b36 e45852'],
19:[192,115,89,219,209,1,'睡莲',65,-43,165,'242e5d fff5ff 9bf4df fda8dc'],
20:[159,121,100,154,217,1,'花籽',59,-64,164,'fff1be 49220d 923511 74350c'],
21:[183,119,96,186,216,0,'灯火',142,31,162,'0d2150 fff6d3 ffcb46 ffce45'],
22:[160,119,93,170,212,0,'金箔',148,29,162,'281b14 fff4d9 ffcd5b ffdf66'],
23:[180,133,89,180,228,0,'星宫',208,332,153,'143c38 fff4d0 ffc674 f9d681'],
24:[168,122,98,185,218,0,'轨道',153,24,160,'101331 e9faff 76e7fd 78e7f9'],
25:[182,120,97,166,217,0,'剪纸',60,-61,166,'fff5df 132359 b82a19 ffdf57'],
26:[202,126,85,209,214,1,'钟摆',141,29,162,'122739 ffe8c3 ffbc68 f7b352'],
27:[186,111,85,223,203,1,'涡流',62,-51,162,'162839 fff1d3 ffa36f ffb85f'],
28:[182,131,90,184,220,0,'圆规',150,391,162,'f7dfab 382318 8c2e0e 582e14'],
29:[180,130,92,180,228,0,'鹤羽',201,339,166,'0e4856 fff6da ffc567 f7e1b4'],
30:[157,112,91,152,204,1,'桥拱',61,-54,164,'f3e0bd 372116 873519 873519'],
31:[171,120,97,133,218,1,'峰峦',60,-60,164,'202621 f5edd4 e6ca89 e2c68c'],
33:[187,100,89,216,193,1,'秋叶',141,25,161,'f5ead1 113435 8b3d1b 166658'],
34:[199,124,83,176,220,0,'墨荷',68,-47,162,'faf2e6 201f22 98301c 242326'],
35:[193,226,86,228,60,1,'驰迹',153,41,160,'eee5d7 23221e a12913 292522'],
36:[162,132,91,175,223,0,'水泡',202,321,160,'fff6e8 292522 86351a 254249'],
37:[170,125,100,160,221,0,'金砂',60,-68,163,'092939 fff1c7 7cebd0 fcd164'],
38:[182,95,90,179,190,1,'花瓣',144,32,163,'191b48 fff4d2 fbc96d ffd16e'],
39:[179,111,92,173,209,0,'梅花',149,29,162,'33221d fff1cf ffc46b ffe8bc'],
41:[180,111,91,153,203,1,'雨线',58,-59,164,'112f45 ebfaff f9da8d ade9ff'],
42:[175,133,95,157,231,0,'雷鼓',207,328,162,'162e2b fff3c9 f7ca63 263c2a']
}
const titles=['行车仪表','电芯电压','保护板连接','控制器连接','温度与故障','显示设置','驻车姿态']
const defaults={speed:68,soc:true,current:18.4,voltage:105.3,percent:76,fd:1,ant:1,lamp:true,turn:true,alert:false,tilt:-12,focus:-1,phase:'main',moving:false}
const pad=n=>String(n).padStart(2,'0'),rad=Math.PI/180,ids=Object.keys(names).map(Number)
let c,n,t,s,paper,ink,accent,hot,light,flat,edge,art,deck={},report=[],hit=[],scale
const has=(...a)=>a.includes(n)
const lum=color=>[.299,.587,.114].reduce((a,b,i)=>a+b*parseInt(color.slice(i*2+1,i*2+3),16),0)
const outline=col=>lum(col)>147?'#0b1020':'#fff7df'
const save=fn=>{c.save();fn();c.restore()}
function at(x,y,a,fn){save(()=>{c.translate(x,y);c.rotate(a*rad);fn()})}
function path(d,f,b,w=1){let q=new Path2D(d);if(b){c.strokeStyle=b;c.lineWidth=w;c.stroke(q)}if(f){c.fillStyle=f;c.fill(q)}}
function arc(x,y,r,col,w=1,a=0,b=360){c.beginPath();c.arc(x,y,r,a*rad,b*rad);c.strokeStyle=col;c.lineWidth=w;c.stroke()}
function dot(x,y,r,f,st,w=1){c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fillStyle=f;c.fill();if(st)arc(x,y,r,st,w)}
function box(x,y,w,h,col){c.fillStyle=col;c.fillRect(x,y,w,h)}
function line(x,y,X,Y,col,w=1){path('M'+x+' '+y+'L'+X+' '+Y,null,col,w)}
function clip(d){c.clip(new Path2D(d))}
function around(a,r,fn){at(180,180,a,()=>{c.translate(r,0);c.rotate(Math.PI/2);fn()})}
function check(x,y,w,h,str){
 let R=Math.hypot(Math.abs(180-x)+w/2,Math.abs(180-y)+h/2)
 if(R>178)report.push([n,str,x,y,w,h,Math.round(R)])
}
function text(v,x,y,sz,col=ink,weight=700,max=320,stroke=edge,face='Arial,"Microsoft YaHei"'){
 save(()=>{
 c.font=weight+' '+sz+'px '+face;c.textAlign='center';c.textBaseline='alphabetic'
 let m=c.measureText(v),a=m.actualBoundingBoxAscent,b=m.actualBoundingBoxDescent
 check(x,y,Math.min(m.width,max),a+b,v)
 c.translate(x,y);c.scale(Math.min(1,max/m.width),1)
 if(stroke){c.strokeStyle=outline(col);c.lineWidth=stroke;c.strokeText(v,0,(a-b)/2)}
 c.fillStyle=col;c.fillText(v,0,(a-b)/2)
 })
}
function mark(kind,f,b,k=1){
 save(()=>{c.scale(k,k)
 let glyph=d=>path(d,f,b,1.65)
 if(['星芒','星宫','爆点','金砂'].includes(kind))glyph('M0 -8 Q1 -1 6 0 Q1 1 0 8 Q-1 1 -6 0 Q-1 -1 0 -8Z')
 else if(['浪花','涡流','桥拱'].includes(kind))glyph('M-6 4Q-3 -9 4 -5Q7 -4 4 0Q0 -4 -1 1Q-2 4 6 4Z')
 else if(['梅花','睡莲','花瓣'].includes(kind)){
  for(let i=0;i<5;i++)at(0,0,i*72,()=>dot(0,-3.9,2.65,f,b,.8));dot(0,0,1.7,b||paper)
 }else if(['莲瓣','飘带','飞白','鹤羽','秋叶','墨荷','翼纹'].includes(kind))glyph('M-5 5Q-5 -5 5 -7Q6 2 -5 5Z')
 else if(['几何','山峰','峰峦','圆规'].includes(kind))glyph('M-6 4L-1 -6L2 -1L4 -3L7 4Z')
 else if(['星环','轨道','雷鼓','水泡','花籽','钟摆'].includes(kind)){dot(0,0,5,f,b,1.2);dot(0,0,2,b||paper)}
 else if(['像素','点阵','色块','剪纸','金箔','阶梯'].includes(kind))glyph('M-4 -5h8v10h-8Z')
 else if(['雨线','电路','光轨','驰迹'].includes(kind))glyph('M-5 6L1 -6H5L-1 6Z')
 else if(['刻度','扇骨'].includes(kind))glyph('M-1.7 -7H1.7L1 6H-1Z')
 else glyph('M0 -7L4 0L0 7L-4 0Z')
 })
}
function abstract(){
 let f=ink,a=accent
 box(0,0,360,360,paper)
 if(n===6){
  dot(322,85,89,'#dd412a');box(0,232,76,91,'#2471cb');path('M0 50L74 0L0 203Z',a)
  arc(95,336,55,a,19);box(264,201,55,55,'#2576ba')
 }else if(n===7){
  for(let i=0;i<60;i++)if(i<12||i>18)around(i*6,149,()=>line(0,0,0,i%5?3:8,i%5?'#63656a':ink,1.4))
  dot(180,36,3.5,a)
 }else if(n===8){
  box(0,0,64,186,'#d42d24');box(261,0,100,87,'#f5cb15');box(266,268,99,97,'#124ca1');box(0,274,88,96,'#ffcc1e')
  for(let l of [[64,0,64,274],[0,186,64,186],[261,0,261,87],[261,87,360,87],[266,268,360,268],[266,268,266,360],[0,274,88,274],[88,274,88,360]])line(...l,f,6)
 }else if(n===9){
  for(let i=0;i<60;i++)around(i*6,179,()=>path('M-9 0 L0 46 L9 0',null,'#976632',1))
  for(let r of [130,134,171,178])arc(180,180,r,a,r===134?2:1)
 }else if(n===10){
  for(let y=0;y<360;y+=5)for(let x=0;x<360;x+=5)dot(x,y,1.18,'#48280e')
  for(let i=0;i<12;i++)around(i*30,172,()=>box(-6,0,12,3,a))
 }else if(n===11){
  for(let i=0;i<6;i++)at(180,180,i*60,()=>{for(let j=0;j<4;j++)at(0,j*6,0,()=>path('M-86 -148H-21L-6 -133H24L37 -146H71',null,j===0?'#fa408d':'#166696',1.6))})
  for(let i=0;i<360;i+=4)line(0,i,360,i,'#0b2442',.75)
 }else if(n===12){
  for(let i=0;i<54;i++)dot(i*53%350,i*i*3%357,i%3?.8:1.7,'#669791')
  at(180,180,-28,()=>{c.beginPath();c.ellipse(0,0,209,99,0,0,7);c.strokeStyle='#729e91';c.lineWidth=1.2;c.stroke()})
  dot(58,113,21,'#ee694c');at(58,113,-25,()=>path('M-35 -5Q-67 16 0 8Q59 3 34 -5',null,f,3));dot(311,206,11,a)
 }else if(n===16){
  box(0,0,360,360,'#15afe0')
  for(let x=0;x<360;x+=9)for(let y=0;y<360;y+=9)dot(x,y,2.7,'#1252a5')
  for(let j=0;j<2;j++){
   let pts=Array.from({length:32},(_,i)=>{let r=(i%2?125:184)-j*8;return [180+Math.cos(i*Math.PI/16)*r,170+Math.sin(i*Math.PI/16)*r]})
   path('M'+pts.join('L')+'Z',j?'#fff0ba':'#fe3276',ink,4)
  }
 }else if(n===17){
  for(let k of [-1,1])save(()=>{c.translate(180,180);c.scale(k,1)
   for(let i=0;i<5;i++)at(-i*5,0,0,()=>path('M30 -153C206 -163 64 -21 150 -2C61 14 207 125 44 144',null,i===2?'#af2935':a,i===2?6:1.2))
  })
  arc(180,180,174,a,2)
 }
}
function ground(){
 if(n===7&&edge===0){box(0,0,360,360,paper);return}
 if(art){
  if(n===1)c.drawImage(art,65,0,715,641,0,0,360,360)
  else c.drawImage(art,0,0,360,360)
 }else abstract()
}
function numeral(value,x,y,h){
 if(value==null){for(let k of [-1,1]){let X=x+k*h*.32;box(X-h*.216-2,y-10,h*.432+4,20,outline(ink));box(X-h*.216,y-8,h*.432,16,ink)}return}
 let str=String(value),w=h*152/144,h0=h*168/144,adv=w*.93
 let fit=Math.min(1,2*(Math.sqrt(171**2-(Math.abs(180-y)+h/2)**2)-Math.abs(x-180))/(adv*(str.length-1)+w*.92))
 let sx=Math.max(.56,fit)
 if(str.length===3){sx=Math.min(has(4,7,9,18,19,25,27,34,41)?.765:.84,sx);if(fit<.70){x=180;sx=.74}}
 let off=document.createElement('canvas');off.width=1080;off.height=390
 let g=off.getContext('2d');g.scale(3,3);g.imageSmoothingQuality='high'
 for(let i=0;i<str.length;i++)g.drawImage(deck[n].digit,Number(str[i])*152,0,152,168,180+((i-(str.length-1)/2)*adv-w/2)*sx,65-h0/2,w*sx,h0)
 let stroke=has(2,5,8,18,20,25,28,30,33,34,36)?'#fff4d8':'#0c1324'
 if(has(20,22,23,25,27,30,31,33,35,37,38,39,42,19,21,1,24,41,26,2,4,29)){
  g.globalCompositeOperation='source-in';g.fillStyle=stroke;g.fillRect(0,0,360,130)
  for(let i=0;i<12;i++)c.drawImage(off,x-180+2.05*Math.cos(i*Math.PI/6),y-65+2.05*Math.sin(i*Math.PI/6),360,130)
 }
 for(let i=0;i<str.length;i++)c.drawImage(deck[n].digit,Number(str[i])*152,0,152,168,x+((i-(str.length-1)/2)*adv-w/2)*sx,y-h0/2,w*sx,h0)
 off.width=0
}
function device(x,y,ant,state,size=1){
 at(x,y,0,()=>{
  c.scale(size,size)
  const f='#fff5d8',b='#101827'
  let d=ant?'M-12 -8H10V8H-12ZM10 -3H13V3H10':'M-10 -10H10V10H-10Z'
  if(!ant)for(let i=-6;i<=6;i+=6)d+=' M'+i+' -13v4M'+i+' 9v4M-13 '+i+'h4M9 '+i+'h4'
  path(d,b,b,5);path(d,b,f,2)
  if(ant)for(let i=-8;i<8;i+=5)box(i,-5,3,10,f)
  else path('M2 -7L-5 1H0L-3 7L6 -2H1Z',f)
  dot(12,9,8,state===1?'#007447':'#c72723','#fffaf0',1.4)
  if(state===1)path('M8 9l3 3l5 -6',null,'white',2)
  if(state===0)path('M9 6l6 6m0 -6l-6 6',null,'white',2)
 })
}
function signals(x,y,col){
 at(x,y,0,()=>{
 const signal=(d,f=false)=>{let cl=lum(col)>147?'#8effbc':'#006548';path(d,f?cl:null,outline(cl),f?3.6:5.5);path(d,f?cl:null,cl,f?1:2.8)}
 if(s.turn)signal('M-65 0l12 -10v6h13v8h-13v6Z',true)
 if(s.lamp)signal('M-12 -9q22 9 0 18ZM-19 -7l-11 4M-19 -1l-11 4M-19 5l-11 4')
 if(s.right)signal('M65 0l-12 -10v6h-13v8h13v6Z',true)
 })
 text(s.speed==null?'--':s.speed===0?'P':'2',x+21,y,26,col,800,25,3)
}
const fmt=(v,k=1)=>v==null?'--':v.toFixed(k).replace('-','−')
function marginArt(page){
 box(0,0,360,360,paper)
 // Art occupies a curved outer margin on dense screens.
 if(page===1){
  save(()=>{c.beginPath();c.arc(180,180,180,0,Math.PI*2);c.arc(180,180,163,0,Math.PI*2,true);c.clip();ground()})
  arc(180,180,162,accent,1.2)
 }else{
  let side=has(2,4,5,6,12,15,19,21,22,26,27,29,33,34,35,37,39,42)?1:-1
  let shapes=['M0 0H126Q-28 180 114 360H0Z','M0 0H85Q20 145 43 192T78 360H0Z','M0 0H106L36 158L74 360H0Z']
  let d=shapes[has(6,8,10,11,16,18,25)?2:has(1,5,12,14,15,20,29,31,34,35,38,39)?1:0]
  save(()=>{if(side<0){c.translate(360,0);c.scale(-1,1)}clip(d);if(side<0){c.translate(360,0);c.scale(-1,1)}ground()})
  save(()=>{if(side<0){c.translate(360,0);c.scale(-1,1)}path(d,null,accent,1.2)})
  arc(180,180,174,accent+'93',.85,side>0?-93:84,side>0?93:276)
 }
}
function wingActive(page){return illustrated()&&(page===4||page===5||((page===2?s.ant:page===3?s.fd:0)===1&&s.phase==="main"))}
function sheet(page){
 flat=page===1||(!has(2,3,4,5,7,9,10,11,13,14,15,17,18,23,28,29,34,36,1,19,24,26,33,38,41)&&!(page===6&&art))
 edge=flat?0:has(7,10,15)?1:3.4
 if(wingActive(page))wing()
 else if(flat)marginArt(page)
 else ground()
 if(!flat&&has(2,4,5,18,23,28,33,34,36)){ink='#122337';accent='#8f2716';light=true}
 if(!flat&&has(14,29)){ink='#fffae6';accent='#ffdc79';light=false}
 text(titles[page],180,page===1?44:48,22,ink,700,171,edge,has(2,5,13,14,15,29,30,31,33,34,35,36,37,38,39,41,42)?'"KaiTi","Microsoft YaHei"':'"Microsoft YaHei"')
 if(page!==1)for(let k of [-1,1])at(180+k*(titles[page].length*11+14),48,0,()=>mark(t[6],accent,edge?outline(accent):null,.7))
}
function cells(){
 let ok=s.ant===1,values=Array.from({length:32},(_,j)=>3284+(j*7)%15)
 values[17]=3282;values[27]=3300
 for(let [j,[name,value]] of [['总压 V',ok?(values.reduce((a,b)=>a+b)/1000).toFixed(2):'--'],['电量 %',ok?fmt(s.percent,0):'--'],['电流 A',ok?fmt(s.current):'--']].entries()){
  text(name,101+j*79,73,14,accent)
  text(value,101+j*79,93,19,ink,700,74)
 }
 text('单体电压 / V',115,118,15)
 text(ok?'压差 18 mV':'压差 -- mV',244,118,15,accent)
 for(let i=0;i<32;i++){
  let x=82+(i%4)*65,y=141+Math.floor(i/4)*18.2
  let extremum=ok&&(i===17||i===27)
  let color=i===17?(light?'#005879':'#6aecfe'):(light?'#a2250b':'#ff926f')
  text(pad(i+1),x-21,y,12,extremum?color:accent,600)
  text(ok?(values[i]/1000).toFixed(3):'--',x+10,y,14,extremum?color:ink,700,39)
  if(extremum)line(x-10,y+7,x+30,y+7,color,1.7)
 }
 text(ok?'最低 18   ·   最高 28':s.ant===2?'等待保护板重连':'保护板未连接',180,299,16,accent)
}
function action(v,x,y,i,max=119){
 let focus=s.focus===i,col=focus?accent:ink
 text(v,x,y,19,col,700,max)
 if(focus){let w=Math.min(26,v.length*5);line(x-w,y+16,x+w,y+16,outline(col),edge+2);line(x-w,y+16,x+w,y+16,col,3)}
 hit.push([x-max/2-2,y-22,max+4,45,'action'+i])
}
function link(ant){
 if(wingActive(ant?2:3))return sideLink(ant)
 let type=ant?'保护板':'控制器',id=ant?'ANT 01':'FD 02',state=ant?s.ant:s.fd,connected=state===1
 let phase=s.phase,confirm=phase==='unbind'||phase==='bind'
 if(phase!=='main'){
  device(177,101,ant,phase==='list'?2:state,1.4)
  text(phase==='unbind'?'确认取消绑定？':phase==='bind'?'确认连接并绑定？':'选择'+type,180,153,23)
  text(id+'   ·   尾号 '+(ant?'A6:01':'D4:02'),180,193,21,accent)
  action(phase==='bind'?'返回列表':'返回',125,252,0,93)
  action(confirm?(phase==='bind'?'连接并绑定':'确认解除'):'选择设备',232,252,1,100)
  text('长按返回',180,306,16)
  return
 }
 if(ant&&connected&&has(2,19,26,34,33,29)){
  const x=has(29,33)?180:224
  device(x,99,true,1,1.42)
  text(id,x,147,30);text("已连接",x,182,21,accent);text("尾号 A6:01",x,216,17)
 }else if(ant||!connected){
  device(177,102,ant,state,1.68)
  text(connected?id:state===2?'等待重连':'未绑定',180,157,33)
  text(connected?'已连接   ·   尾号 A6:01':state===2?'连接中断，稍后自动重试':'搜索并选择'+type,180,197,17,accent,700,225)
  if(connected)text('开机自动连接',180,224,16)
 }else{
  for(let j=0;j<21;j++)aroundRPM(j,j<7)
  text('2661',180,130,46,ink,800)
  text('转 / 分',180,169,16)
  text('FD 02   ·   已连接',180,207,20,accent)
  text('105.3 V     2 挡',180,234,17)
 }
 if(state===0)action('搜索'+type,180,263,0)
 else{action('搜索'+type,132,266,0,100);action('取消绑定',235,266,1,94)}
 text('长按返回',180,308,16)
}
function aroundRPM(i,on){
 at(180,149,195+i*7.5,()=>{let cl=on?accent:ink;line(76,0,85,0,outline(cl),edge+3);line(76,0,85,0,cl,on?5:2)})
}
function temperatures(){
 if(wingActive(4))return inlineTemp()
 const a=s.fd===1
 let data=[['控制器',a?42:null],['电机',a?(s.alert?108:51):null],['主板',null]]
 data.forEach(([name,v],i)=>{
  let x=103+77*i,col=v>90?'#e33b28':accent
  text(name,x,99,17)
  for(let k=0;k<10;k++){
   let y=199-8.2*k,on=v!=null&&k<Math.round(v/12)
   if(on)at(x,y,0,()=>{c.scale(1.52,.48);mark(t[6],col,edge?outline(col):null,1.06)})
   else{line(x-5,y,x+5,y,outline(ink),edge+1.6);line(x-5,y,x+5,y,ink,1.6)}
  }
  text(v==null?'--':v+'°C',x,227,21,v>90?col:ink,700,71)
 })
 text(!a?'控制器离线':s.alert?'⚠ 电机过温':'无故障',180,265,21,a&&s.alert?'#c51d19':accent,800,175,a&&s.alert?3:edge)
 text('短按进入姿态',180,305,16)
 hit.push([78,279,204,55,6])
}
function settings(){
 if(wingActive(5))return sideSettings()
 text('首页读数',180,91,16)
 for(let i=0;i<2;i++){
  let y=147+i*73,on=Number(s.soc)===i,x=92,col=on?accent:ink
  if(edge)arc(x,y,9,outline(col),edge+2)
  arc(x,y,9,col,2)
  if(on)dot(x,y,5,col,edge?outline(col):null,1)
  text(i?'剩余电量':'电池电压',148,y,18,col,700,85)
  text(i?fmt(s.percent,0)+' %':fmt(s.voltage)+' V',241,y,24,col,800,99)
  if(s.focus===i){line(123,y+20,171,y+20,outline(col),edge+2);line(123,y+20,171,y+20,col,3)}
  hit.push([75,y-28,222,56,'soc'+i])
 }
 text(s.focus===-1?'短按选择':'转动选择，短按保存',180,276,17)
 text(s.focus===-1?'长按回首页':'长按取消',180,306,16)
}
function attitude(){
 if(s.moving){text('静止时显示',180,172,27)}
 else{
  text(s.tilt<0?'左倾':s.tilt===0?'水平':'右倾',180,90,18,accent)
  numeral(Math.abs(s.tilt),174,143,64);text('°',174+(Math.abs(s.tilt)<10?37:64),118,33)
  for(let k=-4;k<=4;k++)line(180+k*26,207,180+k*26,k===0?227:219,ink,1.6)
  at(180,214,s.tilt,()=>{
   line(-109,0,109,0,outline(ink),edge+2);line(-109,0,109,0,ink,2.5)
   at(s.tilt*3.4,0,0,()=>mark(t[6],accent,outline(accent),1.6))
  })
  text('后仰  3°',180,264,19)
 }
 text('短按返回    长按归零',180,301,16)
 hit.push([90,276,180,50,4])
}
function draw(canvas,id,page,state={},k=2){
 n=id;t=spec[n];s={...defaults,...state};scale=k;hit=[]
 canvas.width=canvas.height=360*k;c=canvas.getContext('2d')
 c.scale(k,k);c.imageSmoothingQuality='high';c.lineCap='round';c.lineJoin='round'
 ;[paper,ink,accent,hot]=t[10].split(' ').map(x=>'#'+x)
 light=lum(paper)>147;art=deck[n].art;edge=0
 c.beginPath();c.arc(180,180,179.9,0,Math.PI*2);c.clip()
 if(page===0)home()
 else{sheet(page);[null,cells,()=>link(true),()=>link(false),temperatures,settings,attitude][page]()}
 return hit
}
async function init(){
 await Promise.all(ids.map(async id=>{
  let load=async ext=>{let im=new Image();im.src=(typeof embedded!=='undefined'?embedded[pad(id)+ext]:'assets/'+pad(id)+ext);await im.decode();return im}
  deck[id]={digit:await load('.png'),art:id>=6&&id<=12||id===16||id===17?null:await load('.webp')}
 }))
}

// On a busy painting use the natural focal point as a large left-hand illustration.
// Keep the controls in the clear area and reserve the bottom chord for actions.
function illustrated(){
 return has(6,8,12,16,20,21,22,25,27,30,31,35,37,39,42)
}
function wing(){
 box(0,0,360,360,paper)
 let boundary=has(6,8,16,25)?'M0 0H62L134 158L40 360H0Z':'M0 0H34Q233 161 22 360H0Z'
 save(()=>{
  clip(boundary)
  if(art){
   let dx=has(35)?-24:has(31,30,37,20)?-89:has(39)?-200:-43
   c.drawImage(art,dx,0,360,360)
  }else abstract()
 })
 path(boundary,null,accent,1.7)
 arc(180,180,174,accent+'9e',1,-99,97)
}
function sideLink(ant){
 let x=224
 if(ant){
  device(x,106,true,1,1.5)
  text('ANT 01',x,154,31)
  text('已连接',x,189,20,accent)
  text('尾号 A6:01',x,219,17)
 }else{
  for(let i=0;i<18;i++)at(x,142,198+8.2*i,()=>line(61,0,69,0,i<6?accent:ink,i<6?4:1.5))
  text('2661',x,131,39)
  text('转 / 分',x,165,16)
  text('FD 02   ·   已连接',x,201,17,accent)
  text('105.3 V    2 挡',x,227,16)
 }
 action(ant?'搜索保护板':'搜索控制器',152,266,0,100);action('取消绑定',253,266,1,91)
 text('长按返回',180,307,16)
}
function inlineTemp(){
 let ok=s.fd===1
 for(let [i,[label,val]] of [['控制器',ok?42:null],['电机',ok?s.alert?108:51:null],['主板',null]].entries()){
  let y=106+i*57,col=val>90?'#d82a20':accent
  text(label,170,y,17)
  text(val===null?'--':val+'°C',260,y,22,col,700,77)
  for(let j=0;j<14;j++){
   let x=150+j*10.3,on=val!==null&&j<Math.round(val/10)
   if(on)at(x,y+21,0,()=>mark(t[6],col,null,.63))
   else dot(x,y+21,1.3,ink)
  }
 }
 text(!ok?'控制器离线':s.alert?'⚠ 电机过温':'无故障',193,271,20,ok&&s.alert?'#cf2419':accent)
 text('短按进入姿态',180,307,16)
 hit.push([77,282,206,47,6])
}
function sideSettings(){
 for(let i=0;i<2;i++){
  let y=105+i*88,on=Number(s.soc)===i,col=on?accent:ink
  arc(161,y,8,col,2)
  if(on)dot(161,y,4.6,col)
  text(i?'剩余电量':'电池电压',221,y,18,col)
  text(i?fmt(s.percent,0)+' %':fmt(s.voltage)+' V',221,y+37,29,col,800,150)
  if(s.focus===i)line(198,y+13,244,y+13,col,3)
  hit.push([139,y-20,162,72,'soc'+i])
 }
 text(s.focus===-1?'短按选择':'转动选择，短按保存',194,279,16)
 text(s.focus===-1?'长按回首页':'长按取消',180,308,16)
}
