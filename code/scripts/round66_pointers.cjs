// Native dashboard gauge artwork. Each AP embeds just its own head and passed tick.
// Coordinates are relative to the live speed point. Radial designs point outwards.
const fs=require('node:fs'),path=require('node:path'),sharp=require('sharp'),assert=require('node:assert/strict')
const root=path.join(__dirname,'../../doc/round66/assets')
const fill=(d,c)=>'<path d="'+d+'" fill="'+c+'"/>'
const line=(d,c,w=1.4)=>'<path d="'+d+'" fill="none" stroke="'+c+'" stroke-width="'+w+'" stroke-linecap="round" stroke-linejoin="round"/>'
const dot=(x,y,r,c)=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+c+'"/>'
const spin=(s,a)=>'<g transform="rotate('+a+')">'+s+'</g>'
const ring=(n,s)=>Array.from({length:n},(_,j)=>spin(s,360*j/n)).join('')
const star=(n,r,t)=>Array.from({length:2*n},(_,j)=>{
 const a=j*Math.PI/n,l=j%2?t:r
 return (j?'L':'M')+(Math.sin(a)*l).toFixed(3)+' '+(-Math.cos(a)*l).toFixed(3)
}).join('')+'Z'
const snow=()=>ring(6,line('M0 0V-10M-3 -7L0 -4L3 -7','#a9f7ff',1.8))
const cream='#fff5cb',white='#ffffff',gold='#ffcb45',rose='#ff5380',sky='#5adfff',ice='#b6fffd',ink='#132039'
const heart='M0 9C-1 8 -12 1 -9 -5Q-5 -12 0 -5Q5 -12 9 -5C12 1 1 8 0 9Z'
const petal='M0 3Q-9 -5 -3 -9L0 -7L3 -9Q9 -5 0 3Z'
const diamond='M0 -10L7 0L0 10L-7 0Z'
const leaf='M-8 8Q-11 -10 9 -9Q11 9 -8 8Z'
const wing='M-9 7L-8 -1L-4 -6L10 -9L7 -4L-2 -2L6 -1L2 3L-5 4L0 6L-4 9Z'
const flame='M0 -10Q8 -6 5 0L9 -4C12 6 5 10 0 10C-10 9 -10 0 -6 -5L-4 0Q0 -3 0 -10Z'
const paw=c=>fill('M-6 5Q-7 2 -2 0Q0 -2 2 0Q7 2 6 6Q5 9 0 7Q-6 9 -6 5Z',c)+[-1,1].map(k=>dot(k*3,-5,2.6,c)+dot(k*7.5,-1.5,2.2,c)).join('')
const flowers=(c,core)=>ring(5,fill(petal,c)+line('M0 0V-5',white,1))+dot(0,0,3,core)
const feather=c=>fill('M-7 7Q-10 -6 9 -10L8 -5L3 -2L8 -3L6 1L0 3H5Q1 8 -7 7Z',c)+line('M-9 9L5 -6',cream,1.7)
const comet=(c,t)=>fill('M-9 8Q-9 -3 10 -9L0 1L9 -2L-3 8Z',c)+dot(-4,4,5,t)+dot(-5,3,2,white)
const gem=c=>fill(diamond,c)+fill('M0 -10V10L-7 0Z',cream)+fill('M0 -10L7 0H0Z',white)
const blade=(c,h)=>fill('M0 -10L5 5L0 10L-5 5Z',c)+fill('M0 -10V7L-4 4Z',h)
const pin=(c,h)=>fill('M0 -10L8 9L0 5L-8 9Z',c)+fill('M0 -10V5L-8 9Z',h)
const crescent=c=>fill('M5 -10C-4 -5 -1 7 9 6C4 13 -10 9 -9 -1Q-8 -10 5 -10Z',c)
const marks={
 glint:fill(star(4,3.5,1.4),'@'),
 cut:fill('M0 -3.5L2.5 0L0 3.5L-2.5 0Z','@'),
 petal:fill('M-2.7 2.7Q-3 -3 2.7 -2.7Q3 3 -2.7 2.7Z','@'),
 heart:'<g transform="scale(.33)">'+fill(heart,'@')+'</g>',
 bar:fill('M-3.5 -1.6H3.5V1.6H-3.5Z','@'),
 paw:'<g transform="scale(.35)">'+paw('@')+'</g>',
 arrow:fill('M-3 3L0 -3L3 3L0 1Z','@')
}
const designs=[]
function add(id,name,body,tick,color,key='#15213a',radial=false){
 designs.push({id,name,body,tick,color,key,radial})
}
add(43,'林叶',fill(leaf,'#58e989')+line('M-9 9L5 -5M-2 2V-4M1 -1H6',cream),'petal','#8eeeb3')
add(44,'电光',fill('M1 -10L-9 2H-1L-5 10L9 -3H2L7 -10Z',gold)+line('M-3 0L2 -7',white),'glint',gold)
add(45,'蓝调音符',line('M-5 4V-6L7 -9V1',gold,3)+dot(-7,5,3.5,cream)+dot(5,3,3.5,cream),'cut',gold)
add(46,'双弯路标',fill('M-10 8L-3 -8H2L-5 8Z',white)+fill('M-2 8L5 -8H10L3 8Z','#ff4630'),'bar',white,ink,true)
add(47,'像素闪电',fill('M-2 -10H7V-6H3V-2H9V2H5V6H1V10H-6V6H-2V2H-9V-2H-6V-6H-2Z','#82ff56'),'cut','#96ff61')
add(48,'海锚',line('M0 -4V9M-9 2Q0 15 9 2M-9 2V6M9 2V6M-5 -1H5',gold,2.6)+dot(0,-6,3.5,cream)+dot(0,-6,1.3,ink),'glint',gold)
add(49,'朱灯',fill('M-6 -7Q-13 0 -6 6H6Q13 0 6 -7Z','#ff412d')+line('M-4 -8H4M-4 7H4M0 7V10M0 -6V5',gold,2.1),'cut',gold)
add(50,'火苗',fill(flame,'#ff5c19')+fill('M0 9Q-6 6 0 -3Q8 7 0 9Z',gold),'arrow','#ffbd43')
add(51,'炼金星',fill(star(6,10,5.8),'#ff5251')+line('M0 -7L-6 4H6ZM0 7L-6 -4H6Z',cream),'glint',gold)
add(52,'月刃',crescent(ice)+fill('M-6 6L9 -8L2 1Z',white),'cut',ice)
add(53,'墨羽',feather('#c12b4b'),'petal','#ef647c')
add(54,'螺旋钻',fill('M0 -10L9 8H-9Z',gold)+line('M-4 0L3 -3M-7 6L6 1','#ff5434',2),'arrow',gold,ink,true)
add(55,'羽翼',fill(wing,ice)+line('M-8 6L0 -5',white,2),'petal',cream)
add(56,'双星尾迹',comet('#ff73ca',ice),'glint',ice)
add(57,'浪尖',fill('M-10 5Q-5 -12 5 -7Q10 -6 9 1Q4 -4 1 -1Q-3 4 10 4Q3 12 -10 5Z','#27d9df')+line('M-9 3Q0 -12 7 -4',white,2),'cut',ice)
add(58,'咒焰',fill(flame,'#ac63ff')+fill(star(4,6,2),ice),'glint','#dabaff')
add(59,'心章',fill(heart,rose)+fill(star(4,4,1.4),cream),'heart','#ffb3ce')
add(60,'四叶草',ring(4,fill('M0 0Q-9 -7 -3 -9L0 -8L3 -9Q9 -7 0 0Z','#58f0bd'))+dot(0,0,2,cream),'petal',ice)
add(62,'红线表针',blade('#ff2a34',white),'bar','#ff5b5b',ink,true)
add(63,'银翼双叉',pin('#00c4ae',ice)+line('M0 -8V3',white),'cut','#58ead8',ink,true)
add(64,'镀金柳叶针',fill('M0 -10Q9 1 0 10Q-9 1 0 -10Z','#006455')+line('M0 -8V7',cream,2),'cut','#055e54','#432a15',true)
add(65,'金色矛尖',gem('#ff9815'),'arrow',gold,ink,true)
add(66,'双侧楔形',fill('M-9 6L0 -8L9 6H4L0 0L-4 6Z',gold)+fill('M-4 9L0 4L4 9Z',white),'arrow',gold,ink,false)
add(79,'樱花',flowers('#ff7397','#ffde57'),'petal','#ed4770','#711537')
add(80,'蓝玫瑰',ring(5,fill('M0 0Q-10 -5 -3 -9Q5 -12 7 -3Z','#3877ff')+line('M-6 -5Q-2 -11 5 -5',ice,1.6))+line('M-4 1C-6 -5 4 -6 4 -1Q3 4 0 1',white,1.8),'petal',sky)
add(81,'蝶翼',fill('M0 -2Q-12 -15 -10 -3L-6 1Q-10 10 -1 7L0 2L2 8Q10 8 6 1L10 -3Q11 -15 0 -2Z','#b254ff')+line('M0 -3V6M-7 -5L-3 -2M7 -5L3 -2',cream,2),'glint','#a66bff','#411464')
add(82,'睡莲',fill('M-10 -3L-4 0L0 -9L4 0L10 -3Q9 9 0 7Q-9 9 -10 -3Z','#ff80a9')+line('M-5 -1L0 5L5 -1M0 -5V4',cream,1.6),'petal','#ffdcf0','#50214d')
add(83,'向日葵',ring(10,fill('M-2 -4Q-4 -10 0 -10Q4 -9 2 -4Z','#ffb000'))+dot(0,0,5,'#752912')+dot(-1,-2,1.4,cream),'glint',gold,'#4c1b05')
add(84,'风絮',line('M-8 9L2 -2','#fac947',2)+ring(9,line('M1 -2L6 -6',white,1.4)+dot(6,-6,1.4,ice))+dot(0,0,3,gold),'glint',white)
add(85,'玫瑰金时针',fill('M0 -10L5 1L2 5V10H-2V5L-5 1Z','#c23147')+fill('M0 -9V4L-4 1Z','#ffdd98')+dot(0,1,1.8,cream),'cut','#902e49','#501327',true)
add(86,'切面心钻',fill(heart,'#2389ff')+fill('M-9 -3L0 9L-4 -3L-2 -6L-7 -7Z',ice)+fill('M-4 -3L0 -5L5 -3L0 8Z','#8cceff')+line('M-8 -3H8M4 -6L0 -3',white),'heart','#236ed7')
add(87,'银杏扇',fill('M0 7L-10 -3Q-8 -10 -2 -9L0 -4L2 -9Q8 -10 10 -3Z','#ffca42')+line('M-5 -5L0 6L5 -5M0 6L3 10',cream,1.7),'petal',gold,'#163425')
add(88,'珍珠贝壳',fill('M-3 8L-10 -1Q-9 -9 0 -9Q9 -9 10 -1L3 8Z','#ef8ac6')+line('M-6 -4L0 6L6 -4M0 -8V4',cream,1.6)+dot(0,3,4,white)+dot(1,4,2,'#c5aeff'),'cut','#a25097','#632154')
add(89,'金蕊山茶',ring(6,dot(0,-5,4.5,gold)+dot(0,-4,3.5,'#52210c'))+dot(0,0,4,gold)+dot(-1,-1,1.5,white),'glint',gold)
add(90,'缎带结',fill('M0 -2L-9 -7V4L-3 2L-7 9L-1 8L0 2L3 8L8 9L4 2L10 4V-7Z','#00d1c6')+line('M-7 -4L0 0L7 -4',white)+dot(0,0,3,cream),'cut','#046670','#073e4c')
add(91,'熊掌',paw('#db741a'),'paw','#874421','#502112')
add(92,'橘猫',fill('M-9 -9L-3 -5H3L9 -9V3Q8 9 0 9Q-8 9 -9 3Z','#ffa329')+line('M-4 0V2M4 0V2M-1 4H1M0 -5V-3',ink,1.9)+line('M-8 3H-6M6 3H8',white,1.5),'paw','#bb5119','#4f1b11')
add(93,'草莓',fill('M0 10C-11 5 -13 -7 -3 -6H3C13 -7 11 5 0 10Z','#f1244e')+fill('M0 -2L-7 -8L-2 -7L0 -10L3 -7L8 -8Z','#25874a')+dot(-4,-1,1,cream)+dot(4,-1,1,cream)+dot(0,4,1.2,cream),'heart','#de1851','#7b092e')
add(94,'蜜桃',fill('M0 10C-14 5 -10 -9 0 -5C10 -11 14 6 0 10Z','#ff6180')+fill('M0 -4Q-7 -3 -8 -10Q-1 -11 0 -4Z','#239753')+line('M-1 -4Q3 -2 2 4',cream,1.6),'heart','#dd4957','#86293d')
add(95,'兔耳',fill('M-6 -1Q-11 -11 -6 -10Q-2 -11 -1 -3H1Q2 -11 6 -10Q11 -11 6 -1Q13 9 0 9Q-13 9 -6 -1Z',white)+line('M-5 -3L-6 -7M5 -3L6 -7',rose,2)+dot(-3,3,1.3,ink)+dot(3,3,1.3,ink)+dot(0,5,1.2,rose),'petal','#ef4872','#682648')
add(96,'彩虹云',line('M-9 1Q-4 -15 9 0',rose,3)+line('M-8 2Q-2 -10 7 1',gold,2.7)+dot(-5,3,4,white)+dot(5,3,4,white)+dot(0,2,6,ice),'glint','#307ee8')
add(97,'飞天飘带',fill('M-10 5Q-4 -9 4 -6L10 -10Q8 1 0 0Q-5 -1 -5 7Z','#f64135')+line('M-7 8Q-2 1 3 3L8 1',gold,2.5),'petal','#a73413','#761118')
add(98,'凤羽',feather(gold)+dot(4,-5,3,'#c21d00')+dot(4,-5,1.5,cream),'petal',gold,'#5c0910')
add(99,'青花',flowers('#2463d5',white),'petal','#154393','#061f5a')
add(100,'弦月',crescent(gold)+fill('M5 -8L6 -5L10 -4L6 -3L5 1L4 -3L1 -4L4 -5Z',cream),'glint',gold)
add(101,'纸伞',line('M0 -9V7Q0 10 -4 8',gold,2.6)+fill('M-10 1Q0 -16 10 1Q5 -2 0 2Q-5 -2 -10 1Z','#ee3640')+line('M-5 -1L0 -7L5 -1',cream),'cut','#c82f36','#631728')
add(102,'锦鲤',fill('M-10 0Q-4 -10 5 -3L10 -6L9 0L10 6L5 3Q-4 10 -10 0Z','#ff5916')+line('M-2 -4Q1 -2 -2 5',white,2.5)+dot(-6,0,1.5,ink),'petal','#d8380f','#671014')
add(103,'竞速双箭',fill('M-10 0L0 -9L10 0H4L0 -4L-4 0Z',white)+fill('M-10 9L0 0L10 9H5L0 5L-5 9Z','#ff2b96'),'bar','#ff51a4',ink,false)
add(104,'电路棱镜',fill('M0 -10L9 -4V4L0 10L-9 4V-4Z','#aa46ff')+line('M-5 2L0 -5L5 2H-5Z',ice,2),'cut','#d77eff',ink,true)
add(105,'玫瑰火舌',fill(flame,'#ff3614')+fill('M-4 7Q-2 1 1 -4Q7 9 -4 7Z',gold)+line('M-3 0L-5 -3',cream),'arrow','#ff8a31')
add(106,'雪晶',snow()+dot(0,0,2.3,white),'cut',ice)
add(107,'星芒',fill(star(5,10,5),'#ff6bca')+fill(star(5,6,3),cream),'glint','#ff91ed','#43116e')
add(108,'月夜猫影',fill('M-8 -8L-3 -4H3L8 -8V3Q5 9 0 9Q-5 9 -8 3Z','#35105d')+line('M-5 0L-2 1M5 0L2 1',gold,2.3)+dot(0,4,1,rose),'glint',gold,'#ffca54')

