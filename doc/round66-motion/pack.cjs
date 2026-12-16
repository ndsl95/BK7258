// Refresh the self-contained viewer without replacing static comparison pages.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const gallery=path.resolve(__dirname,'../showcase/round66')
const target=path.join(gallery,'index.html')
let html=fs.readFileSync(target,'utf8')
if(!html.includes('const animations=[')){
 html=html.replace("const pages=[[1,'行车首页']", "const pages=[[0,'动态首页'],[1,'原版静帧']")
  .replace('j<8?0:1','j<9?0:1')
  .replace('const path=(i,p)=>images[pics[i][p]];','const animations=[\n];\nconst path=(i,p)=>Number(p)===0?animations[i-43]:images[pics[i][p]];')
  .replace(")[1]+'.webp';",")[1]+(p===0?'.png':'.webp');")
  .replace('可用左右方向键切换主题，保存当前模拟画面。预览仅供查看，不含固件。','左右键切换主题。动态首页每 4 秒循环一次，选「原版静帧」可查看原始布局。动效为主机预览，未上板。')
  .replace(" $('dialog img').src=path(i,p);"," $('dialog img').src=path(i,p);\n $('dialog a').textContent=p===0?'保存动图':'保存画面';")
  .replace('LVGL 主机模拟　·　360 × 360　·　尚未上板','动态首页　·　360 × 360　·　LVGL 主机模拟')
}
const start=html.indexOf('const animations=[\n'),stop=html.indexOf('];\nconst path=',start)
assert(start>0 && stop>start && html.includes("p===0?'.png'"))
const images=Array.from({length:66},(_,j)=>{
 const data=fs.readFileSync(path.join(gallery,'home',j+43+'.png'))
 assert(data.includes(Buffer.from('acTL')))
 return JSON.stringify('data:image/png;base64,'+data.toString('base64'))
})
html=html.slice(0,start)+'const animations=[\n'+images.join(',\n')+'\n'+html.slice(stop)
fs.writeFileSync(target,html)
console.log('Viewer bytes',Buffer.byteLength(html))
