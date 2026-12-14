// 奔马图. Animation space follows the 420 px source. Only the ink of the
// torso, neck and tail is reused. Legs are articulated paths drawn each frame.
const horseRate=p=>p<=0?0:.55+1.38*Math.sqrt(p)
function horseMaterials(){
 const paper=makeCanvas(840),g=paper.getContext('2d'),source=makeCanvas(420)
 const ctx=source.getContext('2d',{willReadFrequently:true})
 ctx.drawImage(art,0,0,420,420)
 const pix=ctx.getImageData(0,0,420,420),data=pix.data
 // Tile clean paper from above the rump. Neither the old feet nor the
 // ground splashes are part of the moving silhouette or paper.
 const tile=makeCanvas(184,152),b=tile.getContext('2d')
 for(let h of [-1,1])for(let v of [-1,1]){
  b.setTransform(h,0,0,v,92,76)
  b.drawImage(source,294,61,46,38,0,0,92,76)
 }
 g.fillStyle=g.createPattern(tile,'repeat');g.fillRect(0,0,840,840)
 for(let i=0;i<data.length;i+=4){
  const value=.3*data[i]+.6*data[i+1]+.1*data[i+2]
  const a=sat((224-value)/141)
  for(let j=0;j<3;j++)data[i+j]=Math.max(12,(data[i+j]-(1-a)*[243,231,216][j])/Math.max(a,.01))
  data[i+3]=255*a*ease((209.7-Math.hypot((i/4)%420-210,Math.floor(i/1680)-210))/6)
 }
 ctx.putImageData(pix,0,0)
 const stamp=(shape)=>{
  const layer=makeCanvas(420),q=layer.getContext('2d')
  q.clip(new Path2D(shape));q.drawImage(source,0,0)
  return layer
 }
 return {
  paper,
  splash:stamp('M71 357L93 338L165 292L213 284L229 296L301 286L323 315L302 364L104 391L71 375Z'),
  torso:stamp('M97 180Q132 132 173 139L199 150Q216 171 258 152L284 164Q302 174 301 192Q297 206 288 210Q269 215 263 223L236 239Q193 253 163 236L147 224L148 218L118 217L92 200Z'),
  neck:stamp('M35 143L75 40L209 26L300 75L290 128L224 147L196 150L180 166Q141 174 128 205L106 192L97 154L37 168Z'),
  tail:stamp('M275 165L321 125L363 94L406 109L417 178L402 218L350 234L323 218L314 186L284 176Z')
 }
}
// Stride keys are in order of ground contact. The trailing and leading
// limbs use different offsets. Positions are elbow/knee/fetlock/toe in
// front and stifle/hock/fetlock/toe in back. A planted hoof stays level.
const foreKeys=[
 [145,213, 92,224, 46,266, 32,291],
 [141,217, 98,246, 64,302, 54,328],
 [146,221,126,260,108,310,102,333],
 [158,221,160,267,161,310,157,333],
 [166,218,187,260,200,294,210,317],
 [159,219,153,259,198,264,217,275],
 [147,215,123,248,168,263,189,256],
 [140,211,101,239,144,263,166,259],
 [141,209, 86,218,118,260,136,264],
 [145,208, 91,207, 82,255,100,271],
 [144,207, 88,209, 54,248, 50,273],
 [146,210, 92,215, 45,254, 32,278]
]
const hindKeys=[
 [268,230,324,247,356,284,374,303],
 [256,232,309,251,337,290,358,304],
 [240,229,288,253,291,296,310,311],
 [222,221,268,251,245,290,255,310],
 [213,216,246,245,212,280,208,304],
 [213,219,235,256,197,292,186,317],
 [217,224,246,264,217,307,210,333],
 [233,231,272,266,263,310,259,333],
 [253,234,294,268,310,309,309,333],
 [269,232,320,259,349,296,358,318],
 [279,225,332,243,363,278,382,292],
 [277,224,332,238,364,272,383,286]
]
function horseSpline(keys,t){
 let z=(t%1+1)%1*keys.length,i=Math.floor(z),w=z-i
 let [a,b,d,e]=[-1,0,1,2].map(j=>keys[(i+j+keys.length)%keys.length])
 return b.map((v,j)=>v+.5*w*(d[j]-a[j]+w*(2*a[j]-5*v+4*d[j]-e[j]+w*(3*(v-d[j])+e[j]-a[j]))))
}
// Cache ink dabs by their taper. Uneven edges and broken washes come
// from a seeded field in brush coordinates, stable over the whole stride.
const horseDabs=new Map()
function horseBrush(a,b,w0,w1,curve,dark,r){
 let dx=b[0]-a[0],dy=b[1]-a[1],L=Math.hypot(dx,dy)
 const key=[w0,w1,curve].join('/')
 const H=Math.max(w0,w1)*1.9+Math.abs(curve)
 if(!horseDabs.has(key)){
  const w=188,h=2*Math.ceil(2*H),tile=makeCanvas(w,h),g=tile.getContext('2d')
  const img=g.createImageData(w,h),data=img.data,random=seeded(Math.floor(137*w0+73*w1+311*curve))
  const grid=Array.from({length:4096},()=>random()-.5)
  const noise=(x,y)=>{
   const i=Math.floor(x),j=Math.floor(y),u=x-i,v=y-j,z=(i+j*79)&4095
   return (grid[z]*(1-u)+grid[(z+1)&4095]*u)*(1-v)+(grid[(z+79)&4095]*(1-u)+grid[(z+80)&4095]*u)*v
  }
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   let t=(x/w-.125)/.75,u=sat(t),width=w0+(w1-w0)*u
   let v=((y/h-.5)*2*H-curve*u*(1-u)*4)/width
   let edge=noise(x*.09,y*.17)*.34+noise(x*.028,y*.089)*.35
   let fiber=noise(x*.03,v*13)*.5+noise(x*.09,v*19)*.43
   let shape=Math.hypot(Math.abs(v),Math.max(0,-t,t-1)*7)
   let opacity=ease((1.16+edge+fiber*.28-shape)*3.1)
   if(w0>14.5)opacity*=.18+.82*ease((t+.04+edge*.45)/.49)
   if(!opacity)continue
   let wash=noise(x*.023,v*1.7)+noise(x*.063,y*.093)*.59
   let ink=sat(.85+wash*.31+fiber*.21+random()*.07-.36*Math.exp(-((v+.42+.24*Math.sin(t*5))**2)*13))
   let k=(x+y*w)*4
   data[k]=43+wash*23;data[k+1]=37+wash*21;data[k+2]=33+wash*20
   data[k+3]=255*ink*opacity
  }
  g.putImageData(img,0,0)
  horseDabs.set(key,tile)
 }
 at(a[0],a[1],Math.atan2(dy,dx)/rad,()=>{
  c.globalAlpha*=dark
  c.drawImage(horseDabs.get(key),-L/6,-H,L*4/3,H*2)
  for(let j=0;j<8;j++){
   let side=(r()*.47+.7)*(j%2?1:-1),lo=r()*.52,hi=lo+.17+r()*.4
   let y0=side*(w0+lo*(w1-w0))+4*curve*lo*(1-lo)
   let y1=side*(w0+hi*(w1-w0))+4*curve*hi*(1-hi)
   let mid=(y0+y1)/2+2*curve*(hi-lo)**2
   let mx=(lo+hi)*L*.5
   path('M'+lo*L+' '+y0+'Q'+mx+' '+(mid-1.4*r())+' '+hi*L+' '+y1+'Q'+mx+' '+(mid+1.2*r())+' '+lo*L+' '+y0,'#261e19a6')
  }
 })
}
function inkJoint(x,y,size,r){
 for(let i=0;i<14;i++){
  const angle=r()*tau,offset=r()*.89*size
  oval(x+offset*Math.cos(angle),y+offset*Math.sin(angle),size*(.18+r()*.44),size*(.1+r()*.45),i%4?'#31282278':'#2d272455',null,0,angle/rad)
 }
}

