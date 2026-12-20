"""PCB1_2 bench installer. Requires Python 3.10+, pyserial and BKFIL bk_loader."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import tempfile
import time
import zlib

ROOT = Path(__file__).resolve().parent
DOWNLOAD, STAGE, CHUNK = 0x2fd000, 0x2fe000, 0x1fe000
BASE, ANIM, SKY, RIM = 526880, 6955944, 1839568, 539976
FLASH = 0x800000
FF = b'\xff'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def package(root):
    manifest = json.loads((root/'manifest.json').read_text('utf8'))
    files = []
    for name in ('app.bin', 'bridge.bin', 'WiFi-OTA.bin'):
        data = (root/name).read_bytes()
        require(digest(data) == manifest[name], '校验失败 ' + name)
        files.append(data)
    app, bridge, ota = files
    require(all(0x165000 < len(x) <= DOWNLOAD for x in (app, bridge)), '主控镜像长度错误')
    require(app[:0x11000] == bridge[:0x11000], '引导和分区表不匹配')
    magic, total, program = struct.unpack_from('<8sII', ota)
    full = magic == b'BK21OTA5'
    art = BASE + (ANIM+SKY+RIM if full else 0)
    require((full or magic == b'BK21OTA6') and total == len(ota) == 80+art+program
            and 4096 < program <= 0x1e0000 and ota[80+art:84+art] == b'RBL\0'
            and hashlib.sha256(ota[80:]).digest() == ota[16:48], 'OTA 文件不匹配')
    parts = [(0x600000, ota[80:80+BASE])]
    scenes = []
    if full:
        pos = 80+BASE
        parts.append((0x800000, ota[pos:pos+ANIM]))
        pos += ANIM
        scenes = [(0x510000, ota[pos:pos+SKY]), (0x6d2000, ota[pos+SKY:pos+SKY+RIM])]
    return app, bridge, parts, scenes


def batches(parts):
    for start, data in parts:
        for i in range(0, len(data), CHUNK):
            block = data[i:i+CHUNK]
            crc = zlib.crc32(block)
            header = struct.pack('<4I', 0x32553242, start+i, len(block), crc)
            header += struct.pack('<I', zlib.crc32(header))
            yield (start+i, len(block), crc), header.ljust(4096, FF) + block.ljust((len(block)+4095)&~4095, FF)


def check_board(old, app):
    require(len(old) == FLASH, '需要 8 MiB 主控')
    boot = old[:0x11000]
    require(boot in (app[:0x11000], FF*len(boot)), '引导或分区未知，停止。仅支持空白板或相同 v5 分区')
    require(old[DOWNLOAD:DOWNLOAD+4096] == FF*4096, '下载首扇区非空，请先核对是否有待升级程序')
    for addr in (0x4fd000, 0x4fe000):
        s = old[addr:addr+4096]
        if s == FF*4096:
            continue
        magic, seq, flags, check = struct.unpack_from('<4I', s)
        require(magic == 0x344d4854 and flags in (0,2,4,5,6,7)
                and check == (~(magic ^ seq ^ (flags*0x9e3779b9)) & 0xffffffff)
                and s[16:] == FF*4080, '主题记录区有未知数据，停止')


def install(io, bundle):
    app, bridge, parts, scenes = bundle
    old = io.read('backup', FLASH)
    check_board(old, app)
    for j, (expected, data) in enumerate(batches(parts)):
        print('U2 0x%06X  %d bytes' % expected[:2], flush=True)
        if j == 0:
            io.write(0, bridge.ljust(STAGE, FF)+data)
        else:
            io.write(STAGE, data)
        io.wait_batch(expected)
    for addr, data in scenes:
        end = addr+len(data)
        io.write(addr, data+old[end:(end+4095)&~4095])
        # BKFIL resets into the bridge again. Wait until it releases U2.
        io.wait_batch(expected)
    # Commit only after all U2 readbacks. Reset the two dedicated selection slots.
    magic, seq, flags = 0x344d4854, 1, 5
    check = ~(magic ^ seq ^ (flags*0x9e3779b9)) & 0xffffffff
    record = struct.pack('<4I', magic, seq, flags, check)
    final = app.ljust(0x4fd000, FF) + record.ljust(8192, FF)
    io.write(0, final)
    after = io.read('verify', 0x756000 if scenes else DOWNLOAD)
    require(after[:len(app)] == app and after[len(app):DOWNLOAD] == FF*(DOWNLOAD-len(app)), '主程序回读失败')
    for addr, data in scenes:
        require(after[addr:addr+len(data)] == data, '动画回读失败')
    print('主控与 U2 数据已核对，等待启动自检', flush=True)
    io.wait_boot()


class Loader:
    def __init__(self, tool, port, folder):
        self.tool, self.port, self.folder = tool, port, folder

    def run(self, op, *args):
        from serial.tools.list_ports import comports
        require(any((p.device,p.hwid)==(self.port.device,self.port.hwid) for p in comports()), '串口已变化')
        cmd = [self.tool, op, '-p', self.port.device, '-b', '921600', *args, '-r']
        result = subprocess.run(cmd, cwd=self.folder, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=600)
        with (self.folder/'loader.log').open('ab') as log:
            log.write(result.stdout)
        require(result.returncode == 0 and (op != 'download' or b'complete, all pass.' in result.stdout),
                'BKFIL 操作未通过，查看 loader.log')

    def read(self, name, size):
        print('串口读取主控', name, flush=True)
        self.run('read', '-f', f'{name}.bin@0x0-{size:#x}')
        path, = self.folder.glob(name+'*.bin')
        data = path.read_bytes()
        require(len(data)==size, '串口读取长度不符')
        (self.folder/(name+'.sha256')).write_text(digest(data)+'  '+path.name+'\n')
        return data

    def write(self, addr, data):
        print(f'主控 0x{addr:06X}  {len(data)} bytes', flush=True)
        path = self.folder/'transfer.bin'
        path.write_bytes(data)
        self.run('download', '-i', str(path), '-s', hex(addr), '-e', '0')

    def lines(self, seconds):
        import serial
        port = serial.Serial(None, baudrate=115200, timeout=.4)
        port.dtr = port.rts = False
        port.port = self.port.device
        port.open()
        with port:
            limit = time.monotonic()+seconds
            while time.monotonic()<limit:
                yield port.read_until(b'\n', 1024)

    def wait_batch(self, expected):
        for line in self.lines(480):
            require(b'SERIAL_U2 FAIL' not in line, 'U2 容量、分批数据或回读校验失败')
            m = re.search(rb'SERIAL_U2 PASS ([0-9a-f]+) (\d+) ([0-9a-f]+)', line)
            if m:
                require((int(m[1],16), int(m[2]), int(m[3],16)) == expected, 'U2 应答与本批地址、长度或 CRC 不符')
                return
        raise TimeoutError('等待 U2 回读超时，未提交应用')

    def wait_boot(self):
        for line in self.lines(90):
            require(b'THEME_FALLBACK' not in line and b'THEME_CHECK failed' not in line, '主题启动失败')
            if b'THEME_CHECK ok' in line:
                print('主题启动自检通过')
                return
        raise TimeoutError('未捕获主题自检成功日志，请核对屏幕与串口，不要盲目重刷')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true', help='verify files without opening a port')
    parser.add_argument('--loader', default=os.environ.get('BK_LOADER') or shutil.which('bk_loader'))
    args = parser.parse_args()
    bundle = package(ROOT)
    print('文件校验通过，U2 共', len(list(batches(bundle[2]))), '批')
    if args.check:
        return
    from serial.tools.list_ports import comports
    tool = Path((args.loader or input('请输入 BKFIL 的 bk_loader.exe 完整路径：')).strip().strip('"')).resolve()
    require(tool.is_file(), '未找到 bk_loader')
    ports = sorted(comports())
    require(ports, '没有可用串口')
    for i, port in enumerate(ports, 1):
        print(i, port.device, port.description)
    value = input('请输入串口序号或 COM 名称：').strip()
    port, = [p for i,p in enumerate(ports,1) if value.upper() in (str(i),p.device.upper())]
    print('仅 PCB1_2，8 MiB 主控、16 MiB U2、16 MiB PSRAM。自动备份主控，不备份 U2。')
    print('将替换主程序、下载区、主题记录和 U2 对应资源。星月夜还会替换主控动画。')
    print('请先备份 U2，关闭串口监控，保持稳定供电。确认已核对分区和可覆盖范围。')
    if input(f'输入 {port.device} 确认写入，其他输入取消：').strip() != port.device:
        return
    folder = Path(tempfile.mkdtemp(prefix='BK7258-backup-', dir=Path.home()))
    print('备份和日志保存在', folder)
    install(Loader(str(tool), port, folder), bundle)


if __name__=='__main__':
    try:
        main()
    except Exception as exc:
        raise SystemExit('安装停止：'+str(exc))
