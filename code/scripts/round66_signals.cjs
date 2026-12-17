// Build only the current theme's instrument symbols into its AP image.
// Coordinates are authored at the 360 px dial's native scale.
const fs=require('node:fs'),path=require('node:path'),sharp=require('sharp'),assert=require('node:assert/strict')
const base=path.resolve(__dirname,'../../doc/round66/assets')
const retained=new Set([47,72,79,85])
// id, design, arrowhead, lens, controller outline, battery, badge, ink, trim, highlight
const styles=`
43 林叶与面纹 leaf dew leaf vine round 103733 93efaa fff5c1
44 雷电与球环 bolt speed orb step oct 202338 ffde3c fff4c8
45 黄铜与音符 note round record staff circle 451e1d ffbe56 fff4cf
46 山道双线 racing speed wing slash oct 08172f 76caff ffffff
48 船舵与绳结 knot sail wheel rope circle 12345b ffc058 fff5ce
49 灯笼与窗棂 tassel round lantern lattice oct 722322 ffa648 fff4b6
50 火纹与旋涡 flame sharp spiral slash diamond 562417 ff8a38 fff5bd
51 炼成阵 star hex sigil jewel diamond 511e21 ffbd55 fff8c8
52 墨焰与月牙 blade sharp crescent blade shield 151f3a 88dfff f7fdff
53 黑羽与苹果 feather slim apple quill diamond 2c1727 ff6678 fff3e0
54 螺旋与钻尖 triple hex drill step oct 103a39 5cffa3 ffde55
55 城墙与羽翼 wing shield tower brick shield 3b2c26 f88b74 fff2ca
56 双彗星 comet dew comet split star 342357 ffaff2 9bf4ff
57 水纹与格纹 wave wave crest check oct 073d50 4ae7ba f4fff4
58 紫电与星轨 flare round orbit split diamond 291244 cd91ff bfeaff
59 星章与花生 heart soft star bow star 28403e ffb0bb fff1a8
60 苍月与花枝 petal dew clover vine flower 183e46 9af7e2 fce9a5
61 蓝红三色 fin sport rotor stripe oct 061e37 31adff ff545f
62 铝环与红线 rail slim rings rail circle 121927 f3f8ff ff455c
63 银翼与青光 blade split turbine blade circle 06262e 41ebcf f5ffff
64 英伦双翼 wing classic wings rail diamond 07332d f5d890 fff7da
65 金盾与菱格 kite shield shield jewel shield 291e16 ffa439 ffe6a8
66 六边形与折角 triple hex honey hex oct 17181a ffe036 fff9bf
67 红翼与尾迹 feather sport wings stripe shield 28121c ff424b fff7ee
68 蓝焰与三叉 fork split tuning slash oct 07194b 39a6ff b3f9ff
69 蓝银折带 flash speed ribbon split diamond 082858 62bcff fffef9
70 绿刃与分段 racing sharp claw blade oct 101d15 8df432 e8ffbf
71 双侧青光 rail split twin rail oct 042735 20f7e1 e4fcff
73 罗盘与指北 north classic compass jewel diamond 492513 ffbb47 fff2c8
74 橙紫渐变 fin cut facets split diamond 251437 ff9540 c19aff
75 赛车斜杠 racing sport rotor stripe shield 041937 66c6ff ff474f
76 红盾与切面 dart shield shield blade shield 710921 ff4258 fff7ed
77 方格旗与弧顶 flag round racer check oct 25143d c393ff ff425c
78 橙色折刃 blade cut offset slash oct 241b16 ff8721 fff4da
80 蓝玫瑰与露滴 dew dew rose vine flower 0a2656 4ca3ff b0faff
81 蝶翼与花粉 butterfly soft butterfly vine flower 482168 d599ff ffe3ff
82 莲瓣与倒影 wave wave lotus ripple round 123d43 79dec2 fff0bd
83 向日葵与晨光 sun round sun seed flower 64301c ffc330 fffac6
84 种子与风絮 seed slim seed quill circle 073956 7bddff ffffff
86 心钻与银光 heart hex heart jewel diamond 203d6a a8dbff ffffff
87 银杏与玉环 fan classic ginkgo rail circle 063a2e ffd579 b9ffdf
88 珍珠与贝壳 pearl dew shell pearl circle 563755 f1b4de fffbf0
89 山茶与金蕊 petal classic rose jewel flower 26201d f3b84c fff0ba
90 丝带与蝴蝶结 bow soft bow bow diamond 034655 5de7da ffffff
91 小熊与松饼 paw soft bear paw round 653923 f6b16a fff1c4
92 橘猫与线球 paw round cat yarn circle 22413b ffa661 fff1ce
93 草莓与糖霜 heart soft berry seed flower 821e41 ff7891 fff3c0
94 蜜桃与气泡 dew soft peach pearl round 913943 ff9d94 fff3d5
95 兔耳与雏菊 petal soft bunny paw flower 275349 ffa2b2 fff6d7
96 云朵与彩虹 pearl round cloud split star 25416d 9bdfff ffc1d5
97 飘带与飞天 tassel wave cloud lattice diamond 713518 f7c462 93edd8
98 金凤与翎羽 feather classic phoenix jewel flower 6b1519 ffd052 fff0ac
99 青花与瓷纹 fan wave porcelain lattice flower 163575 83bafa fffbdf
100 月桂与玉兔 crescent dew crescent vine star 112945 ffc94d fff5cc
101 伞骨与细雨 dew sail umbrella ripple oct 6b2d48 ff9fae ffeccf
102 金鱼与涟漪 wave dew fish ripple circle 753720 ff8850 b6ffe4
103 霓虹赛道 flag cut racer slash oct 29162c ff3f9b ffd9f9
104 机械涡轮 fork hex turbine hex diamond 22103e c977ff 9fefff
105 火焰玫瑰 flame sharp flame blade flower 42131d ff6136 ffe195
106 冰晶与王冠 star hex frost jewel diamond 0b2854 90e2ff f9ffff
107 银河与星芒 comet soft star split star 382059 e2a5ff aff6ff
108 黑猫与弦月 crescent slim cat pearl circle 281435 fcd475 e098ff
`.trim().split('\n').map(s=>s.split(' '))
const S=(d,c,w=1.7,f='none')=>'<path d="'+d+'" fill="'+f+'" stroke="'+c+'" stroke-width="'+w+'" stroke-linejoin="round" stroke-linecap="round"/>'
const P=(d,c)=>S(d,'none',0,c)
const O=(x,y,r,c,stroke='none',w=1)=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+c+'" stroke="'+stroke+'" stroke-width="'+w+'"/>'
const R=(x,y,w,h,r,c,b='none',line=1)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+c+'" stroke="'+b+'" stroke-width="'+line+'"/>'
const turn=(art,a)=>'<g transform="rotate('+a+')">'+art+'</g>'
const ring=(n,art,rot=0)=>Array.from({length:n},(_,k)=>turn(art,rot+k*360/n)).join('')
function polygon(n,r,offset=0,inner=0){
 const count=inner?2*n:n
 return Array.from({length:count},(_,k)=>{
  const a=k*Math.PI*2/count+(offset-90)*Math.PI/180,s=k%2&&inner?inner:r
  return (k?'L':'M')+(s*Math.cos(a)).toFixed(2)+' '+(s*Math.sin(a)).toFixed(2)
 }).join('')+'Z'
}
// Optical corrections in native pixels relative to each dial's original lamp.
const offsets={61:[0,10],62:[-12,0],63:[3,-4],64:[15,-38],66:[5,0],67:[-6,1],
 69:[-19,0],70:[9,10],76:[-17,-4]}
