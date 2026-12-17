"""Verify the paired 01 images and make a single-theme release."""
import struct,sys,zipfile,zlib
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
root=here.parents[1]
build=root/'firmware/round66/1'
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
       'preview.png':(here/'home.png').read_bytes()}
installer=extract_ap(files['01-install-u2.bin'])
app=extract_ap(files['02-all-app.bin'])
signals=(root/'doc/round66/assets/1/signals.rgb').read_bytes()
assert installer.count(data)==1 and app.count(data[:32])==1 and app.count(checks)==1 and data not in app
assert signals[0]==1 and app.count(signals)==1 and '车速 km/h'.encode() in app and '转速 rpm'.encode() not in app
for name,duration in [('home',4000),('attitude',4000),('startup',1500)]:
    with Image.open(here/(name+'.png')) as im:
        assert im.is_animated and im.info['loop']==0 and im.size==(360,360)
        ticks=0
        for j in range(im.n_frames):
            im.seek(j)
            pix=im.convert('RGBA')
            assert all(pix.getpixel(pt)[3]==0 for pt in [(0,0),(359,359),(0,359),(359,0)])
            assert pix.getpixel((180,180))[3]==255
            ticks+=im.info['duration']
        assert abs(ticks-duration)<.1
        print(name,im.n_frames,round(ticks))
files['README.txt']=f"""BK7258 · 01 星月夜 · 八页日轮版 · 2026-12-17
PCB1_2 / ST77916 360×360 / 16 MiB PSRAM / U2 8 MiB SPI NOR
预发布版，仅完成 SDK 编译与 LVGL 主机模拟，尚未上板或实车验证。
请先备份主控和 U2，并核对硬件和 SHA-256。不要与旧六页版脚本或其他主题混用。
1. 主控地址 0x0 烧录 01-install-u2.bin。安装器会覆盖 U2 从 0x600000 开始的主题资源。
   等待串口 KF_NOR_VERIFY PASS，核对 crc={crc:08x}。失败时停止，检查日志或恢复备份。
2. 确认资源后，从主控地址 0x0 烧录同包的 02-all-app.bin。两个完整镜像分开使用，不拼接。
3. 第 7 页调节日轮达到最大尺寸的车速，范围 30–140 km/h，每格 5。短按编辑，再短按保存，长按取消。
   从首页反向滚动一格进入第 8 页。静置后长按归零。preview.png 为模拟预览，演示数据不能用于行车。
""".encode()
def sums(entries):
    return ''.join(f'{sha(v)}  {k}\n' for k,v in entries.items()).encode()
files['SHA256SUMS']=sums(files)
out=build/'BK7258-PCB1_2-001-StarryNight-20261217.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
    for k,v in files.items():
        z.writestr(k,v)
with zipfile.ZipFile(out) as z:
    assert set(z.namelist())==set(files)
    for k,v in files.items():
        assert z.read(k)==v
folder=root/'releases/StarryNight/20261217'
folder.mkdir(parents=True,exist_ok=True)
(folder/'SHA256SUMS').write_bytes(sums({out.name:out.read_bytes(),**files}))
print('PASS',out.name,len(files['02-all-app.bin']),f'{crc:08x}',sha(out.read_bytes()))
