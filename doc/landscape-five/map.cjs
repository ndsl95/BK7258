// Group host captures and label real navigation paths. No synthetic dial data.
const fs=require('node:fs'),path=require('node:path')
const {chromium}=require('playwright')
process.chdir(__dirname)
async function make(page,id){
 const dir=String(id),river=id===32,accent=river?'#91e3c3':'#ffab72'
 const art=n=>'data:image/png;base64,'+fs.readFileSync(dir+'/frames/'+n+'.png','base64')
 const card=(n,label)=>'<div><img src="'+art(n)+'"><span>'+label+'</span></div>'
 const arrow='<b>→</b>'
 const flow=items=>items.map(([i,s])=>card(i,s)).join(arrow)
 const root=[[1,'01  主仪表'],[2,'02  电芯详情'],[3,'03  车辆状态'],[4,'04  驻车状态'],[5,'05  设置菜单']]
 const branches=[
  ['03  车辆状态',[[31,'故障详情']]],['04  驻车状态',[[41,'姿态校准']]],
  ['05  显示设置',[[51,'选择项目'],[511,'首页读数'],[512,'屏幕亮度'],[513,river?'江风满幅车速':'喷发速度']]],
  ['05  设备管理',[[52,'选择设备类型'],[521,'保护板连接'],[522,'控制器连接']]],
  ['05  系统信息',[[53,'系统信息']]]]
 const row=(title,body)=>'<section><strong>'+title+'</strong>'+arrow+body+'</section>'
 const choices=branches.map(([title,items])=>row(title,items.length>1?card(...items[0])+arrow+items.slice(1).map(x=>card(...x)).join('<em>或</em>'):card(...items[0]))).join('')
 await page.setContent(`<!doctype html><meta charset="utf-8"><style>
 *{box-sizing:border-box}body{background:#091320;color:#f6f8ff;font:25px "Microsoft YaHei",sans-serif;margin:0;padding:45px 65px;width:1560px}
 h1{font-size:46px;letter-spacing:2px;margin:0 0 15px}p{color:#ccdae5;margin:0 0 22px;line-height:1.6}
 h2{color:${accent};font-size:30px;border-top:1px solid #3a495c;padding-top:25px;margin:26px 0 0}
 section,main{display:flex;align-items:center;gap:22px;padding:17px 0}section+section{border-top:1px solid #213342}main{justify-content:space-between}div{text-align:center}img{width:202px;display:block;margin:0 auto 10px}span{white-space:nowrap}strong{width:196px}b{color:${accent};font-size:45px}em{color:#a1b3cb;font-style:normal;margin:0 10px}
 </style><h1>${id}　${river?'富春山居图':'凯风快晴'}　·　五页操作图</h1>
 <p>转动滚轮或左右滑动，首尾循环。短按进入，长按 0.7 秒后松开回首页，放弃未保存的调整。</p>
 <main>${root.map(x=>card(...x)).join('<b>↔</b>')}</main>
 <h2>短按进入二级页　／　设置菜单下的三级选项</h2>
 ${choices}
 <h2>设备管理　／　搜索、选择和确认</h2>
 ${[0,1].map(j=>row(j?'控制器连接':'保护板连接',flow([[571+j,'搜索中'],[541+j,'每页最多 4 台'],[551+j,'确认绑定']]))).join('')}
 <p>下拉看下一页，上滑看上一页。转动滚轮也可跨页。绑定和校准默认选中返回或取消。</p>
 <h2>快捷入口</h2><p>首页短按 → 设置选择　　左下图标 → 控制器　　右下图标 → 保护板<br>电芯无数据时短按 → 保护板连接　　连接页返回 → 原入口</p>
 <p>PCB1_2　/　LVGL 主机模拟　/　模拟数据</p>`)
 await page.evaluate(()=>Promise.all([...document.images].map(im=>im.decode())))
 await page.screenshot({fullPage:true,path:dir+'/navigation.png'})
}
;(async()=>{const browser=await chromium.launch({channel:'msedge'})
 try{const page=await browser.newPage({viewport:{width:1560,height:900}})
 for(const id of [32,40])await make(page,id)}finally{await browser.close()}})().catch(e=>{console.error(e);process.exitCode=1})
