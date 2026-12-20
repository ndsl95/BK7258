"""Exercise the production C decoder and compare every phase against the source."""
import ctypes as ct
import json
import subprocess
import numpy as np
from PIL import Image, ImageDraw
from preview_watermark import signed
from bake import OUT, AP, LEVELS


def rgb(a):
    v=a.astype('uint32')
    return np.stack(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31),axis=-1).astype('uint8')


def verify():
    dll=OUT/'player.dll'
    subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-O2','-shared','-fPIC',
                    str(AP/'theme_engine/animation_player.c'),'-lm','-o',str(dll)],check=True)
    player=ct.CDLL(str(dll))
    mount,render=player.theme_mount,player.theme_render
    mount.argtypes=[ct.c_void_p,ct.c_size_t]
    render.argtypes=[ct.c_void_p,ct.c_float,ct.c_float]
    render.restype=mount.restype=ct.c_bool
    blob=bytearray((OUT/'animation.bin').read_bytes())
    buf=(ct.c_uint8*len(blob)).from_buffer(blob)
    assert not mount(buf,len(blob)-1)
    blob[-1]^=1
    assert not mount(buf,len(blob))
    blob[-1]^=1
    assert mount(buf,len(blob))
    src=np.fromfile(OUT/'master.rgb565','<u2').reshape(-1,360,360)
    out=np.empty_like(src)
    k=0
    for amount,n in LEVELS:
        first=k
        for j in range(n):
            assert render(out[k].ctypes.data,amount,j/n)
            k+=1
        tmp=np.empty_like(src[0])
        assert render(tmp.ctypes.data,amount,1) and np.array_equal(tmp,out[first])
    static=np.ptp(src,axis=0)==0
    assert k==len(src) and np.array_equal(src[0],out[0])
    assert np.array_equal(src[:,static],out[:,static])
    assert not mount(None,0) and not render(tmp.ctypes.data,1,0)
    mse=np.array([np.mean((rgb(a).astype('float32')-rgb(b))**2) for a,b in zip(src,out)])
    stats=dict(frames=k,static_pixels=int(static.sum()),psnr_db=float(10*np.log10(255**2/mse.mean())),
               worst_psnr_db=float(10*np.log10(255**2/mse.max())),peak_frame=int(mse.argmax()))
    print(stats)
    (OUT/'quality.json').write_text(json.dumps(stats,indent=2),encoding='utf8')
    i=stats['peak_frame']
    Image.fromarray(np.hstack([rgb(src[i]),rgb(out[i])])).save(OUT/'comparison.png')
    raw=OUT/'dashboard.raw'
    if raw.exists():
        dash=np.fromfile(raw,'<u2').reshape(64,360,360)
        assert len({f.tobytes() for f in dash})==64
        # Gauge, digits and indicators replace some background pixels.
        matches=(dash==out[-64:]).mean(axis=(1,2))
        print('minimum HUD/background match',matches.min())
        assert matches.min()>.70
        mask=Image.new('L',(360,360))
        ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)
        images=[]
        for frame in dash:
            im=Image.fromarray(rgb(frame))
            im.paste((0,0,0),(0,0,360,360),Image.eval(mask,lambda x:255-x))
            images.append(signed(im, "starry"))
        for ext,unit in [('webp',1),('gif',10)]:
            times=[unit*round(i*8000/(3*64*unit)) for i in range(65)]
            images[0].save(OUT/('preview.'+ext),save_all=True,append_images=images[1:],loop=0,
                           duration=np.diff(times).tolist(),lossless=True,method=3)

    if raw.exists() and (OUT/'sweep.raw').exists():
        sweep=np.fromfile(OUT/'sweep.raw','<u2').reshape(250,360,360)
        assert np.array_equal(sweep[0],sweep[-1])
        frames=[]
        for f in sweep:
            im=Image.fromarray(rgb(f))
            im.paste((0,0,0),(0,0,360,360),Image.eval(mask,lambda x:255-x))
            frames.append(signed(im, "starry"))
        frames[0].save(OUT/'sweep.webp',save_all=True,append_images=frames[1:],loop=0,
                       duration=40,lossless=True,method=3)


if __name__=='__main__':
    verify()
