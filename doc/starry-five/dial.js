const $=s=>document.querySelector(s),art={},tau=Math.PI*2,rad=Math.PI/180
const gold='#ffda77',cream='#fff5cf',mint='#7effdb',snow='#f9fdff',blue='#94dcff',ink='#03152c',coral='#ff9b89'
const clamp=(v,a,b)=>Math.max(a,Math.min(v,b))
const topIds=['home','cells','status','imu','menu']
const branches={status:['fault'],imu:['cal'],menu:['display','devices','system'],display:['reading','light','effect'],devices:['bms','ctrl']}
const levels=[topIds,topIds.flatMap(k=>branches[k]||[])]
levels.push(levels[1].flatMap(k=>branches[k]||[]))
const gallery=levels.flat(),parent={},number={}
for(const [key,list] of Object.entries(branches))for(const page of list)parent[page]=key
for(const [i,id] of gallery.entries())number[id]=parent[id]?number[parent[id]]+'.'+(branches[parent[id]].indexOf(id)+1):'0'+(i+1)
const connectionStates=['scan','bind','unbind']
const nodeOf=s=>connectionStates.includes(s.page)?s.device:s.page
const trail=k=>parent[k]?[...trail(parent[k]),k]:[k]
const colors=['#ffda82','#82edd6','#c1bcff']
const levelOf=k=>trail(k).length-1

