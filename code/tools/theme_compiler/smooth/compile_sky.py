"""Build a clean-sky tile override and premultiplied sprite tables for the existing 001 test slot."""
from asset_contract import sprites
import sys,struct,zlib,hashlib,json
from pathlib import Path
import ctypes as c
import numpy as np
from PIL import Image

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
from bake import OUT,LEVELS
from verify import rgb
import subprocess

def compile_library(src,name):
    target=OUT/name
    subprocess.run(['gcc','-DSTARRY_DETAIL_BAKE','-O3','-shared','-fPIC',str(src),'-lm','-o',str(target)],check=True)
    return c.CDLL(str(target))

DEST=OUT/'smooth'
DEST.mkdir(exist_ok=True)
objects=sprites()
samples=73

def build():
    master=(OUT/'animation.bin').read_bytes()
    expected=json.loads((HERE/'scene21.json').read_text())['animation.bin']['sha256']
    if hashlib.sha256(master).hexdigest()!=expected:
        raise ValueError('001 background does not match the frozen Scene21 layout')
    lib=compile_library(HERE/'sample.c','sky-full.dll')
    lib.starry_background.argtypes=[c.c_void_p,c.c_void_p,c.c_float,c.c_float,c.c_int,c.c_int]
    lib.sample_light.argtypes=[c.c_void_p,c.c_int,c.c_float]
    lib.sample_light.restype=lib.starry_background.restype=None
    paper=np.fromfile(OUT/'background.bin','<u2').reshape(360,360)
    ids=np.frombuffer(master,'<u2',15720,259224)
    y,x=np.mgrid[:360,:360]
    region=sum((x-u)**2+(y-v)**2<=(r-1)**2 for u,v,r in objects)
    selected=np.flatnonzero(region.reshape(180,2,180,2).any((1,3)).ravel()[ids]).astype('<u2')
    coords=ids[selected]
    yy=(coords//180*2)[:,None]+[0,0,1,1]
    xx=(coords%180*2)[:,None]+[0,1,0,1]
    buf=[]
    for strength,n in LEVELS[1:]:
        for i in range(n):
            pic=paper.copy()
            lib.starry_background(pic.ctypes.data,paper.ctypes.data,strength,i/n,237,93)
            buf.append(pic[yy,xx])
    enc=compile_library(HERE.parent/'quantize.c','sky-quant.dll').encode
    enc.argtypes=[c.c_void_p,c.c_int,c.c_int,c.c_void_p,c.c_void_p]
    enc.restype=None
    arr=np.ascontiguousarray(np.array(buf).transpose(1,0,2))
    pal=np.zeros((len(selected),16),'<u2')
    codes=np.zeros((196,len(selected),2),'u1')
    enc(arr.ctypes.data,len(selected),196,pal.ctypes.data,codes.ctypes.data)
    data=bytearray(selected.tobytes()+pal.tobytes()+codes.tobytes())
    data.extend(bytes(-len(data)%4))
    offsets=[]
    for i,(_,_,r) in enumerate(objects):
        colors=[]
        for j in range(samples):
            pair=[]
            for base in [0,65535]:
                frame=np.full((360,360),base,dtype='<u2')
                lib.sample_light(frame.ctypes.data,i,j/(samples-1)*.5-.25)
                pair.append(rgb(frame[180-r:181+r,180-r:181+r]).astype(float))
            # White minus black measures the fraction of background left by the brush.
            black,white=pair
            alpha=np.clip(255-(white-black).mean(axis=2),0,255)
            colors.append(np.dstack([np.minimum(alpha[:,:,None],black),alpha]))
        rgba=np.rint(np.array(colors)).astype('u1')
        # Alpha is recoverable from the warm, nearly saturated paints. Average all
        # four channels within each cluster so transparent edges stay premultiplied.
        img=Image.fromarray(rgba[:,:,:,:3].reshape(-1,2*r+1,3)).quantize(255,dither=Image.Dither.NONE)
        idx=np.array(img).reshape(samples,2*r+1,2*r+1)+1
        idx[rgba[:,:,:,3]==0]=0
        bins=np.bincount(idx.ravel(),minlength=256).clip(min=1)
        table=np.array([np.bincount(idx.ravel(),weights=v.ravel(),minlength=256)/bins for v in rgba.transpose(3,0,1,2)]).T
        # Four 5-bit channels, each in its own byte for packed fixed-point interpolation.
        table=np.rint(table*31/255).astype('u1')
        offsets.append(len(data))
        data.extend(table.tobytes()+idx.tobytes())
        data.extend(bytes(-len(data)%4))
    assert len(data)<0x360000
    info=dict(count=len(selected),size=len(data),crc=zlib.crc32(data),offsets=offsets)
    (DEST/'smooth.bin').write_bytes(data)
    (DEST/'smooth.json').write_text(json.dumps(info,indent=2))
    print(info)
    (DEST/'layout.h').write_text('#define SKY_TILES %du\n#define SKY_BYTES %du\n#define SKY_CRC %du\n#define SKY_OFFSETS {%s}\n'%(len(selected),len(data),info['crc'],','.join(map(str,offsets))))

if __name__=='__main__':build()
