const sets=[
 ['海浪与天光',2,14,41],['风过长卷',29,33,35],['花开有时',34,38,39],
 ['山水之间',31,36,37],['笔墨与纹样',5,13,15],['旅途',4,18,30],
 ['花与金箔',20,22,23],['时间与回声',26,27,28],['色块构成',6,8,25],
 ['机械节奏',7,9,10],['光的轨迹',11,12,24],['蓄势',16,17,42],
 ['前作回看',3,19,21,1]]
const effects={}
function scene(id,desc,draw){meta[id]=[names[id],names[id],desc];effects[id]=draw}
function animatedBackground(p){
 if(n===35||n===33)return save(()=>effects[n](p))
 if(art)c.drawImage(art,0,0,360,360)
 else if(has(6,7,8,16))box(0,0,360,360,paper)
 else{
  if(!deck[n].plate){
   const old=c;c=makeCanvas().getContext('2d');c.scale(2,2);c.lineCap=c.lineJoin='round'
   abstract();deck[n].plate=c.canvas;c=old
  }
  c.drawImage(deck[n].plate,0,0,360,360)
 }
 save(()=>effects[n](p,seeded(1511*n)))
}
function fade(v,fn){if(v>0)save(()=>{c.globalAlpha*=sat(v);fn()})}
function oval(x,y,w,h,f,b,l=1,a=0){
 c.beginPath();c.ellipse(x,y,w,h,a*rad,0,tau)
 if(f){c.fillStyle=f;c.fill()}if(b){c.lineWidth=l;c.strokeStyle=b;c.stroke()}
}
function inside(r){c.beginPath();c.arc(180,180,r,0,tau);c.clip()}
function trace(d,p,color,w=1){
 const q=document.createElementNS('http://www.w3.org/2000/svg','path');q.setAttribute('d',d)
 const L=q.getTotalLength()
 if(p>0)save(()=>{c.setLineDash([L*p,L+2]);path(d,null,color,w)})
 return q.getPointAtLength(L*p)
}
function ripples(x,y,w,p,col){
 for(let j=0;j<4;j++){let a=sat(p*1.57-j*.2);fade(ease(a*5)*(.95-a*.54),()=>{
  oval(x,y,w*a,w*.18*a,null,col,1.5-a);oval(x,y+2,w*a*.92,w*.17*a,null,col,.55)
 })}
}
scene(2,'后浪翻卷倾泻，前浪跟着扑下，激起白沫。',kanagawa)
scene(14,'朝阳升至高处，金光四射，江面波纹映出碎金。',riverSun)
scene(41,'雨丝越拉越长，河面溅起细密的水花。',(p,r)=>{
 inside(177)
 fade(p*.29,()=>box(0,0,360,360,gradient(0,0,0,360,'#000721','#224469')))
 for(let j=0;j<530;j++){
  let x=r()*460,y=r()*460-120,h=(.28+r()*.72)*(7+123*p)
  fade((.03+.77*p)*r(),()=>line(x,y,x-h*(.18+.27*p),y+h,j%4?'#d6f9ff':'#061839',j%6?.77:1.6))
 }
 for(let j=0;j<46;j++){
  let x=19+r()*274,y=164+r()*Math.max(7,64-x*.25)
  fade(ease(p*1.6-r()*.72),()=>{
   oval(x,y,1+8*p,1.7*p,null,'#e0f8f9',.75)
   line(x,y,x+2,y-3-j%4,'#ffffef',.88);dot(x-3,y-3,.68,'#ffffff')
  })
 }
})
function crane(x,y,k,a){
 at(x,y,-9,()=>{
  c.scale(k,k)
  const f='#fff1ce',b='#332b25'
  path('M-44 3L-19 0L-44 -1M-44 3L-48 2M-44 -1L-48 -3',null,b,1.1)
  for(let j of [-1,1])save(()=>{
   c.scale(1,j);c.rotate((a-35)*rad)
   path('M-6 1Q1 -14 -12 -23L-32 -42L-27 -29L-39 -36L-29 -21L-38 -25Q-28 -7 -6 1',b)
   path('M-3 2Q7 -10 -10 -24L-28 -43L-23 -30L-34 -37L-24 -22L-32 -26Q-22 -7 -3 2',f,b,.8)
   for(let i=0;i<5;i++)line(-6,-6-i*2,-25+i,-18-i*4,'#aa9672',.65)
  })
  path('M-23 0Q-10 -7 5 -2Q16 3 22 -7T32 -10Q25 -6 24 -4Q17 7 4 3Q-6 7 -23 0',f,b,.9)
  path('M4 1Q20 4 23 -8L30 -12L42 -11L30 -9Q25 -8 24 -4Q19 5 5 3',b)
  oval(29,-12,3.5,1.6,'#c73e24')
 })
}
scene(29,'两只丹顶鹤振翅掠过殿脊，向高空分飞。',p=>{
 inside(177)
 crane(78+197*p,252-155*p,.69+.23*p,21+22*Math.sin(2.8*Math.PI*p))
 crane(45+54*p,238-127*p,.55+.26*p,15+29*Math.sin(2.8*Math.PI*p+1))
})
scene(33,'垂枝迎风轻摆，红叶翻转着掠过水面。',autumnWind)
scene(35,'四蹄交替踏地，尘土和飞墨向身后扬起。',inkHorse)
scene(34,'墨荷从花苞舒展成白花，水纹向外荡开。',p=>{
 inside(176)
 ripples(161,280,96,p,'#635c50')
 at(146,104,16,()=>{
  for(let j=-5;j<=5;j++){
   let i=(j%2?1:-1)*Math.abs(j)
   at(0,0,(j*(6+15*p)),()=>{
    c.scale(.55+.45*p,.68+.46*p-.04*Math.abs(i))
    path('M0 1Q-21 -11 0 -49Q18 -28 0 1',gradient(0,-45,0,0,'#bca69a','#fffcf3','#dfd6c5'),'#413936',1.1)
    path('M0 -4Q-6 -22 0 -43',null,'#726455',.6)
   })
  }
  for(let i=0;i<10;i++){line(0,0,(i-5)*3*p,-8-7*p,'#ab8650');dot((i-5)*3*p,-8-7*p,1.3,'#42382e')}
 })
})
scene(38,'两枝燕子花依次绽开，外瓣下垂露出金纹。',p=>{
 for(let [x,y,k,q] of [[242,201,1,p],[123,88,.73,ease((p-.14)/.86)]]){
  at(x,y,-10,()=>{
   c.scale(k,k)
   path('M-8 127Q3 56 0 0Q7 34 0 127','#125037','#b6983b')
   for(let a of [-1,1])save(()=>{c.scale(a,1);path('M-1 125Q7 45 36 -2Q16 43 4 124','#126139','#ceae58')})
   for(let i of [-1,1,0,-2,2,3])at(0,0,i*(7+49*q),()=>{
    c.scale(.48+q*.55,.68+.39*q)
    path('M0 1Q-5 -15 -16 -19Q-23 -29 -14 -33Q-9 -45 0 -41Q12 -47 13 -35Q28 -28 15 -18Q1 -10 0 1',gradient(0,-42,3,0,'#261261','#372493','#141052'),'#e5bc5a',.9)
    path('M0 0Q-8 -13 -11 -17L-3 -12L-2 -25L2 -15L11 -20Q4 -13 0 0','#ffdb78')
    for(let a of [-10,0,10])line(0,-8,a,-33,'#af9bda88',.6)
   })
  })
 }
})
scene(39,'沿着两岸枝条，白梅先开，红梅接着绽放。',(p,r)=>{
 inside(175)
 for(let a of [-1,1])at(a<0?39:316,a<0?224:143,a<0?22:8,()=>{
  c.scale(-a,1)
  path('M-26 3Q35 -29 99 18L52 -5Q40 -18 21 -12M47 -6L61 -27L73 -31M72 5L91 -2',null,'#38221c',3.2)
  for(let j=0;j<9;j++){
   let x=[0,22,44,59,71,85,91,101,118][j],y=[-7,-19,-3,-29,-38,6,-8,19,17][j]
   let q=ease((p-.033*j-(a+1)*.08)*1.8),k=.23+(.62+r()*.54)*q
   at(x,y,r()*50,()=>{
    c.scale(k,k)
    for(let i=0;i<5;i++)at(0,0,72*i,()=>oval(0,-8,7.3,9,a>0?'#b80d1b':'#fffbe7','#762816',.9))
    dot(0,0,4,'#b5681d')
    for(let i=0;i<13;i++)at(0,0,27.7*i,()=>{line(0,0,0,-8,'#eca84c',.7);dot(0,-8,1.2,'#ffdf71')})
   })
  }
 })
})
scene(31,'两段瀑布连成飞练，崖底云雾渐浓。',(p,r)=>{
 inside(176)
 for(let [x,y,h,w] of [[302,128,94,23],[263,229,55,13]]){
  for(let i=0;i<52;i++){
   let dx=(r()-.5)*w*(.5+1.15*p),k=r()
   fade(.08+.66*p,()=>path('M'+(x+dx)+' '+(y+r()*9)+'q-12 8 '+(-21+dx*.34)+' '+h*(.28+.46*p+.25*k),null,'#fff8e7',.35+k*1.48))
  }
  fade(.13+.76*p,()=>{for(let j=0;j<40;j++){
   let t=r(),xx=x-22+(r()-.5)*(22+p*92),yy=y+h-28*t*p
   aura(xx,yy,5+r()*21,'#fff8eb',.64)
  }})
 }
})
scene(36,'虾尾卷出细泡，几圈水纹交叠散开。',(p,r)=>{
 inside(175)
 for(let [x,y,w] of [[86,85,92],[268,216,108],[102,230,73]]){
  ripples(x,y,w,p,'#514637')
  for(let j=0;j<18;j++){
   let a=r(),xx=x+p*(r()-.5)*90,yy=y-p*a*105,R=.6+r()**3*9*p
   fade(.69*p,()=>{dot(xx,yy,R,'#f7fbf830','#655747',.92);arc(xx,yy,.76*R,'#ffffff',1.35,185,266)})
  }
 }
})
scene(37,'石青石绿顺山脊晕开，金线在峰顶分岔。',(p,r)=>{
 inside(175)
 for(let [x,y,w] of [[77,278,167],[130,257,191],[24,182,91]]){
  let X=x,Y=y
  for(let j=0;j<60;j++){
   r=seeded(773*x+j);let t=j/60,a=ease(9*(p-t*.89))
   let xx=x+t*w+r()*14,yy=y-w*t*.92+11*Math.sin(j*.41)+r()*12
   fade(a,()=>{
    aura(xx,yy,6+r()*17,j%3?'#006c85':'#1445a1',.73)
    line(X,Y,xx,yy,'#ebba57',2.2)
    for(let l=0;l<4;l++)oval(xx+r()*19-9,yy+r()*23-11,.4+r()*2,.3+r(),l%2?'#ffd279':'#45bc9f',null,0,-27)
   })
   X=xx;Y=yy
  }
 }
})
scene(5,'两端的朱砂飘带随风舒展，带出细金边。',p=>{
 inside(159)
 for(let j=0;j<2;j++)at(180,180,180*j,()=>{
  for(let i=0;i<10;i++){
   let u=i/9,w=50+211*p,h=12+p*26
   let d='M-140 '+(-90+u*5)+'c'+w*.36+' '+(h*2+u*29)+' '+w*.64+' '+(-h*2+u*8)+' '+w+' '+(-6+u*4)+'q'+w*.16+' '+(6+u*15)+' '+w*.2+' -6'
   path(d,null,i===0||i===9?'#a56426':['#9c2719','#d9491b','#ed7b37','#ffb363'][i%4],i===0?1:2)
  }
 })
})
scene(13,'藻井从中心逐层打开，青绿莲瓣露出鎏金边。',p=>{
 for(let i=0;i<3;i++)for(let j=0;j<16;j++)at(180,180,j*22.5+i*11.25,()=>{
  const q=ease(p*1.4-.2*i),h=(.34+.66*q)*(142-i*29)
  c.scale(h/140,h/140)
  path('M0 0Q-7 -54 -18 -85Q-24 -112 0 -140Q24 -112 18 -85Q7 -54 0 0',gradient(0,-140,0,0,i%2?'#9f4327':'#186569','#0c232e','#021322'),'#eab564',1.4)
  path('M0 -64Q-23 -108 0 -130Q23 -108 0 -64M0 -118V-80',null,'#ffdc8e',1)
  dot(0,-107,4,i%2?'#2fa5a2':'#d6643c','#ffe897')
 })
 dot(180,180,16,'#ac5026','#e9b26c',3);aura(180,180,100,'#021620',.79)
})
scene(15,'一笔银白从左下绕到山顶，笔锋逐渐飞白。',(p,r)=>{
 inside(176)
 for(let i=0;i<76;i++){
  let a=132+r()*30,R=121+33*r(),end=a+19+p*(138+r()*42)
  fade(.12+r()*.54,()=>arc(175,185,R,'#f5f1e4',.3+r()*1.7,a,end))
  let u=end*rad;dot(175+(R+r()*11)*Math.cos(u),185+R*Math.sin(u),.4+r()**4*3,'#eae8daab')
 }
})