const titles={home:'主仪表',cells:'电芯详情',status:'车辆状态',imu:'驻车状态',menu:'设置菜单',display:'显示设置',devices:'设备管理',system:'系统信息',cal:'姿态校准',fault:'故障详情',effect:'日轮满幅车速',light:'屏幕亮度',reading:'首页读数',ctrl:'控制器连接',bms:'保护板连接',scan:'搜索结果',bind:'确认绑定',unbind:'取消绑定'}
const cellValues=Array.from({length:32},(_,i)=>3283+7*i%16)
cellValues[17]=3282;cellValues[27]=3300
const volts=(cellValues.reduce((a,b)=>a+b)/1000).toFixed(1)
const initial=()=>({page:'home',focus:0,speed:68,auto:true,soc:false,light:85,effect:75,draft:75,roll:-12,pitch:9,zero:[0,0],fault:false,device:'bms',links:{bms:'ANT 01',ctrl:'FD 02'},candidate:'',time:0,toast:''})
let state=initial(),c,S,hits=[],live=false
function zone(x,y,w,h,act){if(live)hits.push({x,y,w,h,act})}
function path(d,color,width=1,fill=false,outline=0){
 const p=typeof d==='string'?new Path2D(d):d
 c.lineJoin=c.lineCap='round'
 if(outline){c.strokeStyle=ink;c.lineWidth=width+outline;c.stroke(p)}
 if(fill){c.fillStyle=color;c.fill(p)}else{c.lineWidth=width;c.strokeStyle=color;c.stroke(p)}
}
function line(x,y,u,v,col=cream,w=1,b=1.7){path('M'+x+' '+y+'L'+u+' '+v,col,w,false,b)}
function circle(x,y,r,col,b=0){const p=new Path2D();p.arc(x,y,r,0,tau);path(p,col,0,true,b)}
function arc(x,y,r,a,b,col,w=1,edge=0){
 const p=new Path2D();p.arc(x,y,r,a*rad,b*rad);path(p,col,w,false,edge)
}
function star(x,y,r,col=gold){
 c.save();c.translate(x,y);c.scale(r/10,r/10)
 path('M0 -11 Q1.5 -2 9 0 Q1.5 2 0 11 Q-1.5 2 -9 0 Q-1.5 -2 0 -11Z',col,0,true,2.8)
 circle(0,0,1.8,snow);c.restore()
}
function txt(t,x,y,size=18,col=snow,align='center',weight=700,border=3.4){
 c.save();c.textAlign=align;c.textBaseline='middle'
 c.font=weight+' '+size+'px Arial,"Microsoft YaHei UI","Microsoft YaHei",sans-serif'
 c.lineJoin='round';c.strokeStyle=ink;c.lineWidth=border
 if(border)c.strokeText(t,x,y+0.7)
 c.fillStyle=col;c.fillText(t,x,y+0.7);c.restore()
}
function digits(value,x,y,h){
 const a=String(Math.abs(value)),w=h*.82
 c.save()
 c.shadowColor=ink;c.shadowBlur=3;c.shadowOffsetY=2
 for(let i=0;i<a.length;i++)c.drawImage(art.nums,82*Number(a[i]),0,82,100,x+w*(i-a.length/2),y-h/2,w,h)
 c.restore()
}
function label(t,x,y){txt(t,x,y,15,gold)}
function heading(t){
 const id=nodeOf(S),lvl=levelOf(id),col=colors[lvl]
 if(lvl){
  const upper=connectionStates.includes(S.page)?id:parent[id]
  txt(titles[upper],180,18,12,col)
 }
 txt(t,180,lvl?43:38,22,cream)
 line(126,60,234,60,col,1.2)
 for(const x of [125,235])circle(x,60,2,col,1.6)
 star(180,60,6,col)
}
function pageDots(i){
 for(let j=0;j<topIds.length;j++){
  const x=180+16*(j-2)
  if(j===i)star(x,337,7.6)
  else circle(x,337,2.1,cream,2)
 }
}
function back(t='返回',act='back',y=311){
 txt(t,180,y,16,cream);zone(118,y-20,124,40,act)
}
function sig(i,x,y,w,h=w){c.drawImage(art['sig'+i],x-w/2,y-h/2,w,h)}
function badge(dev,x,y){
 sig(dev==='ctrl'?3:4,x,y,34,dev==='ctrl'?34:28)
 sig(S.links[dev]?6:5,x+15,y+9,19)
}
function sun(x,y,q,phase){
 const r=9+24*q
 c.save();c.translate(x,y);c.rotate(.04*Math.sin(phase))
 const halo=c.createRadialGradient(0,0,1,0,0,r*1.55)
 halo.addColorStop(0,'#ffffce');halo.addColorStop(.38,'#fff177');halo.addColorStop(.59,'#ffb91fea');halo.addColorStop(.8,'#ffc54877');halo.addColorStop(1,'#ffbf2100')
 circle(0,0,r*1.55,halo)
 for(let k=0;k<39;k++){
  const a=k*137+5*Math.sin(phase+k),rr=r*(.36+(k%12)/17)
  arc(0,0,rr,a,a+25+k%6*8,['#fffee3b3','#ffb326ad','#ffed6db7','#fffdec91'][k%4],r*.058)
 }
 circle(0,0,r*.34,'#fffaca');star(0,0,r*.21,'#fff7ab');c.restore()
}
function home(){
 const v=S.links.ctrl?S.speed:null,q=Math.min(1,(v||0)/S.effect),t=S.time
 c.drawImage(art.home,0,0,360,360)
 sun(237,93,q,t)
 if(v!==null){
  const a=151+238*Math.min(1,v/160)
  arc(180,180,163,151,a,gold,3.2,1.6)
  c.save();c.translate(180,180);c.rotate(a*rad)
  path('M169 0L151 -5L144 0L151 5Z','#ff6545',0,true,3.8)
  path('M169 0L151 -5L144 0L151 5Z',cream,1.3)
  star(155,0,4,cream);c.restore()
  if(v)star(99,121,3+2*q+Math.sin(t),gold)
 }
 if(v!==null){
  if(v&&Math.sin(t*3.5)>=0)sig(0,102,100,23,21)
  sig(1,131,100,26,24);txt(v?'2':'P',161,100,25)
  digits(v,180,178,v>=100?80:88)
 }else txt('--',180,178,66,cream)
 txt(S.links.bms?(S.soc?'76 %':volts+' V'):'--',116,266,23)
 txt(S.links.bms?(v===null?'--':(v?18.4:0).toFixed(1)+' A'):'--',241,266,23)
 for(const [k,x] of [['ctrl',117],['bms',243]]){badge(k,x,306);zone(x-26,282,57,47,k)}
 if(S.fault&&S.links.ctrl)txt('电机温度高',180,303,14,coral)
}
function cells(){
 heading('电芯详情')
 if(!S.links.bms){txt('保护板未连接',180,148,22);back('连接保护板','bms',211);return}
 for(const [x,key,v] of [[95,'总压 V',volts],[180,'电量 %','76'],[265,'电流 A','+18.4']]){
  label(key,x,78);txt(v,x,99,22)
 }
 txt('单体电压  /  mV',180,124,15,cream)
 cellValues.forEach((v,i)=>{
  const x=46+i%4*69,y=146+Math.floor(i/4)*19.2,lo=i===17,hi=i===27
  txt(String(i+1).padStart(2,'0'),x,y,12,gold,'left')
  txt(v,x+20,y,16,lo?mint:hi?coral:snow,'left')
  if(lo||hi){line(x+18,y+8,x+54,y+8,lo?mint:coral,1.4,1);txt(lo?'↓':'↑',x+60,y,12,lo?mint:coral)}
 })
 txt('压差 18 mV',137,306,17);txt('✓ 在线',239,306,16,mint)
}
function temperature(){
 heading('车辆状态')
 const hot=S.fault,ok=S.links.ctrl
 for(let i=0;i<41;i++){
  const a=(196+i*3.7)*rad
  const point=r=>[180+Math.cos(a)*r,191+Math.sin(a)*r]
  line(...point(i%5?108:102),...point(115),ok&&i<=(hot?35:17)?(i>=30?coral:gold):'#b3d1df',i%5?2:3,1.9)
 }
 txt('电机温度',180,125,17)
 if(ok)digits(hot?105:51,170,171,62);else txt('--',166,165,38)
 txt('°C',hot?259:235,161,20,hot?coral:cream)
 for(const [x,t,v] of [[102,'控制器',ok?'42':'--'],[258,'主板','38']]){
  label(t,x,222);txt(v+' °C',x,248,23)
 }
 txt(!ok?'控制器未连接':hot?'!  电机温度高':!S.links.bms?'保护板未连接':'✓  无故障',180,283,19,!ok||hot||!S.links.bms?coral:mint)
 txt('短按查看故障',180,309,15,cream);zone(89,263,182,60,'fault')
}
function attitude(){
 const roll=S.roll-S.zero[0],pitch=S.pitch-S.zero[1],d=clamp(pitch,-20,20)*2.15
 c.save();c.translate(180,180+d);c.rotate(-roll*rad);c.drawImage(art.scene,-228,-228);c.restore()
 heading(titles.imu)
 c.save();c.beginPath();c.rect(0,135,360,101);c.clip()
 c.translate(180,180+d);c.rotate(-roll*rad)
 line(-141,0,141,0,snow,2.8,2.3)
 for(let i=-6;i<=6;i++)if(i){
  const y=-10.75*i,w=i%2?19:30
  c.setLineDash(i<0?[5,4]:[])
  line(-w,y,-6,y,snow,1.7);line(6,y,w,y,snow,1.7)
 }
 c.restore()
 arc(180,180,90,240,300,cream,1.4,2)
 for(let i=-30;i<=30;i+=5){
  const pt=r=>[180+Math.sin(i*rad)*r,180-Math.cos(i*rad)*r]
  line(...pt(90),...pt(i%10?95:100),snow,1.7)
 }
 path('M174 72H186L180 83Z',snow,0,true,2)
 c.save();c.translate(180,180);c.rotate(clamp(roll,-30,30)*rad)
 path('M0 -90L-7 -77H7Z',gold,0,true,2.4);c.restore()
 for(const s of [-1,1]){
  line(180+31*s,180,180+84*s,180,gold,5,3)
  line(180+31*s,180,180+31*s,187,gold,5,3)
 }
 circle(180,180,6,'#ff7141',3)
 for(const [x,t,a] of [[78,roll<0?'左倾':roll>0?'右倾':'横倾',roll],[282,pitch<0?'前俯':pitch>0?'后仰':'俯仰',pitch]]){
  txt(t,x,89,16);digits(a,x-3,120,38);txt('°',x+(Math.abs(a)>9?34:21),113,22)
 }
 const r=S.roll*rad,p=S.pitch*rad
 ;[Math.sin(r)*Math.cos(p),Math.sin(p),Math.cos(r)*Math.cos(p)].map(x=>Math.round(x*1000)).forEach((v,k)=>{
  const x=87+k*93;txt('XYZ'[k]+'  mg',x,254,15,[mint,gold,blue][k]);txt((v>0?'+':'')+v,x,277,21)
 })
 if(!S.toast)back('短按校准','cal',309)
}
const icons={
 display:'M-12 -8H12V7H-12ZM0 7V11M-7 11H7M-6 -3H-3M1 -3H6M-5 2H4',
 devices:'M-9 -8L8 6L0 12V-12L8 -6L-9 8',
 cal:'M-12 0H-5M5 0H12M0 -12V-6M0 6V12M9 0A9 9 0 1 1-9 0A9 9 0 1 1 9 0',
 system:'M10 0A10 10 0 1 1-10 0A10 10 0 1 1 10 0M0 -5V-4M-2 0H0V5H2',
 reading:'M-12 -6H10V6H-12ZM12 -2V2M-7 0H-3M-5 -2V2M2 0H6',
 light:'M6 0A6 6 0 1 1-6 0A6 6 0 1 1 6 0M0 -12V-9M0 9V12M9 0H12M-12 0H-9M-9 -9L-7 -7M7 7L9 9M-9 9L-7 7M7 -7L9 -9',
 effect:'M-11 6A12 12 0 1 1 11 6M0 2L7 -5M-8 -1H-6M0 -8V-6M-4 7H4',
 back:'M-3 -8L-11 0L-3 8M-10 0H6Q12 0 10 7',
 scan:'M6 -3A9 9 0 1 1-12 -3A9 9 0 1 1 6 -3M3 4L11 12',
 unbind:'M-10 -7H-3L3 7H10M-10 7H-3M3 -7H10',
 ok:'M-9 0L-2 7L10 -7'
}
function icon(k,x,y,col){
 c.save();c.translate(x,y)
 if(icons[k]){path(icons[k],col,2.1,false,2.7);if(k==='cal')circle(0,0,2,gold)}
 else if(k==='bms'||k==='ctrl')sig(k==='bms'?4:3,0,0,27,k==='bms'?22:27)
 else star(0,0,10,col)
 c.restore()
}
function settingsLanding(){
 heading('设置菜单')
 const active=S.focus>=0
 for(const [i,k] of branches.menu.entries()){
  const y=109+65*i,selected=S.focus===i,col=selected?gold:snow
  if(selected)star(58,y,8)
  icon(k,82,y,col)
  txt(titles[k],115,y,21,col,'left')
  if(selected)line(115,y+18,199,y+18,gold,2.4)
  txt('›',272,y-1,27,col)
  zone(47,y-28,266,56,'item:'+i)
 }
 if(active){
  const col=S.focus===3?gold:cream
  icon('back',126,298,col);txt('退出选择',198,298,16,col)
  if(S.focus===3)line(163,314,233,314,col,2)
  zone(89,274,182,47,'item:3')
 }else{
  txt('短按选择',180,299,16,gold)
  zone(88,269,184,54,'0')
 }
}
function rows(){
 const k=S.page
 const list={
 menu:[...branches.menu.map(id=>[id,titles[id]]),['back','退出选择']],
 display:[['reading','首页读数',S.soc?'剩余电量':'电池电压'],['light','屏幕亮度',S.light+' %'],['effect','日轮满幅',S.effect+' km/h'],['back','返回']],
 devices:[['bms','保护板',S.links.bms||'未绑定'],['ctrl','控制器',S.links.ctrl||'未绑定'],['back','返回']],
 reading:[['volts','电池电压',volts+' V'],['soc','剩余电量','76 %'],['back','返回']],
 scan:[['first',S.device==='bms'?'ANT 01':'FD 02','−48 dBm'],['second',S.device==='bms'?'ANT 03':'FD 05','−65 dBm'],['back','返回']],
 bind:[['back','返回列表'],['ok','连接并绑定']],
 unbind:[['back','保留绑定'],['ok','确认解绑']],
 cal:[['back','取消'],['ok','确认归零']]
 }
 if(['ctrl','bms'].includes(k))return [['scan','搜索'+(k==='ctrl'?'控制器':'保护板')],...(S.links[k]?[['unbind','取消绑定']]:[]),['back','返回']]
 return list[k]||[]
}
function menu(){
 const k=S.page,items=rows(),confirm=items.length===2&&['cal','bind','unbind'].includes(k)
 heading(titles[k])
 if(confirm){
  if(k==='cal'){
   icon('cal',180,91,gold);txt('以当前姿态为零点？',180,129,21)
   txt('请保持车辆静止',180,164,16,gold)
  }else{
   if(k==='bind')icon(S.device,180,96,gold);else badge(S.device,180,96)
   txt(k==='bind'?S.candidate:S.links[S.device],180,140,26)
   txt(k==='bind'?'绑定这台设备？':'解除与此设备的绑定？',180,172,17,gold)
  }
 }
 const device=k==='ctrl'||k==='bms'
 if(device){
  badge(k,105,100);txt(S.links[k]||'未绑定',205,100,25)
  txt(S.links[k]?'✓ 已连接':'等待连接',180,140,19,S.links[k]?mint:cream)
  if(S.links[k])txt(k==='ctrl'?S.speed+' km/h     '+volts+' V     '+(S.speed?'2':'P')+' 挡':'32 串     '+volts+' V     76 %',180,169,16)
 }
 if(k==='devices')txt('选择连接设备',180,91,16,mint)
 if(k==='reading')txt('选择仪表左侧读数',180,94,16,cream)
 if(k==='scan')txt(S.device==='ctrl'?'控制器':'电池保护板',180,95,17,gold)
 const [start,step]=device?[210,46]:confirm?[222,60]:items.length===5?[100,50]:items.length===4?[107,59]:[144,66]
 items.forEach(([key,title,value],i)=>{
  const y=start+step*i,pick=S.focus===i
  const col=pick?gold:key==='unbind'?coral:snow
  if(key==='back'){
   icon('back',title.length>2?123:141,y,col)
   txt(title,193,y,17,col)
   if(pick)line(161,y+16,225,y+16,gold,2)
  }else{
   const x=value?64:97
   if(pick)star(x-23,y,6)
   const used=k==='reading'&&S.soc===(key==='soc')
   icon(used?'ok':key,x,y,used?mint:col)
   txt(title,x+25,y,value?18:20,col,'left')
   if(value)txt(value,301,y,17,(k==='devices'&&!S.links[key])?coral:mint,'right')
   else if(!confirm)txt('›',255,y,26,col)
   if(pick)line(x+26,y+17,x+24+title.length*(value?18:20),y+17,gold,2.3)
  }
  zone(34,y-22,292,44,'item:'+i)
 })
}
function editValue(){
 const fx=S.page==='effect',v=S.draft,lo=fx?30:10,hi=fx?140:100,f=(v-lo)/(hi-lo)
 heading(titles[S.page])
 digits(v,180,127,79);txt(fx?'km/h':'%',180,181,19,cream)
 if(fx)sun(276,173,f*.78,S.time)
 else icon('light',253,170,gold)
 for(let i=0;i<=(hi-lo)/5;i++){
  const x=82+196*i*5/(hi-lo),h=i%2?4:8
  line(x,229-h,x,229+h,lo+i*5<=v?gold:snow,2)
 }
 star(82+196*f,229,12)
 for(const [x,a,t] of [[51,-1,'−'],[309,1,'+']]){txt(t,x,228,31,cream);zone(x-22,202,44,50,'turn:'+a)}
 zone(79,204,202,48,'range')
 txt(lo,82,253,14);txt(hi,278,253,14)
 txt('每格 5 '+(fx?'km/h':'%'),180,257,16,gold)
 txt('保存',136,302,18,mint);txt('取消',224,302,18,cream)
 zone(92,277,87,50,'save');zone(180,277,89,50,'back')
}
function details(){
 const k=S.page
 heading(titles[k])
 if(k==='fault'){
  const on=S.fault&&S.links.ctrl
  txt(on?'电机温度高':!S.links.ctrl||!S.links.bms?'设备未连接':'✓ 无故障',180,107,23,on||!S.links.ctrl||!S.links.bms?coral:mint)
  ;[['控制器',S.links.ctrl?(on?'温度告警':'正常'):'未连接'],['保护板',S.links.bms?'正常':'未连接'],['电机温度',S.links.ctrl?(on?'105 °C':'51 °C'):'--']].forEach(([t,v],i)=>{
   txt(t,68,164+i*42,18,cream,'left');txt(v,292,164+i*42,19,v==='正常'?mint:on?coral:snow,'right')
  })
 }else{
  txt('星月夜',180,99,25,gold)
  ;[['主控','BK7258'],['屏幕','360 × 360'],['姿态传感器','SC7A20'],['主题存储','8 MiB U2']].forEach(([t,v],i)=>{
   txt(t,73,147+36*i,17,cream,'left');txt(v,290,147+36*i,18,snow,'right')
  })
 }
 back()
}
function render(canvas,data,interactive=false){
 c=canvas.getContext('2d');S=data;live=interactive;if(live)hits=[]
 const scale=canvas.width/360
 c.setTransform(scale,0,0,scale,0,0);c.clearRect(0,0,360,360)
 c.save();c.beginPath();c.arc(180,180,179.9,0,tau);c.clip()
 const k=S.page
 if(k!=='home'&&k!=='imu')c.drawImage(art.sky,94,0,641,641,0,0,360,360)
 if(k==='home')home()
 else if(k==='menu')settingsLanding()
 else if(k==='cells')cells()
 else if(k==='status')temperature()
 else if(k==='imu')attitude()
 else if(k==='effect'||k==='light')editValue()
 else if(['fault','system'].includes(k))details()
 else menu()
 if(topIds.includes(k))pageDots(topIds.indexOf(k))
 if(S.toast)txt(S.toast,180,310,17,mint)
 arc(180,180,179,0,360,colors[levelOf(nodeOf(S))],1.4,1.3)
 c.restore()
}