function horseLeg(front,near,phase,p,body,active){
 const r=seeded((front?74:818)+(near?2:1))
 const keys=front?foreKeys:hindKeys
 const lag=hoofOffset(front,near)
 const pose=horseSpline(keys,phase+lag)
 const still=front?(near?[149,214,95,223,48,274,31,298]:[147,216,113,222,83,260,73,280]):
  (near?[270,229,317,251,344,277,363,302]:[230,230,274,252,301,269,319,282])
 const root=front?body(near?130:117,191):body(near?271:258,197)
 let joints=[root]
 for(let j=0;j<8;j+=2){
  let reach=pose[j]-(front?141:264)
  let x=pose[j]-reach*(1-p)*(j<4?.09:.22)
  let y=pose[j+1]-Math.max(0,pose[j+1]-320)*.03
  let point=body(x,y)
  const plant=ease((y-265)/56)
  let stop=body(still[j],still[j+1])
  joints.push([stop[0]+(point[0]-stop[0])*active,stop[1]+(point[1]+plant*(y-point[1])-stop[1])*active])
 }
 let [a,b,d,e,f]=joints
 save(()=>{
  c.globalAlpha=near?.98:.69
  const w=near?1:.88
  if(!front){
   // Croup to stifle, with the haunch curving behind the joint.
   horseBrush(a,b,25*w,15*w,-6,.84,r)
   horseBrush([a[0]+12,a[1]-7],[b[0]+9,b[1]-2],12*w,9*w,-6,.76,r)
  }else horseBrush(a,b,18*w,12*w,-3,.81,r)
  inkJoint(...b,front?10:13,r)
  horseBrush(b,d,(front?12:14)*w,6*w,front?2:-3,1,r)
  inkJoint(...d,7.8*w,r)
  horseBrush(d,e,5.5*w,3.9*w,1,1,r)
  inkJoint(...e,6.6*w,r)
  const mid=[e[0]+(f[0]-e[0])*.57,e[1]+(f[1]-e[1])*.57]
  horseBrush(e,mid,4*w,4.9*w,-.7,.94,r)
  at(...f,Math.atan2(f[1]-e[1],f[0]-e[0])/rad-90,()=>{
   c.scale(w,w)
   c.globalAlpha*=.95
   path('M-10 0Q-12 -3 -7 -10L-3 -12L5 -11L8 -4L6 -1Q-3 1 -10 0',gradient(-10,0,7,-7,'#191613','#332e2a','#74665a','#221c18'))
   path('M-9 -1Q-6 -5 -5 -9M0 -11L-4 -4M4 -11L5 -7',null,'#e4cfab91',.84)
   for(let j=0;j<14;j++){let x=-6+r()*14;line(x,-10-r()*4,x-r()*3,-5+r()*4,'#2b2119aa',r()*1.2)}
  })
 })
}
function horsePose(phase,p){
 const ang=phase*tau,active=ease(p/.13)
 const strength=active*(.48+.52*p)
 let lift=strength*(6*Math.cos(ang-1.48)+4.7*Math.cos(ang*2-2.6))
 let angle=strength*(-5.5*Math.cos(ang-1.65)+1.4*Math.sin(2*ang))
 let dx=strength*(2.4*Math.sin(ang)+1.3*Math.cos(2*ang)),u=angle*rad
 function body(x,y){
  return [210+dx+(x-210)*Math.cos(u)-(y-199)*Math.sin(u),199+lift+(x-210)*Math.sin(u)+(y-199)*Math.cos(u)]
 }
 return {ang,active,strength,lift,angle,dx,body}
}
// The same offsets drive the feet and their individual contact events.
const hoofOffset=(front,near)=>front?(near?0:.115):(near?.078:-.048)
function hoofWake(im,phase,p,active){
 if(!active)return
 const energy=active*(.45+.55*p)
 for(let front of [true,false])for(let near of [false,true]){
  const lag=hoofOffset(front,near),keys=front?foreKeys:hindKeys
  const strike=front?1.45:5.85,release=front?3.2:7.95
  const age=(phase+lag-strike/12+2)%1
  if(age>.95)continue
  const strength=energy*(near?1:.69)
  const seed=(front?138:621)+(near?17:0),r=seeded(seed)
  // Sample the toe where it hit the ground, independent of the current pose.
  function hoofAt(frame){
   const pose=horseSpline(keys,frame/12)
   const x=pose[6]-(pose[6]-(front?141:264))*(1-p)*.22
   return horsePose(frame/12-lag,p).body(x,pose[7]-Math.max(0,pose[7]-320)*.03)[0]
  }
  const x0=hoofAt(strike),x1=hoofAt(release)
  const ground=near?334:332,drift=380+151*p
  // A broken, dry imprint recedes with the ground. Use the original
  // brushwork from the painting, so no mark is baked into the paper.
  const x=x0+age*drift
  const wash=ease(age/.075)*(1-ease((age-.19)/.47))
  if(wash>0&&x<486)fade(strength*wash*.84,()=>{
   at(x,ground+4+age*9,near?12:15,()=>{
    const w=(near?162:121)*(.55+.45*p)
    c.drawImage(im.splash,72,283,251,110,-w*.46,-29,w,61)
   })
  })
  // Soft airborne earth expands, then drifts away behind the hoof.
  for(let i=0;i<9;i++){
   const t=(age-r()*.14)/(.32+r()*.34)
   const speed=(front?.59:.37)+r()*.48,rise=9+r()*33,sz=10+r()*20
   if(t<=0||t>=1)continue
   const X=x0+age*drift*speed,Y=ground+7-rise*energy*t*(2-t)
   if(X>455)continue
   at(X,Y,-8,()=>{
    c.scale(1.5,.55+t*.39)
    aura(0,0,sz*(.55+t),'#947253',strength*.32*ease(t*6)*(1-ease(t)))
   })
  }
  // Two impulses per contact. Ejected flecks have their own launch
  // angle and flight time, keyed to stride so pause and replay are exact.
  for(let i=0;i<(front?42:52);i++){
   const push=i>=18,delay=(push?(release-strike)/12:0)+r()*.056
   const life=(push&&!front?.36:.24)+r()*.35,t=(age-delay)/life
   const speed=(front?.54:.23)+r()*.94,spread=(r()-.5)*28
   const h=(push?14:7)+r()**2*(push?62:32)
   const radius=.5+3.6*r()**3,slant=r(),alpha=.44+.53*r()
   if(t<=0||t>=1)continue
   const X=(push?x1:x0)+spread+(age-delay)*speed*drift
   const Y=ground+4+spread*.28-4*t*(1-t)*h*energy+12*t
   if(X>421)continue
   const a=Math.atan2((8*t-4)*h*energy+12,life*speed*drift)/rad
   fade(strength*alpha*ease(t*11)*(1-ease((t-.46)/.54)),()=>{
    const size=radius*(.75+.25*p)
    at(X,Y,a,()=>{
     c.scale(size*(1+slant*.95),size)
     path('M-1.3 .17Q-.46 -.48 -.31 -.87L.43 -.8Q1.4 -.5 .81 .54L.19 .8Q-.36 .94 -1.3 .17',i%3?'#3a2b21':'#665345')
     if(radius>2.2){
      dot(.66,1.1,.34,'#3f3028')
      dot(-1.4,-.47,.23,'#39291e')
      if(slant>.53)path('M.1 -.5L-4.9 -.1L-.4 .15Z','#443227a0')
     }
    })
   })
  }
 }
}

