"""Verify the paired 01 images and make a single-theme release."""
import struct,sys,zipfile,zlib
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
root=here.parents[2]
build=root/'firmware/starry-five/flow'
sys.path.insert(0,str(root/'doc/round66'))
from bundle import extract_ap,sha
if not __debug__:
    raise RuntimeError('Assertions are required')
data=(build/'u2.bin').read_bytes()
magic,version,length,crc,layout,w,side,stride=struct.unpack('<4s7I',data[:32])
assert (magic,version,length,crc,w,side,stride)==(b'KFNR',1,len(data)-32,zlib.crc32(data[32:]),360,456,512)
assert len(data)<=0x85000
checks=bytearray()
running=0
for start in range(32,len(data),stride):
    running=zlib.crc32(data[start:start+stride],running)
    checks+=struct.pack('<I',running)
files={'01-install-u2.bin':(build/'bk7258_bms_nor_install.bin').read_bytes(),
       '02-all-app.bin':(build/'wb5e_lvgl_pcb1_2_bms_nor.bin').read_bytes(),
       'preview.png':(here/'1.png').read_bytes()}
installer=extract_ap(files['01-install-u2.bin'])
app=extract_ap(files['02-all-app.bin'])
signals=(root/'doc/round66/assets/1/signals.rgb').read_bytes()
assert installer.count(data)==1 and app.count(data[:32])==1 and app.count(checks)==1 and data not in app
assert signals[0]==1 and app.count(signals)==1
for label in ('设置菜单','退出选择','屏幕亮度','主仪表','驻车状态','确认归零','日轮满幅车速','STAR_PWM_FAILED','选择保护板','选择控制器','上页','下页'):
    assert label.encode() in app,label
for label in ('转速 rpm','上一串','长按归零'):
    assert label.encode() not in app,label
with Image.open(here/'1.png') as im:
    assert im.size==(360,360) and im.n_frames==72 and im.info['loop']==0
    ticks=0
    for j in range(im.n_frames):
        im.seek(j)
        assert im.convert('RGBA').getpixel((0,0))[3]==0
        ticks+=im.info['duration']
    assert abs(ticks-4000)<.1
files['lists.png']=(here/'lists.png').read_bytes()
files['overview.png']=(here/'overview.png').read_bytes()
files['README.txt']=f"""BK7258 · 01 星月夜 · 五页版 · 流动星空与村庄光影 · 四行设备列表
PCB1_2 / ST77916 360×360 / 16 MiB PSRAM / U2 8 MiB SPI NOR
仅完成 SDK 编译和 LVGL 主机模拟，尚未上板或实车验证。预览使用模拟数据。
核对硬件与 SHA-256，先备份主控和 U2。不要与旧六页版脚本或其他主题混用。
1. 主控地址 0x0 烧录 01-install-u2.bin。安装器覆盖 U2 自 0x600000 起的资源。
   等待串口 KF_NOR_VERIFY PASS 并核对 crc={crc:08x}。失败时停止并检查日志或恢复备份。
   已经验证为相同星月夜资源的设备可跳过安装器。U2 完整资源 SHA-256 为 {sha(data)}。
2. 主控地址 0x0 单独烧录 02-all-app.bin。两个完整镜像不能拼接。
3. 正反转循环切换 主仪表 ↔ 电芯详情 ↔ 车辆状态 ↔ 驻车状态 ↔ 设置菜单。
   首页短按直接选择设置。电芯无数据时短按进保护板连接。车辆状态短按查看故障。
   驻车状态短按进入校准，默认取消。静止后选择确认归零并短按。
   翻到设置菜单短按开始选择，转动定位，短按进入。退出选择后继续翻页。
   显示设置可改首页读数、亮度、日轮满幅车速。设备管理可连接保护板或控制器。
   日轮满幅车速同时控制星光、卷云、天空与山坡的笔触和屋顶光影。停车或车速丢失时恢复静态。
   设备列表每页最多 4 台。下拉下一页，上滑上一页。转动跨页选择，短按进入绑定确认。
   短按保存，点取消放弃修改。任意页长按 0.7 秒后松开，放弃未保存修改并回首页。
""".encode()
def sums(entries):
    return ''.join(f'{sha(v)}  {k}\n' for k,v in entries.items()).encode()
files['SHA256SUMS']=sums(files)
out=build/'BK7258-PCB1_2-001-StarryNight-5-Flow.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
    for k,v in files.items():
        z.writestr(k,v)
with zipfile.ZipFile(out) as z:
    assert set(z.namelist())==set(files)
    for k,v in files.items():
        assert z.read(k)==v
(build/'SHA256SUMS').write_bytes(sums({out.name:out.read_bytes()}))
print('PASS',out.name,len(files['02-all-app.bin']),f'{crc:08x}',sha(out.read_bytes()))
