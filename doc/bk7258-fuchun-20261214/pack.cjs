// The same landscape and brush digit sheet used in the December 13 design gallery.
const fs=require('fs'), sharp=require('sharp'), {chromium}=require('playwright');
process.chdir(__dirname);
const lines=[], emit=(s)=>lines.push(s);
function array(name,bytes){
 emit('static const uint8_t '+name+'[] = {');
 for(let i=0;i<bytes.length;i+=32)emit(Array.from(bytes.slice(i,i+32)).join(',')+',');
 emit('};');
}
function font(name,height,glyphs){
 const bytes=[],desc=['{0}'],codes=[];
 for(const [ch,w,h,adv,alpha] of glyphs.sort((a,b)=>a[0].charCodeAt()-b[0].charCodeAt())){
  codes.push(ch.charCodeAt()-32);
  desc.push('{'+[bytes.length,adv*16,w,h,0,Math.floor((height-h)/2)].join(',')+'}');
  for(let i=0;i<w*h;i+=2)bytes.push((alpha[i]&240)|(alpha[i+1]>>4));
 }
 array(name+'_bits',bytes);
 emit('static const lv_font_fmt_txt_glyph_dsc_t '+name+'_glyphs[]={'+desc.join(',')+'};');
 emit('static const uint16_t '+name+'_codes[]={'+codes.join(',')+'};');
 emit('static const lv_font_fmt_txt_cmap_t '+name+'_map={.range_start=32,.range_length=65280,.glyph_id_start=1,.unicode_list='+name+'_codes,.list_length='+codes.length+',.type=LV_FONT_FMT_TXT_CMAP_SPARSE_TINY};');
 emit('static const lv_font_fmt_txt_dsc_t '+name+'_data={.glyph_bitmap='+name+'_bits,.glyph_dsc='+name+'_glyphs,.cmaps=&'+name+'_map,.cmap_num=1,.bpp=4,.bitmap_format=LV_FONT_FMT_TXT_PLAIN};');
 emit('const lv_font_t '+name+'={.get_glyph_dsc=lv_font_get_glyph_dsc_fmt_txt,.get_glyph_bitmap=lv_font_get_bitmap_fmt_txt,.line_height='+height+',.base_line=0,.dsc=&'+name+'_data};');
}
(async()=>{
 const b=await chromium.launch({channel:'msedge',headless:true});
 try{
 const page=await b.newPage();
 const bg=await page.evaluate(async src=>{
  const im=new Image();im.src=src;await im.decode();
  const a=document.createElement('canvas');a.width=a.height=360;
  const c=a.getContext('2d');c.imageSmoothingQuality='high';
  c.fillStyle='#000';c.fillRect(0,0,360,360);
  function ring(r,color,w){c.beginPath();c.arc(180,180,r,0,2*Math.PI);c.strokeStyle=color;c.lineWidth=w;c.stroke()}
  c.beginPath();c.arc(180,180,179,0,Math.PI*2);c.clip();
  c.drawImage(im,0,0,360,360);ring(177,'#51473f',3);ring(174,'#f2eddb',1.5);
  return a.toDataURL().split(',')[1];
 },'data:image/png;base64,'+fs.readFileSync('landscape.png','base64'));
 const indexed=await sharp(Buffer.from(bg,'base64')).removeAlpha().png({palette:true,colours:256,dither:0}).toBuffer();
 const rgb=await sharp(indexed).removeAlpha().raw().toBuffer();
 // Bake the home page's basic haze into the I8 palette. Keep the bezel black.
 const baseMist=42;
 emit('#define FC_BASE_MIST '+baseMist);
 const palette=new Map(),out=Buffer.alloc(1024+360*360);
 for(let i=0;i<360*360;i++){
  const color=rgb.readUIntBE(3*i,3);
  if(!palette.has(color)){
   const j=palette.size;palette.set(color,j);
   let blended=0;
   for(const shift of [0,8,16]){
    const channel=(color>>shift)&255, paper=(0xf5e9d7>>shift)&255;
    const v=color===0?0:Math.round((channel*(255-baseMist)+paper*baseMist)/255);
    blended|=v<<shift;
   }
   out.writeUInt32LE(blended+0xff000000,4*j)
  }
  out[1024+i]=palette.get(color);
 }
 array('fc_pixels',out);
 // Pre-rasterize fine ink strokes at build time, including the bamboo veins.
 async function mask(w,h,body){
  const svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w*4+'" height="'+h*4+'" viewBox="0 0 '+w+' '+h+'">'+body+'</svg>';
  return sharp(Buffer.from(svg)).resize(w,h).ensureAlpha().extractChannel('alpha').raw().toBuffer();
 }
 const strokes={
  ' ':[5,''],
  '-':[10,'M0 12 Q4 10 10 11 L9 13 1 14Z'],
  '.':[6,'M1 20 Q2 16 5 18 Q6 22 2 22Z'],
  'A':[16,'M0 20 Q6 9 9 3 L12 4 Q12 12 16 21 L13 21 10 8 3 21Z M4 14 L13 13 14 15 3 16Z'],
  'V':[16,'M0 4 L4 3 Q5 9 7 17 L14 3 16 5 8 21 5 21Z'],
  'P':[16,'M1 21 Q3 9 2 4 Q15 0 15 7 Q16 13 5 14 L4 21Z M5 11 Q13 10 12 7 Q12 4 6 6Z'],
  '%':[18,'M2 21 L14 3 17 4 4 22Z M1 9 C1 2 9 1 9 7 C9 14 1 14 1 9 M3 9 C3 12 7 9 7 7 C7 4 3 5 3 9 M10 18 C10 11 18 10 18 16 C18 23 10 23 10 18 M12 18 C12 21 16 18 16 16 C16 13 12 14 12 18']
 };
 for(const [w,h] of [[70,86],[44,48],[17,24]]){
  const glyphs=[];
  for(let i=0;i<10;i++){
   const alpha=await sharp('digits.png').extract({left:i*152,top:0,width:152,height:168}).resize(w,h,{fit:'fill'}).extractChannel('alpha').raw().toBuffer();
   if(h!==48){
    const src=Buffer.from(alpha);
    for(let y=0;y<h;y++)for(let x=1;x<w;x++){
     const k=y*w+x;
     alpha[k]=Math.max(src[k],Math.round(src[k-1]*(h===86?0.94:0.73)),h===86 && x>1?src[k-2]*0.64:0);
    }
   }
   glyphs.push([String(i),w,h,h===24?16:w-4,alpha]);
  }
  if(h===86)glyphs.push(['-',45,h,48,await mask(45,h,'<path d="M2 43 Q21 37 44 39 L42 46 4 49Z"/>')]);
  if(h===24)for(const [ch,[width,path]] of Object.entries(strokes)){
   const a=await mask(width,h,'<path fill-rule="evenodd" d="'+path+'"/>');
   glyphs.push([ch,width,h,width,a]);
  }
  font('fc_num'+h,h,glyphs);
 }
 // Local origin of each blade is (22,9). Small angle changes follow the rim.
 for(let i=0;i<5;i++){
  const blade='<g transform="rotate('+(i-2)*-11+' 22 9)">'+
   '<path d="M23 9 Q13 1 2 13 Q11 9 23 9" />'+
   '<path opacity=".87" d="M22 9 Q16 5 8 15 Q13 12 22 9"/>'+
   '<path opacity=".6" d="M22 9 Q16 2 8 6 Q17 5 22 9"/></g>';
  array('fc_leaf_'+i,await mask(24,24,blade));
 }
 emit('static const lv_image_dsc_t leaves[] = {');
 for(let i=0;i<5;i++)emit('{.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_A8,.w=24,.h=24,.stride=24},.data_size=576,.data=fc_leaf_'+i+'},');
 emit('};');
 // Rasterize the fine stems as well. Line endpoints otherwise differ by
 // a pixel between LVGL full-frame and partial-area clipping.
 const points=[];
 for(let i=0;i<24;i++){
  const t=i/23,a=(66-126*t)*Math.PI/180;
  const x=Math.round(179.5+171*Math.cos(a)),y=Math.round(179.5+171*Math.sin(a));
  const color=(Math.round(59+107*t)<<8)+Math.round(37+89*t);
  points.push([x,y,Math.round(t*4),'0x'+color.toString(16)]);
  if(i){
   const [px,py]=points[i-1],ox=Math.min(x,px)-1;
   const stem='<path d="M'+(x-ox+.5)+' 1.5 L'+(px-ox+.5)+' '+(py-y+1.5)+'" stroke="black" stroke-linecap="round" stroke-width="1.2"/>';
   array('fc_stem_'+i,await mask(20,20,stem));
  }
 }
 emit('static const lv_image_dsc_t stems[] = {');
 for(let i=1;i<points.length;i++)emit('{.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_A8,.w=20,.h=20,.stride=20},.data_size=400,.data=fc_stem_'+i+'},');
 emit('};');
 emit('static const struct { int16_t x,y; uint8_t blade; uint32_t ink; } bamboo[] = {');
 for(const p of points)emit('{'+p.join(',')+'},');
 emit('};');
 for(const [size,chars] of [[16,'搜索并选择保护板控制器未启用开机自动连接绑定已失败等待重正在尾号设备地址蓝牙忙，请稍后再试服务不可停止秒第次 0123456789ABCDEFPRMOV:-./'],[22,'电池保护板控制器连接温度与故障显示设置驻车姿态'],[14,'电池保护板控制器连接温度与故障显示设置驻车姿态左倾右水平前仰后俯短按返回首页长归零未校准等待稳定行驶中参考值无数据静止时相对仅供总压流单体差离线在线转分剩余量选择保存取消主机进入传感异常当前开机自动搜索波轮切换已绑定偏角，·°0123456789-+.%VACSO /']]){
  const glyphs=await page.evaluate(({size,chars})=>{
    const a=document.createElement('canvas'),c=a.getContext('2d',{willReadFrequently:true});
    const h=size+6, result=[];
    for(const ch of new Set(chars)){
     const face='bold '+size+'px '+(ch.charCodeAt(0)>255?(size===16?'Microsoft YaHei, sans-serif':'SimSun, serif'):'Arial');
     c.font=face;const adv=Math.ceil(c.measureText(ch).width),w=adv+2;
     a.width=w;a.height=h;c.font=face;c.textBaseline='middle';c.fillText(ch,1,h/2+1);
     result.push([ch,w,h,adv,Array.from(c.getImageData(0,0,w,h).data.filter((v,i)=>i%4===3))]);
    }
    return result;
  },{size,chars});
  font('fc_text'+size,size+6,glyphs);
 }
 fs.writeFileSync('fuchun_assets.inc',lines.join('\n')+'\n');
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