function layout(id){
 const compact=id>=61&&id<=78&&![65,68,72,73,74,75,77,78].includes(id)
 const [dx,dy]=offsets[id]||[0,0]
 return [dx,dy,compact?22:29]
}
function shapes([id,name,arrow,lens,body,cell,badge,a,b,c]){
 const dark='#'+a,trim='#'+b,hi='#'+c,ice='#fbfbf3',outline='#07121f'
 const green=id>=61&&id<=78?'#68ffba':id>=79?'#79ffd1':'#84ffae'
 const defs='<defs><linearGradient id="edge" x1="0" y1="0" x2="1" y2="1"><stop stop-color="'+hi+'"/><stop offset=".62" stop-color="'+trim+'"/><stop offset="1" stop-color="'+hi+'"/></linearGradient></defs>'
 const metal='url(#edge)'
 const line=(d,w=2.1,lit=green)=>S(d,dark,w+2.3)+S(d,lit,w)
 const solid=(d,lit=green)=>S(d,dark,2.4,lit)+P(d,lit)
 const head='M-10 0L-1 -8V-3H8V3H-1V8Z'
 const chevron='M-2 -8L-10 0L-2 8'
 const heart='M0 12Q-19 0 -10 -8Q-4 -13 0 -6Q5 -13 10 -8Q19 0 0 12Z'
 const arrows={
  leaf:solid('M-10 0Q-7 -6 1 -9L-1 -3Q5 -7 10 -5Q9 0 1 1L2 8Z')+S('M-5 0L5 -2',dark,1.25),
  bolt:solid('M-10 0L1 -9L-1 -3H9L4 1H0L2 8Z')+line('M4 5L9 1',1.6,trim),
  note:line(chevron+'M-8 0H5V-6L9 -4')+O(4,3,3,trim,dark),
  racing:solid('M-10 0L-3 -8H3L-4 0L3 8H-3Z')+line('M9 -7L3 0L9 7',2.6,hi),
  knot:line(chevron+'M-9 0H3')+O(6,0,3.5,dark,trim,2.4),
  tassel:solid(head)+S('M4 -3V4M8 -3V5',trim,1.8),
  flame:solid('M-10 0L1 -9L0 -3Q5 -1 10 -7Q10 0 4 1L9 4Q4 6 0 3L1 8Z')+S('M-5 0H4',dark,1.4),
  star:line(chevron+'M-9 0H1')+S(polygon(4,4,0,1.7),dark,1.2,trim).replace('<path','<path transform="translate(6)"'),
  blade:solid('M-10 0L4 -8L0 -2H10L6 2H0L4 8Z'),
  feather:line('M-3 -7L-10 0L-3 7M-9 0H9M2 0L6 -5M5 0L9 -5M2 0L6 5M5 0L9 5',1.8),
  triple:line('M-4 -6L-10 0L-4 6M3 -6L-3 0L3 6M10 -6L4 0L10 6',2.3),
  wing:solid('M-10 0L-1 -8V-3L10 -6L6 -1H-1V7Z')+line('M1 3L6 2',1.6,hi),
  comet:solid('M-10 0L-1 -8L-1 -2L8 -5L1 0L-1 8Z')+line('M3 3L9 0',1.8,hi),
  wave:line(chevron+'M-8 0Q-4 -4 2 0T10 -2',2.5)+line('M0 5Q6 7 9 4',1.6,hi),
  flare:line(chevron+'M-4 -5L-8 0L-4 5M-7 0H8')+O(6,0,3,trim,hi),
  heart:solid('M-10 0L-1 -8V-2H2V2H-1V8Z')+'<g transform="translate(6,0) scale(.36)">'+S(heart,dark,3,trim)+'</g>',
  petal:solid('M-10 0L0 -8V-1H3V1H0V8Z')+O(6,-2,3,trim,dark)+O(6,3,3,hi,dark),
  fin:solid('M-10 0L-1 -8H3L-3 -2H10L7 2H-3L3 8H-1Z')+S('M3 -2L1 2M7 -2L5 2',hi,1.4),
  rail:line('M-1 -7L-10 0L-1 7M-4 -2H9M-4 2H9',2),
  kite:solid('M-10 0L0 -8L-2 -3L5 -3L10 0L5 3H-2L0 8Z')+P('M1 0L4 -2L7 0L4 2Z',dark),
  fork:line(chevron+'M-9 0H9M2 0L7 -5H9M2 0L7 5H9',2),
  flash:solid('M-10 0L1 -8V-3H10L6 1H0V8Z')+P('M3 3L7 3L4 6H0Z',hi),
  north:solid('M-10 0L8 -7L4 0L8 7Z')+P('M-6 0H4L7 5Z',trim),
  dart:solid('M-10 0L2 -8L-1 -2H9V2H-1L2 8Z')+P('M-7 0L-3 -2V2Z',dark),
  flag:solid(head)+P('M0 -3H3V0H0ZM3 0H6V3H3ZM6 -3H9V0H6Z',dark),
  dew:line(chevron+'M-8 0H1')+solid('M1 0Q7 -8 9 -1Q10 5 6 4Q3 4 1 0Z',hi),
  butterfly:line(chevron+'M-8 0H2')+solid('M2 0Q2 -6 8 -6Q12 -4 6 0Q12 5 8 6Q2 6 2 0Z',trim),
  sun:line(chevron+'M-8 0H1')+'<g transform="translate(6)">'+O(0,0,3,trim,dark)+ring(6,S('M0 -4L0 -5',hi,1.5))+'</g>',
  seed:line(chevron+'M-9 0Q-1 2 6 -2M6 -2L5 -6M6 -2L10 -1M6 -2L9 -6',1.9),
  fan:solid('M-10 0L-1 -8V-2L8 -7Q12 0 8 7L-1 2V8Z')+S('M0 0L8 -3M0 0L8 3',dark,1.25),
  pearl:line(chevron+'M-9 0H1')+O(4,0,3,hi,dark)+O(9,0,1.8,trim,dark),
  bow:line(chevron+'M-9 0H4')+solid('M0 -5L10 4V-5L0 4Z',hi),
  paw:solid('M-10 0L-1 -8V8Z')+O(4,1,3.4,green,dark)+[-1,0,1].map(i=>O(8-i*i,-4+i*4,1.75,hi,dark)).join(''),
  crescent:line(chevron+'M-9 0H1')+solid('M9 -6Q-1 0 9 6Q-6 6 0 -3Q2 -6 9 -6Z',trim)
 }
 const lenses={
  dew:'M0 0Q0 -11 5 -7Q15 -2 8 5Q0 12 0 0Z',speed:'M0 -7H7L11 -3L8 5L0 7Z',
  round:'M0 -7C14 -9 14 9 0 7Z',sail:'M0 -8Q8 -6 11 5L0 8Z',sharp:'M0 -8L11 -3L7 5L0 8Z',
  hex:'M0 -7H6L10 -3V3L6 7H0Z',slim:'M0 -7Q17 -1 0 7Z',shield:'M0 -8L10 -5Q10 4 0 8Z',
  wave:'M0 -7Q5 -9 10 -3Q7 7 0 7Z',soft:'M0 -5Q1 -10 8 -5Q13 0 8 5Q1 10 0 5Z',
  sport:'M0 -7H10L8 3L3 7H0Z',split:'M0 -7H5L10 -4V4L5 7H0Z',classic:'M0 -7Q10 -7 10 0Q10 7 0 7Z',
  cut:'M0 -7L10 -5L6 7H0Z'
 }
 function lamp(high){
  const lit=high?'#80bfff':'#89fff5',d=lenses[lens]
  assert(d)
  const rays=[-1,0,1].map(j=>line('M-10 '+(j*5+(high?0:3))+'L-4 '+(j*5),2.3,lit)).join('')
  return rays+S(d,dark,4.3,dark)+S(d,lit,2.2)+
   (lens==='split'||lens==='hex'?S('M3 -3V3',trim,1.6):O(3.5,-1,1.5,metal))
 }
 const circle='M0 -12A12 12 0 1 0 .01 -12Z', shield='M0 -13L12 -9Q13 6 0 14Q-13 6 -12 -9Z'
 const wing='M-15 -7H15L10 5L0 12L-10 5Z'
 const petals=(n,color=trim)=>ring(n,O(0,-10,4.8,color,outline,1.5))
 const spokes=n=>ring(n,S('M0 -10V-14',dark,5)+S('M0 -10V-14',metal,2.6))
 const speed='M-14 -3L-5 -11H14L9 6L3 11H-14Z'
 const ears='M-5 -7L-12 -14L-12 -2M5 -7L12 -14L12 -2'
 const bodies={
  leaf:['M-11 6Q-17 -9 12 -13Q17 14 -5 12Z',S('M-13 14L-5 6',trim,3)],
  orb:[circle,'',S('M-11 0H11',hi,2.5)+O(0,0,6,dark,trim,1.5)],
  record:[circle,'',ring(3,S('M-10 0Q-10 -7 -4 -9',trim,1.4))],
  wing:[wing,'',S('M-12 -3H12M-10 1H10',trim,1.5)],
  wheel:[circle,spokes(8),O(0,0,9,'none',trim,1.5)],
  lantern:['M-7 -10Q-17 0 -7 10H7Q17 0 7 -10Z',R(-7,-14,14,28,2,trim,dark,2),S('M-6 -9Q-11 0 -6 9M6 -9Q11 0 6 9',trim,1.4)],
  spiral:[circle,'',S('M-6 7Q-15 -4 -3 -9Q10 -12 9 2Q8 11 -1 8',trim,2)],
  sigil:[circle,'',ring(2,S(polygon(3,11),trim,1.3))],
  crescent:[circle,'',P('M5 -10Q-8 0 5 10Q-9 11 -10 0Q-9 -11 5 -10',hi)],
  apple:['M0 -8C-20 -17 -11 20 0 11C12 20 19 -17 0 -8Z',solid('M0 -9Q1 -16 9 -14Q7 -9 0 -9',trim)],
  drill:[polygon(3,15,180),'',S('M-8 -4H8M-5 1H5',trim)],
  tower:['M-11 -12H-6V-8H-3V-12H3V-8H6V-12H11V11H-11Z','',S('M-10 5H10',trim)],
  comet:[circle,turn(S('M-14 1Q-12 -13 14 -2Q7 16 -14 1Z',hi,2),-42)],
  crest:[polygon(8,13,22.5),'',S('M-11 2Q-7 -4 0 2T11 2M-9 6Q-5 1 0 6T9 6',trim)],
  orbit:[circle,'',turn(S('M-14 0Q0 -9 14 0Q0 9 -14 0Z',hi,2),-32)],
  star:[polygon(5,14,0,9)],clover:[polygon(8,11),petals(4)],rotor:[circle,spokes(6),ring(6,P('M-2 -10L2 -8L0 -6Z',hi))],
  rings:[circle,'',O(0,0,9,'none',hi,1.6)],turbine:[circle,'',ring(8,S('M0 -10L4 -6',trim,2))],
  wings:[shield,ring(2,S('M3 -7H15L11 2H5',dark,2,trim))],
  shield:[shield,'',S('M-8 -6L0 -9L8 -6',trim)],honey:[polygon(6,14,30),'',S(polygon(6,10),trim)],
  tuning:[circle,'',ring(3,S('M-3 -10L0 -6L3 -10',trim,1.7))],
  ribbon:['M-13 -4L0 -12L13 -5L6 0L13 5L0 12L-13 5L-6 0Z'],
  claw:[speed,'',ring(2,S('M7 -10L3 6M11 -10L7 6',trim,1.8))],
  twin:[polygon(6,14,30),'',ring(2,S('M7 -6L10 0L7 6',trim,2))],
  compass:[circle,ring(4,P('M-4 -9L0 -16L4 -9Z',trim)),ring(4,O(0,-9,1.4,hi),45)],
  facets:[polygon(6,14),'',ring(6,P('M0 -12L9 -5L5 -4Z',hi))],
  racer:[speed,'',ring(2,R(-11,-4,4,4,0,trim)+R(-7,-8,4,4,0,hi))],
  offset:[speed,'',S('M-8 9L-2 -9M4 9L10 -9',trim,2)],
  rose:[polygon(6,11),petals(6),ring(3,S('M-8 -4Q-2 -12 5 -6',trim,1.8))],
  butterfly:['M0 -5C-15 -23 -18 -3 -9 1C-15 14 -2 14 0 9C2 14 15 14 9 1C18 -3 15 -23 0 -5Z','',ring(2,O(9,-5,2,trim))],
  lotus:['M0 -13Q6 -8 6 -4L14 -6Q14 12 0 11Q-14 12 -14 -6L-6 -4Q-6 -8 0 -13Z','',S('M-9 -3L-3 8M9 -3L3 8',trim)],
  sun:[circle,spokes(12)],seed:[circle,ring(8,S('M0 -10V-14',hi,1.5)+O(0,-14,1.6,trim,dark))],
  heart:[heart],ginkgo:['M0 13L-14 -4Q-13 -13 -2 -11L0 -7L2 -11Q13 -13 14 -4Z','',S('M-8 -7L0 10L8 -7',trim)],
  shell:[polygon(9,13,180),'',ring(9,S('M0 -10L0 -5',trim,1.5))],
  bow:[circle,solid('M0 -9L10 -15V-4L-10 -15V-4Z',trim)],
  bear:[circle,O(-10,-9,5,trim,dark,1.7)+O(10,-9,5,trim,dark,1.7)],
  cat:[circle,'',S(ears,dark,4,trim)+P(ears,trim)+S('M-15 1L-8 3L-15 6M15 1L8 3L15 6',hi,1.6)],
  berry:['M0 13C-15 7 -18 -12 0 -9C18 -12 15 7 0 13Z',solid('M0 -6L-9 -13L-2 -11L0 -15L3 -11L9 -13Z',green),ring(2,O(-8,-2,1.2,hi))],
  peach:[heart,solid('M0 -6Q-8 -7 -7 -14Q0 -13 0 -6Z',green)],
  bunny:[circle,ring(1,R(-9,-16,6,13,3,trim,dark)+R(3,-16,6,13,3,trim,dark))],
  cloud:['M-9 9Q-18 4 -12 -4L-8 -5Q-1 -18 7 -6Q16 -5 13 5Q11 10 5 9Z'],
  phoenix:[shield,ring(2,solid('M6 0L15 -11L12 0L6 6Z',trim))],
  porcelain:[circle,'',ring(8,O(0,-8,2,hi))],
  umbrella:['M-14 0Q0 -24 14 0L9 0Q8 12 0 12Q-8 12 -9 0Z','',S('M-10 -1Q-5 -4 0 -1Q5 -4 10 -1',trim)],
  fish:['M-14 0Q-6 -17 9 -5L14 -9V9L9 5Q-6 17 -14 0Z','',O(-9,-1,1.7,hi)],
  flame:['M0 13Q-15 10 -9 -7L-5 -3L0 -14L6 -6L9 -8Q16 8 0 13Z'],
  frost:[polygon(6,14,0,10),spokes(6)]
 }
 assert(arrows[arrow]&&bodies[body],name)
 const [shape,back='',detail='']=bodies[body]
 const controller=back+S(shape,outline,4.5,dark)+S(shape,metal,2.35)+detail+solid('M0 -8L-6 1H-1L-3 9L6 -2H1L4 -8Z',ice)
 const cellDetails={
  vine:S('M-12 6Q-6 1 -11 -6M-10 0L-13 -2',trim,1.7),
  step:P('M-13 -6H-9V1H-11V6H-13Z',trim),
  staff:S('M-12 -5V5M-9 -3V3',hi,1.6),
  slash:S('M-13 5L-9 -5',trim,3),
  rope:S('M-11 -6L-9 -3L-12 0L-9 3L-11 6',hi,1.6),
  lattice:S('M-11 -7V7M-14 -3H-8M-14 3H-8',trim,1.5),
  jewel:P('M-11 -6L-8 0L-11 6L-14 0Z',metal),
  blade:P('M-13 7L-13 -5L-8 -7Z',trim),
  quill:S('M-12 6L-10 -5M-11 0L-8 -3M-11 4L-9 2',trim,1.7),
  brick:R(-13,-5,5,4,0,trim)+R(-13,1,4,4,0,hi),
  split:R(-12,-6,3,5,1,trim)+R(-12,1,3,5,1,hi),
  check:R(-14,-5,3,4,0,trim)+R(-11,-1,3,4,0,hi)+R(-14,3,3,4,0,trim),
  bow:P('M-13 -5L-8 5V-5L-13 5Z',trim),
  stripe:P('M-14 4L-12 -5H-10L-12 4Z',trim)+P('M-11 4L-9 -5H-7L-9 4Z',hi),
  rail:S('M-11 -5V5',hi,2.6),
  hex:S('M-9 -4L-12 0L-9 4',trim,2),
  ripple:S('M-12 -5Q-8 -2 -12 1T-11 6',trim,2),
  seed:O(-11,-3,1.8,hi)+O(-10,3,1.6,trim),
  pearl:O(-11,0,2.6,metal)+O(-11,-5,1.4,hi)+O(-11,5,1.4,hi),
  paw:O(-11,2,2.5,trim)+O(-13,-2,1.1,hi)+O(-11,-4,1.2,trim)+O(-9,-2,1.1,hi),
  yarn:O(-11,0,3,'none',trim,1.6)+S('M-11 -3V-6M-11 3V6',hi)
 }
 assert(cellDetails[cell],cell)
 const cut=['slash','hex','step','stripe','check','blade','brick'].includes(cell)
 const casing=(c,w)=>cut?S('M-15 -6L-11 -10H9L11 -8V6L7 10H-13L-15 8Z',c,w,dark):R(-15,-10,26,20,id>=79?6:3,dark,c,w)
 const battery=R(8,-5,8,10,1,metal,outline,1.5)+casing(outline,4)+casing(metal,2.2)+cellDetails[cell]+S('M-5 -4L4 4L-1 7V-7L4 -4L-5 4',ice,2.15)
 function mark(mode){
  const fill=mode===1?'#007153':'#c22136'
  const box={diamond:polygon(4,9.1,0,6.9),flower:polygon(7,8.8,0,7.4),oct:polygon(8,8.9,22.5),star:polygon(5,9,0,7.2),shield:'M0 -8L8 -6V0Q8 5 0 9Q-8 5 -8 0V-6Z'}
  return (box[badge]?S(box[badge],ice,1.75,fill):badge==='round'?R(-8,-8,16,16,5,fill,ice,1.8):O(0,0,8.4,fill,ice,1.8))+
   (mode===2?O(0,0,3,ice):S(mode?'M-4 0L-1 3L4 -3':'M-3 -3L3 3M-3 3L3 -3',ice,2.5))
 }
 return [arrows[arrow],lamp(false),lamp(true),controller,battery,mark(0),mark(1),mark(2)].map((art,i)=>{
  const [w,h]=sizes[i]
  return Buffer.from('<svg xmlns="http://www.w3.org/2000/svg" width="'+w*4+'" height="'+h*4+'" viewBox="0 0 '+w+' '+h+'">'+defs+'<g transform="translate('+w/2+' '+h/2+') scale('+(i<3&&layout(id)[2]===22 ? .79 : 1)+')">'+art+'</g></svg>')
 })
}
const sizes=[[23,21],[25,23],[25,23],[33,33],[33,27],[19,19],[19,19],[19,19]]
async function pack(buf,i){
 const [w,h]=sizes[i],data=await sharp(buf).resize(w,h).ensureAlpha().raw().toBuffer()
 const pixels=Buffer.alloc(w*h*3)
 for(let p=0;p<w*h;p++){
  const j=4*p,alpha=Math.round(data[j+3]*32/255)
  if(!alpha)continue
  pixels.writeUInt16LE((data[j]>>3)<<11|(data[j+1]>>2)<<5|(data[j+2]>>3),3*p)
  pixels[3*p+2]=alpha
 }
 return pixels
}
async function main(){
 const ids=new Set(retained),images=new Set()
 for(const row of styles){
  const id=Number(row[0])
  assert(row.length===10&&id>=43&&id<=108&&!ids.has(id))
  const bytes=Buffer.concat(await Promise.all(shapes([id,...row.slice(1)]).map(pack)))
  ids.add(id);images.add(bytes.toString('base64'))
  fs.writeFileSync(path.join(base,String(id),'signals.rgb'),Buffer.concat([Buffer.from([id,...layout(id)]),bytes]))
 }
 assert.equal(ids.size,66);assert.equal(images.size,62)
 console.log('PASS 62 unique symbol sets, 4 originals preserved')
}
if(require.main===module)main().catch(e=>{console.error(e);process.exitCode=1})
module.exports={styles,retained,layout,shapes,pack}
