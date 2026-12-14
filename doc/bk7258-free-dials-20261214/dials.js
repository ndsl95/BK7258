// Speed centre, height, optical width, angle, vehicle signals, two readings.
// Gauge descriptors are circular or follow a path in picture coordinates.
const classic=(r=160)=>['dial',180,180,r,151,389]
const arcDial=(x,y,r,a,b)=>['arc',x,y,r,a,b]
const trail=(...pts)=>['line',...pts]
const layouts={
 1:[180,173,78,176,0,180,108,124,265,236,265,classic(161)],
 2:[232,148,69,144,0,223,88,118,246,227,263,arcDial(180,180,151,160,286)],
 3:[180,163,78,182,0,180,101,124,261,236,261,classic(150)],
 4:[129,135,66,151,0,206,65,252,125,252,158,trail(62,221,295,221)],
 5:[181,154,84,180,0,183,89,116,250,230,268,arcDial(180,180,150,164,374)],
 6:[124,159,85,166,0,126,86,269,148,269,189,trail(67,245,294,245)],
 7:[180,178,81,176,0,180,104,124,266,236,266,classic(164)],
 8:[149,155,73,147,0,153,90,274,148,274,186,trail(91,248,251,248)],
 9:[180,166,73,165,0,180,106,126,259,234,259,classic(146)],
10:[180,165,79,178,0,179,101,124,258,236,258,classic(163)],
11:[132,198,77,158,-7,207,74,269,142,269,177,trail(59,128,284,97)],
12:[222,151,74,158,0,221,88,99,224,212,265,arcDial(219,150,105,154,396)],
13:[180,175,71,154,0,180,116,129,257,231,257,classic(140)],
14:[182,89,83,189,0,181,177,122,241,232,241,arcDial(180,180,162,144,212)],
15:[231,142,83,166,0,215,77,114,225,114,260,arcDial(180,180,151,129,258)],
16:[169,154,86,185,-9,174,84,120,247,230,262,arcDial(180,180,162,145,388)],
17:[180,162,75,172,0,180,101,125,263,235,263,classic(159)],
18:[180,206,83,186,0,181,143,125,97,236,97,arcDial(180,180,161,204,336)],
19:[211,145,73,158,0,207,88,104,241,215,266,arcDial(207,142,108,155,394)],
20:[182,148,72,148,0,182,91,126,264,234,264,['petals',180,151,102,-206,26]],
21:[229,122,69,148,-5,216,65,115,258,223,271,trail(49,229,309,206)],
22:[130,162,75,152,0,261,123,264,170,264,201,['tiles',69,82,201,82]],
23:[180,167,69,149,0,181,111,127,252,233,252,arcDial(180,170,105,147,393)],
24:[225,135,74,156,0,123,68,92,214,199,264,arcDial(224,139,101,245,427)],
25:[141,154,74,151,-9,171,62,264,178,255,216,trail(74,251,273,274)],
26:[229,129,71,161,4,214,64,114,264,229,278,['wave',44,212,316,212]],
27:[225,146,73,150,-7,218,87,148,238,247,270,arcDial(218,142,105,201,372)],
28:[139,145,63,133,0,147,251,275,125,275,163,arcDial(137,147,82,138,390)],
29:[180,156,78,177,0,180,91,123,244,236,244,arcDial(180,180,161,202,338)],
30:[179,211,83,179,0,179,144,124,70,237,70,['bridge',56,211,304,211]],
31:[112,158,64,139,0,115,102,262,144,262,181,trail(195,276,195,55)],
33:[243,132,66,139,0,224,77,130,241,239,263,arcDial(180,180,154,129,259)],
34:[236,149,78,160,0,218,78,109,220,109,253,arcDial(180,180,162,-57,49)],
35:[139,240,62,132,-8,199,50,265,215,254,248,trail(42,204,308,142)],
36:[153,166,77,162,0,154,99,115,266,226,245,arcDial(180,180,148,141,239)],
37:[128,122,67,150,-9,144,63,247,217,206,255,trail(55,257,297,106)],
38:[180,156,75,150,0,180,62,127,259,234,259,trail(108,96,252,96)],
39:[139,128,69,147,0,245,70,238,217,238,251,arcDial(140,133,101,134,294)],
41:[130,125,76,154,0,150,61,136,266,244,222,trail(45,258,307,143)],
42:[180,158,65,140,0,180,109,114,253,246,253,arcDial(180,158,98,154,386)]
}
function speedScale(){
 const [form,x,y,r,a,b]=layouts[n][11]
 let v=Math.max(0,Math.min(160,s.speed??0)),p=v/160,fg=light?'#172333':'#fff5d8'
 const red='#ef3925',color=has(2,14,15,29,37,41)?hot:accent
 const trim=(f,w=1.5)=>{c.strokeStyle=outline(f);c.lineWidth=w}
 if(['line','wave','tiles','bridge'].includes(form)){
  if(form==='bridge'){
   for(let i=0;i<=40;i++){
    let angle=180+180*i/40
    at(x+124+124*Math.cos(angle*rad),y+2+116*Math.sin(angle*rad),angle+90,()=>{
     let col=i/40<=p&&p>0?(i===Math.floor(40*p)?'#ff3212':color):'#f1ddaf'
     path('M-3 -6h6v12h-6Z',col,'#452411',1.4);if(p>0&&i===Math.floor(40*p))path('M0 9L-5 16H5Z',red,'#fff9da',1.5)
    })
   }
   return
  }
  let count=form==='tiles'?8:has(4,6,8,25)?20:40
  let angle=Math.atan2(a-y,r-x)/rad+90
  for(let j=0;j<(form==='tiles'?2:1);j++)for(let i=0;i<count;i++){
   let k=(i+.5)/count,z=i+j*count,head=Math.ceil(p*count*(form==='tiles'?2:1))-1
   let X=x+(r-x)*k,Y=y+(a-y)*k+(form==='wave'?Math.sin(k*Math.PI*3)*11:0)+j*15
   at(X,Y,angle-90,()=>{
    let active=z<=head,col=z===head?red:active?hot:light?'#eee4ce':'#637487'
    if(form==='tiles'){path('M-7 -6h14v12h-14Z',col,'#211507',2);return}
    if(has(4,6,8,25,38)){
     let w=has(38)?4:8,H=z===head?20:i%5===0?15:10
     let shape='M'+(-w/2)+' '+(-H/2)+'h'+w+'v'+H+'h-'+w+'Z'
     path(shape,col,outline(col),1.6)
    }else{
     let h=z===head?10:i%5===0?8:5
     line(0,-h,0,h,outline(col),6);line(0,-h,0,h,col,z===head?5:3.4)
    }
   })
  }
  return
 }
 const large=form==='dial',start=a,end=b
 let classicInk=has(2,5,16,20,28,33,34,36,42)?'#16223a':'#fff2d5'
 if(large){
  arc(x,y,r+5,outline(classicInk),2,start,end)
  arc(x,y,r+5,hot,1.2,start,end)
  if(p>0)arc(x,y,r-1,hot,4,start,start+p*(end-start))
 }
 if(has(19,23,24,28,39,42,12))arc(x,y,r+4,classicInk,1.35,start,end)
 let count=large?80:has(20,23,42,24)?32:has(2,5,14,15,19,29,33,34,36,39)?24:48
 for(let i=0;i<=count;i++){
  let deg=start+(end-start)*i/count,active=i/count<=p&&p>0
  let col=active?hot:large?classicInk:light?'#f1e5cf':'#9da3aa'
  let major=i%(large?10:6)===0
  at(x+r*Math.cos(deg*rad),y+r*Math.sin(deg*rad),deg+90,()=>{
   if(large){
    let L=major?14:i%5?5:9
    if(art)line(0,0,0,L,outline(col),3.5)
    line(0,0,0,L,col,major?2.6:1.2)
   }else if(form==='petals'){
    path('M0 10Q-15 -4 0 -24Q15 -4 0 10Z',active?'#cf5216':'#ffe066','#693315',1.3)
   }else if(has(12,24,27,28,42)){
    let width=has(28,27)?2:5
    line(0,-4,0,major?8:4,outline(col),width+2);line(0,-4,0,major?8:4,col,width)
   }else mark(t[6],col,outline(col),active?.92:.67)
  })
 }
 if(large){
  let rr=r-32
  for(let i=0;i<=8;i++){
   let deg=(start+(end-start)*i/8)*rad
   text(String(i*20),x+rr*Math.cos(deg),y+rr*Math.sin(deg),14,classicInk,700,28,art?2.7:0)
  }
 }
 if(p>0){
  let deg=start+p*(end-start)
  at(x+r*Math.cos(deg*rad),y+r*Math.sin(deg*rad),deg+90,()=>{
   path(large?'M-4 -6H4L0 22Z':'M-5 -8H5L0 10Z',red,'#fff4d9',1.4)
  })
 }
}
function home(){
 const [x,y,h,w,angle,sx,sy,bx,by,ix,iy]=layouts[n]
 ground()

 if(has(28)){path('M36 52H305V272H36ZM232 52V272M36 234H305',null,'#542c16',1.4)}
 if(n===8){box(61,0,4,235,ink);box(221,0,5,232,ink);box(63,229,297,5,ink)}
 if(n===22){path('M48 103V229H212V103',null,'#302018',3)}
 if(n===25){at(144,154,-9,()=>path('M-82 -62H76V20M52 70H-82V-62',null,'#fff4dc',3))}
 if(n===39){arc(231,233,62,'#f8e1ae',1.8)}
 if(n===24){arc(92,214,50,'#ffbd61',1.7);arc(199,264,44,'#dac9ff',1.5)}
 if(n===19){arc(104,241,41,'#aef6df',1.5)}
 if(n===42){for(let x of [114,246])arc(x,253,42,'#ffecb8',1.8)}
 speedScale()
 let f=has(2,4,5,8,16,18,20,22,23,25,28,30,33,34,35,36,38,39,42)?'#101d2b':'#fff9e6'
 let unit=has(2,5,8,18,20,25,28,30,33,34,36,38,39,42,16)?'#111d2a':'#fffae8'
 let digits=String(s.speed??'--').length,cap=digits===3?Math.min(h,w/2.21):h
 save(()=>{
  c.translate(x,y);c.rotate(angle*rad);c.translate(-180,-180)
  c.translate(180,180);c.scale(Math.min(1,w/(cap*(digits===3?2.49:2.01))),1);c.translate(-180,-180)
  numeral(s.speed,180,180,cap)
 })
 text('km/h',(has(37)?103:x-Math.sin(angle*rad)*(h/2+15)),y+h/2+15+(has(37)?9:0),18,unit,700,69,3)
 signals(sx,sy,f)
 let v=s.soc?fmt(s.percent,0)+' %':fmt(s.voltage)+' V',i=fmt(s.current)+' A'
 let limit=has(6,8,11,22,25,28,31,35)?86:has(19,24,42)?91:104
 text(v,bx,by,23,f,800,limit,3.4)
 text(i,ix,iy,23,f,800,limit,3.4)
 if(s.alert)text('⚠ 电机过温',184,308,15,'#b41015',900,75,4)
 for(let k=0;k<2;k++){device(117+k*126,310,k,k?s.ant:s.fd);hit.push([93+k*128,287,48,46,k?2:3])}
}
