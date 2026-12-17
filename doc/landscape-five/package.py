"""Check each paired five-page app and installer, and generate its own manifest."""
import struct,sys,zipfile,zlib
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
root=here.parents[1]
sys.path.insert(0,str(root/'doc/round66'))
from bundle import extract_ap,sha
if not __debug__:
    raise RuntimeError("Assertions are required")

def package(i,title,slug,label):
    art=here/str(i)
    build=root/'firmware/landscape-five'/str(i)
    data=(build/'u2.bin').read_bytes()
    magic,version,n,crc,layout,w,side,stride=struct.unpack('<4s7I',data[:32])
    assert (magic,version,n,crc,w,side,stride)==(b'KFNR',1,len(data)-32,zlib.crc32(data[32:]),360,456,512)
    assert len(data)<=0x85000
    running=0
    checks=bytearray()
    for start in range(32,len(data),stride):
        running=zlib.crc32(data[start:start+stride],running)
        checks+=struct.pack('<I',running)
    files={'01-install-u2.bin':(build/'bk7258_bms_nor_install.bin').read_bytes(),
           '02-all-app.bin':(build/'wb5e_lvgl_pcb1_2_bms_nor.bin').read_bytes()}
    installer=extract_ap(files['01-install-u2.bin'])
    app=extract_ap(files['02-all-app.bin'])
    assert installer.count(data)==1 and app.count(data[:32])==1 and app.count(checks)==1 and data not in app
    signals=(root/'doc/round66/assets'/str(i)/'signals.rgb').read_bytes()
    assert signals[0]==i and app.count(signals)==1
    for text in (title,label,'设置菜单','屏幕亮度','驻车状态','确认归零','选择保护板','选择控制器','上页','下页'):
        assert text.encode() in app,text
    for text in ('星月夜','凯风快晴' if i==32 else '富春山居图','单串详情'):
        assert text.encode() not in app,text
    for stem in (str(i),str(i)+'-bg','startup','attitude'):
        p=art/(stem+'.png')
        with Image.open(p) as im:
            assert im.size==(360,360) and im.n_frames>=30 and im.info['loop']==0
            ms=0
            for j in range(im.n_frames):
                im.seek(j)
                assert im.convert('RGBA').getpixel((0,0))[3]==0
                ms+=im.info['duration']
            assert abs(ms-(1500 if stem=='startup' else 4000))<1
        files[p.name]=p.read_bytes()
    for name in ['navigation.png','lists.png']:
        files[name]=(art/name).read_bytes()
    files['README.txt']=f"""BK7258 · {i} {title} · 五页预发布版
PCB1_2 / ST77916 360 × 360 / 16 MiB PSRAM / 8 MiB U2 SPI NOR
已编译并完成 LVGL 主机模拟，尚未上板或实车验证。图中数值均为模拟数据。

核对硬件和 SHA-256，先备份主控和 U2。只使用本 ZIP 的配套镜像，不能混用旧版脚本。
1. 在主控地址 0x0 写入 01-install-u2.bin。它会覆盖 U2 自 0x600000 起的主题资源。
   等待串口 KF_NOR_VERIFY PASS 并核对 crc={crc:08x}。失败时停止，检查日志或恢复备份。
   U2 资源 SHA-256 为 {sha(data)}。
2. 在主控地址 0x0 单独写入 02-all-app.bin。安装器和运行固件不能拼接。
3. 开机后检查五页顺序。主仪表 ↔ 电芯详情 ↔ 车辆状态 ↔ 驻车状态 ↔ 设置菜单。
   首页短按直达设置选择。转动滚轮选择，短按进入。显示设置可改读数、亮度、{label}。
   设备管理下可搜索保护板和控制器，每页 4 台，下拉下一页，上滑上一页，滚轮也可跨页。
   静止时短按驻车状态进入校准，默认取消，需选中确认归零再短按。任意页长按 0.7 秒后松开回首页。
   详见 navigation.png。设备连接、断电保存、姿态精度和实车读数仍须验证。
""".encode()
    def sums(entries):
        return ''.join(f'{sha(v)}  {k}\n' for k,v in entries.items()).encode()
    files['SHA256SUMS']=sums(files)
    out=build/f'BK7258-PCB1_2-{i:03d}-{slug}-5.zip'
    with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=3) as z:
        for k,v in files.items():
            z.writestr(k,v)
    with zipfile.ZipFile(out) as z:
        assert z.testzip() is None and set(z.namelist())==set(files)
        for k,v in files.items():
            assert z.read(k)==v
    (build/'SHA256SUMS').write_bytes(sums({out.name:out.read_bytes()})+sums(files))
    print('PASS',out.name,len(app),f'{crc:08x}',sha(out.read_bytes()))

package(32,'富春山居图','Fuchun','江风满幅车速')
package(40,'凯风快晴','Kaifeng','喷发速度')