scene(4,'灯塔扫过夜海，左上星群和右上明月随车速点亮。',harborNight)
scene(18,'两侧悬阶逐块升起，在塔楼间合拢成桥。',p=>{
 inside(177)
 for(let a of [-1,1])for(let i=0;i<9;i++){
  let q=ease(2*p-i*.125),x=180+a*(8+16*(8-i)),y=154-i*7+(1-q)*(108+i*4)
  if(!q)continue
  at(x,y,0,()=>{
   c.scale(.5+.5*q,.5+.5*q);c.globalAlpha=ease(q*3)
   path('M-16 0L0 8V33L-16 25Z','#e99688')
   path('M16 0L0 8V33L16 25Z','#72b1bc')
   path('M-16 0L0 8L16 0L0 -8Z','#fff2ba','#fff7db',.7)
  })
 }
})
scene(30,'虹桥边一排灯笼从近到远依次点亮。',p=>{
 inside(175)
 for(let j=0;j<11;j++){
  let x=47+j*26,y=117+.00365*(x-231)**2,q=ease(p*1.9-j*.09)
  line(x,y+8,x,y-35,'#46230f',2)
  line(x,y-35,x+9,y-35,'#503318',2)
  at(x+9,y-20,-6-12*p,()=>{
   aura(0,0,13+q*24,'#ffaf26',q*.95)
   box(-4,-13,8,26,'#482014')
   oval(0,0,8.8,10.5,blend('#892e14','#ff8826',q),'#7b1e0c')
   oval(0,0,5.5,10.5,blend('#8b2714','#ffde62',q),'#bd4119',.8)
   for(let i=-1;i<2;i++)line(i,13,i*1.8,21,'#a12a0e')
  })
 }
})
scene(20,'右上角的向日葵舒开两圈金色花瓣。',(p,r)=>{
 inside(179)
 at(270,162,0,()=>{
  for(let j=0;j<52;j++)at(0,0,j*360/52,()=>{
   let h=37+(j%2?52:40)*ease(1.18*p-.17*(j%2))+r()*9
   c.scale(.83+r()*.36,h/90)
   path('M0 -16Q-20 -42 -9 -62T4 -90Q21 -55 0 -16',gradient(0,-86,0,-21,j%2?'#ffdb24':'#ffa500','#ed850a','#983308'),'#a04d0f',.95)
   path('M-2 -31Q-6 -58 1 -80M1 -43L6 -65',null,'#ffdc55',1.7)
  })
  dot(0,0,31,'#59250e','#be560e',3)
  for(let j=0;j<270;j++){let a=j*2.4,l=1.85*Math.sqrt(j);oval(l*Math.sin(a),l*Math.cos(a),1.8,1.1,['#3b170f','#9b4b19','#e19426'][j%3],null,0,j*137)}
 })
})
scene(22,'沿金箔花藤，彩色嵌片一圈圈旋入涡心。',p=>{
 inside(177)
 let X,Y
 for(let i=0;i<174;i++){
  let u=i/173,a=u*11.5-2,R=117-111*u,x=238+R*Math.cos(a),y=186+R*Math.sin(a)
  fade(ease((p-u*.96)*24),()=>{
   if(i){line(X,Y,x,y,'#4c2613',15);line(X,Y,x,y,'#f8cb56',12)}
   at(x,y,a/rad,()=>box(-4,-2.6,8,5,['#a62d19','#166b74','#fff2c3','#413066','#e7ad2b'][i%5]))
  });X=x;Y=y
 }
})
scene(23,'从底部顺时针点亮十二宫，星线紧随指针。',zodiacLight)
scene(26,'树枝上的软钟继续下坠，指针缓缓旋转。',p=>{
 at(139,97,0,()=>{
  let h=69+117*p
  path('M-9 1Q-20 45 -4 58C10 63 0 '+h+' 11 '+h+'S21 34 25 4Z',gradient(-11,0,24,0,'#744625','#fffadd','#c2b8a0','#706151','#fff4cc'),'#42240f',4)
  path('M-4 30Q12 39 11 '+(h-7),null,'#f3f1d6',2)
  for(let i=0;i<9;i++)line(14,14+h*.088*i,18,14+h*.088*i,'#3d2b18',1.3)
  fade(p,()=>oval(11,h-7,5,8,'#e5d6a5','#6c431a'))
 })
 at(78,221,-5,()=>{c.scale(1,.6);for(let a of [-30+p*125,-135+p*429])at(0,0,a,()=>line(0,0,0,-27,'#27160f',2.7));dot(0,0,4,'#ad741b')})
})
scene(27,'从张开的嘴边，一层层声浪卷进红色天空。',p=>{
 inside(177)
 for(let j=0;j<9;j++){
  let l=ease((p-.06*j)*1.85)
  fade(l*.81,()=>at(85,239,-50,()=>{
   c.scale(.26+l*(1.5-j*.116),.28+l*(1.1-j*.089))
   let d='M8 -122C52 -64 127 -81 109 1S35 57 8 129'
   path(d,null,'#3b211c',10);path(d,null,['#e9631e','#ffc057','#668591'][j%3],7)
   path(d,null,'#ffe4b5',1.2)
  }))
 }
})
scene(28,'圆规张开，沿羊皮纸画出同心圆。',p=>{
 let a=-141+318*p,R=23+93*p,x=181+Math.cos(a*rad)*R,y=183+Math.sin(a*rad)*R
 for(let r of [R,R+4,R*.618])arc(181,183,r,'#653417',1.1,-142,a)
 at(181,183,a,()=>{
  path('M0 0L'+(R*.5-5)+' -47h10L'+R+' 0L'+R+' -9L'+(R*.5)+' -59L0 -8Z','#b57127','#4a240d',1.8)
  dot(R*.5,-51,8,'#dfb977','#572a14',2);dot(R*.5,-51,3,'#4a280e')
 })
 dot(x,y,3,'#41220e')
})

