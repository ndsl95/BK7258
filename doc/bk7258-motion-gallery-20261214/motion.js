const track=(speed,limit)=>Math.max(0,Math.min(1,(speed||0)/limit))
const scenes=ids
const meta={
 3:['蒸汽波','霓虹日出','太阳越过山脊，天空和地面逐渐亮起。'],
 19:['睡莲','花瓣舒展','外层花瓣先展开，内层随后露出金黄花心。'],
 21:['夜间露天咖啡座','月升星辉','右上角的金色月亮渐渐变大，星光随之增强。'],
 1:['星月夜','逐日','金色日轮随车速放大，笔触向外舒展。']
}
const sat=x=>Math.max(0,Math.min(1,x))
const ease=x=>sat(x)**2*(3-2*sat(x))
const tau=Math.PI*2
const makeCanvas=(w=720,h=w)=>{let o=document.createElement('canvas');o.width=w;o.height=h;return o}
function gradient(x,y,X,Y,...colors){
 const g=c.createLinearGradient(x,y,X,Y)
 colors.forEach((v,i)=>g.addColorStop(i/(colors.length-1),v));return g
}
function blend(a,b,t){
 const nums=[1,3,5].map(i=>Math.round(parseInt(a.slice(i,i+2),16)*(1-t)+t*parseInt(b.slice(i,i+2),16)))
 return 'rgb('+nums.join(',')+')'
}
function aura(x,y,r,tone,opacity){
 save(()=>{c.globalAlpha*=opacity;let g=c.createRadialGradient(x,y,0,x,y,r)
  g.addColorStop(0,tone);g.addColorStop(.56,tone+'75');g.addColorStop(1,tone+'00')
  box(x-r,y-r,r*2,r*2,g)
 })
}
function seeded(seed){
 return ()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
}
function flare(x,y,r,alpha,tone='#fff4c7'){
 at(x,y,0,()=>{
  c.globalAlpha*=alpha
  aura(0,0,r*1.5,tone,.5)
  c.scale(r,r)
  path('M0 -1 Q.04 -.08 .82 0 Q.05 .05 0 1 Q-.05 .06 -.82 0 Q-.05 -.05 0 -1Z',tone)
 })
}
// Foreground opacity for the original palms, mountains, grid and chrome bezel.
function vaporLayers(){
 const o=makeCanvas(),g=o.getContext('2d',{willReadFrequently:true}),im=deck[3].art
 g.drawImage(im,0,0,720,720)
 let raw=g.getImageData(0,0,720,720)
 const ridge=[[0,170],[38,176],[62,196],[82,191],[94,196],[108,190],[128,203],[138,204],[156,213],[175,215],[187,211],[195,211],[206,203],[219,207],[231,203],[249,190],[260,195],[272,190],[290,198],[318,190],[360,170]]
 for(let i=0;i<720;i++){
  let x=i/2,j=1
  while(x>ridge[j][0])j++
  let [x1,y1]=ridge[j-1],[x2,y2]=ridge[j]
  let h=y1+(y2-y1)*(x-x1)/(x2-x1)
  for(let k=0;k<452;k++){
   let off=4*(k*720+i),y=k/2,d=Math.hypot(x-180,y-180)
   const bezel=sat((d-163)/3),mountain=sat((y-h+2)/2.5)
   let palm=0
   if((x<112||x>252)&&y>82){
    const red=raw.data[off],blue=raw.data[off+2]
    palm=sat((49-red)*.065)*sat((88-blue)*.048)*sat((y-82)/6)
   }
   raw.data[off+3]=Math.round(255*Math.max(palm,mountain,bezel))
  }
 }
 g.putImageData(raw,0,0)
 return o
}
const sunHeight=p=>218-117*p
function vapor(p){
 const y=sunHeight(p),r=71
 box(0,0,360,236,gradient(0,0,0,225,blend('#040823','#171552',p),blend('#100d38','#582385',p),blend('#351354','#e1459c',p),blend('#aa3077','#ff9264',p)))
 const rng=seeded(313)
 for(let i=0;i<80;i++)dot(22+312*rng(),8+113*rng(),.22+.55*rng(),'#efdafa9e')
 flare(108,63,6,.9,'#ffccfa');flare(252,53,5,.85,'#ffeafa')
 aura(180,y,r*1.76,'#ff5078',.48+.35*p)
 aura(180,y,r*1.18,'#ffbd46',.42+.28*p)
 save(()=>{
  c.beginPath();c.arc(180,y,r,0,tau);c.clip()
  let ramp=gradient(0,y-r,0,y+r,blend('#ff9777','#fff899',p),blend('#fb4e79','#ffac4b',p),'#ff5676','#fa2790','#ea1297')
  box(104,y-r,152,r*.59,ramp)
  for(let i=0;i<11;i++)box(104,y-r*.41+i*9.5,152,8.4-.58*i,ramp)
 })
 save(()=>{
  c.filter='brightness('+(0.62+p*.58).toFixed(3)+')'
  c.drawImage(deck[3].front,0,0,360,360)
 })
 save(()=>{
  c.beginPath();c.arc(180,180,162,0,tau);c.clip()
  c.globalCompositeOperation='screen'
  c.translate(180,225);c.scale(1,.23);aura(0,0,128,'#ff65ab',.08+.38*p)
 })
}
function padLeaf(x,y,w,h,angle,i){
 const rng=seeded(77*i+125)
 at(x,y,angle,()=>{
  c.scale(w/52,h/25)
  const loop='M-51 -1C-51 -13 -36 -25 -5 -25C22 -27 51 -18 52 -2C54 17 19 26 -4 25C-28 26 -54 14 -51 -1Z'
  at(1,2,0,()=>path(loop,'#0f2747'))
  path(loop,gradient(-23,-21,13,25,'#83998d','#345d77','#25485a','#223b50'),'#112641',1.1)
  clip(loop)
  const choice=[[208,308,39,31],[238,373,36,34],[118,264,38,21],[84,362,39,26]][i%4]
  c.drawImage(deck[19].art,...choice,-54,-25,108,51)
  for(let j=0;j<17;j++){
   let a=tau*(j+.65*rng())/17,b=a+.16*rng()+.07
   c.globalAlpha=.13+rng()*.31
   c.beginPath();c.moveTo(-3,2);c.lineTo(57*Math.cos(a),28*Math.sin(a));c.lineTo(57*Math.cos(b),28*Math.sin(b));c.closePath()
   c.fillStyle=['#f6e296','#224f56','#798c90','#36525c','#637f6f','#447a76'][j%6];c.fill()
   line(-3,2,51*Math.cos(a),25*Math.sin(a),j%3?'#375872':'#fcf6b4',.7)
  }
  for(let j=0;j<185;j++){
   let a=rng()*tau,r=rng(),X=r*54*Math.cos(a),Y=r*26*Math.sin(a)
   c.globalAlpha=.17+.52*rng()
   line(X,Y,X+1+rng()*9,Y+7*rng()-3.5,['#728d60','#536c87','#fff2a9','#667ea4','#213855','#c8d29f'][j%6],.4+rng()*2.5)
  }
 })
}
function lilyBed(){
 let temp=makeCanvas(),old=c;c=temp.getContext('2d')
 c.scale(2,2);c.lineCap='round';c.drawImage(deck[19].art,0,0,360,360)
 // Overlapping leaves sit beneath the new, articulated blooms.
 ;[[12,180,26,16,-6],[57,201,39,20,4],[47,271,41,26,10],[88,253,36,17,-9],[112,266,42,27,-7],[158,302,44,28,9],[311,183,36,17,-3],[348,188,19,11,1]].forEach((a,i)=>padLeaf(...a,i))
 c=old;return temp
}
function petal(az,bend,length,breadth,layer,k){
 // Rotate each blade about its own base, then project its arc into the pond view.
 const sin=Math.sin(az),cos=Math.cos(az),projection=.39
 let reach=length*Math.sin(bend),up=length*Math.cos(bend)
 let x=cos*reach,y=projection*sin*reach-.91*up
 const bx=cos*length*.085,by=sin*length*.032
 let midX=x*.49,midY=y*.5+length*(.04+.084*Math.sin(bend))
 let dx=-sin*breadth,dy=cos*projection*breadth
 let ratio=sat(.88-bend*.6)
 if(Math.abs(sin)<.56)dx+=(sin<0?1:-1)*ratio*breadth*.57
 let cross=Math.abs(dx*y-dy*x)/(1+Math.hypot(x,y))
 if(cross<breadth*.33){
  let a=Math.atan2(y,x)
  dx=-Math.sin(a)*breadth*.38;dy=Math.cos(a)*breadth*.38
 }
 const blade=new Path2D()
 blade.moveTo(bx,by)
 blade.bezierCurveTo(midX*.55+dx,midY*.6+dy,midX+dx*1.17,midY+dy*1.15,x,y)
 blade.bezierCurveTo(midX-dx*1.15,midY-dy*1.17,midX*.52-dx,midY*.64-dy,bx,by)
 let tone=layer===0?'#87205f':layer===1?'#b12567':'#eb5686'
 let g=gradient(bx,by,x,y,tone,layer===0?'#d73c90':layer===1?'#e857a0':'#f684aa',k%3?'#ff9ebf':'#ffded8','#fff5e7')
 c.fillStyle=g;c.fill(blade)
 c.strokeStyle='#e997ad85';c.lineWidth=.45;c.stroke(blade)
 save(()=>{
  c.clip(blade)
  for(let j=-2;j<=2;j++){
   c.lineWidth=j===0?.78:.38;c.strokeStyle=j===0?'#fff8e6a6':j===-2?'#fff8e685':'#b6317270'
   c.beginPath();c.moveTo(bx,by);c.quadraticCurveTo(midX+dx*j*.32,midY+dy*j*.32,x,y);c.stroke()
  }
 })
}
function flower(x,y,size,p,seed,angle){
 at(x,y,angle,()=>{
  c.scale(size/48,size/48)
  save(()=>{c.scale(1,.27);aura(0,11,45,'#1a102c',.72)})
  const opening=ease(p),sides=[[],[]],rng=seeded(seed)
  for(let layer=0;layer<3;layer++){
   let count=[13,11,9][layer]
   for(let k=0;k<count;k++){
    let az=(k+.3*layer+.12*rng())/count*tau+seed
    let q=ease((p-layer*.07)/(1-.07*layer))
    let bend=[.49,.32,.18][layer]+[.88,.79,.74][layer]*q+.09*(rng()-.5)
    let L=[49,42,33][layer]*(.79+.21*opening)*(.90+rng()*.22)
    sides[Math.sin(az)>0?1:0].push({az,bend,L,layer,k,z:Math.sin(az)*Math.sin(bend)*L})
   }
  }
  const paintHalf=half=>half.sort((a,b)=>a.z-b.z).forEach(t=>petal(t.az,t.bend,t.L,14.3-t.layer*1.14,t.layer,t.k))
  paintHalf(sides[0])
  if(p>.18)save(()=>{
   c.globalAlpha=ease((p-.18)*2.8)
   c.scale(.45+.55*p,.7+.3*p)
   dot(0,-7,9.5,'#ed831b')
   for(let i=0;i<33;i++){
    let a=tau*i/33,xx=Math.cos(a)*(8+5*rng()),yy=Math.sin(a)*4-11-6*rng()
    line(xx*.41,-1,xx,yy,'#ffb620',1.5);dot(xx,yy,1.45,i%2?'#ffdf3a':'#fff8ac')
   }
  })
  paintHalf(sides[1])
 })
}
function lilies(p){
 c.drawImage(deck[19].bed,0,0,360,360)
 // Stagger the blooms slightly while keeping both endpoints identical.
 for(let [x,y,r,seed,angle] of [[12,186,17,2,-6],[56,209,38,3,-3],[346,192,13,6,5],[309,191,31,5,2],[45,280,29,9,4],[102,279,48,4,-6],[160,308,42,7,3]]){
  flower(x,y,r,p**(1+(seed%4)*.09),seed,angle)
 }
}
function cafe(p){
 c.drawImage(art,0,0,360,360)
 // The upper-right rim of the moon is stationary as it grows inward.
 let R=16+22*p,x=296-18*p,y=66+17*p
 save(()=>{
  c.globalCompositeOperation='screen'
  for(let [X,Y,size] of [[165,23,11],[214,8,6],[253,25,7],[179,86,4],[210,115,9]]){
   aura(X,Y,size*2.8,'#ffc452',.09+.69*p)
   flare(X,Y,size*(.24+1.18*p),.1+.89*p,'#fff6b5')
  }
  aura(x,y,R*1.61,'#ffb52c',.44+.26*p)
 })
 at(x,y,0,()=>{
  // Night strokes are tangent to the crescent, with a bright inner rim.
  let rng=seeded(2121),g=c.createRadialGradient(.26*R,-.24*R,0,0,0,R)
  g.addColorStop(0,'#fffea2');g.addColorStop(.54,'#ffeb86');g.addColorStop(1,'#f7ad14')
  dot(0,0,R,g)
  c.scale(R/36,R/36)
  path('M18 -31C-4 -33 -31 -12 -12 12C0 27 22 23 33 7C21 37 -14 49 -33 15C-46 -12 -15 -51 18 -31Z','#ffbb14')
  for(let i=0;i<440;i++){
   let a=rng()*tau,rr=rng()**.63*48,w=rng()*2+.5,span=rng()*.65+.09
   let tone=rr>35?['#fff283','#f8d754','#ffae21','#fcffc7']:['#ffe34c','#e68407','#fffbc4','#f8b81f']
   if(rr<20)tone=['#fffaaf','#ffef80','#fff3b2','#ffdc5b']
   c.globalAlpha=(.18+rng()*.55)*(rr>36?Math.max(0,1-(rr-36)/13):1)
   c.strokeStyle=tone[i%4];c.lineWidth=w
   c.beginPath();c.arc(rr<25?7:0,rr<25?-5:0,rr,a,a+span);c.stroke()
  }
  c.globalAlpha=.9
  path('M14 -31C-14 -28 -21 8 6 16C20 21 32 8 34 5C30 30 2 41 -17 30C-49 12 -35 -34 14 -31Z',gradient(-32,-31,21,29,'#ffb313','#f6a000','#ffce21','#fff489'))
  for(let i=0;i<112;i++){
   c.globalAlpha=.18+rng()*.5
   let start=1.2+rng()*2.7
   c.beginPath();c.arc(4,-2,23+9*rng(),start,start+rng()*.48)
   c.strokeStyle=i%2?'#fff691':'#e49402';c.lineWidth=.4+rng();c.stroke()
  }
 })
}
function ground(){
 const p=s.progress
 if(!has(1,3,19,21))return animatedBackground(p)
 if(n===3)vapor(p)
 if(n===19)lilies(p)
 if(n===21)cafe(p)
 if(n===1){c.drawImage(art,64,0,641,641,0,0,360,360);sun(p*160)}
}