function inkHorse(p){
 if(!deck[35].horse)deck[35].horse=horseMaterials()
 const im=deck[35].horse
 c.drawImage(im.paper,0,0,360,360)
 const phase=s.stride||0,{ang,active,strength,lift,angle,dx,body}=horsePose(phase,p)
 save(()=>{
  c.translate(180,160);c.scale(.81,.81);c.translate(-210,-199)
  hoofWake(im,phase,p,active)
  horseLeg(false,false,phase,p,body,active)
  horseLeg(true,false,phase,p,body,active)
  at(210+dx,199+lift,angle,()=>{
   c.translate(-210,-199)
   at(287,166,-4*p+strength*12*Math.sin(ang-1.34),()=>{
    c.drawImage(im.tail,-287,-166)
    for(let i=0;i<13;i++){
     let k=(i*7%13)/12,h=(k-.5)*46
     let a=h+strength*22*Math.sin(ang-2+k)
     let end=104+k*15+14*Math.cos(i*4)
     path('M0 0C50 '+(h-60)+' 81 '+(a+58)+' '+end+' '+(a-37)+'C79 '+(a+66)+' 46 '+(h-47)+' 0 0',i%3?'#382e2544':'#352a2377')
    }
   })
   c.drawImage(im.torso,0,0)
   at(144,171,(-4.2*p+strength*4.4*Math.sin(ang-.11)),()=>{
    c.translate(-144,-171)
    c.drawImage(im.neck,0,0)
    const r=seeded(192)
    for(let j=0;j<28;j++){
     let x=126+r()*42,y=71+r()*46,L=42+r()*74+33*p
     let f=-12*r()+strength*12*Math.sin(ang*1-1.8+j*.09)-10*p
     let a=r()*28-11,b=r()*35-22,w=r()*4
     path('M'+x+' '+y+'c'+L*.35+' '+a+' '+L*.65+' '+(b+f*.44)+' '+L+' '+f+'q'+(-L*.33)+' '+(b-f*.18+w)+' '+(-L*.64)+' '+(-f+w)+'Z',j%3?'#27232140':'#19161361')
    }
   })
  })
  horseLeg(false,true,phase,p,body,active)
  horseLeg(true,true,phase,p,body,active)
 })
}
