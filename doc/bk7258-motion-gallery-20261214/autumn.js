// 鹊华秋色图. Coordinates follow the original 420 px scroll. Wind travels
// down the valley from the near willow to the more distant trees.
const windRate=p=>p>0?(.42+.84*p)/10:0
const willowBoughs=[
 // branch fork, tip of the arch, length of the pendulous shoots, spread, count
 [86,223,58,205,65,22,8],[64,234,33,220,63,17,6],
 [93,230,84,216,49,18,7],[97,204,110,173,52,16,7],
 [112,204,143,185,42,14,6],[110,265,148,236,76,22,10],
 [162,251,190,231,51,19,7],[180,249,211,242,42,12,5]
]
const autumnTrees=[
 // far shore
 [333,216,307,187,16],[332,211,323,169,17],[329,199,348,174,17],
 [348,213,364,187,15],[392,211,390,182,14],[400,206,411,169,15],
 [52,188,49,165,11],[59,186,71,166,9],
 // near bank, above the tiled roofs
 [342,323,309,301,16],[342,317,327,285,18],[343,315,354,283,15],
 [368,324,382,269,18],[364,318,394,296,14],[221,336,208,314,14],
 [146,399,149,353,15],[156,393,172,365,12],[141,391,118,379,13]
]
function autumnMaterials(){
 const base=makeCanvas(420),g=base.getContext('2d',{willReadFrequently:true})
 g.drawImage(art,0,0,420,420)
 // Only the free ends of the old willow overlap open water. Sample more
 // water on the same horizontal stroke behind those moving twigs.
 const pixels=g.getImageData(0,0,420,420),src=pixels.data,dst=new Uint8ClampedArray(src)
 const masks=[[111,182,266,325,195,9],[179,233,252,302,248,10],[138,171,199,229,187,8]]
 for(let [left,right,top,bottom,water,span] of masks){
  for(let y=top;y<bottom;y++)for(let x=left;x<right;x++){
   let i=(y*420+x)*4
   const warm=sat((src[i]-src[i+1]-12)/30)
   const density=sat((123-src[i+1])/68)
   let k=ease((y-top)/12)*ease((bottom-y)/5)*ease(Math.min(x-left,right-x)/4)*Math.max(warm,density)
   if(x>132&&x<181&&y>=284&&y<=322)k=Math.max(k,ease((y-284)/7)*ease((322-y)/3))
   if(!k)continue
   // Leave the dark bank markings intact.
   let row=y>302?302-Math.floor((y-302)*.52):y
   let j=(row*420+water+Math.floor(span*Math.sin(x*.16+y*.08)))*4
   for(let d=0;d<3;d++)dst[i+d]=src[i+d]+k*(src[j+d]-src[i+d])
  }
 }
 src.set(dst);g.putImageData(pixels,0,0)
 const rand=seeded(1736)
 let strands=[],sprigs=[]
 for(let [bx,by,x,y,len,spread,num] of willowBoughs){
  for(let j=0;j<num;j++){
   let q=(j+.35*rand())/num*2-1
   let sx=x+q*spread,sy=y+11*q*q+rand()*6
   let L=len*(.64+.38*rand())*(1-.22*q*q)
   let leaves=[]
   for(let u=.02;u<1;u+=.052+rand()*.05)
    leaves.push([u,rand()>.5?1:-1,2.6+rand()*5,rand()*1.1,Math.floor(rand()*7)])
   strands.push({bx,by,sx,sy,L,q,lag:rand()*.58,leaves})
  }
 }
 for(let [bx,by,x,y,size] of autumnTrees){
  for(let j=-1;j<=1;j++){
   let leaves=[]
   for(let i=0;i<18;i++){
    let a=rand()*tau,h=(.2+.74*rand())*size
    leaves.push([Math.cos(a)*h*.59,Math.sin(a)*h*.47,rand()*Math.PI,2.3+rand()*3.9,Math.floor(rand()*7)])
   }
   sprigs.push({bx,by,sx:x+j*size*.61,sy:y+6*Math.abs(j),lag:rand()*.3,leaves})
  }
 }
 return {base,strands,sprigs}
}
const russet=['#8d331c','#ad3b16','#cd5614','#e9791d','#a94920','#da7626','#f1a139']
const leafTip=new Path2D('M0 0 Q-3 3 -1 7 L0 10Q3 6 1 2Z')
function giltLeaf(x,y,a,size,col){
 c.save();c.translate(x,y);c.rotate(a);c.scale(size/10,size/10)
 c.fillStyle=russet[col];c.fill(leafTip)
 c.lineWidth=.7;c.strokeStyle='#6b331980';c.stroke(leafTip)
 c.restore()
}
function autumnWind(p){
 const tree=deck[33].autumn??=autumnMaterials()
 c.drawImage(tree.base,0,0,360,360)
 c.scale(360/420,360/420)
 const time=(s.wind||0)%1,t=time*tau
 const power=ease(p/.19)*(.22+.78*p)
 const gust=(x,lag=0)=>{
  const a=3*t-x*.012-lag
  return power*(.58+.38*Math.sin(a)+.25*Math.sin(5*t-x*.018-lag+.4)+.13*Math.sin(8*t-x*.022-2*lag))
 }
 // Anchored forks flex into the wind. The shoots lag behind the heavier
 // branches and straighten under gravity between gusts.
 for(const {bx,by,sx,sy,L,q,lag,leaves} of tree.strands){
  const flex=gust(sx,lag),drift=gust(sx,lag+.65)
  const x=sx+flex*(sx-bx>10?8:5),y=sy+q*flex*3
  const bend=q*.23+.52*drift
  const stroke=new Path2D()
  stroke.moveTo(bx,by)
  stroke.quadraticCurveTo((bx+x)*.5+flex*3,y-10,x,y)
  let X=x,Y=y,prev=0
  let tips=[]
  for(let i=0;i<leaves.length;i++){
   let [u,side,len,angle,col]=leaves[i]
   const a=.09+.24*q+.24*flex+u*bend+.16*power*Math.sin(6*t+lag*7-3*u-sx*.01)
   X+=L*(u-prev)*Math.sin(a);Y+=L*(u-prev)*Math.cos(a);prev=u
   stroke.lineTo(X,Y)
   tips.push([X,Y,-a+side*(.27+.44*angle)+power*.18*Math.sin(9*t+u*6+lag),len,col])
  }
  c.strokeStyle='#6f391b99';c.lineWidth=.8;c.stroke(stroke)
  for(let [X,Y,a,l,col] of tips)giltLeaf(X,Y,a,l,col)
 }
 for(const {bx,by,sx,sy,lag,leaves} of tree.sprigs){
  let q=gust(sx,lag),angle=.26*q
  let x=bx+(sx-bx)*Math.cos(angle)-(sy-by)*Math.sin(angle)
  let y=by+(sx-bx)*Math.sin(angle)+(sy-by)*Math.cos(angle)
  const far=by<=220
  c.globalAlpha=far?.76:.92
  c.beginPath();c.moveTo(bx,by);c.quadraticCurveTo(bx+(x-bx)*.34-3*q,(y+by)/2,x,y)
  c.strokeStyle='#54341fb0';c.lineWidth=.95;c.stroke()
  for(let [dx,dy,a,l,col] of leaves){
   let flutter=power*Math.sin(7*t+a+dx*.14-sx*.021)
   giltLeaf(x+dx+flutter*1.6,y+dy+angle*dx,a+angle+.47*flutter,l*(far?.83:1.12),col)
  }
 }
 c.globalAlpha=1
 // The flight of each detached leaf has its own launch time, lift,
 // tumbling axis and depth. Both ends of its path are transparent.
 const r=seeded(1183)
 for(let i=0;i<63;i++){
  const crossing=i>=50,far=i<14,near=i>=34,fromRight=!crossing&&i%7===0
  const offset=crossing?(i-50+.65*r())/13:r(),u=(offset+time*(far?2:near?4:3))%1
  let sx=fromRight?298+r()*64:far?33+r()*84:63+r()*118
  let sy=fromRight?180+103*r():far?167+r()*23:179+r()*71
  const variety=r(),v=r(),roll=r(),delay=r(),phase=r()*tau
  let amount=ease((Math.sqrt(p)-variety*(crossing?.70:.84))/.21)*ease(u/.12)*ease((1-u)/.22)
  if(amount<=.001)continue
  const length=fromRight?106+34*p:100+(far?176:216)*p+55*v
  const horizontal=u+.021*Math.sin(tau*u*2+phase)*Math.sin(Math.PI*u)
  const lift=(far?21:30+54*roll)*(.38+.62*p)
  let x=sx+length*horizontal+gust(sx,.9)*8
  let y=sy+(far?36:52+39*v)*u-lift*Math.sin(Math.PI*u*1.42)
  y+=Math.sin(4*Math.PI*u+phase)*(.32+.68*p)*(far?6:13)
  if(crossing){
   // Leaves released together ride one gust before dropping towards the inlet.
   x=112+roll*36+u*(135+104*p)+7*Math.sin(2*t+phase+u*5)
   y=178+u*83+16*Math.sin(2*t+u*5)+25*(v-.5)-p*(16+15*delay)*Math.sin(2.6*Math.PI*u)
  }
  const flip=phase+tau*u*(1.35+1.7*delay)
  const z=(far?.33:crossing?.83:near?.99:.65)*(.7+.55*v)
  const spin=40+230*u+104*Math.sin(flip*.65+phase)
  at(x,y,spin,()=>{
   c.globalAlpha=amount*(far?.68:.94)
   c.scale(z,z*(.17+.83*Math.abs(Math.cos(flip))))
   let col=['#c84411','#a93513','#ea8017','#cb5916','#db6318'][i%5]
   path('M-1 6L-8 6L-7 3L-13 -2L-8 -2L-9 -7L-4 -4L-1 -12L2 -7L4 -9L4 -4L10 -7L9 -3L13 -3L8 3L10 5L1 6Z',col,'#7c3618',.85)
   path('M0 5L-1 -11L2 -7L3 -8L2 -1L9 -5L6 2L8 4Z',Math.cos(flip)>0?'#ffb42c99':'#70220861')
   path('M-1 10Q1 5 -1 -9M0 4L-8 -3M0 4L8 -3M0 2L3 -4',null,'#ffe2a0',.76)
  })
 }
}