scene(6,'红圆沿右侧上升，蓝色方块向下让位。',p=>{
 path('M0 50L74 0L0 203Z',accent)
 box(0,232,76,91,'#2471cb');arc(95,336,55,accent,19)
 dot(300-36*p,285-214*p,42+46*p,'#dd412a')
 at(277,69+197*p,90*p,()=>box(-28,-28,56,56,'#2576ba'))
})
scene(8,'红黄蓝沿黑色分界线伸展，重新分割留白。',p=>{
 let y=94+134*p,h=48+62*p,l=256-127*p
 box(0,0,64,y,'#d42d24');box(261,0,100,h,'#f5cb15');box(l,268,360-l,96,'#124ca1');box(0,274,88,96,'#ffcc1e')
 for(let pts of [[64,0,64,274],[0,y,64,y],[261,0,261,h],[261,h,360,h],[l,268,360,268],[l,268,l,360],[0,274,88,274],[88,274,88,360]])line(...pts,ink,6)
})
scene(25,'彩纸沿蜗壳的螺线逐片向外翻开。',p=>{
 inside(177)
 for(let j=0;j<17;j++){
  let q=ease(2*p-j/16)
  if(!q)continue
  let a=j*42,r=23+7*j
  around(a,r,()=>{
   c.scale(.4+r/197,q*(.38+r/190));c.rotate(.55*(1-q))
   path('M-37 -19L22 -28L41 14L-19 17Z',['#da180e','#f4be03','#1c359a','#106039','#201522','#f95614'][j%6],'#fff0cd',3)
  })
 }
})
scene(7,'两侧橙色游标同步抬升，保留表盘中央的留白。',p=>{
 for(let a of [-1,1])at(180,180,0,()=>{
  c.scale(a,1)
  arc(0,0,99,'#17181a',8,-42,42)
  arc(0,0,99,'#f28137',6,41-83*p,42)
  for(let j=-4;j<=4;j++)at(0,0,j*10,()=>line(107,0,111,0,'#bebebd',1))
  at(0,0,41-83*p,()=>{line(89,0,112,0,'#ff7926',3);dot(99,0,5,'#ff7926','#ffefcc',1)})
 })
})
scene(9,'金色扇骨从中轴对称展开，逐渐露出扇面。',p=>{
 for(let a of [-1,1])for(let i=12;i>=0;i--)at(180,218,a*i*(.98+4.9*p),()=>{
  let h=114+32*Math.cos(i*.43)
  path('M0 0L-7 '+(-h)+'l7 -8l7 8Z',gradient(0,-h,0,0,'#7c501e','#342114','#161218'),'#cd995e',1.15)
  line(0,-h+8,0,-h*.65,'#ffe2a3',1)
 })
})
scene(10,'磁带从左卷到右卷，两只卷盘同步转动。',p=>{
 let L=Math.sqrt(18**2+(1-p)*394),R=Math.sqrt(18**2+p*394)
 line(64,234+L,296,234+R,'#b37d4c',2)
 for(let a of [-1,1])at(180+a*116,234,(a<0?1:1.13)*p*590,()=>{
  c.scale(.64,.64);let r=(a<0?L:R)/.64
  dot(0,0,44,'#150e09','#ce924e',2);dot(0,0,r,'#713812','#e69e46',2)
  for(let j=21;j<r;j+=3)arc(0,0,j,'#29190a',.8)
  dot(0,0,19,'#15100b','#ffc877',2)
  for(let j=0;j<6;j++)at(0,0,j*60,()=>box(-3,-19,6,8,'#ffc674'))
  dot(0,0,6,'#ffb44a')
 })
})
scene(11,'青蓝和品红的光沿电路走线向两侧推进。',p=>{
 for(let j=0;j<5;j++)for(let a of [-1,1])at(180,180,a*90,()=>{
  c.translate(0,j*7)
  let d='M-110 78H-78L-44 112H12L34 90H75L133 32',col=j%2?'#ff4093':'#28faff'
  path(d,null,'#155380',1.8)
  let q=trace(d,p,col,2)
  aura(q.x,q.y,13,col,.85);dot(q.x,q.y,2.4,'#ffffff')
 })
})
scene(12,'两颗星体沿不同的椭圆轨道飞行，拖出彗尾。',p=>{
 for(let j=0;j<2;j++)at(180,180,j?31:-28,()=>{
  let col=j?'#ffb386':'#a3fff7',a=(j?1.6:4.1)+p*(j?3.7:4.6)
  oval(0,0,156,87,null,'#b2d5bb',1)
  for(let i=0;i<46;i++){
   let t=i/46,u=a-t*p*1.43
   fade((1-t)*.77,()=>dot(156*Math.cos(u),87*Math.sin(u),1+4*(1-t),col))
  }
  let x=156*Math.cos(a),y=87*Math.sin(a);aura(x,y,28,col,.65);dot(x,y,9,col,'#ffffdf',2)
 })
})
scene(24,'朱红和淡紫的圆相向漂移，交叠处透出新色。',p=>{
 c.globalCompositeOperation='screen'
 for(let [x,y,X,Y,R,col] of [[71,92,224,220,75,'#ef3428'],[268,282,117,108,85,'#6248be'],[232,64,146,240,37,'#f09820']]){
  let u=x+(X-x)*p,v=y+(Y-y)*p,h=15+(R-15)*p
  fade(.7,()=>dot(u,v,h,gradient(u-h,v-h,u+h,v+h,col,col+'66'),col,1.4))
 }
})
scene(16,'漫画爆炸框向四周迸开，露出放射状撞色。',p=>{
 box(0,0,360,360,'#15afe0')
 for(let x=0;x<360;x+=9)for(let y=0;y<360;y+=9)dot(x,y,1.6+2*p,'#1252a5')
 for(let j=0;j<3;j++){
  let pts=Array.from({length:32},(_,i)=>{let r=(i%2?105+20*p:127+83*p)-j*9;return [180+Math.cos(i*Math.PI/16)*r,170+Math.sin(i*Math.PI/16)*r]})
  path('M'+pts.join('L')+'Z',['#ffdc12','#fe3276','#fff0ba'][j],ink,3)
 }
})
scene(17,'车身两侧的火焰拉花向上抽长，内焰转为金色。',p=>{
 for(let a of [-1,1])at(180,180,0,()=>{
  c.scale(a,1)
  for(let j=0;j<3;j++)at(100-j*4,77,0,()=>{
   c.scale(1-j*.23,(.23+p*.77)*(1-j*.14))
   path('M0 0C-35 -67 21 -78 3 -133Q33 -118 20 -88C60 -117 12 -148 6 -186C63 -135 75 -71 35 -61Q51 -69 51 -94Q64 -30 0 0',['#b12422','#ff7d23','#ffe08c'][j],'#ffe39a',1.4)
  })
 })
})
scene(42,'雷鼓之间迸出金色闪电，枝杈沿云层延伸。',p=>{
 inside(177)
 for(let d of ['M134 105L197 74L185 88L258 44L246 53L307 42','M108 171L49 232L89 214L57 292L113 246L107 305L173 334','M139 63L190 80L207 45L212 57L260 30','M63 230L36 274L52 269L56 306']){
  let q=trace(d,p,'#7b3d0b',8)
  trace(d,p,'#ffb915',6);trace(d,p,'#ffffdd',2.7)
  flare(q.x,q.y,17*p,.93)
 }
})
