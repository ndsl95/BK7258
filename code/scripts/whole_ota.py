"""Build a device-paired PCB1_2 update. Never include the pairing key in a release."""
from pathlib import Path
import sys, struct, hashlib, hmac, zlib, gzip

MAGIC = b'BK21OTA5'
SIZES = (526880, 6955944, 1839568, 539976)
MAX_RBL = 0x1e0000

def partitions(project):
    part = project / 'partitions/bk7258/auto_partitions.csv'
    s = part.read_text()
    old = 'ota,,1088K,data,TRUE,TRUE\nusr_config,,60K,data,TRUE,TRUE'
    if s.count(old) != 1:
        raise ValueError('Unexpected partition layout')
    part.write_text(s.replace(old, 'ota,0x2fd000,2048K,data,TRUE,TRUE\nusr_config,0x4fd000,60K,data,TRUE,TRUE\nscene,0x510000,2328K,data,TRUE,TRUE'))

def setup(project,key):
    partitions(project)
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/theme_compiler'))
    from native_pack import basic_font
    basic_font(project/'ap/basic_font.inc')
    folder = project / 'ap/whole_ota'
    page = gzip.compress((folder/'phone.html').read_bytes(),mtime=0)
    def carray(name, data):
        return 'static const unsigned char '+name+'[]={'+','.join(map(str,data))+'};\n'
    (folder/'generated.inc').write_text(carray('ota_key',key)+carray('ota_page',page))

def bundle(key, assets, rbl):
    compact=len(assets)==1
    if tuple(map(len,assets)) != (SIZES[:1] if compact else SIZES) or not 4096 < len(rbl) <= MAX_RBL:
        raise ValueError('incompatible asset or program sizes')
    if rbl[:4] != b'RBL\0' or rbl[12:16]!=b'app\0' or struct.unpack_from('<I',rbl,88)[0]+96 != len(rbl):
        raise ValueError('expected SDK CP+AP app_pack.rbl')
    if zlib.crc32(rbl[:92]) != struct.unpack_from('<I',rbl,92)[0] or zlib.crc32(rbl[96:])!=struct.unpack_from('<I',rbl,76)[0]:
        raise ValueError('RBL CRC')
    payload = b''.join(assets)+rbl
    head = struct.pack('<8sII',b'BK21OTA6' if compact else MAGIC,len(payload)+80,len(rbl))+hashlib.sha256(payload).digest()
    return head+hmac.digest(key,head,'sha256')+payload

if __name__ == '__main__':
    cmd, *args = sys.argv[1:]
    key = Path(args[1]).read_bytes()
    if len(key)!=32: raise ValueError('32-byte key required')
    if cmd=='setup':
        setup(Path(args[0]),key)
    elif cmd=='pack':
        out,_,scene,base,rbl=map(Path,args)
        assets=[p.read_bytes() for p in (base,scene/'animation.bin',scene/'smooth/smooth.bin',scene/'smooth/planes.bin')]
        data=bundle(key,assets,rbl.read_bytes())
        out.write_bytes(data)
        print(out,len(data),hashlib.sha256(data).hexdigest())
    else: raise ValueError(cmd)
