const watch=$('#watch')
let historyStack=[],toastUntil=0,phase=Math.acos(1-68/55)
function paint(){
 if(state.toast&&performance.now()>toastUntil)state.toast=''
 render(watch,state,true)
 watch.style.filter='brightness('+(.45+(state.page==='light'?state.draft:state.light)*.55/85)+')'
}
function toast(msg){state.toast=msg;toastUntil=performance.now()+1350;paint()}
let searchTimer
function show(k,focus=0){
 clearTimeout(searchTimer)
 // Replace the transient search screen so Back from results returns to the connection.
 if(k==='search')searchTimer=setTimeout(()=>show('scan'),2200)
 state.page=k;state.focus=focus;state.toast=''
 if(k!=='home')state.skyOnly=false
 if(k==='scan')state.scanStart=Math.floor(focus/pageSize)*pageSize
 if(k==='light'||k==='effect')state.draft=state[k]
 if(k==='reading')state.focus=state.soc?1:0
 if(k==='bms'||k==='ctrl')state.device=k
 const node=nodeOf(state),level=levelOf(node)
 $('#number').textContent=number[node]
 $('#number').style.color=colors[level]
 $('#name').textContent=titles[k]
 const i=topIds.indexOf(k)
 $('#crumb').textContent=i>=0
  ? (k==='menu'&&focus>=0?'设置菜单 → 选择中':titles[topIds[(i+4)%5]]+'  ←　一级页面　→  '+titles[topIds[(i+1)%5]])
  : trail(node).map(id=>titles[id]).join('  →  ')+(node!==k?'  ·  '+titles[k]:'')
 $('#hint').textContent=({
  home:'正转查看电芯，反转进入设置 · 短按直接选设置项',
  cells:state.links.bms?'转动翻页，长按返回首页':'短按进入保护板连接',
  status:'短按查看故障详情',
  imu:'静置示例 · 短按进入姿态校准',
  menu:focus<0?'短按开始选择，继续正转回到主仪表':'转动选项，短按进入 · 选「退出选择」恢复翻页',
  search:'搜索完成后自动显示列表 · 短按取消搜索',
  scan:'下拉下一页，上滑上一页 · 转动逐台选，短按确认',
  bind:'默认返回列表 · 转动选择连接并绑定',
  fault:'短按返回车辆状态',system:'短按返回设置菜单',
  light:'转动调亮度，短按保存',effect:'转动调节日轮满幅车速，短按保存',
  cal:'默认取消 · 正转一格后短按归零'
 })[k]||'转动移动焦点，短按选择'
 updateMap(node,k)
 simControls();paint()
}
function jump(k,select=false){
 historyStack=[]
 for(const part of trail(k).slice(0,-1)){
  const next=trail(k)[historyStack.length+1]
  historyStack.push([part,branches[part].indexOf(next)])
 }
 show(k,k==='menu'&&!select?-1:0)
}
function openPage(k,focus=0){historyStack.push([state.page,state.focus]);show(k,focus)}
function backOne(){
 if(state.page==='menu')return show('menu',-1)
 show(...(historyStack.pop()||['home',0]))
}
function refreshCards(){drawMap();paint()}
function flipScan(dir){
 if(state.page!=='scan')return
 const next=state.scanStart+dir*pageSize
 if(next<0||next>=peers[state.device].length)return
 state.focus=state.scanStart=next
 paint()
}
function turn(step){
 const k=state.page
 if(topIds.includes(k)&&(k!=='menu'||state.focus<0)){
  const n=topIds.length
  return jump(topIds[(topIds.indexOf(k)+step+n)%n])
 }
 if(k==='scan'){
  const n=peers[state.device].length
  if(state.focus===n)state.focus=step>0?state.scanStart:Math.min(n,state.scanStart+pageSize)-1
  else state.focus=state.focus+step<0?n:state.focus+step
  if(state.focus<n)state.scanStart=Math.floor(state.focus/pageSize)*pageSize
 }else if(k==='effect'||k==='light'){
  const fx=k==='effect';state.draft=clamp(state.draft+step*5,fx?30:10,fx?140:100)
 }else{
  const n=rows().length
  if(n)state.focus=(state.focus+step+n)%n
 }
 paint()
}
function activate(){
 const k=state.page
 if(k==='home')return jump('menu',true)
 if(k==='menu'&&state.focus<0)return show('menu',0)
 if(k==='cells'){if(!state.links.bms)openPage('bms');return}
 if(k==='status')return openPage('fault')
 if(k==='imu')return openPage('cal')
 if(['fault','system'].includes(k))return backOne()
 if(k==='effect'||k==='light'){
  state[k]=state.draft;backOne();refreshCards();return
 }
 const choice=rows()[state.focus][0]
 if(choice==='back')return backOne()
 if(k==='reading'){state.soc=choice==='soc';backOne();refreshCards();return}
 if(k==='scan'){state.candidate=rows()[state.focus][1];return openPage('bind')}
 if(k==='bind'||k==='unbind'){
  state.links[state.device]=k==='bind'?state.candidate:''
  if(k==='bind')historyStack.pop()
  backOne();state.focus=0;refreshCards();return
 }
 if(k==='cal'){
  state.zero=[state.roll,state.pitch];backOne();refreshCards();toast('角度已归零');return
 }
 openPage(choice)
}
function command(a,x){
 const [op,value]=String(a).split(':')
 if(op==='home')return jump('home')
 if(op==='back')return backOne()
 if(op==='flip')return flipScan(Number(value))
 if(op==='turn')return turn(Number(value))
 if(op==='item'){state.focus=Number(value);return activate()}
 if(op==='range'){
  const fx=state.page==='effect'
  state.draft=(fx?30:10)+5*Math.round(clamp((x-82)/196,0,1)*(fx?22:18));paint();return
 }
 if(op==='save'||op==='0')return activate()
 if(op==='1'||op==='-1')return turn(Number(op))
 openPage(op)
}
function simControls(){
 const el=$('#sim'),k=state.page
 el.replaceChildren()
 function btn(name,fn){const b=document.createElement('button');b.textContent=name;b.onclick=fn;el.append(b)}
 function range(title,min,max,n,unit,fn){
  const field=document.createElement('input'),out=document.createElement('output')
  field.type='range';field.min=min;field.max=max;field.value=n;field.setAttribute('aria-label',title)
  out.textContent=n+unit
  field.oninput=()=>{const v=Number(field.value);out.textContent=v+unit;fn(v);paint()}
  el.append(title,field,out)
 }
 if(k==='home'){
  if(!state.links.ctrl){btn('控制器未绑定 · 前往连接',()=>openPage('ctrl'));return}
  range('模拟车速',0,160,state.speed,' km/h',v=>{state.speed=v;state.auto=false;el.querySelector('button').textContent='自动调速'})
  btn(state.auto?'暂停调速':'自动调速',()=>{state.auto=!state.auto;if(state.auto)phase=Math.acos(clamp(1-state.speed/55,-1,1));simControls()})
  btn(state.skyOnly?'显示仪表':'只看星空',()=>{state.skyOnly=!state.skyOnly;simControls();paint()})
 }else if(k==='imu'){
  range('模拟横倾',-30,30,state.roll,'°',v=>{state.roll=v})
  btn('恢复初始姿态',()=>{state.roll=-12;state.pitch=9;state.zero=[0,0];simControls();refreshCards()})
 }else if(k==='status'||k==='fault'){
  btn(state.fault?'恢复正常':'模拟温度告警',()=>{state.fault=!state.fault;simControls();refreshCards()})
 }else if(k==='cells'&&state.links.bms){el.textContent='32 串　·　绿色最低　·　橙色最高'}
 if(historyStack.length)btn('‹ 返回'+titles[historyStack.at(-1)[0]],backOne)
 else if(k==='menu'&&state.focus>=0)btn('退出选择',backOne)
}
let start=null
watch.oncontextmenu=e=>e.preventDefault()
watch.onpointerdown=e=>{
 if(e.button!==0)return
 watch.setPointerCapture(e.pointerId);start=[e.clientX,e.clientY,performance.now(),state.page]
}
watch.onpointercancel=()=>start=null
watch.onpointerup=e=>{
 if(!start)return
 const [sx,sy,at,origin]=start;start=null
 if(origin!==state.page)return
 const dx=e.clientX-sx,dy=e.clientY-sy
 if(state.page==='scan'&&Math.abs(dy)>Math.abs(dx)&&Math.abs(dy)>12){
  if(Math.abs(dy)*360/watch.getBoundingClientRect().height>=40)flipScan(Math.sign(dy))
  return
 }
 if(Math.max(Math.abs(dx),Math.abs(dy))>24)return turn((Math.abs(dx)>Math.abs(dy)?dx:dy)<0?1:-1)
 if(performance.now()-at>=700)return jump('home')
 const box=watch.getBoundingClientRect(),x=(sx-box.x)/box.width*360,y=(sy-box.y)/box.height*360
 if(Math.hypot(x-180,y-180)>180)return
 const hit=hits.find(t=>x>=t.x&&x<=t.x+t.w&&y>=t.y&&y<=t.y+t.h)
 if(hit)command(hit.act,x)
 else if((!rows().length&&!['effect','light'].includes(state.page))||(state.page==='menu'&&state.focus<0))activate()
}
let lastWheel=-Infinity
watch.addEventListener('wheel',e=>{
 e.preventDefault()
 if(e.deltaY&&performance.now()-lastWheel>125){lastWheel=performance.now();turn(Math.sign(e.deltaY))}
},{passive:false})
let pressed=0
addEventListener('keydown',e=>{
 if($('dialog').open)return
 if(e.key==='Escape'){e.preventDefault();jump('home');return}
 if(e.target.tagName==='INPUT'&&e.key!=='Enter')return
 if(['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key)){
  e.preventDefault();turn(['ArrowRight','ArrowDown'].includes(e.key)?1:-1)
 }else if(['Enter',' '].includes(e.key)){
  e.preventDefault();if(!e.repeat)pressed=performance.now()
 }
})
addEventListener('keyup',e=>{
 if(['Enter',' '].includes(e.key)&&pressed){
  e.preventDefault();command(performance.now()-pressed>=700?'home':'0');pressed=0
 }
})
addEventListener('blur',()=>{pressed=0;start=null})
document.querySelectorAll('[data-act]').forEach(b=>{
 let down=0
 b.onpointerdown=()=>{down=performance.now()}
 b.onclick=e=>{
  const long=e.detail&&b.dataset.act==='0'&&down&&performance.now()-down>=700
  command(long?'home':b.dataset.act);down=0
 }
})
$('#reset').onclick=()=>{state=initial();phase=Math.acos(1-68/55);jump('home');refreshCards()}
$('#save').onclick=()=>{
 const a=document.createElement('a');a.download='星月夜-'+titles[state.page]+'.png'
 a.href=capture(state);a.click()
}
function capture(data){
 const canvas=document.createElement('canvas');canvas.width=canvas.height=360
 render(canvas,data);const png=canvas.toDataURL();paint();return png
}
function init(){
 buildMap()
 jump('home');refreshCards();window.ready=true
 let prev=performance.now()
 setInterval(()=>{
  const now=performance.now(),dt=Math.min((now-prev)/1000,.15);prev=now
  if(state.page==='home'&&state.links.ctrl){
   if(state.auto){
    phase+=dt*tau/9
    state.speed=Math.round(55*(1-Math.cos(phase)))
    $('#sim input').value=state.speed;$('#sim output').textContent=state.speed+' km/h'
   }
   const f=Math.min(1,state.speed/state.effect)
   state.skyAngle=f?((state.skyAngle||0)+dt*tau*(1+2*f)/8)%tau:0
   state.time+=dt*2.1
   if(state.auto||f)paint()
  }else if(state.page==='search'){state.time+=dt;paint()}
  else if(state.toast)paint()
 },50)
}
Promise.all(Object.entries(assets).map(async([k,url])=>{
 const im=new Image();im.src=url;await im.decode();art[k]=im
})).then(init)
