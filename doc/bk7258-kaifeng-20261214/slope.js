// Coordinates follow the gullies in the woodblock, relative to the summit.
const gullies=[
 [[-4,1],[-15,12],[-18,18],[-26,23],[-29,29],[-40,37],[-48,46],[-54,48],[-61,54],[-74,61],[-83,71],[-91,74],[-108,88]],
 [[-2,1],[-7,11],[-13,17],[-14,25],[-23,38],[-22,43],[-29,53],[-37,61],[-43,74],[-54,80],[-57,87],[-69,94]],
 [[1,0],[2,10],[-2,20],[1,27],[-4,37],[-3,48],[-9,55],[-8,62],[-14,74],[-16,89],[-23,98]],
 [[4,0],[10,9],[12,17],[18,26],[17,35],[22,40],[26,54],[33,62],[35,69],[42,75],[46,88],[58,98]],
 [[5,0],[16,8],[22,17],[29,21],[32,30],[45,39],[51,49],[62,57],[64,62],[73,67],[83,78]],
 [[8,0],[22,9],[30,17],[38,20],[47,29],[55,32],[61,41],[74,46],[84,54],[93,57]]
];
const channels=gullies.map((pts,i)=>{
 let points=[];
 for(let k=1;k<pts.length;k++){
  const [x0,y0]=pts[k-1],[x1,y1]=pts[k],n=Math.ceil(Math.hypot(x1-x0,y1-y0)/2.5);
  for(let j=0;j<n;j++){
   const u=j/n,z=rand(i*171+k*24+j);
   points.push([x0+(x1-x0)*u+(j?z*1.8-.9:0),y0+(y1-y0)*u,z])
  }
 }
 points.push([...pts.at(-1),.3]);
 return points
});
function recent(level,trail){
 if(!trail?.length)return ()=>level;
 const now=trail.at(-1)[0];
 return age=>{
  const at=now-age;
  if(at<=trail[0][0])return trail[0][1];
  if(at>=now)return level;
  let lo=0,hi=trail.length-1;
  while(hi>lo+1){const k=(lo+hi)>>1;if(at<trail[k][0])hi=k;else lo=k}
  const [a,x]=trail[lo],[b,y]=trail[hi];
  return x+(y-x)*(at-a)/(b-a)
 }
}
function fractureLight(t,L,past){
 const hot=smooth((L-.12)/.39),front=clamp((L-.2)/.69);
 if(hot>0){
  c.save();c.globalAlpha=hot*.68;
  haze(5,80-65*front,71-23*front,35,[[0,'#ff5a009e'],[.58,'#ff360058'],[1,'#ff240000']]);c.restore()
 }
 for(let i=0;i<channels.length;i++){
  const pts=channels[i],n=pts.length-1;
  const delay=[1.85,1.18,1.66,1.45,1.9,1.1][i];
  const branch=[.72,1,.75,1,.68,.53][i];
  const offset=[.17,0,.07,.02,.13,.25][i];
  for(let j=n;j>0;j--){
   const u=j/n,[x,y,z]=pts[j],[x0,y0]=pts[j-1];
   const travel=front+u-1-offset*(1-front);
   const wave=(.5+.5*Math.cos(t*5+u*13+i*4))**2;
   const light=hot*smooth((travel+.19)/.22)*smooth((1.08-u)/.25)*(.32+.45*wave+.23*z)*branch;
   // Sample the emission time at this point along the downhill path.
   const fuel=past(.08+delay*Math.sqrt(u));
   const flow=smooth((fuel-1-.19*u-.03*(i%3))/.14)*smooth((1.05-u)/.18);
   const strength=Math.max(light,flow);
   if(strength<.006)continue;
   const w=1+branch*(1.5+.75*z)*(1-.54*u)+flow*1.2;
   c.globalAlpha=strength*.27;line(x0,y0,x,y,'#ee3104',w*2.2);
   c.globalAlpha=strength;line(x0,y0,x,y,'#ff7610',w*1.28);
   c.globalAlpha=strength*(.82+.18*Math.cos(14*u-t*4+i));
   line(x0,y0,x,y,flow>.37?'#fff79d':'#ffdb55',w*.6);
   if(j%4===0&&z>.35){
    c.globalAlpha=strength*.7;let d=z>.68?1:-1;
    path('M'+x+' '+y+'l'+(d*4)+' 3 '+(d*1.2)+' 4 '+(d*5)+' 4',null,'#ff9e25',.95)
   }
   if(j%4===0){
    c.globalAlpha=strength*.48;
    haze(x,y,8,8,[[0,'#ffac149c'],[1,'#ff3f0000']])
   }
  }
 }
 c.globalAlpha=1
}
function risingSmoke(t,past){
 // Plumes expand with age, following the breeze after the vent cools.
 const puffs=[];
 for(let i=0;i<32;i++){
  const life=2.55+.55*rand(i+891),age=(t+life*i/32)%life,force=past(age);
  const density=smooth((force-.77)/.48);
  if(density<.01)continue;
  const u=age/life,flux=smooth((force-.85)/.45);
  const x=u*(-u*23+Math.sin(i*5.4)*16)+Math.sin(age*3)*3;
  const y=-age*(17+16*flux)*(1-.18*u);
  const r=(4+u*24)*(.68+.46*rand(240+i))*(.74+.26*flux);
  puffs.push({x,y,r,u,age,i,density,flux})
 }
 puffs.sort((a,b)=>b.u-a.u);
 for(const {x,y,r,u,age,i,density,flux} of puffs){
  const alpha=density*smooth((1-u)/.42)*smooth(age/.38);
  if(alpha<.006)continue;
  at(x,y,()=>{
   c.globalAlpha=alpha*.77;
   const q=grad(-16,16,[0,flux<.3?'#c2b89d':'#797581'],[.43,'#34364b'],[.85,'#74382f'],[1,'#d15320']);
   path('M-12 8C-22 5 -18 -8 -11 -8C-10 -18 5 -18 8 -10C16 -11 22 2 14 6Q12 14 2 12Q-7 17 -12 8Z',q,'#252d40',.8);
   path('M-15 0Q-14 -9 -7 -7C-7 -13 2 -15 6 -10C-2 -12 -4 -7 -5 -3Q-11 -7 -15 0','#b4a39284');
   path('M-10 7Q-9 0 1 2Q-3 3 -4 6Q2 4 10 9L-1 11Z','#f874366c')
  },.28*Math.sin(i*.5+age*1.4),r/16)
 }
 c.globalAlpha=1
}
function spray(t,past){
 // Continuous launch stream. Each trajectory uses the pressure at its own birth.
 const sparks=[];
 for(let i=0;i<236;i++){
  const fine=i<130,life=fine?1.63:1.16;
  const age=(t+((i*.61803399)%1)*life)%life;
  const load=past(age),force=smooth((load-.97)/.38),first=smooth((load-.88)/.18);
  if(first<.01)continue;
  const gain=.09*first+.91*force;
  const phase=t-age;
  const v=(.87+.11*Math.sin(phase*6)+.073*Math.sin(phase*14))*(fine?110+108*rand(i+43):94+75*rand(i+43))*Math.sqrt(gain);
  const vx=(rand(i+621)-.5)*(fine?156:82)*Math.sqrt(gain);
  const gravity=360;
  const x0=(rand(i+671)-.5)*(fine?10:12);
  const y=age*(.5*gravity*age-v),x=x0+age*vx;
  const duration=2*v/gravity;
  if(age>=duration||y>0)continue;
  const a=age/duration;
  const alpha=first*smooth((1-a)/.23)*smooth(age/.033)*smooth((x+37)/12)*smooth((53-x)/14);
  const r=(fine?.58+1.08*rand(i+31):1.1+1.85*rand(i+31))*(1-.5*a);
  const tail=Math.min(age,(fine?.031:.115)*(.46+.54*rand(i+15)));
  const y0=(age-tail)*(.5*gravity*(age-tail)-v);
  c.globalAlpha=alpha*.33;
  line(x,y,x-vx*tail,y0,'#ff3100',r*3.4);
  c.globalAlpha=alpha;line(x,y,x-vx*tail,y0,'#ff730a',r*1.9);
  sparks.push({x,y,vx,tail,y0,a,r,alpha})
 }
 c.save();c.globalCompositeOperation='lighter';
 for(const {x,y,vx,tail,y0,a,r,alpha} of sparks){
  c.globalAlpha=alpha*(a>.5?.49:.83);
  line(x,y,x-vx*tail*.7,y*.3+y0*.7,a<.5?'#ffbd54':'#ffb644',r*1.08)
 }
 c.restore();c.globalAlpha=1
}
function volcano(t,L,trail){
 const past=recent(L,trail);
 const heat=smooth((L-.64)/.34),blast=smooth((L-.95)/.4);
 const pulse=.9+.065*Math.sin(t*5)+.04*Math.cos(t*11);
 fractureLight(t,L,past);
 risingSmoke(t,past);
 if(heat>.001){
  c.globalAlpha=heat*pulse;
  haze(0,-3-11*blast,24+26*blast,13+40*blast,[[0,'#ffcf32'],[.27,'#ff7419b9'],[.6,'#fa35024e'],[1,'#f43b0000']]);
  c.globalAlpha=heat;
  path('M-12 0 Q-8 -3 -2 -1 L6 -2 11 0 Q2 6 -12 0Z','#ff5410');
  path('M-8 0 Q0 -2 8 0 Q0 3 -8 0Z','#fffaaa')
 }
 spray(t,past);
 c.globalAlpha=1
}
