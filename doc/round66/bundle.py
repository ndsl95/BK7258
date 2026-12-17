"""Validate actual SDK flash images and export one matching pair per ZIP."""
import hashlib
import os
import json
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import struct
import zipfile
import zlib

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[1] / 'firmware/round66'
PACKAGES = OUT/'packages'
IDS = range(43,109)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def extract_ap(flash):
    if not 0x165000 < len(flash) <= 0x2fd000:
        raise ValueError('Invalid flash bounds')
    ap = flash[0x165000:]
    return b''.join(ap[i:i+32] for i in range(0,len(ap),34))


def export(i):
    directory = OUT/str(i)
    name = json.loads((HERE/'assets'/str(i)/'theme.json').read_text())['name']
    blob = (directory/'u2.bin').read_bytes()
    magic, version, length, crc, layout, width, side, stride = struct.unpack('<4s7I',blob[:32])
    assert (magic, version, length, width, side, stride)==(b'KFNR',1,len(blob)-32,360,456,512)
    assert len(blob)<=0x85000
    running = 0
    checks = bytearray()
    for offset in range(32,len(blob),stride):
        running = zlib.crc32(blob[offset:offset+stride],running)
        checks += struct.pack('<I',running)
    assert running == crc
    installer = (directory/'bk7258_bms_nor_install.bin').read_bytes()
    firmware = (directory/'wb5e_lvgl_pcb1_2_bms_nor.bin').read_bytes()
    a, b = extract_ap(installer), extract_ap(firmware)
    # A matching U2 header alone cannot distinguish an old controller page.
    assert '车速 km/h'.encode() in b and '挡位'.encode() in b and '转速 rpm'.encode() not in b
    assert a.count(blob)==1 and a.count(blob[:32])==1
    assert b.count(blob[:32])==1 and b.count(checks)==1 and blob not in b
    for other in IDS:
        if i==other:
            continue
        with (OUT/str(other)/'u2.bin').open('rb') as file:
            header = file.read(32)
        assert header not in a and header not in b
    archive = PACKAGES/f'BK7258-{i}-{name}.zip'
    if 67 <= i <= 78:
        events=(HERE/'assets'/str(i)/'speed.bar').read_bytes()
        assert events[:32]==blob[:32] and b.count(events[32:])==1
    if i!=61 and not 67<=i<=78:
        pointer=(HERE/'assets'/str(i)/'pointer.rgb').read_bytes()
        assert len(pointer)==7745 and pointer[0]==i and b.count(pointer)==1
    pilot = i in (47,72,79,85)
    if not pilot:
        icons=(HERE/'assets'/str(i)/'signals.rgb').read_bytes()
        assert len(icons)==14092 and icons[0]==i and b.count(icons)==1
    preview=(HERE/'motion'/f'{i}.png').read_bytes()
    assert preview.startswith(b'\x89PNG\r\n\x1a\n') and b'acTL' in preview
    contents = {'01-install-u2.bin':installer,'02-all-app.bin':firmware,
                'preview.png':preview}
    contents['README.txt'] = f"""BK7258  {i} {name}
PCB1_2 / ST77916 360×360 / 16 MiB PSRAM / U2 8 MiB
本地验证版。预览为 LVGL 模拟数据，未在实板或实车验证。
preview.png 为动态 PNG，使用模拟数据演示加减速。固件由车速和计时驱动绘制。
更换前备份主控原固件及 U2 原主题。先核对模组、PSRAM 和 U2 容量。
01-install-u2.bin 是临时安装器，覆盖 U2 主题区。等待串口出现 KF_NOR_VERIFY PASS 并核对 crc={crc:08x}。
失败时停止，排查存储或恢复备份。与当前 U2 内容完全相同才可跳过安装。
02-all-app.bin 是本主题唯一运行固件。两份镜像都是主控完整镜像，从 0x0 分两次使用，不拼接、不混用。
第 7 页调节动效满幅速度，短按进入、滚动修改、短按保存、长按取消。
首页向前翻一页进入第 8 页驻车姿态，使用静止相对角度。
""".encode('utf8')
    contents['SHA256SUMS'] = ''.join(f'{sha(data)}  {key}\n' for key,data in contents.items()).encode()
    if not pilot or os.getenv('ROUND_RETAIN_APPROVED')!='1':
        with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
            for key,data in contents.items():
                z.writestr(key,data)
    with zipfile.ZipFile(archive) as z:
        assert set(z.namelist())==set(contents)
        for key,data in contents.items():
            assert z.read(key)==data
    return dict(id=i,name=name,crc32=f'{crc:08x}',file=archive.name,sha256=sha(archive.read_bytes()),
                installer=sha(installer),application=sha(firmware),size=len(blob))


if __name__=='__main__':
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    PACKAGES.mkdir(parents=True,exist_ok=True)
    with ProcessPoolExecutor(max_workers=6) as pool:
        items=list(pool.map(export,IDS))
    for key in ('sha256','installer','application','crc32'):
        assert len({item[key] for item in items})==66
    (PACKAGES/'SHA256SUMS').write_text(''.join(f"{r['sha256']}  {r['file']}\n" for r in items))
    (HERE/'manifest.json').write_text(json.dumps(items,ensure_ascii=False,indent=2)+'\n')
    print('PASS 66 distinct applications, installers, CRCs and verified archives')
