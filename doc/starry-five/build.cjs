// Run with Node from the repository. Embed the existing dashboard art for offline use.
const fs=require('node:fs')
const {shapes}=require('../../code/scripts/round66_signals.cjs')
process.chdir(__dirname)
const data=(bytes,type='png')=>'data:image/'+type+';base64,'+bytes.toString('base64')
const assets={sky:data(fs.readFileSync('../bk7258-free-dials-20261214/assets/01.webp'),'webp')}
for(const id of ['home','scene','nums'])assets[id]=data(fs.readFileSync('../round66/assets/1/'+id+'.png'))
const symbols=shapes([1,'星轨与金晕','star','round','orbit','pearl','star','061c43','ffc744','fff5ad'])
symbols.forEach((buf,i)=>assets['sig'+i]=data(buf,'svg+xml'))
const flow=require('./flow.cjs')
const read=f=>fs.readFileSync(f,'utf8')
fs.writeFileSync('index.html',read('layout.html').replace('/*ASSETS*/',JSON.stringify(assets)).replace('/*SCRIPT*/',()=>'const skyFlow='+JSON.stringify(flow)+';\n'+read('dial.js')+'\n'+read('map.js')+'\n'+read('controls.js')))
