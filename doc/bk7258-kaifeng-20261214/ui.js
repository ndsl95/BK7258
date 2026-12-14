const el=id=>document.getElementById(id);
const sim={level:0,latched:false};s.level=0;
let auto=false,begin=0,last=0,saved=false,seq={fd:0,bms:0};
const controls=el('choices');
const nav=el('nav');
function btn(parent,label,action,active=false){
 const b=document.createElement('button');b.textContent=label;b.onclick=action;if(active)b.className='active';parent.append(b);return b
}
const pageOrder=[0,1,2,3,4,5,7,6];
pageOrder.forEach(i=>btn(nav,names[i],()=>page(i)));
let choosingDisplay=false;
function page(n){
 if(s.page===5)s.soc=saved;
 choosingDisplay=false;s.ventDraft=null;s.page=n;s.dialog='';s.cell=-1;auto=false;
 if(n===0)restoreSpeed();
 sync()
}
function restoreSpeed(){s.v=+el('speedRange').value;s.gear=s.v===0?'P':2}
function cycle(t,limit=75){
 const z=t%14,peak=Math.min(160,limit+28);
 if(z<6.5)return Math.round(peak*smooth(z/6.5));
 if(z<8.5)return peak;
 return Math.round(peak*(1-smooth((z-8.5)/5)))
}
function setVent(value){
 s.threshold=value;s.ventSaved=true;s.ventDraft=null;
 sim.latched=false;el('startRange').value=value;sync()
}
function adjustVent(delta){
 s.ventDraft=Math.max(30,Math.min(140,(s.ventDraft??s.threshold)+delta));sync()
}
function cancelVent(){s.ventDraft=null;sync()}
function ventPress(){if(s.ventDraft==null)adjustVent(0);else setVent(s.ventDraft)}
function syncPhase(){
 el('startRange').value=s.threshold;
 el('velocity').textContent=s.v??'--';el('start').textContent=s.threshold;
 el('phase').textContent=s.page?'':s.v===null?'无数据':stage(sim.level);
 if(s.v!==null)el('speedRange').value=s.v;
}
function choiceRow(){const row=document.createElement('div');row.className='actions';controls.append(row);return row}
function toggle(field){s[field]=!s[field];sync()}
function setLink(field,mode){
 const id=++seq[field];s[field]=mode;s.dialog='';s.cell=-1;
 s[field+'Due']=mode===2?Date.now()+3000:0;
 if(field==='fd'&&mode!==1)s.alert=false;
 sync();
 if(mode!==2)return;
 const tick=()=>{
  if(id!==seq[field]||s[field]!==2)return;
  const remaining=s[field+'Due']-Date.now();
  if(remaining<=0){setLink(field,1);return}
  if(s.page===2||s.page===3)draw();
  setTimeout(tick,Math.min(1000,remaining))
 };
 setTimeout(tick,1000)
}
function showDialog(kind){s.dialog=kind;sync()}
function chooseDevice(k,i){s[k+'Choice']=i;setLink(k,2)}
function chooseCell(i){if(s.bms!==1)return;s.cell=i;sync()}
function saveDisplay(){saved=s.soc;page(0)}

