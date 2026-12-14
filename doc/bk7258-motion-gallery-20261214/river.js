// 千里江山. The sky follows speed, the currents have an independent phase.
// All coordinates use the original 360 px dial and the shorelines in 14.webp.
function riverSun(p,rng){
 inside(179.55)
 const x=225+63*p,y=201-96*p,R=11+15*p
 const dawn=ease((p-.18)/.82),peak=ease((p-.6)/.4)
 // The long shafts disappear behind the mountains, leaving the peaks in ink.
 save(()=>{
  clip('M0 0H360V153L350 141L344 142L338 151L331 157L324 178L315 182L310 180L305 181L293 190L286 181L281 185L270 193L263 188L245 201L234 211L219 207L206 215L173 212L146 222L122 192L96 199L58 169L0 180Z')
  aura(x,y,47+96*dawn,'#ffab39',.23+.41*dawn)
  at(x,y,0,()=>{
   c.globalCompositeOperation='screen'
   // Broad bands of warm air, followed by narrow tapered rays of varying reach.
   for(let layer=0;layer<2;layer++){
    let count=layer?68:21
    for(let i=0;i<count;i++){
     let angle=360*(i+.64*rng())/count
     let len=layer?31+72*rng()**2:60+77*rng()
     let w=layer?.36+1.45*rng():1.8+rng()*5
     let L=R+len*(.19*dawn+.81*peak),glow=.26+.74*rng()
     if(L<=R)continue
     at(0,0,angle,()=>{
      c.globalAlpha=(layer?.42:.18)*glow*(.14*dawn+.86*peak)
      let g=gradient(R-3,0,L,0,'#fff3a6','#ffcb57','#ffa33c00')
      path('M'+(R-4)+' -1L'+(R+8)+' '+(-w)+'L'+L+' '+(-w*(layer?.15:2.7))+'L'+L+' '+(w*(layer?.15:2.7))+'L'+(R+4)+' '+w+'Z',g)
     })
    }
   }
   for(let i=0;i<12;i++)at(0,0,6+30*i,()=>{
    let L=R+peak*(i%3?44:95)
    c.globalAlpha=peak*(i%3?.52:.89)
    path('M'+(R-5)+' -3Q'+(R+9)+' -1 '+L+' 0Q'+(R+9)+' 1 '+(R-5)+' 3Z','#ffed9c')
   })
  })
 })
 aura(x,y,R*2.25,'#ffb130',.38+.54*peak)
 aura(x,y,R*1.53,'#fff397',.19+.68*peak)
 fade(peak,()=>{
  arc(x,y,R+4.3,'#fff7b5b0',.8)
  arc(x,y,R+8.3,'#ffcd7775',.5)
 })
 const sunFill=gradient(x,y-R,x,y+R,blend('#ffffcc','#fffffa',peak),blend('#ffcd65','#fffbc1',dawn),blend('#ee7941','#ffb733',dawn))
 dot(x,y,R,sunFill,'#fff3ad',1)
 fade(peak,()=>aura(x,y-3,R*1.25,'#fffff1',.96))
 // Wisps of gold leaf drift in front of the lower rim at sunrise.
 fade(.72-.57*peak,()=>{
  const q=seeded(604)
  for(let i=0;i<15;i++){
   let yy=y+R*(.25+q()*1.15),xx=x+q()*45-61,w=q()*60+18
   line(xx,yy,xx+w,yy,gradient(xx,yy,xx+w,yy,'#ffde8400','#fff4bb','#ffefad00'),.55+q())
  }
 })
 riverWater(p,s.waterPhase||0)
}
// Negative spaces cut the two hulls and sails out of the water mask.
const channel='M185 243L225 243L238 247L210 252L206 261L241 265L244 268L234 274L267 276L280 279L261 285L268 291L292 299L305 301L292 314L264 345L116 363L101 344L157 336L178 334L163 328L143 323L175 317L161 309L150 298L153 294L142 291L145 286L128 282L142 279L115 274L118 265L146 261L159 258L149 254L174 253Z'
const hulls='M161 261L165 261V252H171L172 261H176L174 265L163 265Z M209 293L216 293L217 282L223 280H225V292L233 291L229 298L213 298Z'
function riverWater(p,phase){
 save(()=>{
  c.clip(new Path2D(channel+hulls),'evenodd')
  const a=phase*tau,q=seeded(6229)
  const light=.09+.91*ease(p),cx=192+24*p
  // Perspective shortens far ripples. A second wave crossing the first
  // breaks the reflection into slivers instead of a stationary gold column.
  save(()=>{
   c.translate(cx,292);c.scale(.38,1)
   aura(0,0,87,'#ffb430',light*.32)
  })
  function sliver(x,y,l,h,col,alpha,bend){
   c.globalAlpha=alpha
   c.beginPath()
   c.moveTo(x-l,y)
   c.bezierCurveTo(x-l*.54,y+bend-h,x-l*.23,y-h,x,y-h*.46)
   c.quadraticCurveTo(x+l*.42,y+bend-h*.28,x+l,y+bend*.67)
   c.quadraticCurveTo(x+l*.31,y+h+bend*.65,x,y+h*.42)
   c.quadraticCurveTo(x-l*.65,y+h+bend,x-l,y)
   c.fillStyle=col;c.fill()
  }
  for(let i=0;i<330;i++){
   const z=q(),dist=.21+.79*z,off=tau*q()
   let x=109+182*q()+4*dist*Math.cos(2*a+off)
   let y=242+114*(.42*z+.58*z*z)+1.8*dist*Math.sin(3*a+off)
   let slope=Math.sin(y*.86-a*5+Math.cos(x*.086+a*2))+.6*Math.sin(x*.12-y*.49+a*3)
   let l=(3+q()*13)*dist*(1+.22*slope)
   let h=(.52+q()*.56)*dist
   let b=Math.sin(off+2*a)*dist*1.35
   sliver(x,y+h,l*1.1,h,'#063e43',.14+.12*p,b)
   sliver(x,y,l,h,'#a7f1d9',(.09+.15*p)*(1+.54*slope),b)
  }
  // Expanding bow waves spread out from the painted boats.
  for(let [x,y,k] of [[168,264,.63],[220,297,1]]){
   for(let i=0;i<4;i++){
    let t=(phase*3+i/4)%1
    c.globalAlpha=(.36+.48*p)*Math.sin(Math.PI*t)
    let w=k*(9+39*t),h=w*.17
    c.beginPath();c.ellipse(x,y+3*t,w,h,0,.12,Math.PI-.2)
    c.strokeStyle='#ffedaf';c.lineWidth=k*(1.2-.64*t);c.stroke()
    c.beginPath();c.ellipse(x,y+3*t+1,w,h,0,.32,2.83)
    c.strokeStyle='#064e49';c.lineWidth=.85*k;c.stroke()
   }
  }
  for(let i=0;i<190;i++){
   const z=q(),dist=.28+.72*z,off=tau*q(),side=q()-.5
   const x=cx-11*z+side*(19+74*z)+dist*5*Math.sin(3*a+off)
   const y=243+109*(.52*z+.48*z*z)+dist*2.4*Math.cos(off+3*a)
   const crest=.5+.5*Math.cos(4*a+y*.91+Math.sin(x*.18-a*2)+.48*Math.sin(3*a+off))
   const gleam=light*(.16+.84*crest**2)*(.96-.84*(side*2)**2)
   const l=(1.8+q()*10)*dist*(.6+.7*crest),h=dist*(.5+q()*1.2)
   const bend=dist*Math.sin(2*a+off)*1.1
   sliver(x,y,l*1.45,h*1.46,'#ffb331',gleam*.7,bend)
   sliver(x,y-.3,l,h,'#fff3a2',gleam,bend)
   if(i%9===0&&crest>.65){
    c.globalAlpha=1
    flare(x,y,dist*4.5,ease((crest-.65)/.35)*gleam,'#fffacf')
   }
  }
 })
}
