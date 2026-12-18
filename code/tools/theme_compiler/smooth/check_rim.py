"""Compare masked wind with the installed base at every high-speed phase."""
from reference import *
def check():
    src=HERE.parents[2]/'projects/wb5e_lvgl/ap'
    code="""
#include <math.h>
#include "graphics/rgb565.h"
static inline pixel wire(pixel v){return (pixel)~__builtin_bswap16(v);}
#include "themes/001-starry-night/rim.h"
static pixel cache[RIM_POSES*RIM_N];
void play(pixel *a,pixel *b,const pixel *art,float f,float t){if(!rim_cache)rim_init(cache,art);rim_draw(a,b,art,f,t);}
"""
    path=DEST/'rim.dll'
    subprocess.run(['gcc','-I'+str(src),'-xc','-','-shared','-fPIC','-O3','-Wall','-Werror','-o',str(path),'-lm'],input=code,text=True,check=True)
    lib=c.CDLL(str(path))
    lib.play.argtypes=[c.c_void_p]*3+[c.c_float]*2
    lib.play.restype=None
    m=np.load(DEST/'rim.npz')
    area=m['mask']
    protected=m['protected']
    y,x=np.where(area)
    assert np.all((y>=1)&(x>=1)&(x<359))
    assert (area&protected).sum()==0
    frames=[]
    b=(DEST/'smooth.bin').read_bytes()
    meta=json.loads((DEST/'smooth.json').read_text())
    raw=(OUT/'animation.bin').read_bytes()
    ids,pal,codes=unpack(raw)
    newpal=pal.copy()
    newcodes=codes.copy()
    n=meta['count']
    sel=np.frombuffer(b,'<u2',n)
    newpal[sel]=np.frombuffer(b,'<u2',16*n,n*2).reshape(n,16)
    newcodes[:,sel]=np.frombuffer(b,'u1',392*n,n*34).reshape(196,n,2)
    paper=np.fromfile(OUT/'background.bin','<u2').reshape(360,360)

    static=(~paper).byteswap()
    initial=static.copy()
    lib.play(initial.ctypes.data,None,paper.ctypes.data,0,.37)
    assert np.array_equal(initial,static)
    for f in [.01,.25,.5,.75,1]:
        first=static.copy()
        last=static.copy()
        lib.play(first.ctypes.data,None,paper.ctypes.data,f,0)
        lib.play(last.ctypes.data,None,paper.ctypes.data,f,1)
        assert np.array_equal(first,last)
        assert np.array_equal(first[:264][protected],static[:264][protected])
    changes=[]
    for i in range(80):
        t=i/80
        pic=paper.copy()
        write(pic,ids,newpal,newcodes[132+int(t*64+.5)%64])
        new=(~pic).byteswap()
        twin=new.copy()
        lib.play(new.ctypes.data,twin.ctypes.data,paper.ctypes.data,1,t)
        assert np.array_equal(new,twin)
        new=(~new).byteswap()
        assert np.array_equal(pic[:264][~area],new[:264][~area])
        changes.append(new[:264])
        crop=np.hstack([pic[:76,61:299],new[:76,61:299]])
        frames.append(Image.fromarray(rgb(crop)).resize((952,152),Image.Resampling.NEAREST))
    moving=np.ptp(changes,axis=0)>0
    band=(m['r']>=148)&(m['r']<166)&(np.arange(264)[:,None]<130)
    print('moving in band', (moving&band).sum(),'eligible', (area&band).sum(),'outer moving', (moving&area).sum())
    assert (moving&band).sum()>3000
    frames[0].save(DEST/'rim.webp',save_all=True,append_images=frames[1:],duration=[round((i+1)*1000/30)-round(i*1000/30) for i in range(80)],loop=0,lossless=True,method=1)
    frames[15].save(DEST/'rim.png')
if __name__=='__main__':check()
