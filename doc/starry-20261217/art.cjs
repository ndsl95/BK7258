// Generate Starry Night's single-theme resources from the existing artwork.
const sharp=require('sharp'),fs=require('node:fs'),path=require('node:path')
const {shapes,pack}=require('../../code/scripts/round66_signals.cjs')
const root=path.join(__dirname,'../round66/assets/1')
const source=path.join(__dirname,'../bk7258-free-dials-20261214/assets/01.')
const out=f=>path.join(root,f)
const polar=(i,r)=>{
 const a=(151+i*238/80)*Math.PI/180
 return [180+r*Math.cos(a),180+r*Math.sin(a)].map(Math.round)
}
const svg=s=>Buffer.from('<svg width="360" height="360" xmlns="http://www.w3.org/2000/svg">'+s+'</svg>')
async function main(){
 fs.mkdirSync(root,{recursive:true})
 const points=Array.from({length:81},(_,i)=>polar(i,161))
 const spec={id:1,name:'星月夜',light:false,accent:'#ffd35e',hot:'#ff492a',focus:[237,93],
   speed:[180,177,76,151],lamp:[133,101,1],gear:[162,101,24],read:[118,266,240,266,22],
   devices:[117,243,309],points,max_kmh:160}
 fs.writeFileSync(out('theme.json'),JSON.stringify(spec,null,1)+'\n')
 let rim=''
 for(const [stroke,width] of [['#0a1e39',3],['#ffe896',1.3]]){
  rim+='<path d="M'+polar(0,167).join(' ')+' A167 167 0 1 1 '+polar(80,167).join(' ')+'" stroke="'+stroke+'" stroke-width="'+width+'" fill="none"/>'
 }
 for(let i=0;i<=80;i++){
  const d='M'+polar(i,162).join(' ')+' L'+polar(i,i%10===0?148:i%5===0?153:157).join(' ')
  for(const [col,w] of [['#061830',3.6],['#fff4c4',i%10===0?2.6:1.45]])
    rim+='<path d="'+d+'" stroke="'+col+'" stroke-width="'+w+'" stroke-linecap="round"/>'
  if(i%20===0){
    const [x,y]=polar(i,129)
    for(const s of ['stroke="#051830" stroke-width="3.4"','fill="#fff4d7"'])
     rim+='<text x="'+x+'" y="'+(y+5)+'" text-anchor="middle" font-family="Arial" font-weight="bold" font-size="15" '+s+'>'+i*2+'</text>'
  }
 }
 const crop=()=>sharp(source+'webp').extract({left:64,top:0,width:641,height:641})
 await crop().resize(360,360).composite([{input:svg(rim+'<text x="180" y="237" text-anchor="middle" font-family="Arial" font-size="19" font-weight="bold" paint-order="stroke" stroke="#061832" stroke-width="3.5" fill="#fff5d6">km/h</text><text x="180" y="237" text-anchor="middle" font-family="Arial" font-size="19" font-weight="bold" fill="#fff5d6">km/h</text>')}]).png().toFile(out('home.png'))
 await crop().resize(240,240).png().toFile(out('boot.png'))
 // Keep the cypress along the rim and the village below the data.
 await sharp(source+'webp').extract({left:94,top:0,width:641,height:641}).resize(240,240).png().toFile(out('page.png'))
 await sharp(source+'webp').extract({left:140,top:100,width:540,height:540}).resize(456,456).png().toFile(out('scene.png'))
 await sharp(source+'png').resize(820,100,{fit:'fill'}).png().toFile(out('nums.png'))
 const icons=shapes([1,'星轨与金晕','star','round','orbit','pearl','star','061c43','ffc744','fff5ad'])
 fs.writeFileSync(out('signals.rgb'),Buffer.concat([Buffer.from([1,0,0,29]),...await Promise.all(icons.map(pack))]))
}
main().catch(e=>{console.error(e);process.exitCode=1})
