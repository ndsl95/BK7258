// Detail screens use the same unshaded landscape as the speedometer.
const blue='#051f38',snow='#fffcf1',aqua='#88ffdc',peach='#ffd292';
function light(t,x,y,size,col=snow,width=3.5,weight=700){
 txt(t,x,y,size,col,undefined,weight,'center',blue,width)
}
function dark(t,x,y,size,col=blue){txt(t,x,y,size,col,undefined,700,'center',snow,2.35)}
function head(title){
 const x=180-(title.length*23+31)/2+11;
 at(x,41,()=>{box(-11.5,-11.5,23,23,red,3,snow,1.3);summit(0,0,.64,snow)});
 light(title,195,41,23,snow,4.2)
}
function foot(str){light(str,180,311,16,snow,3.6)}
function artValue(t,x,y,w,h,unit){
 const a=String(t),left=x-a.length*w/2-9;
 if(t==null){light('--',x-8,y,56);light(unit,x+35,y-12,23);return}
 for(let i=0;i<a.length;i++)c.drawImage(outlinedDigit(a[i],w,h),left+i*w-6,y-h/2-6,w+12,h+12);
 light(unit,left+a.length*w+10,y-h*.23,22,snow,4)
}
function stateMark(x,y,state,r=11){
 circle(x,y,r,state===1?'#006747':state===2?'#b04410':'#a62316',snow,1.6);
 at(x,y,()=>{
  if(state===1)path('M-5 0L-1 4 5 -4',null,'white',2.6);
  else if(state===2)circle(0,0,3,snow);
  else path('M-4 -4L4 4M-4 4L4 -4',null,'white',2.2)
 },0,r/11)
}
function action(x,y,w,str){
 box(x-w/2,y-19,w,38,blue,7,snow,1.6);
 txt(str,x,y,17,snow)
}
const mv=[3287,3290,3285,3294,3286,3291,3283,3292,3288,3283,3295,3284,3289,3291,3287,3293,3284,3282,3290,3287,3294,3288,3292,3289,3291,3286,3289,3300,3287,3294,3285,3291];
const vmax=Math.max(...mv),vmin=Math.min(...mv),sum=mv.reduce((a,b)=>a+b)/1000;
const cellId=i=>String(i+1).padStart(2,'0');
const hasDetail=()=>s.bms===1&&Number.isInteger(s.cell)&&s.cell>=0;
function packInfo(){
 const labels=['总压 V','电量 %','电流 A'],values=[sum.toFixed(2),s.pct,(s.amps>0?'+':'')+s.amps.toFixed(1)];
 for(let i=0;i<3;i++){
  const x=90+i*90;
  light(labels[i],x,73,14,peach,3);
  light(s.bms===1?values[i]:'--',x,95,i===2&&values[i].length>5?19:22,snow,3.6)
 }
}
function cells(){
 const online=s.bms===1;
 if(hasDetail()){
  const i=s.cell,v=mv[i];
  light('第 '+cellId(i)+' 串',133,89,22);
  light((v/1000).toFixed(3),124,135,45,snow,5);light('V',202,145,20);
  light(v===vmax?'最高电压':v===vmin?'最低电压':'单体电压',134,178,17,v===vmax?peach:v===vmin?aqua:snow);
  dark('最低   '+vmin+' mV',180,219,18);
  dark('最高   '+vmax+' mV',180,249,18);
  foot('上一串  ·  总览  ·  下一串');return
 }
 packInfo();
 if(!online){
  stateMark(127,166,s.bms,14);
  light(s.bms===2?'重连中':'已离线',193,166,25);
  dark('暂无单体电压',180,216,18);action(180,260,144,'保护板连接');
  foot('长按返回首页');return
 }
 light('单体电压  /  mV',180,120,14,snow,3.2);
 for(let row=0;row<8;row++){
  const y=141+row*19.5;
  for(let k=0;k<4;k++){
   const i=row*4+k,x=45+k*68,v=mv[i],high=v===vmax,low=v===vmin;
   if(high||low){
    box(x+1,y-9.3,65,18.6,high?'#a62516':'#00675f',3,snow,1.1);
    txt(cellId(i),x+13,y,12,snow);
    txt(v,x+44,y,16,'white')
   }else{
    box(x+2,y-7.5,19,15,blue,2);
    txt(cellId(i),x+11.5,y,12,peach);
    light(v,x+44,y,16,snow,3.2)
   }
  }
 }
 light('压差  '+(vmax-vmin)+' mV',145,310,18);
 stateMark(218,310,1,9);light('在线',249,310,15,aqua)
}
const samplesByType={
 bms:[['ANT 01','A6:01'],['ANT 03','B8:03']],
 fd:[['远驱 02','D2:02'],['远驱 05','C1:05']]
};
const deviceName=k=>k==='fd'?'控制器':'保护板';
const retryLeft=k=>Math.max(1,Math.ceil(((s[k+'Due']||Date.now()+3000)-Date.now())/1000));
function identity(k){return samplesByType[k][s[k+'Choice']||0]}
function radioIcon(x,y,fd){
 at(x,y,()=>{
  const d=fd?'M-12 -10H12V10H-12Z M-7 -14V-10 M0 -14V-10 M7 -14V-10 M-7 10V14 M0 10V14 M7 10V14 M2 -6L-4 1H3L-2 6':'M-8 -8L7 6 0 13V-13 L7 -6 -8 8';
  circle(0,0,24,blue,snow,1.7);
  path(d,null,snow,2.4)
 })
}
function linkAction(x,y,label,secondary=false){
 light(label,x,y,18,secondary?peach:snow)
}
function linkPage(fd){
 const k=fd?'fd':'bms',st=s[k],ok=st===1,[name,addr]=identity(k),type=deviceName(k);
 if(s.dialog==='search'){
  radioIcon(180,100,fd);light('选择附近的'+type,180,146,18);
  for(let j=0;j<2;j++){
   const [label,tail]=samplesByType[k][j],y=191+54*j;
   box(57,y-21,246,42,blue,6,snow,1.3);txt(label,116,y,19,snow);txt(tail,214,y,17,peach);
   path('M276 '+(y-6)+'l6 6 -6 6',null,snow,2)
  }
  foot('返回连接页');return
 }
 if(s.dialog==='remove'){
  radioIcon(180,100,fd);light(name,180,154,29);
  light('确认取消绑定？',180,203,20);
  linkAction(118,255,'返回');linkAction(242,255,'取消绑定',true);
  foot('长按取消');return
 }
 radioIcon(77,104,fd);
 light(st===0?'未绑定':name,169,104,27,snow,4.4);
 stateMark(126,149,st,11);
 light(['离线','已连接','重连中'][st],179,149,20,ok?aqua:peach);
 if(fd){
  ['转速 rpm','电压 V','挡位'].forEach((label,i)=>{
   const x=82+i*98;light(label,x,189,14,peach,3.3);light(ok?[2661,'105.3',2][i]:'--',x,213,24)
  });
 }else{
  light('地址尾号',107,193,17);light(st===0?'--':addr,207,193,23);
 }
 if(!st)linkAction(180,256,'搜索'+type);
 else{
  linkAction(116,256,'搜索'+type);
  linkAction(250,256,'取消绑定',true)
 }
 foot(st===2?'等待重连，'+(retryLeft(k))+' 秒后重试':ok?'开机自动连接':'搜索并选择'+type)
}
function diagnostics(){
 const ok=s.fd===1;
 light('电机温度',124,79,17);
 artValue(ok?51:null,131,134,53,68,'°C');
 ['控制器','主板'].forEach((label,i)=>{
  const x=103+i*150;light(label,x,197,17,peach);light(ok?[42,38][i]+' °C':'-- °C',x,224,26)
 });
 if(ok&&s.alert){
  box(94,249,172,35,red,5,snow,1.6);txt('！ 控制器故障',180,266,19,'white')
 }else{
  stateMark(136,265,ok?1:0);
  dark(ok?'无故障':'无数据',195,265,20)
 }
 foot('短按进入姿态')
}
function settings(){
 const avail=s.bms===1;
 for(let i=0;i<2;i++){
  const selected=Number(s.soc)===i,y=90+i*104;
  circle(66,y,13,selected?'#006b53':blue,snow,2);
  if(selected)at(66,y,()=>path('M-6 0L-1 5 7 -5',null,'white',2.8));
  else circle(66,y,7,null,snow,1.6);
  light(i?'剩余电量':'电池电压',135,y,19,selected?aqua:snow,3.5);
  light((avail?(i?s.pct:'105.3'):'--')+(i?' %':' V'),253,y,selected?25:21,snow,4);
 }
 dark('滚动切换首页读数',180,254,17);
 foot('短按保存  ·  长按取消')
}
function attitude(){
 if(s.moving){
  light('静止时显示',136,132,24,snow,4.5);
  dark('行驶中',180,253,19);foot('短按返回');return
 }
 const a=s.tilt;
 light(a===0?'水平':a<0?'左倾':'右倾',125,79,19);
 artValue(Math.abs(a),133,132,56,69,'°');
 at(180,208,()=>{
  for(const [col,w] of [[blue,4.5],[snow,2]]){
   line(-127,0,127,0,col,w);
   for(let i=-5;i<=5;i++)line(i*24,0,i*24,i%5?6:11,col,w-.45)
  }
  circle(a*3.8,0,12,'#c52f17',snow,2.4)
 },a*Math.PI/180);
 path('M173 181L180 190 187 181Z',snow,blue,1.6);
 dark(s.zeroed?'前后水平  0°':'后仰  3°',180,261,20);
 foot('短按返回  ·  长按归零')
}
function ventSettings(){
 const editing=s.ventDraft!=null,v=s.ventDraft??s.threshold;
 const w=v<100?70:52,h=v<100?86:76;
 const digits=String(v);
 for(let i=0;i<digits.length;i++)
  c.drawImage(outlinedDigit(digits[i],w,h),126-digits.length*w/2+i*w-6,121-h/2-6,w+12,h+12);
 light('km/h',126,182,21);
 for(let i=0;i<=22;i++){
  const x=92+i*8,n=30+i*5,r=n===75?8:n%25===0?6:3;
  line(x,230-r,x,230+r,blue,3);line(x,231-r,x,229+r,n===75?peach:snow,1.3)
 }
 const x=92+8*(v-30)/5;
 circle(x,230,8,editing?'#006754':red,blue,3);circle(x,230,6,null,snow,2);
 light('−',58,230,30,v===30?peach:snow);light('+',302,230,30,v===140?peach:snow);
 if(editing){
  light('每格 5 km/h',180,269,16);light('短按保存',140,308,16,aqua);light('长按取消',220,308,16)
 }else{
  light(s.ventSaved?'已保存':'30 - 140 km/h',180,269,16);
  foot('短按调节 · 长按返回')
 }
}
function secondary(){
 skyline();head(names[s.page]);
 [null,cells,()=>linkPage(false),()=>linkPage(true),diagnostics,settings,attitude,ventSettings][s.page]()
}