function resetDemo(){seq.bms++;seq.fd++;s.fdDue=0;s.bmsDue=0;auto=false;Object.assign(s,base);saved=false;sim.latched=false;s.trail=sim.trail=[];s.level=sim.level=0;el('startRange').value=s.threshold;sync()}
function sync(){
 const i=s.page;
 el('heading').textContent=names[i];el('sliders').hidden=!!i;
 el('description').textContent=[
  '火光沿山纹向上汇聚，约 '+s.threshold+' km/h 时从山口喷出。减速后，熔岩沿坡流淌，烟尘随风散去。',
  '32 串电压以 mV 显示。青色代表最低值，朱色代表最高值。点选任一串查看详情。',
  '模拟 ANT 保护板的连接状态。断开后，首页的电池数据会显示双横线。',
  '模拟远驱控制器的连接状态。断开后，首页的车速与挡位会显示双横线。',
  '查看三处温度和故障状态。驻车姿态已移至第 8 页。',
  '选择首页左下方的读数，保存后可回到首页查看。',
  '金色双翼代表车身。山景和白线一起旋转。保持侧倾，拖动俯仰滑块，山景沿屏幕上下移动。长按表盘 0.7 秒归零角度，保留三轴读数。',
  '当前设定 '+s.threshold+' km/h，降至 '+(s.threshold-4)+' km/h 开始回落。可调范围 30–140 km/h，每格 5 km/h。'
 ][i];
 el('hint').textContent=['点击下方两个设备图标可查看连接状态',hasDetail()?'滚动查看前后单体，短按回总览':s.bms===1?'点选单体可放大，长按返回首页':'点击保护板连接可查看设备','点操作文字，长按返回','点操作文字，长按返回','点击表盘回首页','点击切换，点底部文字保存','向前翻到喷发速度，向后翻回行车首页',s.ventDraft==null?'点击数字开始调节，也可直接点刻度或加减号':'滚动或按方向键调节，回车保存，长按取消'][i];
 [...nav.children].forEach((item,k)=>item.classList.toggle('active',pageOrder[k]===i));
 controls.replaceChildren();
 let row=choiceRow();
 const add=(name,action,selected=false)=>btn(row,name,action,selected);
 if(!i){
  add(auto?'暂停演示':'自动演示',()=>{auto=!auto;begin=performance.now();if(auto){s.fd=1;s.gear='P';s.v=0;s.level=sim.level=0;sim.latched=false;s.trail=sim.trail=[]}sync()}).id='auto';
  add('静止',()=>{auto=false;s.fd=1;s.v=0;s.gear='P';s.left=s.beam=false;sync()});
  add('急加速',()=>{auto=false;s.fd=1;s.v=Math.min(160,s.threshold+21);s.gear=2;sync()});
  add('复位',resetDemo);
  row=choiceRow();add('左转灯',()=>toggle('left'),s.left);add('车灯',()=>toggle('beam'),s.beam);add('右转灯',()=>toggle('right'),s.right);
  add(s.soc?'切到电压':'切到电量',()=>{s.soc=saved=!s.soc;sync()})
 }else if(i<=3){
  const k=i===3?'fd':'bms';
  if(i===1&&hasDetail()){
   add('上一串',()=>chooseCell((s.cell+31)%32));add('下一串',()=>chooseCell((s.cell+1)%32));add('回总览',()=>chooseCell(-1));
  }else if(s.dialog==='search'){
   samplesByType[k].forEach(([name],j)=>add(name,()=>chooseDevice(k,j)));
   add('返回',()=>showDialog(''))
  }else if(s.dialog==='remove'){
   add('保留绑定',()=>showDialog(''));add('确认取消绑定',()=>setLink(k,0))
  }else{
   ['未绑定','已连接','重连中'].forEach((t,n)=>add(t,()=>setLink(k,n),s[k]===n));
   row=choiceRow();
   if(i===1){
    if(s.bms===1){add('最低电压',()=>chooseCell(mv.indexOf(vmin)));add('最高电压',()=>chooseCell(mv.indexOf(vmax)))}
    else add('查看连接',()=>page(2))
   }else add('搜索设备',()=>showDialog('search'));
   add('回首页',()=>page(0))
  }
 }else if(i===4){
  if(s.fd===1)add('模拟故障',()=>toggle('alert'),s.alert);else add('查看控制器',()=>page(3));
  add('回首页',()=>page(0))
 }else if(i===5){
  add('电池电压',()=>{s.soc=false;sync()},!s.soc);add('剩余电量',()=>{s.soc=true;sync()},s.soc);
  row=choiceRow();add('保存并返回',saveDisplay);add('取消',()=>page(0))
 }else if(i===7){
  if(s.ventDraft==null){
   add('开始调节',ventPress);
   add('回首页试跑',()=>{page(0);auto=true;begin=performance.now();s.v=0;s.level=sim.level=0;sim.latched=false;s.trail=sim.trail=[];sync()})
  }else{
   add('减 5',()=>adjustVent(-5));add('加 5',()=>adjustVent(5));
   row=choiceRow();add('保存',ventPress);add('取消',cancelVent)
  }
  add('默认 75',()=>{s.ventDraft=75;sync()})
 }else{
  row.remove();imuButtons()
 }
 if(s.fd!==1&&!s.page){auto=false;s.v=null;s.gear='--';s.level=sim.level=0;sim.latched=false;s.trail=sim.trail=[]}
 syncPhase();imuControls();el("counter").textContent=String(pageOrder.indexOf(i)+1).padStart(2,"0")+" / 08";draw(performance.now()/1000)
}
el('speedRange').oninput=()=>{auto=false;s.fd=1;restoreSpeed();sync()};
el('startRange').oninput=e=>{auto=false;setVent(+e.target.value)};
function hold(){
 if(s.page===7&&s.ventDraft!=null)cancelVent();
 else if(s.dialog)showDialog('');
 else if(s.page===6)zeroTilt();
 else if(hasDetail()&&s.page===1)chooseCell(-1);
 else page(0)
}
function tap(x,y){
 if(Math.hypot(x-180,y-180)>180)return;
 if(!s.page){
  if(Math.abs(y-313)<=24){if(Math.abs(x-148)<28)page(3);else if(Math.abs(x-214)<28)page(2)}
 }else if(s.page===1){
  if(hasDetail()){
   if(y>284&&x<147)chooseCell((s.cell+31)%32);
   else if(y>284&&x>213)chooseCell((s.cell+1)%32);
   else chooseCell(-1)
  }else if(s.bms!==1){
   if(Math.abs(y-260)<23&&Math.abs(x-180)<75)page(2)
  }else if(x>=45&&x<317&&y>=131.25&&y<287.25){
   chooseCell(4*Math.floor((y-131.25)/19.5)+Math.floor((x-45)/68))
  }
 }else if(s.page===7){
  if(Math.abs(y-230)<=24){
   if(x<80||x>280)adjustVent(x<80?-5:5);
   else{s.ventDraft=30+5*Math.max(0,Math.min(22,Math.round((x-92)/8)));sync()}
  }else if(y>=286&&s.ventDraft!=null){if(x<180)ventPress();else cancelVent()}
  else if(s.ventDraft==null&&((x<220&&y>70&&y<200)||y>=286))ventPress()
 }else if(s.page===4)page(0);
 else if(s.page===6)page(0);
 else if(s.page===5){
  if(y>289){if(x<180)saveDisplay();else page(0)}
  else if(y>=65&&y<=221&&Math.abs(y-142)>=24){choosingDisplay=true;s.soc=y>142;sync()}
 }else{
  const k=s.page===2?'bms':'fd';
  if(s.dialog==='search'){
   if(y>287)showDialog('');
   else if(x>53&&x<307&&Math.min(Math.abs(y-191),Math.abs(y-245))<=23)chooseDevice(k,y>218?1:0)
  }else if(s.dialog==='remove'){
   if(Math.abs(y-255)<23){
    if(Math.abs(x-118)<57)showDialog('');
    else if(Math.abs(x-242)<57)setLink(k,0)
   }
  }else if(Math.abs(y-256)<22){
   if(!s[k]){if(Math.abs(x-180)<80)showDialog('search')}
   else if(Math.abs(x-116)<68)showDialog('search');
   else if(Math.abs(x-250)<60)showDialog('remove')
  }
 }
}
let pressTimer,pressed=null;
canvas.onpointerdown=e=>{
 if(e.button!==0||pressed)return;
 canvas.setPointerCapture(e.pointerId);
 pressed={id:e.pointerId,x:e.clientX,y:e.clientY};
 pressTimer=setTimeout(()=>{pressed=null;hold()},700)
};
canvas.onpointercancel=canvas.onlostpointercapture=()=>{clearTimeout(pressTimer);pressed=null};
canvas.onpointerup=e=>{
 clearTimeout(pressTimer);
 const origin=pressed;pressed=null;
 if(!origin||e.pointerId!==origin.id||Math.hypot(e.clientX-origin.x,e.clientY-origin.y)>16)return;
 const r=canvas.getBoundingClientRect();tap((e.clientX-r.left)*360/r.width,(e.clientY-r.top)*360/r.height)
};
canvas.oncontextmenu=e=>e.preventDefault();
function step(dir){
 if(s.page===1&&hasDetail())chooseCell((s.cell+dir+32)%32);
 else if(s.page===5&&choosingDisplay)toggle('soc');
 else if(s.page===7&&s.ventDraft!=null)adjustVent(dir*5);
 else if(!s.dialog){
  page(pageOrder[(pageOrder.indexOf(s.page)+dir+8)%8])
 }
}
let lastScroll=-Infinity;
canvas.addEventListener('wheel',e=>{
 e.preventDefault();if(e.timeStamp-lastScroll<160||!e.deltaY)return;
 lastScroll=e.timeStamp;step(Math.sign(e.deltaY))
},{passive:false});
document.addEventListener('keydown',e=>{
 if(e.target.tagName==='INPUT')return;
 if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
  e.preventDefault();step(e.key==='ArrowLeft'?-1:1)
 }
 if(e.key==='Escape'){if(s.page===7&&s.ventDraft!=null)cancelVent();else if(s.dialog)showDialog('');else if(hasDetail())chooseCell(-1);else page(0)}
 if(e.key==='Enter'&&e.target.tagName!=='BUTTON'){
  if(s.page===7)ventPress();else if(s.page===5)saveDisplay();else if(s.page===4)page(0);else if(s.page===6)page(0)
 }
});
function frame(now){
 if(window.testing)return;
 if(now-last>=32){
  const dt=Math.min(100,now-last)/1000;last=now;
  if(s.page===6)imuTick(now/1000);
  if(!s.page){
   if(s.fd===1&&s.v===null)restoreSpeed();
   if(auto){s.v=cycle((now-begin)/1000,s.threshold);s.gear=s.v===0?'P':2}
   advanceMagma(sim,s.v,s.threshold,dt);
   s.level=sim.level;s.trail=sim.trail;s.blink=now%1060<590;
   syncPhase();draw(now/1000)
  }
 }
 requestAnimationFrame(frame)
}
canvas.addEventListener("pointermove",e=>{if(pressed&&Math.abs(e.clientX-pressed.x)>12)clearTimeout(pressTimer)});
canvas.addEventListener("pointerup",e=>{if(pressed&&Math.abs(e.clientX-pressed.x)>42&&Math.abs(e.clientY-pressed.y)<Math.abs(e.clientX-pressed.x)*.65){step(e.clientX<pressed.x?1:-1);pressed=null;clearTimeout(pressTimer)}},true);
for(const field of ['roll','pitch']){
 el(field).oninput=()=>setPose('manual',+el('roll').value,+el('pitch').value)
}
Promise.all([art.decode(),letters.decode()]).then(()=>{if(!window.testing){imu.base=performance.now()/1000;if(location.hash==="#vent")page(7);else if(location.hash==="#imu")page(6);auto=!s.page;begin=performance.now();s.v=0;s.gear='P';sync();requestAnimationFrame(frame)}});
