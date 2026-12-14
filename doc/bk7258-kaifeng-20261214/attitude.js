// Standalone design preview. Static gravity in the SC7A20 coordinate system.
const rad=Math.PI/180;
const imu={roll:-12,pitch:3,zero:[0,0,1],mode:'auto',time:0,base:0,notice:0};
function orient(r,p){
 const x=Math.tan(r*rad),y=Math.tan(p*rad),d=Math.hypot(x,y,1);
 return [x/d,y/d,1/d]
}
function dot(a,b){return a.reduce((v,n,i)=>v+n*b[i],0)}
function relative(a){
 const z=imu.zero,q=Math.hypot(z[1],z[2]);
 const y=[0,z[2]/q,-z[1]/q],x=[q,z[0]*y[2],-z[0]*y[1]];
 return [x,y].map(axis=>Math.atan2(dot(a,axis),dot(a,z))/rad||0)
}
function sample(){
 const a=orient(imu.roll,imu.pitch);
 const moving=imu.mode==='moving',lost=imu.mode==='lost';
 const vals=a.map((n,i)=>{
  const wave=imu.time*(2.7+i*.9)+i*3;
  const noise=(Math.sin(wave)+Math.sin(wave*1.87))*(moving?39:1.45);
  return lost?null:Math.round(n*1000+noise)
 });
 const [roll,pitch]=relative(a);
 return {roll:Math.round(roll)||0,pitch:Math.round(pitch)||0,vals,lost,moving,bank:roll,elevation:pitch}
}
function signed(n){return n==null?'--':n<0?'−'+(-n):n>0?'+'+n:'0'}
const axisColors=['#79ffcd','#ffcd6c','#87e5ff'];
// Bank the scene around the dial centre, then translate it along screen Y.
function artificialHorizon(bank,elevation){
 const yellow='#ffce4a',radius=90;
 at(180,180,()=>{
  const arc=new Path2D();
  arc.arc(0,0,radius,-120*rad,-60*rad);
  for(const [col,w] of [[blue,4.1],[snow,1.8]]){
   paint(arc,null,col,w);
   for(let i=-30;i<=30;i+=5)at(0,0,()=>{
    line(0,-radius,0,-radius-(i%10?4:10),col,w)
   },i*rad)
  }
  path('M-6 -105H6L0 -94Z',snow,blue,1.9);
  at(0,0,()=>path('M0 -89L-7 -76H7Z',yellow,blue,2),Math.max(-30,Math.min(30,bank))*rad);
  c.save();
  const field=new Path2D();
  field.roundRect(-143,-46,286,103,12);
  c.clip(field);
  const shift=pitchOffset(elevation);
  c.translate(0,shift);
  at(0,0,()=>{
   const scale=2.15;
   // Keep the horizon on-screen even at large offsets after calibration.
   const offset=shift;
   for(const w of [5.2,2.6])line(-136,0,136,0,w>3?blue:snow,w);
   for(let deg=-15;deg<=15;deg+=5){
    if(!deg)continue;
    const y=offset-deg*scale;
    const major=deg%10===0;
    if(Math.abs(y)>46)continue;
    c.globalAlpha=clamp((46-Math.abs(y))/9);
    for(const side of [-1,1]){
     const end=side*(major?34:21);
     c.setLineDash(deg<0?[5,4]:[]);
     for(const [col,w] of [[blue,3.8],[snow,1.7]]){
      line(side*8,y-shift,end,y-shift,col,w);
      if(major)line(end,y-shift,end,y-shift+Math.sign(deg)*4,col,w)
     }
     c.setLineDash([])
    }
   }
  },-bank*rad);
  c.restore();
  for(const d of [-1,1])at(0,0,()=>{
   c.scale(d,1);
   path('M28 9V-3H82L88 0L82 3H34V9Z',yellow,blue,2.3)
  });
  circle(0,0,6.8,red,blue,4);circle(0,0,6.3,'#cf3217',yellow,2)
 })
}
function attitude(){
 const {roll:r,pitch:p,vals,lost,moving,bank,elevation}=sample();
 if(!lost&&!moving){
  artificialHorizon(bank,elevation);
  light(r<0?'左倾':r>0?'右倾':p?'横倾':'水平',83,81,18,snow,3.8);
  artValue(Math.abs(r),86,115,35,44,'°');
  light(p<0?'前俯':p>0?'后仰':'俯仰',277,81,18,snow,3.8);
  artValue(Math.abs(p),285,115,35,44,'°');
 }else{
  light(lost?'传感异常':'行驶中',180,143,26,snow,4);
  light('横倾  --°',113,192,19);light('俯仰  --°',247,192,19);
 }
 for(let i=0;i<3;i++){
  const x=87+i*93;
  light('XYZ'[i],x-13,256,19,axisColors[i],3.8);
  light('mg',x+10,258,14,axisColors[i],3.2);
  light(signed(vals[i]),x,281,22,snow,3.8)
 }
 light(lost?'等待传感器恢复':moving?'停车后显示角度':imu.notice>performance.now()?'角度已归零':'长按归零',180,317,16,lost?peach:imu.notice>performance.now()?aqua:snow,3.3)
}