// Dilation of the union avoids seams between petals, facets and spokes.
async function raster(body,side,scale,edge,outline,light){
 const n=side*scale*3
 const svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+n+'" height="'+n+'" viewBox="0 0 '+side+' '+side+'"><g transform="translate('+side/2+' '+side/2+')">'+body+'</g></svg>'
 const art=await sharp(Buffer.from(svg)).ensureAlpha().raw().toBuffer()
 const ink=Buffer.from(edge.slice(1),'hex')
 const r=Math.ceil((outline+light)*3*scale)
 const pixels=Buffer.from(art)
 const mask=[]
 for(let y=-r;y<=r;y++)for(let x=-r;x<=r;x++){
  const d=Math.hypot(x,y)/(3*scale)
  if(d<=outline+light)mask.push([x,y,d<=outline?ink:[255,249,228]])
 }
 mask.sort((a,b)=>Math.hypot(a[0],a[1])-Math.hypot(b[0],b[1]))
 for(let i=mask.length-1;i>=0;i--){
  const [dx,dy,c]=mask[i]
  for(let y=Math.max(-dy,0);y<Math.min(n,n-dy);y++)for(let x=Math.max(-dx,0);x<Math.min(n,n-dx);x++){
   const k=(y*n+x)*4
   if(art[k+3]<125||art[k+4*(dy*n+dx)+3]>=125)continue
   const p=k+4*(dy*n+dx)
   pixels[p]=c[0];pixels[p+1]=c[1];pixels[p+2]=c[2];pixels[p+3]=255
  }
 }
 const data=await sharp(pixels,{raw:{width:n,height:n,channels:4}}).resize(side*scale,side*scale).raw().toBuffer()
 const bytes=Buffer.alloc(side*side*scale*scale*3)
 for(let j=0;j<data.length;j+=4){
  const k=j*3/4
  bytes.writeUInt16LE((data[j]>>3)<<11|(data[j+1]>>2)<<5|(data[j+2]>>3),k)
  bytes[k+2]=Math.round(data[j+3]*32/255)
 }
 return bytes
}
async function main(){
 assert.deepEqual(designs.map(d=>d.id),Array.from({length:66},(_,i)=>i+43).filter(i=>i!==61&&(i<67||i>78)))
 for(const d of designs){
  const small=d.id>=62&&d.id<=66
  // Straight scales use their slope. The right half of the twin rail mirrors this art.
  const symbol=d.id===103?spin(d.body,24.34):d.id===66?spin(d.body,31.25):d.body
  // Long diagonal silhouettes need extra clearance from the circular bezel.
  const fit={43:.84,44:.92,45:.84,47:.92,48:.82,53:.79,55:.8,56:.82}
  const scale=fit[d.id]??(small ? .83 : .96)
  const body='<g transform="scale('+scale+')">'+symbol+'</g>'
  const head=await raster(body,25,2,d.key,1.2,.87)
  const mark=await raster(marks[d.tick].replaceAll('@',d.color),9,1,d.key,.92,.3)
  const file=Buffer.concat([Buffer.from([d.id,+d.radial]),head,mark])
  assert.equal(file.length,7745)
  fs.writeFileSync(path.join(root,String(d.id),'pointer.rgb'),file)
 }
 console.log('Generated',designs.length,'pointer sets')
}
if(require.main===module)main().catch(e=>{console.error(e);process.exitCode=1})
module.exports=designs