layouts[3]=[180,178,76,173,0,180,116,124,268,236,268,classic(151)]
layouts[19]=[202,122,71,152,0,205,69,212,217,224,251,arcDial(202,126,108,156,375)]
layouts[21]=[186,142,70,147,-5,129,72,111,264,225,278,trail(53,239,306,217)]
function paintFace(){
 if(n===1){
  ground();s.velocity=s.speed;gauge()
  signals(150,98,'#fff9e6')
  save(()=>{c.translate(180,180);c.scale(s.speed>=100?.89:1,1);c.translate(-180,-180);numeral(s.speed,180,180,78)})
  text('km/h',180,234,18,'#fffae8',700,69,3.2)
  text('76 %',124,265,23,'#fff9e6',800,104,3.4)
  text('18.4 A',236,265,23,'#fff9e6',800,104,3.4)
  device(117,310,0,1);device(243,310,1,1)
 }else home()
}
function settingsFace(v,editing){
 text('动效满幅车速',180,47,21,'#fff7df',700,145,3.2)
 numeral(v,180,127,72)
 text('km/h',180,181,19,'#fff6e6',700,80,3)
 for(let j=0;j<23;j++){
  let X=92+8*j,H=j===9?8:j%5===4?6:4
  line(X,227-H,X,227+H,'#08172c',5);line(X,227-H,X,227+H,'#fff3cc',2)
 }
 dot(92+(v-30)*1.6,227,8,editing?'#00785f':'#b52c15','#ffffff',2)
 text('−',55,227,30,'#fff6dc',700,38,3)
 text('+',305,227,30,'#fff6dc',700,38,3)
 text(editing?'每格 5 km/h':'30 – 140 km/h',180,264,17,'#fff6e6',700,160,3)
 text(editing?'短按保存    长按取消':'短按调节    长按返回',180,300,16,'#fffdfa',700,173,3.4)
}
function render(canvas,id,velocity,limit,mode='dial',k=2,draft=null,waterPhase=0,stride=0,wind=0){
 n=id;t=spec[n];scale=k;hit=[];edge=0
 s={...defaults,wind:velocity>0?wind:0,stride:velocity>0?stride:0,waterPhase:velocity==null?0:waterPhase,speed:velocity==null?null:Math.round(velocity),progress:track(velocity,limit)}
 ;[paper,ink,accent,hot]=t[10].split(' ').map(x=>'#'+x)
 light=lum(paper)>147;art=deck[id].art
 if(canvas.width!==360*k||canvas.height!==360*k)canvas.width=canvas.height=360*k
 c=canvas.getContext('2d',{alpha:false})
 box(0,0,canvas.width,canvas.height,'#0d1019')
 c.save();c.scale(k,k);c.lineJoin=c.lineCap='round';c.imageSmoothingQuality='high'
 c.beginPath();c.arc(180,180,179.8,0,tau);c.clip()
 if(mode==='dial')paintFace()
 else if(mode==='sky')ground()
 else{ground();settingsFace(draft??limit,draft!==null)}
 c.restore()
}
async function prepare(){
 await Promise.all(scenes.map(async id=>{
  let load=async ext=>{let im=new Image();im.src=embedded[pad(id)+ext];await im.decode();return im}
  deck[id]={digit:await load('.png'),art:embedded[pad(id)+'.webp']?await load('.webp'):null}
 }))
 deck[3].front=vaporLayers()
 deck[19].bed=lilyBed()
}