// 456 x 456 logical pixels. Cache once at the same 2x sampling as the dial.
const overscan=48,sceneSide=360+2*overscan;
let terrain;
function pitchOffset(deg){return 2.15*Math.min(20,Math.max(-20,deg))}
function mountainScene(){
 if(terrain)return terrain;
 const paper=document.createElement('canvas'),layer=document.createElement('canvas');
 paper.width=paper.height=layer.width=layer.height=2*sceneSide;
 const g=paper.getContext('2d'),l=layer.getContext('2d');
 g.scale(2,2);g.imageSmoothingQuality='high';
 g.drawImage(art,101,65,188,89,0,0,sceneSide,244);
 // The source is a circular print. Reuse the original mountain projection
 // in the middle, sampling the extra forest and slope inside the print rim.
 const forest=124+(322-97)*.615;
 for(let row=0;row<layer.height;row++){
  const y=(row+.5)/2-overscan;
  if(y<77)continue;
  const v=y<forest?97+(y-124)/.615:322+(y-forest)/(.615*320/190);
  const dx=Math.sqrt(246**2-(v-256)**2);
  const off=244+.23*((Math.min(y,forest)-124)/.615);
  const source=x=>375+(x-overscan-off)/1.05;
  const left=Math.max(source(0),253-dx),right=Math.min(source(sceneSide),253+dx);
  // Move the joins inward at the rounded corners so each strip
  // retains a useful span of the slopes, tree line or clouds.
  const project=u=>overscan+off+(u-375)*1.05;
  const x1=Math.max(111,Math.ceil(project(left+74)),Math.round(111+111*smooth((y-285)/155)));
  const end=Math.min(sceneSide-122,Math.floor(project(right-36)));
  const edge=sceneSide,u1=source(x1),uEnd=source(end);
  const stripe=(x,a,xx,b)=>{
   if(xx>x&&b>a)l.drawImage(art,a,v-.5,b-a,1,2*x,row,2*(xx-x),1)
  };
  stripe(0,left,x1,u1);stripe(x1,u1,end,uEnd);stripe(end,uEnd,edge,right)
 }
 const fade=l.createLinearGradient(0,2*(77+overscan),0,2*(127+overscan));
 fade.addColorStop(0,'#0000');fade.addColorStop(1,'#000');
 l.globalCompositeOperation='destination-in';l.fillStyle=fade;
 l.fillRect(0,0,layer.width,layer.height);
 g.drawImage(layer,0,0,sceneSide,sceneSide);
 terrain=paper;
 return terrain
}
function pitchSkyline(){
 const {bank,elevation,moving,lost}=sample();
 const shift=moving||lost?0:pitchOffset(elevation);
 const angle=moving||lost?0:-bank*rad;
 // Rotate around the scene centre, then translate along the screen Y axis.
 at(180,180+shift,()=>c.drawImage(mountainScene(),-sceneSide/2,-sceneSide/2,sceneSide,sceneSide),angle)
}
function poses(t){
 const stops=[[0,0,0],[.4,0,0],[1.8,-25,0],[2.2,-25,0],[3.4,-25,-20],[3.9,-25,-20],
              [5.6,-25,20],[6,-25,20],[7.2,-25,0],[8.9,25,0],[10,25,17],[11.3,25,-15],[12.5,0,0]];
 const u=t%12.5;
 for(let i=1;i<stops.length;i++){
  const [t1,r1,p1]=stops[i],[t0,r0,p0]=stops[i-1];
  if(u<=t1){const q=smooth((u-t0)/(t1-t0));return [r0+(r1-r0)*q,p0+(p1-p0)*q]}
 }
}
function imuControls(){
 const m=imu.mode;
 el('imu').hidden=s.page!==6;
 if(s.page!==6)return;
 el('roll').value=Math.round(imu.roll);el('pitch').value=Math.round(imu.pitch);
 el('rollV').textContent=signed(Math.round(imu.roll))+'°';
 el('pitchV').textContent=signed(Math.round(imu.pitch))+'°';
 el('roll').disabled=el('pitch').disabled=m==='moving'||m==='lost';
 el('phase').textContent=m==='auto'?'自动演示':m==='lost'?'数据中断':m==='moving'?'模拟行驶':'手动调节';
}
function setPose(mode,r=imu.roll,p=imu.pitch){
 Object.assign(imu,{mode,roll:r,pitch:p,base:performance.now()/1000,notice:0});
 sync()
}
function zeroTilt(){
 if(imu.mode==='moving'||imu.mode==='lost')return;
 imu.mode='manual';imu.zero=orient(imu.roll,imu.pitch);imu.notice=performance.now()+1600;
 sync()
}
function resetImu(){
 imu.zero=[0,0,1];setPose('manual',0,0)
}
function imuButtons(){
 const m=imu.mode;
 let row=choiceRow();
 btn(row,m==='auto'?'暂停演示':'自动演示',()=>setPose(m==='auto'?'manual':'auto'),m==='auto');
 btn(row,'角度归零',zeroTilt).disabled=m==='moving'||m==='lost';
 btn(row,'复位',resetImu);
 row=choiceRow();
 btn(row,'行驶中',()=>setPose(m==='moving'?'manual':'moving'),m==='moving');
 btn(row,'传感异常',()=>setPose(m==='lost'?'manual':'lost'),m==='lost');
}
function imuTick(t){
 imu.time=Math.floor(t*8)/8;
 if(imu.mode==='auto')[imu.roll,imu.pitch]=poses(t-imu.base);
 imuControls();draw(t)
}
