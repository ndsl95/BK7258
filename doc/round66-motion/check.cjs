const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const {chromium}=require('playwright'),sharp=require('sharp')
const root=path.resolve(__dirname,'../..'),dir=path.join(root,'doc/showcase/round66')
const md=fs.readFileSync(path.join(root,'README.md'),'utf8')
const ids=Array.from(md.matchAll(/round66\/home\/(\d+)\.png/g),m=>Number(m[1]))
assert.deepEqual(ids,Array.from({length:66},(_,j)=>j+43))
assert.equal([...md.matchAll(/themes\/gallery\/\d+\.png/g)].length,39)
async function test(){
 const browser=await chromium.launch({channel:'msedge',headless:true})
 try{
  const page=await browser.newPage({viewport:{width:1366,height:860},acceptDownloads:true})
  const errors=[];page.on('pageerror',e=>errors.push(e.message))
  await page.goto(pathToFileURL(path.join(dir,'index.html')).href)
  assert.equal(await page.locator('#view').inputValue(),'0')
  assert.equal(await page.locator('main img').count(),66)
  for(const width of [1366,375]){
   await page.setViewportSize({width,height:860})
   await page.selectOption('#category','3')
   assert.equal(await page.locator('main img').count(),12)
   await page.fill('input','钱江')
   await page.click('main button')
   assert.equal(await page.locator('dialog a').textContent(),'保存动图')
   assert.equal(await page.evaluate(()=>document.body.scrollWidth),width)
   assert(await page.locator('dialog').evaluate(d=>d.clientWidth===d.scrollWidth))
   const [download]=await Promise.all([page.waitForEvent('download'),page.click('dialog a')])
   assert(download.suggestedFilename().endsWith('.png'))
   assert(fs.readFileSync(await download.path()).equals(fs.readFileSync(path.join(dir,'home/72.png'))))
   await page.keyboard.press('ArrowRight')
   await page.click('nav button[value="1"]')
   assert.equal(await page.locator('dialog a').textContent(),'保存画面')
   await page.click('nav button[value="7"]')
   await page.click('#close')
   await page.fill('input','')
  }
  assert.equal(await page.evaluate(async()=>{
   let n=0
   for(let i=43;i<=108;i++)await Promise.all(pages.map(async ([p])=>{
    const img=new Image();img.src=path(i,p);await img.decode()
    if(img.naturalWidth===360&&img.naturalHeight===360)n++
   }))
   return n
  }),66*17)
  assert.deepEqual(errors,[])
  await page.setViewportSize({width:1080,height:1080})
  for(let k=0;k<66;k+=36){
   const group=ids.slice(k,k+36)
   await page.setContent('<style>body{margin:0;display:grid;grid-template-columns:repeat(6,180px)}</style>'+
    group.map(i=>'<img width="180" height="180" src="'+pathToFileURL(path.join(dir,'home',i+'.png')).href+'">').join(''))
   await page.evaluate(()=>Promise.all([...document.images].map(i=>i.decode())))
   const shot=async()=>sharp(await page.screenshot()).removeAlpha().raw().toBuffer()
   const a=await shot()
   await page.waitForTimeout(830)
   const b=await shot()
   for(const [j,id] of group.entries()){
    const start=((j%6)*180+Math.floor(j/6)*180*1080)*3
    assert.equal(a[start],255)
    let changed=0
    for(let y=0;y<180;y++)for(let x=0;x<180;x++){
     const p=start+(y*1080+x)*3
     if(Math.abs(a[p]-b[p])+Math.abs(a[p+1]-b[p+1])+Math.abs(a[p+2]-b[p+2])>42)changed++
    }
    assert(changed>100,'No motion in '+id)
   }
  }
  console.log('PASS 66 playing APNGs, 1122 viewer images, 375/1366 px, search, download, static pages')
 }finally{await browser.close()}
}
test().catch(e=>{console.error(e.message.slice(0,450));process.exitCode=1})
