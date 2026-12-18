"""Reference decoder for pixel and rim checks."""
from compile_sky import *
import subprocess

def unpack(b):
    _,_,_,n,crc,*ns=struct.unpack('<4sHHII4H',b[:24])
    assert zlib.crc32(b[24:])==crc
    ids=np.frombuffer(b,'<u2',n,259224)
    pal=np.frombuffer(b,'<u2',16*n,259224+n*2).reshape(n,16).copy()
    code=np.frombuffer(b,'u1',offset=259224+n*34).reshape(sum(ns),n,2).copy()
    return ids,pal,code

def write(dst,ids,pal,codes):
    y=(ids//180*2)[:,None]+[0,0,1,1]
    x=(ids%180*2)[:,None]+[0,1,0,1]
    dst[y,x]=pal[np.arange(len(ids))[:,None],np.stack((codes&15,codes>>4),-1).reshape(-1,4)]
