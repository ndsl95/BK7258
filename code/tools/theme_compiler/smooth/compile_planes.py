"""Compile the installed TAP1 and dial into one non-overlapping display list."""
from asset_contract import sprites
from pathlib import Path
import ctypes as c
import hashlib, struct, subprocess, zlib
import numpy as np
from rim import ROOT,OUT,compile_rim

def build():
    compile_rim()
    ap=ROOT/'code/projects/wb5e_lvgl/ap'
    source="""
#include <math.h>
#include "graphics/rgb565.h"
static inline pixel wire(pixel v){return (pixel)~__builtin_bswap16(v);}
#include "themes/001-starry-night/rim.h"
void sample(pixel *pixels,const pixel *paper){rim_init(pixels,paper);}
"""
    dll=OUT/'compile_planes.dll'
    subprocess.run(['gcc','-I'+str(ap),'-xc','-','-O3','-shared','-fPIC','-lm','-o',str(dll)],input=source,text=True,check=True)
    sample=c.CDLL(str(dll)).sample
    sample.argtypes=[c.c_void_p,c.c_void_p]
    sample.restype=None
    ids=np.fromfile(OUT.parent/'animation.bin','<u2',15720,offset=259224).astype(int)
    paper=np.fromfile(OUT.parent/'background.bin','<u2')
    mask=np.zeros((360,360),bool)
    mask[:264]=np.load(OUT/'rim.npz')['mask']
    poses=np.zeros((16,mask.sum()),'<u2')
    sample(poses.ctypes.data,paper.ctypes.data)
    # Each record covers only one source. Tile bits select individual pixels.
    # Only ranges clear of all sprites may be copied from the previous scene.
    sprite=np.zeros_like(mask)
    for x,y,r in sprites():
        sprite[y-r:y+r+1,x-r:x+r+1]=1
    bits=(~mask).reshape(180,2,180,2).transpose(0,2,1,3).reshape(-1,4)@[1,2,4,8]
    overlay=sprite.reshape(180,2,180,2).any((1,3)).ravel()
    tiles=np.zeros(32400,bool)
    tiles[ids]=True
    records=[]
    for j,i in enumerate(ids):
        pos=int(i//180*720+i%180*2)
        kind=int(bits[i])
        if not kind:continue
        if not overlay[i]:kind|=16
        if records and records[-1][3]==kind and records[-1][0]+2*records[-1][2]==pos:
            records[-1][2]+=1
        else:records.append([pos,j,1,kind])
    for use,kind in [(mask,32),(sprite&~mask&~tiles.reshape(180,180).repeat(2,0).repeat(2,1),64)]:
        d=np.diff(np.r_[0,use.flatten().astype(int),0])
        base=0
        for start,end in zip(np.flatnonzero(d==1),np.flatnonzero(d==-1)):
            while start<end:
                length=min(255,end-start)
                records.append([start,base,length,kind])
                base+=length
                start+=length
    records.sort()
    counts=np.zeros(129600,int)
    for p,i,n,k in records:
        if k>=32:counts[p:p+n]+=1
        else:
            for j,off in enumerate([0,1,360,361]):
                if k&(1<<j):counts[p+off:p+off+2*n:2]+=1
    assert np.array_equal(counts.reshape(360,360),mask|sprite|tiles.reshape(180,180).repeat(2,0).repeat(2,1))
    payload=b''.join(struct.pack('<IHBB',*rec) for rec in records)+poses.tobytes()
    assert len(payload)<=0xa0000
    (OUT/'planes.bin').write_bytes(payload)
    (OUT/'planes.h').write_text(f'''#define PLANE_N {poses.shape[1]}u
#define PLANE_RECORDS {len(records)}u
#define PLANE_BYTES {len(payload)}u
#define PLANE_CRC {zlib.crc32(payload)}u
''')
    print(len(records),len(payload),hashlib.sha256(payload).hexdigest())
if __name__=='__main__':build()
