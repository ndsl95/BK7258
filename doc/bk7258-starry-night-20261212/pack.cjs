// Convert rendered layers into inputs for the two original project packers.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),zlib=require('node:zlib');
const {execFileSync}=require('node:child_process'),sharp=require('sharp'),assert=require('node:assert/strict');
process.chdir(__dirname);
const py=process.env.PYTHON||'python',dir=fs.mkdtempSync(path.join(os.tmpdir(),'starry-nor-'));
const hex=Array.from({length:256},(_,v)=>'0x'+v.toString(16).padStart(2,'0'));
const init=buf=>Array.from(buf,v=>hex[v]).join(',');
const run=(script,...args)=>execFileSync(py,['-B','../../code/scripts/pack_'+script+'.py',...args],{stdio:'inherit'});
async function dashboard(){
  const rows=[];
  for(const k of ['backplate','illuminated',...Array.from({length:10},(_,i)=>'digit'+i)]){
    const {data,info}=await sharp('layers/'+k+'.png').ensureAlpha().raw().toBuffer({resolveWithObject:true});
    const alpha=k.startsWith('digit'),name='hyperx_'+k.replace('digit','digit_'),w=info.width,h=info.height,n=w*h;
    const bytes=Buffer.alloc(n*(alpha?3:2));
    for(let i=0;i<n;i++){
      const [r,g,b,a]=data.subarray(i*4,i*4+4);
      bytes.writeUInt16LE(((r>>3)<<11)|((g>>2)<<5)|(b>>3),i*2);
      if(alpha)bytes[2*n+i]=a
    }
    rows.push('static const uint8_t '+name+'_data[] = {'+init(bytes)+'};',
      'const lv_image_dsc_t '+name+' = { .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565'+(alpha?'A8':'')+', .w = '+w+', .h = '+h+', .stride = '+2*w+' }, .data_size = sizeof('+name+'_data), .data = '+name+'_data };')
  }
  const src=path.join(dir,'dashboard.c');fs.writeFileSync(src,rows.join('\n'));
  run('hyperx_assets',src,'nor/hyperx_dashboard_assets.bin','nor/hyperx_nor_pack.h')
}
async function indexed(k){
  const png=await sharp('layers/'+k+'.png').removeAlpha().png({palette:true,colours:256,dither:0,effort:7}).toBuffer();
  const data=await sharp(png).removeAlpha().raw().toBuffer(),colors=new Map(),out=Buffer.alloc(1024+360*360);
  assert.equal(data.length,360*360*3);
  for(let i=0;i<360*360;i++){
    const rgb=data.readUIntBE(i*3,3);
    if(!colors.has(rgb)){
      const idx=colors.size;assert(idx<256);colors.set(rgb,idx);
      out.writeUInt32LE(0xff000000+rgb,4*idx)
    }
    out[1024+i]=colors.get(rgb)
  }
  if(k==='bms'){
    const src=path.join(dir,'bms.inc');fs.writeFileSync(src,init(out));
    run('bms_backdrop',src,'nor/bms_backdrop_assets.bin','nor/bms_nor_pack.h')
  }else fs.writeFileSync('layers/shared.i8',out)
}
function check(file,tag,offset,size,header,prefix){
  const b=fs.readFileSync('nor/'+file+'.bin'),meta=fs.readFileSync('nor/'+header+'.h','utf8');
  assert.equal(b.length,size);assert.equal(b.toString('ascii',0,4),tag);
  const crc=zlib.crc32(b.subarray(32));assert.equal(b.readUInt32LE(offset),crc);
  const list=meta.split(prefix+'_NOR_PREFIX_CRC_INITIALIZER')[1].split('}')[0].match(/0x[0-9a-f]+/g);
  let acc=0,j=0;
  for(let i=32;i<b.length;i+=512){acc=zlib.crc32(b.subarray(i,i+512),acc);assert.equal(Number(list[j++]),acc)}
  assert.equal(j,list.length);return {file,size,crc32:crc.toString(16).padStart(8,'0'),prefixes:j}
}
(async()=>{
  fs.mkdirSync('nor',{recursive:true});
  try{
    await dashboard();await indexed('bms');await indexed('shared');
    const result=[check('hyperx_dashboard_assets','HXPI',16,543552,'hyperx_nor_pack','HYPERX'),check('bms_backdrop_assets','BMSI',28,130656,'bms_nor_pack','BMS')];
    console.log(result);fs.writeFileSync('nor/verification.json',JSON.stringify(result,null,2)+'\n')
  }finally{
    for(const file of ['dashboard.c','bms.inc']){const src=path.join(dir,file);if(fs.existsSync(src))fs.unlinkSync(src)}
    fs.rmdirSync(dir)
  }
})().catch(e=>{console.error(e);process.exitCode=1})
