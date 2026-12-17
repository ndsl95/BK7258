// Use the author-adjusted landscapes and original numeral atlases.
const fs=require('node:fs'), path=require('node:path'), sharp=require('sharp')
const {shapes,pack,layout}=require('../../code/scripts/round66_signals.cjs')
const root=path.resolve(__dirname,'..')
const kf=path.join(root,'bk7258-kaifeng-20261214')
const fc=path.join(root,'bk7258-fuchun-20261214')
const src=fs.readFileSync(path.join(kf,'kaifeng_assets.inc'),'utf8')
const array=name=>src.split(name+'[]={')[1].split('};')[0].match(/\d+/g).map(Number)
const color=v=>[v>>11,(v>>5)&63,v&31].map((x,i)=>Math.round(255*x/(i===1?63:31)))
async function build(id){
 const river=id===32,folder=path.join(root,'round66/assets',String(id))
 fs.mkdirSync(folder,{recursive:true})
 const file=name=>path.join(folder,name)
 const row=river?[32,'竹影','leaf','dew','leaf','ripple','round','123c32','80d9ab','fff4cd']:
  [40,'赤富士','flame','sharp','spiral','slash','diamond','092849','ff8345','fff0be']
 const rgb=await Promise.all(shapes(row).map(pack))
 fs.writeFileSync(file('signals.rgb'),Buffer.concat([Buffer.from([id,...layout(id)]),...rgb]))
 const points=Array.from({length:24},(_,i)=>{
  const a=(66-126*i/23)*Math.PI/180
  return [Math.round(179.5+171*Math.cos(a)),Math.round(179.5+171*Math.sin(a))]
 })
 const m=river?{name:'富春山居图',accent:'#006847',hot:'#bb3219',focus:[230,262],speed:[181,81,77,146],
  lamp:[241,181,1],gear:[270,181,23],read:[240,207,240,233,23],devices:[154,201,310]}:
  {name:'凯风快晴',accent:'#f7cf88',hot:'#ff5318',focus:[254,110],speed:[126,115,91,164],
  lamp:[156,222,1],gear:[185,222,23],read:[113,263,249,263,24],devices:[145,215,308]}
 fs.writeFileSync(file('theme.json'),JSON.stringify({id,light:river,...m,max_kmh:160,points:river?points:[[0,0],[1,0]]},null,1)+'\n')
 if(river){
  const ink=sharp(path.join(fc,'landscape.png'))
  await ink.clone().resize(360,360).composite([{input:Buffer.from('<svg width="360" height="360"><circle cx="180" cy="180" r="177" fill="none" stroke="#51473f" stroke-width="3"/><circle cx="180" cy="180" r="174" fill="none" stroke="#f2eddb" stroke-width="1.5"/></svg>')}]).png().toFile(file('home.png'))
  await ink.clone().resize(456,456).png().toFile(file('scene.png'))
  const alpha=await sharp(path.join(fc,'digits.png')).resize(820,100,{fit:'fill'}).extractChannel('alpha').raw().toBuffer()
  await sharp({create:{width:820,height:100,channels:3,background:'#19271c'}}).joinChannel(alpha,{raw:{width:820,height:100,channels:1}}).png().toFile(file('nums.png'))
 }else{
  // The summit was positioned by hand in the published 360 px view.
  const pal=array('kf_palette').map(color),digits=array('kf_colors').map(color)
  await sharp(Buffer.from(array('kf_art').flatMap(i=>pal[i])),{raw:{width:360,height:360,channels:3}}).png().toFile(file('home.png'))
  const rgba=array('kf_digits').flatMap(n=>[n&15,n>>4]).flatMap(v=>[...digits[v],v?255:0])
  await sharp(Buffer.from(rgba),{raw:{width:820,height:100,channels:4}}).png().toFile(file('nums.png'))
  fs.copyFileSync(path.join(kf,'terrain.png'),file('scene.png'))
 }
 const home=sharp(file('home.png'))
 await home.clone().resize(240,240).png().toFile(file('boot.png'))
 await home.clone().resize(240,240).modulate({brightness:river?.61:.73,saturation:.78}).png().toFile(file('page.png'))
}
Promise.all([build(32),build(40)]).catch(e=>{console.error(e);process.exitCode=1})
