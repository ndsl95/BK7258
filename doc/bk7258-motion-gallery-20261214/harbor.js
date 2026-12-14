// 04 · A night watch in the pixel harbor. The 180 x 180 grid is drawn
// at integer pixels inside the original copper bezel. No daytime interior
// is used. All the light and reflection layers share the same progress.
function harborNight(p){
 const cache=deck[4],time=(s.waterPhase||0)*tau
 const outer=c
 cache.night??=makeCanvas(180)
 c=cache.night.getContext('2d')
 const px=(x,y,w,h,col)=>box(Math.round(x),Math.round(y),Math.round(w),Math.round(h),col)
 const rnd=seeded(445)
 function disk(x,y,r,col){
  for(let dy=-r;dy<=r;dy++){
   const w=Math.floor(Math.sqrt(r*r-dy*dy))
   px(x-w,y+dy,2*w+1,1,col)
  }
 }
 function sparkle(x,y,k,color,alpha){
  fade(alpha,()=>{
   px(x-k,y,2*k+1,1,color);px(x,y-k-1,1,k*2+3,color)
   if(k>1){px(x-1,y-1,3,3,color);px(x,y,1,1,'#ffffff')}
  })
 }
 // Distant layered banks of clouds with a cool moonlit rim.
 function cloud(x,y,w,h,level){
  const top=['#455cb0','#566bd0','#9278d4'][level]
  const shade=['#14255a','#1a3074','#383989'][level]
  const middle=['#253c7c','#2c4993','#6456b9'][level]
  for(let i=0;i<w;i++){
   const u=i/w
   let d=Math.max(0,1-((u-.54)*4)**2,.62-((u-.31)*6)**2,.32-((u-.17)*7)**2,.51-((u-.76)*5)**2,.13-((u-.86)*6)**2)
   let ht=Math.max(1,Math.round((.52*d+.48*Math.sqrt(d))*h+.5*rnd()))
   const back=y-ht
   px(x+i,back,1,ht,shade)
   px(x+i,back,1,Math.max(1,ht*.56+Math.sin(i*.6)),middle)
   if(i%8!==2&&i<w*.91)px(x+i,back,1,1,top)
  }
  for(let j=0;j<6;j++)px(x-4+rnd()*w,y+rnd()*3,3+7*rnd(),1,j%3?shade:middle)
 }
 function pine(x,y,h){
  px(x,y-h,1,h,'#0c1236')
  for(let j=1;j<h-1;j++){
   let w=Math.max(0,Math.round(j*.34-(j%3)*.38))
   px(x-w,y-h+j,2*w+1,1,'#080e2b')
   px(x+w,y-h+j,1,1,j%2?'#25617a':'#164664')
  }
 }
 function cottage(x,y,w,h,lit){
  px(x,y-h,w,h,'#111434');px(x+1,y-h,w-2,h-1,'#474074')
  px(x+1,y-h,2,h-1,'#8275a0')
  for(let i=0;i<4;i++){
   px(x-1+i,y-h-i,w+2-2*i,1,i===3?'#ff9b79':i===2?'#b64363':'#722a51')
  }
  for(let j=2;j<w-2;j+=3){
   px(x+j,y-h+2,2,2,'#19173d')
   if(lit){px(x+j,y-h+2,1,2,'#ffe073');px(x+j,y-h+2,1,1,'#fff6c0')}
  }
 }
 function boat(x,y,k,light){
  save(()=>{
   c.translate(Math.round(x),Math.round(y))
   let h=Math.round(k*18),w=Math.round(k*10)
   px(0,-h-2,1,h+2,'#180f36');px(1,-h-2,5*k,2*k,'#ff505c')
   for(let j=0;j<h-2;j++){
    let d=Math.max(1,Math.round((j+1)*w/h))
    px(-1-d,-h+1+j,d,1,j%4===1?'#d3acbc':'#ffe2bf')
    px(-1-d,-h+1+j,1,1,'#fffbca')
    px(1,-h+1+j,d,1,j>h*.67&&j<h*.8?'#ff7061':'#b5caf6')
    px(d,-h+1+j,1,1,'#7383c7')
   }
   px(-w-2,-1,2*w+4,2,'#121336')
   px(-w,0,2*w+1,1,'#ff724f')
   px(-w+1,1,w*2-2,1,'#9a2350');px(-w+2,2,w*2-4,1,'#07112b')
   if(light){aura(-3,-2,5,'#ffbb57',.72);px(-3,-2,1,1,'#fffaba')}
   px(-w+3,4,2*w-6,1,'#2d5faa')
  })
 }
 // Layers which do not depend on time or vehicle speed.
 if(!cache.dusk){
  const dynamic=c
  cache.dusk=makeCanvas(180)
  c=cache.dusk.getContext('2d')
  const night=gradient(0,5,0,121,'#060e31','#10194e','#172c72','#45418f','#c36b9b')
  box(0,0,180,180,night)
  aura(133,42,60,'#5963e6',.27)
  for(let j=0;j<82;j++){
   let x=180*rnd(),y=82+37*rnd()
   fade(.08+rnd()*.14,()=>px(x,y,5+rnd()*20,1,'#ff94c9'))
  }
  cloud(-12,66,52,10,0);cloud(148,62,44,11,0)
  cloud(-19,91,60,14,1);cloud(122,100,66,12,1)
  cloud(61,112,44,7,2);cloud(94,108,29,4,2)
  for(let x=0;x<180;x++){
   let y=116-Math.floor(1.6*Math.sin(.2*x)+1.1*Math.cos(.51*x)+3*Math.sin(.04*x)+rnd())
   px(x,y,1,121-y,'#423984')
   if(x%7===0)px(x,y,1,1,'#eca592')
  }
  box(0,120,180,60,gradient(0,120,0,153,'#273f9b','#0d418a','#0c2264','#17174a'))
  px(0,120,180,1,'#8987dc')
  for(let i=0;i<400;i++){
   const x=rnd()*180,y=rnd()*32+121
   fade(.2+rnd()*.54,()=>px(x,y,1+rnd()*(y-113)*.23,1,['#3061b0','#347abc','#0d245a','#0d1647','#2263a8'][i%5]))
  }
  c=dynamic
 }
 c.drawImage(cache.dusk,0,0)
 // Sparse distant stars across the sky, with the brightest group at upper left.
 const stars=seeded(1277)
 for(let i=0;i<195;i++){
  let x=Math.floor(180*stars()),y=Math.floor(97*stars()),z=stars()
  if(Math.hypot(x-133,y-40)<16)continue
  const glint=.88+.12*Math.cos(3*time+i)
  fade((.15+.65*z)*(.38+.62*p)*glint,()=>px(x,y,1,1,i%3?'#c4deff':'#fff7b1'))
 }
 for(let [i,[x,y,k]] of [[43,44,3],[57,30,2],[68,42,1],[32,57,1],[77,18,1],[25,76,1],[64,20,1],[52,52,1],[97,22,1],[156,68,1],[107,61,1],[73,79,1]].entries()){
  let f=.92+.08*Math.sin(3*time+i*3.7),light=(.17+.83*p)*f
  const col=i%3===1?'#ffe78e':'#c4f9ff'
  aura(x,y,k*3+5,col,light*.58)
  sparkle(x,y,k,col,light)
  if(k>1){
   fade(p*.78,()=>{for(let a of [-1,1])for(let b of [-1,1])px(x+2*a,y+2*b,1,1,col)})
   px(x,y,1,1,'#fffbe5')
  }
 }
 // Fixed-size full moon. The reflected light grows with the illuminated disk.
 const moon=blend('#897d9f','#fffac4',p),shade=blend('#565884','#f7cf72',p)
 aura(133,40,26+9*p,'#ffdf82',.08+.49*p)
 aura(133,40,17,'#ffed91',.13+.77*p)
 disk(133,40,12,blend('#ad92aa','#fff9b7',p))
 disk(133,40,11,shade)
 disk(134,39,10,moon)
 for(let [dx,dy,w,h] of [[-7,-4,3,2],[-6,-5,3,2],[3,-7,3,2],[4,-6,3,2],[6,0,2,1],[-3,5,4,2],[-2,4,2,1],[-6,3,2,1]]){
  fade(.52,()=>px(133+dx,40+dy,w,h,shade))
 }
 aura(134,38,12,'#ffffd5',.48*p)
 // Fan of light across the night air. The beam widens and lengthens as
 // speed rises. The azimuth sweeps even when speed is held constant.
 const bx=37,by=93
 const bearing=-.016-.025*p+(.023+.130*p)*Math.sin(time*2)
 const spread=.032+.133*p,range=73+98*p
 for(let dx=1;dx<=Math.min(143,range);dx++){
  const top=by+Math.tan(bearing-spread)*dx-1
  const low=by+Math.tan(bearing+spread)*dx+1
  const a=(.63+.25*p)*(1-.60*dx/range)*(1-ease((dx/range-.72)/.28))
  const y=Math.round(top),h=Math.round(low)-y
  fade(a,()=>px(bx+dx,y,1,h,'#ffd771'))
  fade(a*.65,()=>px(bx+dx,y+h*.19,1,Math.max(1,Math.round(h*.59)),'#fff3af'))
  fade(a*.43,()=>px(bx+dx,y+h*.43,1,Math.max(1,Math.round(h*.14)),'#ffffff'))
 }
 // Broken pixel reflections at different depths.
 const waves=seeded(317)
 for(let i=0;i<155;i++){
  const q=waves(),x=180*waves(),y=121+q*30,f=i*3.6
  const b=.5+.5*Math.cos(3*time+f)
  fade(.12+b*.51,()=>px(x+q*3*Math.sin(2*time+i),y,1+(2+q*6)*b,1,'#61bef3'))
 }
 for(let side=0;side<2;side++){
  const start=side?126:37
  for(let i=0;i<50;i++){
   let t=waves(),q=.5+.5*Math.sin(time*4+i)
   let x=start+(waves()-.5)*(8+34*t)+3*Math.sin(time*2+t*41)
   fade((.13+.74*p)*(.24+.73*q),()=>px(x,(side?121:127)+(side?28:21)*t,1+6*q,1,i%2?'#ffe19c':'#ffeec7'))
  }
 }
 if(!cache.shore){
  const dynamic=c
  cache.shore=makeCanvas(180)
  c=cache.shore.getContext('2d')
  const r=seeded(947)
  for(let x=117;x<174;x++){
   let h=Math.max(1,Math.floor((x-118)*.31+r()*2))
   let y=120-h
   px(x,y,1,h+2,'#11133e')
   px(x,y+2,1,h*.7,x%6<2?'#3f4481':'#242458')
   px(x,y,1,2,'#286681')
   if(r()<.3)pine(x,y,3+Math.floor(r()*9))
  }
  cottage(138,114,9,5,true);cottage(149,111,13,6,true)
  px(115,122,50,1,'#5a89c4')
  for(let x=9;x<60;x++){
   const h=Math.floor(1.5+6*Math.sin((x-9)/51*Math.PI)+2*r())
   px(x,125-h,1,h,'#101431')
   px(x,125-h+2,1,h*.47,x%4?'#2c3166':'#42487e')
   px(x,125-h,1,2,'#245777')
  }
  for(let [x,h] of [[16,11],[23,8],[29,14],[48,9],[51,6]])pine(x,119,h)
  px(11,125,53,1,'#679fc7')
  // Red and ivory lighthouse, catwalk and glass lantern room.
  for(let j=0;j<23;j++){
   const w=4+Math.floor(j/9),y=98+j,red=j<5||j>=12&&j<17
   px(37-w,y,2*w+1,1,'#110f35')
   px(38-w,y,2*w-1,1,red?'#9e2549':'#969ed4')
   px(38-w,y,w,1,red?'#ff484a':'#ffe7b7')
   px(38,y,2,1,red?'#da2b46':'#d8d5e3')
   if(j===6||j===18)px(37,y,1,3,'#091939')
  }
  cottage(21,121,14,6,true)
  px(30,96,15,2,'#23163a');px(30,96,15,1,'#d35650')
  px(32,89,11,7,'#1c1235');px(33,90,9,6,'#ff983d')
  px(37,83,1,5,'#241333')
  for(let j=0;j<5;j++){
   px(31+j,89-j,13-2*j,1,'#6a1c42')
   px(32+j,89-j,8-j,1,j%2?'#ff6850':'#df3141')
  }
  // Continuous grass and wildflowers across the foreground, open in the middle.
  px(0,153,180,27,'#160f32')
  for(let i=0;i<184;i++)px(9+r()*163,153+r()*24,1+r()*3,1+r()*2,['#251942','#322353','#50305d','#703f61'][i%4])
  for(let x=0;x<180;x++){
   px(x,151,1,3+r()*6,'#153450')
   px(x,151,1,1+r()*3,'#1e5962')
   px(x,150-r()*3,1,2+r()*2,r()>.56?'#288a80':'#196e71')
   if(r()>.47)px(x,149,1,1,'#71cc9c')
  }
  for(let x of [39,44,49,67,74,83,96,108,128,136]){
   let y=145+Math.floor(4*r())
   px(x,y,1,151-y,'#389175')
   px(x-1,y,3,1,'#77dbe5');px(x,y-1,1,3,'#96eced');px(x,y,1,1,'#ffe376')
  }
  c=dynamic
 }
 c.drawImage(cache.shore,0,0)
 aura(bx,by,8+11*p,'#ff920d',.77)
 aura(bx,by,5+6*p,'#ffed68',.88)
 px(34,91,7,4,'#fff083');px(36,90,4,5,'#ffffe7')
 px(30,92,16,1,'#ffffb6')
 boat(72,121,.49,false);boat(144,133,.73,false)
 const X=49+66*p,Y=139+Math.sin(time*2)*.68
 for(let j=0;j<7;j++){
  const w=(4+j*1.4)*p
  fade(.42+.38*p,()=>px(X-10-w*2,Y+1+j%4,w+2,1,j%2?'#92deff':'#fbfbeb'))
 }
 boat(X,Y,1,true)
 c=outer
 inside(167.3)
 c.imageSmoothingEnabled=false
 c.drawImage(cache.night,0,0,360,360)
}
