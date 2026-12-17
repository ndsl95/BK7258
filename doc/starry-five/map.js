// The diagram and the live wheel share the same page tree and dashboard renderer.
const canvasMap=$('#map'),buttons={},mapW=1720,mapH=1558
const mx=i=>330+302*i, my=j=>126+j*409,diam=232
const pairing=['search','scan','bind']
const paths=['bms','ctrl'].map((device,i)=>({
 device,label:i?'控制器':'保护板',candidate:i?'FD 05':'ANT 03',
 color:i?blue:mint,x:n=>152+854*i+281*n,y:1386,d:212
}))
function pairingSample(path,k){
 return {device:path.device,candidate:path.candidate,focus:k==='scan'?1:0}
}
function sample(k,base=initial(),more={}){
 return {...base,page:k,time:.36,toast:'',focus:k==='menu'?-1:0,
   speed:68,draft:k==='light'?base.light:base.effect,...more}
}
function pen(canvas,w,h){
 canvas.width=w;canvas.height=h
 const ctx=canvas.getContext('2d')
 ctx.fillStyle='#0a1322';ctx.fillRect(0,0,w,h)
 function text(msg,x,y,n,color,align='center',weight=600){
  ctx.font=weight+' '+n+'px "Microsoft YaHei UI", "Microsoft YaHei",sans-serif'
  ctx.textAlign=align;ctx.textBaseline='middle';ctx.fillStyle=color;ctx.fillText(msg,x,y)
 }
 function wire(points,col,width=4){
  ctx.strokeStyle=col;ctx.lineWidth=width;ctx.lineJoin='round';ctx.lineCap='round'
  ctx.beginPath();for(const [x,y] of points)ctx.lineTo(x,y);ctx.stroke()
 }
 function tip(x,y,a,col){
  ctx.save();ctx.fillStyle=col;ctx.translate(x,y);ctx.rotate(a);ctx.fill(new Path2D('M0 0L-18 -10L-15 0L-18 10Z'));ctx.restore()
 }
 function arrow(x,u,y,col,both=false){
  const a=u>x?0:Math.PI
  wire([[x,y],[u,y]],col);tip(u,y,a,col);if(both)tip(x,y,Math.PI,col)
 }
 function face(k,x,y,d,base,more){
  const im=document.createElement('canvas');im.width=im.height=540
  render(im,sample(k,base,more));ctx.drawImage(im,x-d/2,y-d/2,d,d)
 }
 return {ctx,text,wire,tip,arrow,face}
}
function diagram(output,base){
 const {ctx,text,wire,tip,arrow,face}=pen(output,mapW,mapH)
 const labels=[['一级','滚轮翻页','首尾循环'],['二级','短按进入','↑ 返回上级'],['三级','调整或连接','保存或取消']]
 for(const [j,list] of levels.entries()){
  const y=my(j),col=colors[j]
  text(labels[j][0],101,y-30,37,col)
  wire([[59,y+2],[143,y+2]],col,2)
  text(labels[j][1],101,y+39,25,'#edf3ff')
  text(labels[j][2],101,y+77,23,'#b0c3da','center',400)
  for(const [i,id] of list.entries()){
   const x=mx(i)
   face(id,x,y,diam,base)
   text(number[id]+'  '+titles[id],x,y+151,29,col)
   if(!j&&i<4)arrow(x+129,mx(i+1)-129,y,col,true)
  }
 }
 function branch(id,offset,col,desc){
  const j=levelOf(id),from=mx(levels[j].indexOf(id))
  const start=my(j)+180,via=start+offset,stop=my(j+1)-128
  const targets=branches[id].map(k=>mx(levels[j+1].indexOf(k)))
  wire([[from,start],[from,via]],col)
  const left=Math.min(from,...targets),right=Math.max(from,...targets)
  wire([[left,via],[right,via]],col)
  for(const x of targets){
   wire([[x,via],[x,stop-4]],col);tip(x,stop,Math.PI/2,col)
   ctx.beginPath();ctx.arc(x,via,5.5,0,tau);ctx.fillStyle=col;ctx.fill()
  }
  if(desc)text(desc,from+16,start+14,21,col,'left')
 }
 branch('status',16,'#87dfef','短按')
 branch('imu',46,'#ffcd86','短按')
 branch('menu',76,colors[1],'选择')
 branch('display',34,colors[2],'选择')
 branch('devices',34,'#8dcaff','选择')
 for(const [i,path] of paths.entries()){
  const {device,label,color,x,y,d}=path
  const from=mx(levels[2].indexOf(device)),via=1137+i*36
  wire([[from,my(2)+181],[from,via],[x(1),via],[x(1),1204]],color)
  tip(x(1),1209,Math.PI/2,color)
  text(number[device]+'  '+label+'配对',x(1),1240,31,color)
  for(const [j,k] of pairing.entries()){
   face(k,x(j),y,d,base,pairingSample(path,k))
   text(['搜索'+label,'选择'+label,'确认绑定'][j],x(j),y+143,27,snow)
   if(j<2)arrow(x(j)+117,x(j+1)-117,y,color)
  }
 }
 wire([[860,1216],[860,1541]],'#304662',2)
}
function diagramFile(){
 const src=document.createElement('canvas');diagram(src,initial())
 const out=document.createElement('canvas')
 const {ctx,text,wire}=pen(out,mapW,mapH+208)
 text('星月夜',44,51,42,gold,'left');text('五页导航与菜单层级',222,54,32,snow,'left')
 text('↔  转动切页      ↓  短按进入      长按 0.7 秒回主仪表',mapW-46,54,26,'#d3e0f0','right',500)
 wire([[45,101],[mapW-45,101]],'#2d435e',2)
 ctx.drawImage(src,0,120)
 wire([[45,mapH+120],[mapW-45,mapH+120]],'#2d435e',2)
 text('设置菜单  ·  短按开始选择 → 转动定位 → 短按进入。选「退出选择」后继续翻页。',44,mapH+162,25,cream,'left',500)
 text('主仪表反转一格 → 设置菜单',mapW-45,mapH+162,24,'#b6cce5','right')
 return out.toDataURL()
}
function linkFile(){
 const out=document.createElement('canvas'),{text,wire,arrow,face}=pen(out,1890,1056)
 text('星月夜   /   设备管理',42,50,38,gold,'left')
 text('先搜索，再从列表选择设备，最后确认绑定',1845,54,26,snow,'right')
 wire([[45,100],[1845,100]],'#2d435e',2)
 for(const [j,path] of paths.entries()){
  const {device,label,color}=path,y=287+j*427,x=i=>190+i*377
  for(const [i,k] of ['unbind',device,...pairing].entries()){
   face(k,x(i),y,274,initial(),pairingSample(path,k))
   text([label+'解绑确认',number[device]+'  '+titles[device],'搜索'+label,'选择'+label,'确认绑定'][i],x(i),y+177,28,i===1?color:cream)
  }
  for(const i of [0,1,2,3]){
   const a=x(i)+148,b=x(i+1)-148
   arrow(i?a:b,i?b:a,y,i?color:coral)
   text(['解绑','搜索','完成','选中'][i],(a+b)/2,y-32,23,i?color:coral)
  }
 }
 wire([[45,956],[1845,956]],'#2d435e',2)
 text('搜索中可取消。选中设备后默认返回列表，转动选择「连接并绑定」并短按，才会更换绑定。',945,1006,25,'#c9d8ef')
 return out.toDataURL()
}
function mapButton(key,label,x,y,d,go){
 const b=document.createElement('button')
 b.type='button';b.setAttribute('aria-label',label)
 b.style.cssText='left:'+100*(x-d/2)/mapW+'%;top:'+100*(y-d/2)/mapH+'%;width:'+100*d/mapW+'%;'
 b.onclick=()=>{go();if(innerWidth<=950)$('article').scrollIntoView({behavior:'smooth'})}
 $('#tree').append(b);buttons[key]=b
}
function buildMap(){
 for(const [j,ids] of levels.entries()){
  for(const [i,k] of ids.entries()){
   mapButton(k,trail(k).map(id=>titles[id]).join(' → '),mx(i),my(j),diam,()=>jump(k))
  }
 }
 for(const path of paths){
  for(const [i,k] of pairing.entries()){
   mapButton(path.device+'-'+k,titles[path.device]+' → '+titles[k],path.x(i),path.y,path.d,()=>{
    jump(path.device)
    if(k==='search')return openPage(k)
    openPage('scan',1)
    if(k==='bind')activate()
   })
  }
 }
 for(const [id,label] of [['overview','保存层级图'],['links','保存配对图']]){
  $('#'+id).onclick=()=>{
   const a=document.createElement('a');a.download='星月夜-'+label.slice(2)+'.png'
   a.href=id==='links'?linkFile():diagramFile();a.click();paint()
  }
 }
 $('#zoom').onclick=()=>{
  const dialog=$('dialog');$('#large').src=diagramFile();dialog.showModal();paint()
 }
 $('#connections').onclick=()=>{ $('#large').src=linkFile();$('dialog').showModal();paint() }
 $('#close').onclick=()=>$('dialog').close()
}
function drawMap(){diagram(canvasMap,state)}
function updateMap(id,view){
 const current=pairing.includes(view)?id+'-'+view:id
 const parents=trail(id).slice(0,-1)
 if(current!==id)parents.push(id)
 if(view==='bind')parents.push(id+'-scan')
 for(const [k,b] of Object.entries(buttons)){
  b.setAttribute('aria-current',k===current)
  b.classList.toggle('parent',parents.includes(k))
 }
}
