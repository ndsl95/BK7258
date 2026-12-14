// Each 40 km/h is a quarter turn. A configurable light level must never
// advance or hold back the head of the speed scale.
const zodiacStart=90,zodiacRadius=106
// Keep the electrical readings within the lower arc.
layouts[23].splice(7,5,142,241,218,241,arcDial(180,180,zodiacRadius,zodiacStart,zodiacStart+360))
function zodiacAngle(speed){return zodiacStart+360*track(speed,160)}
function zodiacPoint(degrees,r){
 const a=degrees*rad
 return [180+r*Math.cos(a),180+r*Math.sin(a)]
}
function zodiacLight(brightness){
 const head=zodiacAngle(s.speed)
 if(head<=zodiacStart)return
 const glow=.34+.66*brightness
 for(let i=0;i<12;i++){
  const a=zodiacStart+30*i,[x,y]=zodiacPoint(a,135)
  const revealed=ease((head-a+5)/10)*ease((head-zodiacStart)/6)
  fade(revealed*glow,()=>{
   aura(x,y,36,'#ffdc68',.65)
   arc(x,y,31,'#815119',3)
   arc(x,y,31,'#fff2a4',1.8)
   flare(x,y-24,9,1)
  })
 }
 arc(180,180,zodiacRadius,'#663c16',4,zodiacStart,head)
 arc(180,180,zodiacRadius,'#fff49b',2.6,zodiacStart,head)
 const [x,y]=zodiacPoint(head,zodiacRadius)
 aura(x,y,16,'#fff2a0',glow)
 flare(x,y,10,1)
}
function zodiacScale(){
 const head=zodiacAngle(s.speed)
 for(let i=0;i<40;i++){
  const angle=zodiacStart+i*9
  const active=head>zodiacStart&&angle<=head
  const [x,y]=zodiacPoint(angle,zodiacRadius)
  at(x,y,angle+90,()=>mark('星宫',active?'#fff482':'#a6acb4','#39231c',active?.80:.64))
 }
 if(s.speed!=null){
  const [x,y]=zodiacPoint(head,zodiacRadius)
  at(x,y,head+90,()=>{
   const shape='M-5 7L0 -11L5 7Z'
   path(shape,'#ee301d','#522815',3.1)
   path(shape,'#ee301d','#fff5c8',1.35)
  })
 }
}
