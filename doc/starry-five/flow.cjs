// Trace through the painted sky at 360 px. Resample by arc length so a tuft of
// paint doesn't speed up on a bend. Compile the same tracks for LVGL and Canvas.
const fs=require('node:fs'),path=require('node:path')
const colors=['123b86','2368ae','4f9bd3','81c6e0','bcdfdf','3984c8','174c94','75afe5']
const tracks=[
 // [brush spacing, pigment, guide points] from the cypress into the large roll
 [55,2,[[62,110],[85,100],[112,81],[143,66],[176,66],[202,79],[219,101],[220,122],[210,137],[193,141],[179,131],[170,113]]],
 [49,4,[[82,113],[110,92],[140,77],[166,74],[194,84],[209,103],[210,119],[204,130],[190,133],[181,124]]],
 [62,1,[[82,134],[105,116],[130,96],[156,86],[178,90],[191,99],[196,111],[194,123]]],
 [43,3,[[91,144],[112,125],[131,106],[149,98],[163,97],[174,104],[181,118],[188,124]]],
 // Inner sweep back out of the main curl and into the smaller one
 [58,3,[[161,108],[146,119],[143,138],[153,155],[175,167],[199,171],[224,164],[247,151],[267,143],[282,146],[294,158],[294,172]]],
 [50,1,[[168,104],[154,116],[153,134],[163,151],[184,160],[205,161],[227,152],[253,139],[272,135],[292,142],[303,154],[306,177]]],
 [59,2,[[106,166],[126,137],[136,140],[145,159],[159,171],[183,182],[209,183],[235,172],[256,159],[269,156]]],
 [47,0,[[127,173],[155,186],[185,193],[210,192],[239,180],[252,173]]],
 // Narrow bands below the clouds and in the clear sky
 [69,3,[[98,222],[125,215],[149,205],[185,201],[215,199],[236,193],[257,186]]],
 [58,2,[[122,230],[162,214],[203,208],[241,199],[266,202],[287,204],[310,196],[323,181]]],
 [44,1,[[102,60],[126,49],[155,43],[194,43],[223,53],[238,65]]],
 [54,2,[[262,75],[264,96],[270,115],[288,130],[309,137],[320,149]]]
]
// The lower paths follow the hill strata. Break at the church steeple.
const hills=[
 [43,1,[[130,269],[146,258],[164,252],[182,259],[198,254],[212,245]]],
 [37,0,[[146,269],[164,264],[182,268],[196,272],[211,265]]],
 [48,1,[[224,245],[244,236],[261,231],[279,235]]],
 [39,2,[[226,260],[245,253],[259,242],[274,240]]],
 [46,1,[[228,269],[249,270],[271,265],[294,251]]],
 [36,2,[[230,282],[246,276],[264,277],[281,271],[300,275]]],
 [35,1,[[168,274],[185,280],[201,278],[212,281]]]
]
// y range, left/right limits at ridge and eave, moonlight strength.
// Leave windows, gables and the narrow church tower in the original painting.
const roofs=[
 [280,294,161,166,145,181,19],[290,296,160,176,178,193,13],
 [299,307,161,172,157,168,24],[296,303,188,197,187,191,27],
 [290,304,201,203,210,214,25],[296,308,220,222,211,215,24],
 [299,305,231,241,235,246,19],[296,301,266,279,251,275,18],
 [311,316,280,291,273,289,24],[309,317,188,193,188,193,15],
 [306,315,206,209,206,209,18],[309,319,214,218,214,218,17],
 [322,329,197,213,194,226,25],[321,328,226,246,220,239,26],
 [334,352,245,264,237,251,25],[341,348,175,217,169,219,14],
 [330,335,197,216,195,217,18],[325,335,249,254,243,261,16]
]
function sample([stride,tone,points],ground=false){
 const curve=[],dist=[0],last=points.length-1
 for(let i=0;i<last;i++){
  for(let k=0;k<24;k++){
   const t=k/24,pt=[0,1].map(axis=>{
    const [a,b,c,d]=[-1,0,1,2].map(j=>points[Math.max(0,Math.min(i+j,last))][axis])
    return b+.5*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*b-3*c+d-a)))
   })
   const prev=curve.at(-1)
   if(prev)dist.push(dist.at(-1)+Math.hypot(pt[0]-prev[0],pt[1]-prev[1]))
   curve.push(pt)
  }
 }
 const pts=[]
 let n=1
 for(let s=0;s<dist.at(-1);s+=2){
  while(dist[n]<s)n++
  const [x,y]=curve[n-1],[u,v]=curve[n],len=dist[n]-dist[n-1],m=(s-dist[n-1])/len
  const X=x+(u-x)*m,Y=y+(v-y)*m
  // Fade before the painted dial, scale numbers, unit and moon.
  const fade=ground?Math.min(1,s/9,(dist.at(-1)-s)/9,
   (Math.abs(X-219)-6)/7,(Math.hypot(X-292,Y-245)-13)/8):Math.min(1,s/12,(dist.at(-1)-s)/14,
   (142-Math.hypot(X-180,Y-180))/9,(Math.hypot(X-237,Y-93)-39)/10,
   (Math.hypot(X-180,Y-51)-13)/7,(Math.hypot(X-291,Y-115)-15)/8,
   (Math.hypot(X-69,Y-115)-12)/8,Math.max((Math.abs(X-180)-33)/6,(215-Y)/7))
  pts.push([Math.round(8*X),Math.round(8*Y),Math.round(32*(y-v)/len),Math.round(32*(u-x)/len),Math.max(0,Math.round(32*fade))])
 }
 return {stride,tone,pts,ground}
}
const paths=[...tracks.map(t=>sample(t)),...hills.map(t=>sample(t,true))]
const data=paths.flatMap(p=>p.pts)
let start=0
const rows=paths.map(({stride,tone,pts,ground})=>{
 const row=[start,pts.length,stride,tone,+ground];start+=pts.length;return row
})
const table=arr=>arr.map(r=>'{'+r.join(',')+'}').join(',\n')
// Vertical strips in the original 360 px painting. The upper and lower
// contours follow the ridge, cypress, plaster and window recesses.
const strips=[]
function trace(kind,points){
 for(let i=1;i<points.length;i++){
  const [x0,a,b]=points[i-1],[x1,c,d]=points[i]
  for(let x=x0;x<x1;x++){
   const t=(x-x0)/(x1-x0)
   strips.push([x,Math.round(a+t*(c-a)),Math.round(b+t*(d-b)),kind])
  }
 }
}
trace(0,[[129,265,278],[146,254,286],[163,246,281],[183,258,286],[194,254,284],[214,242,278]])
trace(0,[[19,263,267],[29,260,282],[43,255,289],[55,254,278]])
trace(1,[[45,194,230],[52,150,230],[59,136,229],[70,174,227],[78,210,226]])
trace(1,[[60,260,281],[78,255,313],[94,243,331],[107,262,337],[121,274,348],[136,305,350],[160,345,354]])
// Plaster, chapel and the lower row of houses. Leave the steeple alone.
trace(2,[[140,298,308],[159,296,311],[171,296,310],[185,299,316],[200,297,316],[213,306,318],[220,290,320],[233,300,318],[245,309,315]])
trace(2,[[258,304,315],[275,302,318],[291,302,313],[304,297,306]])
trace(2,[[158,338,350],[185,338,358],[217,337,353],[222,332,350],[240,331,346],[264,335,339]])
// The ivory and ochre marks are the window panes, not added light sprites.
const panes=[[181,311,5,6,0],[273,311,5,6,94],[296,299,5,4,127],[228,336,4,6,159],[237,337,5,6,180]]
// A 4 px lattice covers the sky between brush tracks. Store two
// quadrature offsets in 1/32 px units so the target only animates knots.
const wind=[]
// The dual renderer protects individual dial strokes in rim.py.
const rimPass=process.argv.includes("--rim-field")
const limit=v=>Math.min(1,Math.max(0,v))
function contour(x,pts){
 for(let i=1;i<pts.length;i++){
  const [a,b]=pts[i-1],[c,d]=pts[i]
  if(x<=c)return b+(d-b)*(x-a)/(c-a)
 }
 return pts.at(-1)[1]
}
const horizon=[[0,263],[30,249],[90,253],[124,262],[162,245],[184,257],[215,241],[264,224],[282,227],[320,218],[360,207]]
const tree=[[22,47,49],[80,39,55],[120,35,62],[185,31,72],[212,27,79],[235,27,98],[264,22,130]]
const right=tree.map(([y,l,r])=>[y,r])
const guides=paths.filter(p=>!p.ground).flatMap(p=>p.pts)
for(let y=0;y<=264;y+=4)for(let x=0;x<=360;x+=4){
 const radius=Math.hypot(x-180,y-180)
 let dist=Math.min(rimPass?190:x,rimPass?190:359-x,rimPass?190:y,contour(x,horizon)-y,rimPass?190:180-radius,
  rimPass?190:Math.max(143-radius,radius-171))
 if(y>=20)dist=Math.min(dist,Math.max(contour(y,tree)-x,x-contour(y,right)))
 for(const [cx,cy,w,h] of [[69,115,13,10],[180,51,13,10],[291,115,16,10],
 [180,230,28,12],[218,240,6,20],[66,242,9,11],[293,243,16,10]]){
  dist=Math.min(dist,Math.max(Math.abs(x-cx)-w,Math.abs(y-cy)-h))
 }
 const fade=limit((dist-3)/8)
 if(!fade){wind.push([0,0,0,0]);continue}
 let dx=0,dy=0
 for(const [px,py,nx,ny] of guides){
  const r2=(x-px/8)**2+(y-py/8)**2
  if(r2<1600){const weight=1/(36+r2)**2;dx+=ny*weight;dy-=nx*weight}
 }
 let angle=dx||dy?Math.atan2(dy,dx):.36*Math.sin(.047*x+.028*y)
 const phi=.049*x+.032*y+1.2*Math.sin(.034*y-.023*x)
 const amp=fade*(2.35+.65*Math.cos(.044*x+.023*y))
 const u=amp*Math.cos(angle),v=amp*Math.sin(angle),a=Math.cos(phi),b=Math.sin(phi)
 wind.push([u*a-.42*v*b,v*a+.42*u*b,u*b+.42*v*a,v*b-.42*u*a].map(z=>Math.round(32*z)))
}
const header=`/* Auto-generated by doc/starry-five/flow.cjs. XY in eighths of a pixel. */
static const struct wind_knot {int8_t ax,ay,bx,by;} wind_grid[]={
${table(wind)}
};
static const pixel sky_blues[]={${colors.map(s=>'RGB(0x'+s+')').join(',')}};
static const struct sky_path {uint16_t start,count;uint8_t stride,tone,ground;} sky_paths[]={
${table(rows)}
};
static const struct roof_plane {uint16_t top,bottom,x0,x1,x2,x3,light;} roofs[]={
${table(roofs)}
};
static const struct light_strip {uint16_t x,top,bottom,kind;} light_strips[]={
${table(strips)}
};
static const struct window_pane {uint16_t x,y,rx,ry,delay;} panes[]={
${table(panes)}
};
static const struct sky_knot {uint16_t x,y;int8_t nx,ny;uint8_t fade;} sky_knots[]={
${table(data)}
};
`
if(rimPass)process.stdout.write(JSON.stringify(wind))
else fs.writeFileSync(path.join(__dirname,'../../code/projects/wb5e_lvgl/ap/themes/001-starry-night/generated/flow.inc'),header)
module.exports={colors,paths,roofs,strips,panes,wind}
