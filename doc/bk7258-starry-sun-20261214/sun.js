// Deterministic oil strokes. Each stroke has a tapered tip, a curved body and a ridge.
const SX=237,SY=93
const clampSpeed=v=>Math.max(0,Math.min(160,Number(v)||0))
const radius=v=>11+28*clampSpeed(v)/160
function demoSpeed(phase){
 let t=((phase%1)+1)%1, ramp=Math.min(1,Math.max(0,(Math.min(t,1-t)-.035)/.43))
 return 80*(1-Math.cos(Math.PI*ramp))
}
function brushes(){
 let seed=98411
 function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
 const groups=[
  [360,0,1,['#ffe059','#ffed8a','#ffd32b','#fbb817','#efa11b','#fff6b1']],
  [190,1,1.24,['#eba31a','#ffe56c','#fff8b5','#f4b122','#db8820','#f9bd15']],
  [360,1.19,2.04,['#ffeaa0','#fff6c0','#ffe179','#bdd7ac','#84b0b0','#ffdb5b','#698d97']]
 ]
 return groups.map(([count,lo,hi,palette],g)=>Array.from({length:count},(_,i)=>{
  let d=rnd(),a=rnd()*Math.PI*2
  return {d, a,phase:rnd()*6.28,span:(.1+rnd()*.51)*(g===0?1.32:1),width:.38+rnd()**2*2.4,
    tone:palette[Math.floor(rnd()*palette.length)],opacity:.32+rnd()*.64,
    drift:(rnd()-.48)*.22,rough:rnd()*1.4,ridge:i%3===0}
 }))
}
const strokes=brushes()
function sun(v){
 let p=clampSpeed(v)/160,R=radius(v)
 save(()=>{
 c.translate(SX,SY)
 // A warm, uneven aureole with blue showing through between the outer strokes.
 let outer=R*1.42+10
 let wash=c.createRadialGradient(0,0,R*.94,0,0,outer)
 wash.addColorStop(0,'#ffe266e5');wash.addColorStop(.4,'#ffde737b');wash.addColorStop(1,'#ffeca200')
 dot(0,0,outer,wash)
 let core=c.createRadialGradient(2,-2,0,0,0,R)
 core.addColorStop(0,'#fff6b3');core.addColorStop(.53,'#ffdf4b');core.addColorStop(.95,'#f5ae0a');core.addColorStop(1,'#df8616')
 dot(0,0,R,core)
 for(let g of [2,1,0]){
  for(let st of strokes[g]){
   let t=st.d
   let r=g===0?R*Math.sqrt(t):g===1?R+(t-.18)*(R*.16+2):R+(R*.42+11)*(.12+.88*t)
   let angle=st.a+(g===2?-.34:g===1?.24:.08)*p+st.phase*.018
   let width=st.width*(.55+.49*p)*(g===2?1.23:1)
   let alpha=st.opacity*(g===2?.9*(1-t*t):g===1?.91:.69)
   let span=st.span*(g===2?.84:1)
   let x0,y0,x1,y1,x2,y2
   for(let k=0;k<3;k++){
    let a=angle+span*(k-1)*.5
    let rr=r+Math.sin(a*3+st.phase*.3)*st.rough+Math.sin(5*a+st.phase)*.38+(k-1)*st.drift*r*.5
    if(k===1)rr*=2-Math.cos(span*.5)
    let x=rr*Math.cos(a),y=rr*Math.sin(a)
    if(!k){x0=x;y0=y}else if(k===1){x1=x;y1=y}else{x2=x;y2=y}
   }
   c.globalAlpha=alpha;c.fillStyle=st.tone
   const dx=width*Math.cos(angle),dy=width*Math.sin(angle)
   c.beginPath();c.moveTo(x0,y0);c.quadraticCurveTo(x1+dx,y1+dy,x2,y2)
   c.quadraticCurveTo(x1-dx,y1-dy,x0,y0);c.fill()
   if(st.ridge){
    c.strokeStyle=g===0?'#fff9c8':'#fff2c9';c.lineWidth=.42;c.globalAlpha=alpha*.81
    c.beginPath();c.moveTo(x0,y0);c.quadraticCurveTo(x1+dx*.6,y1+dy*.6,x2,y2);c.stroke()
   }
  }
 }
 })
}
function ground(){
 c.drawImage(art,64,0,641,641,0,0,360,360)
 sun(s.velocity)
}
function gauge(){
 const v=clampSpeed(s.velocity),end=151+238*v/160
 arc(180,180,166,'#08112e',3,151,389)
 arc(180,180,166,hot,1.2,151,389)
 if(v>0)arc(180,180,160,hot,4,151,end)
 for(let i=0;i<=80;i++){
  let a=151+238*i/80,L=i%10===0?14:i%5===0?9:5
  around(a,161,()=>{
   line(0,0,0,L,'#06122b',3.6)
   line(0,0,0,L,a<=end&&v>0?hot:'#fff4d8',i%10===0?2.6:1.3)
  })
  if(i%20===0)text(String(i*2),180+129*Math.cos(a*rad),180+129*Math.sin(a*rad),15,'#fff6d7',700,30,3.3)
 }
 if(v>0)around(end,161,()=>path('M-4 -6H4L0 22Z','#ef3925','#fff4d9',1.4))
}
function paint(canvas,velocity,k=2,onlySky=false){
 const speed=Math.round(clampSpeed(velocity))
 n=1;s={speed,velocity,lamp:true,turn:true,fd:1,ant:1}
 hot='#ffe268';ink='#ffeec2';edge=0;art=deck[1].art
 if(canvas.width!==360*k||canvas.height!==360*k)canvas.width=canvas.height=360*k
 c=canvas.getContext('2d',{alpha:false})
 c.fillStyle='#090f1b';c.fillRect(0,0,canvas.width,canvas.height)
 c.save();c.scale(k,k);c.lineJoin=c.lineCap='round';c.imageSmoothingQuality='high'
 c.beginPath();c.arc(180,180,179.8,0,Math.PI*2);c.clip()
 ground()
 if(!onlySky){
  gauge()
  signals(150,98,'#fff9e6')
  save(()=>{
    c.translate(180,180);c.scale(speed>=100?.89:1,1);c.translate(-180,-180)
    numeral(speed,180,180,78)
  })
  text('km/h',180,234,18,'#fffae8',700,69,3.2)
  text('76 %',124,265,23,'#fff9e6',800,104,3.4)
  text('18.4 A',236,265,23,'#fff9e6',800,104,3.4)
  device(117,310,0,1);device(243,310,1,1)
 }
 c.restore()
}
async function loadAssets(){
 const [digit,art]=await Promise.all(assets.map(async url=>{let im=new Image();im.src=url;await im.decode();return im}))
 deck[1]={digit,art}
}
