"""Build a random-access animation with one palette per moving tile."""
import ctypes as ct
import hashlib
import json
import struct
import subprocess
import zlib
from pathlib import Path
import numpy as np
from bake import bake, OUT, LEVELS

def encode_master(src,counts,work):
    """Encode one parked frame and four animated tiers into a TAP1 blob."""
    if len(counts)!=4 or any(n<1 or n>256 for n in counts):
        raise ValueError("four counts in 1..256 required")
    frames=1+sum(counts)
    if src.shape!=(frames,360,360) or src.dtype!=np.dtype('<u2'):
        raise ValueError("invalid little-endian RGB565 master")
    src=src.reshape(frames,180,2,180,2)
    tiles=src.transpose(1,3,0,2,4).reshape(-1,frames,4)
    changed=np.any(tiles!=tiles[:,:1],axis=(1,2))
    ids=np.flatnonzero(changed).astype('<u2')
    data=np.ascontiguousarray(tiles[changed,1:])
    palettes=np.zeros((len(ids),16),'<u2')
    codes=np.zeros((frames-1,len(ids),2),'u1')
    dll=work/'quantize.dll'
    subprocess.run(['gcc','-O3','-shared','-fPIC',str(Path(__file__).with_name('quantize.c')),'-o',str(dll)],check=True)
    encode=ct.CDLL(str(dll)).encode
    encode.argtypes=[ct.c_void_p,ct.c_int,ct.c_int,ct.c_void_p,ct.c_void_p]
    encode.restype=None
    encode(data.ctypes.data,len(ids),frames-1,palettes.ctypes.data,codes.ctypes.data)
    # The parked frame includes the small moon. Full source art remains in background.bin.
    body=src[0].tobytes()+ids.tobytes()+palettes.tobytes()+codes.tobytes()
    header=struct.pack('<4sHHII4H',b'TAP1',360,360,len(ids),zlib.crc32(body),*counts)
    blob=header+body
    return blob,len(ids)


def pack():
    bake()
    master=np.fromfile(OUT/'master.rgb565','<u2').reshape(-1,360,360)
    blob,tiles=encode_master(master,[n for _,n in LEVELS[1:]],OUT)
    (OUT/'animation.bin').write_bytes(blob)
    info=dict(id=1,name='Starry Night',format='TAP1',width=360,height=360,levels=LEVELS,
              layout='layout.json',source='background.bin',animation='animation.bin',
              bytes=len(blob),tiles=tiles,sha256=hashlib.sha256(blob).hexdigest())
    (OUT/'theme.json').write_text(json.dumps(info,indent=2),encoding='utf8')
    print(info)

if __name__=='__main__':
    pack()
