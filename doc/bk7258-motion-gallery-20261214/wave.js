// Kanagawa. Coordinates in the original 360 px dial. The rim, clouds,
// distant mountain and lower swells stay on the original background.
function kanagawa(p){
 inside(164.3)
 const navy='#092c51',ivory='#fff1ce',foam='#fff4d8',sea='#79b5c6'
 const mix=(a,b,t)=>a+(b-a)*t
 const ramp=(a,b)=>ease((p-a)/(b-a))
 let R=seeded(763)
 if(!deck[2].paper){
  // Repeat a clean patch of the painted sky on the former crest's footprint.
  const tile=makeCanvas(256,192),g=tile.getContext('2d')
  for(const a of [-1,1])for(const b of [-1,1]){
   g.setTransform(a,0,0,b,128,96)
   g.drawImage(art,art.width*192/360,art.height*155/360,64*art.width/360,48*art.height/360,0,0,128,96)
  }
  const sheet=makeCanvas(),w=sheet.getContext('2d')
  w.fillStyle=w.createPattern(tile,'repeat');w.fillRect(0,0,720,720)
  w.scale(2,2)
  w.globalCompositeOperation='destination-in'
  w.filter='blur(3px)'
  w.fillStyle='#fff'
  w.fill(new Path2D('M-20 -5H190Q184 64 249 82V163L163 162L145 188L180 238L-10 252Z'))
  deck[2].paper=sheet
  const grain=makeCanvas(512,512),ctx=grain.getContext('2d'),data=ctx.createImageData(512,512),r=seeded(192)
  for(let i=0;i<data.data.length;i+=4){
   let v=r()<.57?0:255;data.data.set([v,v,v,r()*25],i)
  }
  ctx.putImageData(data,0,0);deck[2].grain=grain
 }
 c.drawImage(deck[2].paper,0,0,360,360)
 // Each flow line runs from the trough, past the hollow and over the lip.
 // At impact the outer lip overtakes the inner streams.
 function breaker(back){
  R=seeded(back?3715:1907)
  c.save()
  if(back)clip('M-10 -10H280V203Q249 251 210 254Q184 267 136 273Q64 281 0 349Z')
  else clip('M-20 22H230V254Q178 274 142 295Q104 311 42 301L-20 269Z')
  const rise=back?ramp(0,.43):ramp(.13,.63)
  const reach=back?ramp(.19,.64):ramp(.33,.78)
  const fall=back?ramp(.45,.92):ramp(.62,1)
  const dive=back?ramp(.65,1):ramp(.79,1)
  const k=back?1:.73
  let X=back?72+27*rise+32*reach-14*fall:46+19*rise+19*reach-5*fall
  let Y=back?139-84*rise+10*dive:213-73*rise+6*dive
  const W=back?33+11*rise-14*dive:22+13*rise-13*dive
  const root=back?246:274,base=back?196:175
  const tip=back?X+30+21*reach+8*dive:X+21+26*reach-9*dive
  const drop=back?Y+W+5+14*reach+(229-Y-W-19)*fall:Y+W+4+7*reach+(245-Y-W-11)*fall
  function rail(u){
   let x=X+(back?12:8)*u
   let y=Y+u*W
   let neck=(back?-11:-30)+u*(back?106:85)+reach*(back?11:10)-dive*12
   let mid=mix(y,root,back?.56:.53),tail=root+18-13*u
   let L=x-neck
   return [[base+20-45*(1-u),tail+19*(1-u)],
     [neck+45,tail-17+9*(1-u)+8*rise],[neck-6*rise,mid+(root-mid)*.77],[neck,mid],
     [neck+6*rise,mid-(mid-y)*.68],[x-L*.48,y],[x,y],
     [x+(tip-x)*(.65-.24*u),y],[tip-u*W*.96-fall*16, y+(drop-y)*.31],[tip-u*W*1.15,drop-13*k*u]]
  }
  function curve(a,t){
   let j=Math.min((a.length-4)/3,Math.floor(t)),v=t-j,z=1-v
   return [0,1].map(d=>a[j*3][d]*z**3+3*a[j*3+1][d]*z*z*v+3*a[j*3+2][d]*z*v*v+a[j*3+3][d]*v**3)
  }
  function strip(u,v,col,border){
   let a=rail(u),b=rail(v)
   let d='M'+a[0]+'C'+a.slice(1).join(' ')+'L'+b[9]+'C'+b.slice(0,9).reverse().join(' ')+'Z'
   path(d,col,border,.65)
  }
  strip(0,1,navy,navy)
  // Irregular print bands taper into a fringe of separate foamy fingers.
  let paints=['#90bdc8','#3579a0','#06294e','#0e4c77','#133660','#0d2750','#174e7b','#092d5d','#08294c','#246790','#0c3962','#122746','#07254e','#2d6e95','#0a3559','#113f6c']
  let bands=[0,.054,.081,.147,.204,.239,.33,.381,.48,.559,.61,.664,.755,.837,.867,.94,1]
  for(let i=0;i<paints.length;i++){
   let u=bands[i],v=bands[i+1]
   strip(u,v,paints[i],navy)
   let a=rail(u+.007)
   path('M'+a[0]+'C'+a.slice(1).join(' '),null,i%3?'#afe0e079':ivory,i%3?.46:.94)
  }
  for(let i=0;i<208;i++){
   const a=rail(R()),t=.35+R()*2.32,[x,y]=curve(a,t)
   dot(x,y,(.24+R()**2*1.65)*k,R()>.37?'#fff5dabc':'#86b1c5')
  }
  // Back of the wave: the long rising outline has several interleaving combs.
  for(let j=0;j<3;j++){
   let count=j===0?24:17
   for(let i=0;i<count;i++){
    let t=.93+(i+R()*.67)/count*1.23-j*.066
    let a=rail(j*.19+R()*.13),[x,y]=curve(a,t),[xx,yy]=curve(a,t+.01)
    froth(x,y,Math.atan2(yy-y,xx-x)/rad+R()*35-12,k*(.32+R()*.96)*(1-.12*j))
   }
  }
  // Split the falling face into free, gravity-curved jets.
  for(let i=0;i<23;i++){
   let u=i/22,a=rail(u),[x,y]=a[6],[cx,cy]=a[7],[dx,dy]=a[8],[tx,ty]=a[9]
   let len=R(),f=fall*(.5+len*.5)
   tx+=(R()-.53)*k*(21+27*f)
   ty+=k*((len-.47)*36+fall*(len-.5)*38)
   ty=Math.max(y+6,Math.min(back?239:252,ty))
   let b=[[x,y],[cx,cy],[dx+(R()-.5)*14,dy],[tx,ty]]
   // Alternate overhanging white claws and broken trails of foam.
   let start=.03+R()*.19,end=.63+R()*.45
   let w=(1.1+R()**2*3.7)*k*(i<2?.51:1),fringe=[]
   let col=['#39769d',sea,'#d8e7d8','#4b90ae',foam,'#24567b'][i%6]
   let phase=R()*tau
   for(let j=0;j<=18;j++){
    let t=start+(end-start)*j/18
    let [X,Y]=curve(b,t),[A,B]=curve(b,t+.001),ang=Math.atan2(B-Y,A-X)
    let offset=Math.sin(t*11+phase)*(2+fall*3)*k
    let radius=w*(.085+Math.sin(Math.PI*j/18)**.64)*(.8+.24*Math.cos(phase+t*25))
    let q=offset+radius,r=offset-radius
    fringe.push([[X-q*Math.sin(ang),Y+q*Math.cos(ang)],[X-r*Math.sin(ang),Y+r*Math.cos(ang)]])
   }
   path('M'+fringe.map(a=>a[0]).concat(fringe.reverse().map(a=>a[1])).join('L')+'Z',col,navy,.68)
   for(let j=0;j<5;j++){
    let t=j===0?end:R(),[X,Y]=curve(b,t),[A,B]=curve(b,t+.001)
    let ang=Math.atan2(B-Y,A-X)/rad+R()*60-34
    if(j<3)froth(X,Y,ang,k*(.26+R()*.76))
    else dot(X,Y,.5+R()*1.9,foam,navy,.53)
   }
  }
  // Curl at the foot blends into the painted diagonal swell.
  for(let j=0;j<3;j++){
   let x0=back?96:50,y0=back?213:251
   let dy=j*6,dx=j*5
   let a=[[x0-dx,y0+dy],[x0+33,y0+53+dy],[x0+61,y0+24+dy],[x0+95,y0+35+dy]]
   path('M'+a[0]+'C'+a.slice(1).join(' '),null,j===1?'#2c638d':ivory,j===1?5:3)
   for(let i=0;i<18;i++){
    let t=R(),[x,y]=curve(a,t),[xx,yy]=curve(a,t+.001)
    froth(x,y+R()*8,Math.atan2(yy-y,xx-x)/rad+R()*35-20,k*(.16+.42*R()))
   }
  }
  // Cast off spray on parabolic trajectories with a stable seed per droplet.
  for(let j=0;j<155;j++){
   let q=R(),v=.16+R()*.92,h=R()*26*k
   let x=X+k*(q-.39)*79+(10+q*25)*reach+fall*(q-.42)*27
   let y=Y+12+v*v*(drop-Y)*(.22+1.02*reach)-h*Math.sin(v*3.1)-h*.86
   dot(x,y,k*(.35+R()**3*1.7),foam,'#1a476579',.46)
  }
  c.restore()
 }
 function froth(x,y,angle,k){
  at(x,y,angle,()=>{
   c.scale(k,k)
   path('M-12 4Q-13 -4 -8 -4Q-8 -10 -2 -9C4 -14 11 -10 11 -6Q17 -6 18 1Q18 6 14 6Q16 0 10 0C13 4 10 10 6 9Q9 3 3 3Q5 8 0 9Q0 3 -6 5Q-9 6 -12 4',foam,navy,1.35)
   path('M-12 4Q-5 -2 -7 -5Q-3 -3 -4 -7Q0 -6 3 -8C6 -9 9 -6 9 -3Q7 -6 3 -4Q9 0 6 4Q4 0 1 2Q2 -1 -2 0Q-2 4 -12 4',sea)
   path('M-6 2Q0 -4 -4 -5M0 -3Q4 -6 6 -3M11 -4Q15 -3 16 1',null,'#174570',.85)
  })
 }
 breaker(true)
 // A smaller swell rides the face underneath the main barrel.
 breaker(false)
 // The two troughs overlap in front of the rocks.
 path('M37 230Q61 268 95 268T163 268Q133 271 93 287Q65 291 37 230','#10385f')
 for(let i=0;i<5;i++)path('M'+(38+i*4)+' 247Q76 '+(316-i*7)+' 163 268',null,[ivory,sea,'#1f5079',navy,ivory][i],i===3?4:1.35)
 for(let i=0;i<38;i++){
  let u=R(),x=49+u*103,y=248+21*(1-(1-u)**5)+R()*8
  froth(x,y,54*(1-u)**4-8+R()*27,.22+R()*.37)
 }
 for(let j=0;j<31;j++){
  let t=R()
  froth(122+51*t,299-21*t+R()*4,-20+R()*22,.27+R()*.26)
 }
 const wash=ramp(.64,.99)
 for(let j=0;j<56;j++){
  let t=R(),x=128+90*t,y=244+11*t+R()*6-14*wash*Math.sin(t*3)
  froth(x,y,14-25*wash+R()*15,(.24+R()*.31)*(.85+wash))
  let h=R()**2*36*wash
  dot(x+30*t*wash,y-h,.45+R()**3*2,foam,navy,.52)
 }
 for(let j=0;j<2;j++){
  let q=j?ramp(.85,1):ramp(.73,.98),x0=j?121:158,y0=j?264:246
  for(let i=0;i<72;i++){
   let t=R(),vx=(R()-.45)*(j?112:136),h=R()*(j?43:68)
   let x=x0+vx*t*q,y=y0+6*t-(4*t*(1-t)*h+4)*q
   if(i<15&&Math.abs(vx*t)<45)froth(x,y,-125+R()*90,q*(.4+.63*R())+.002)
   else dot(x,y,.03+q*(.38+R()**2*2),foam,navy,.48*q+.01)
  }
 }
 save(()=>{
  clip('M0 0H253V229L202 266L174 295L0 318Z')
  c.globalAlpha=.52;c.drawImage(deck[2].grain,0,0,256,256);c.drawImage(deck[2].grain,0,256,256,256)
 })
}
