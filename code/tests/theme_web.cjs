// Exercise the offline and embedded browser codec without a device or DOM.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(__dirname+'/../tools/theme_compiler/background.html','utf8');
const ctx={getImageData:()=>({data:new Uint8ClampedArray(360*360*4)}),createImageData:()=>({data:new Uint8ClampedArray(360*360*4)}),putImageData(){}};
const dom=new Map();
function querySelector(id){
    if(!dom.has(id))dom.set(id,{getContext:()=>ctx});
    return dom.get(id);
}
let tick;
const app=vm.runInNewContext(html.split('<script>')[1].split('</script>')[0]+'\n;({preview,encode,load:a=>pack=preview(a)})',
    {document:{querySelector},location:{hostname:''},setInterval:f=>{tick=f;return 1},clearInterval:()=>{}});
assert.equal(querySelector('section').hidden,true);
const pixels=new Uint8Array(360*360*4);
pixels.set([255,0,0,255,0,255,0,255,0,0,255,255]);
const data=app.preview(app.encode(pixels));
assert.equal(data.length,259224);
assert.deepEqual([...data.slice(24,30)],[0,248,224,7,31,0]);
if(process.argv[2])fs.writeFileSync(process.argv[2],data,{flag:'wx'});
data[25]^=1;
assert.throws(()=>app.preview(data));
for(const file of process.argv.slice(3)){
    app.load(new Uint8Array(fs.readFileSync(file)));
    querySelector('#play').onclick();
    for(let i=0;i<9;i++)tick();
    querySelector('#play').onclick();
}
console.log('PASS browser RGB565, export, preview and corruption checks');
