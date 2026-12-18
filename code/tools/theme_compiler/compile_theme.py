"""Compile four tiers of 360px RGB565 animation and test the C player."""
import argparse
import os
import ctypes as ct
import hashlib
import json
from pathlib import Path
import subprocess
import sys

import numpy as np
from bake import AP, CODE, bake, indexed, metadata
from pack import encode_master


def render_river(folder, out, levels):
    # Use the same geometry, random function and brush as the firmware.
    colors, bitmap = indexed(folder, 'home', (360, 360))
    paper = np.array(colors, '<u2')[np.frombuffer(bitmap, 'u1')]
    helpers = (AP/'round66_motion.h').read_text(encoding='utf8')
    code = (AP/'kaifeng.c').read_text(encoding='utf8')
    random = next(line for line in code.splitlines() if line.startswith('static unsigned randomish('))
    unit = '''
#include <math.h>
#include <stdbool.h>
#include "graphics/rgb565.h"
#define ROUND_THEME_ID 32
#define LV_CLAMP(l,v,h) ((v)<(l)?(l):(v)>(h)?(h):(v))
static pixel *dst,*paper;
static int speed,r_points[48];
static void disc(int x,int y,int r,pixel c){}
static void stroke(int x,int y,int u,int v,int w,pixel c){}
''' + helpers[helpers.index('#define TAU66'):helpers.index('static void spark66')] + random + '''
#include "themes/landscape/motion.h"
void draw(pixel *img,pixel *base,float f,float t){
    dst=img;paper=base;
    if(f>0)landscape_flow(f,t);
}
'''
    dll = out/'river.dll'
    subprocess.run(['gcc','-O3','-I'+str(AP),'-xc','-','-shared','-fPIC','-lm','-o',str(dll)],
                   input=unit, text=True, check=True)
    draw = ct.CDLL(str(dll)).draw
    draw.argtypes = [ct.c_void_p,ct.c_void_p,ct.c_float,ct.c_float]
    draw.restype = None
    with (out/'master.rgb565').open('wb') as stream:
        for strength,count in levels:
            for j in range(count):
                frame = paper.copy()
                draw(frame.ctypes.data,paper.ctypes.data,strength,j/count)
                stream.write(frame.tobytes())


def check(blob, src, out, counts):
    dll = out/'decoder.dll'
    subprocess.run(['gcc','-O3','-shared','-fPIC',str(AP/'theme_engine/animation_player.c'),
                    '-lm','-o',str(dll)],check=True)
    player = ct.CDLL(str(dll))
    mount, render = player.theme_mount, player.theme_render
    mount.argtypes = [ct.c_void_p,ct.c_size_t]
    render.argtypes = [ct.c_void_p,ct.c_float,ct.c_float]
    mount.restype = render.restype = ct.c_bool
    corrupt = bytearray(blob)
    corrupt[-1] ^= 1
    if mount(blob,len(blob)-1) or mount(bytes(corrupt),len(blob)) or not mount(blob,len(blob)):
        raise ValueError('decoder mount/CRC failure')
    fixed = (src.min(axis=0)==src.max(axis=0))
    image = np.empty_like(src[0])
    k = 0
    errors = []
    for band,n in enumerate([1]+list(counts)):
        for j in range(n):
            if not render(image.ctypes.data,band/4,j/n):
                raise ValueError('decoder rejected frame')
            if j==0:
                first=image.copy()
            if not np.array_equal(image[fixed],src[k][fixed]) or (k==0 and not np.array_equal(image,src[k])):
                raise ValueError(f'changed stationary pixel in frame {k}')
            errors.append(int(np.count_nonzero(image!=src[k])))
            k+=1
        if not render(image.ctypes.data,band/4,1.) or not np.array_equal(first,image):
            raise ValueError('loop mismatch')
    mount(None,0)
    return dict(frames=k,static_pixels=int(fixed.sum()),max_quantized_pixels=max(errors))


def validate_bundle(out):
    tools=Path(__file__).resolve().parent/'smooth'
    env=dict(os.environ,BK7258_SCENE_DIR=str(out))
    headers=out/'sdk'
    headers.mkdir()
    for script,*args in [(tools/'compile_sky.py',),(tools/'compile_planes.py',),
                         (tools/'sdk_headers.py',headers),(CODE/'tests/sky_contract.py',),
                         (tools/'check_scene.py',),(tools/'check_rim.py',)]:
        subprocess.run([sys.executable,'-B',str(script),*map(str,args)],env=env,check=True)
    result={}
    for name in ('animation.bin','smooth/smooth.bin','smooth/planes.bin'):
        blob=(out/name).read_bytes()
        result[name]=dict(size=len(blob),sha256=hashlib.sha256(blob).hexdigest())
    return result


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('theme',type=int)
    parser.add_argument('--scene21',action='store_true',help='rebuild and verify the complete frozen 001 bundle')
    parser.add_argument('--master',type=Path,help='little-endian RGB565, parked frame then four tiers')
    parser.add_argument('--counts',nargs=4,type=int,default=[40,44,48,64])
    parser.add_argument('--output',type=Path)
    parser.add_argument('--sprites',type=Path,help='optional indexed sprite manifest for row bounds')
    parser.add_argument('--limit',type=int,default=0x800000,help='maximum output bytes')
    opt=parser.parse_args()
    if sys.byteorder!='little' or any(n<1 or n>256 for n in opt.counts):
        parser.error('little-endian host and four counts in 1..256 required')
    if not opt.master and opt.theme not in (1,32):
        parser.error('provide --master for this theme')
    if opt.scene21 and (opt.theme!=1 or opt.master or opt.sprites or opt.counts!=[40,44,48,64] or not __debug__):
        parser.error('--scene21 requires unmodified 001 input and enabled Python assertions')
    folder,layout=metadata(opt.theme)
    name='001-starry-night' if opt.scene21 else f'{opt.theme:03d}-tap'
    out=(opt.output or CODE.parent/'build/themes'/name).resolve()
    if out.exists() and any(out.iterdir()):
        parser.error('select an empty output directory to preserve installed assets')
    out.mkdir(parents=True,exist_ok=True)
    levels=[(0,1)]+[(i/4,n) for i,n in enumerate(opt.counts,1)]
    master=opt.master or out/'master.rgb565'
    if not opt.master:
        if opt.theme==1:
            bake(out,levels)
        else:
            render_river(folder,out,levels)
    if master.stat().st_size != 259200*(1+sum(opt.counts)):
        parser.error('master frame count or dimensions mismatch')
    src=np.memmap(master,dtype='<u2',mode='r',shape=(1+sum(opt.counts),360,360))
    # Exact TAP1 budget before allocating the quantizer and full tile history.
    moving=np.zeros((360,360),dtype=bool)
    for frame in src[1:]:
        moving |= frame!=src[0]
    active=int(moving.reshape(180,2,180,2).any(axis=(1,3)).sum())
    required=259224+active*(34+2*sum(opt.counts))
    if required>opt.limit:
        parser.error(f'needs {required} bytes, budget {opt.limit}')
    blob,n=encode_master(src,opt.counts,out)
    if len(blob)!=required or n!=active:
        raise ValueError('inconsistent tile count or encoded size')
    if len(blob)>opt.limit:
        parser.error(f'needs {len(blob)} bytes, budget {opt.limit}')
    quality=check(blob,src,out,opt.counts)
    # Contiguous runs bound each row, including the stride of the second pixel row.
    ids=np.frombuffer(blob,'<u2',n,259224).astype(int)
    split=np.flatnonzero((np.diff(ids)!=1)|(np.diff(ids//180)!=0))+1
    runs=[[int(run[0]),len(run)] for run in np.split(ids,split) if len(run)]
    info=dict(id=opt.theme,name=layout['name'],format='TAP1',width=360,height=360,
              levels=levels,tiles=n,animation='animation.bin',bytes=len(blob),
              sha256=hashlib.sha256(blob).hexdigest(),quality=quality,
              header_and_palette=259224+n*34,frame_bytes=2*n,
              working_set_101=259224+n*(34+2*min(101,sum(opt.counts))),
              row_runs=len(runs))
    if opt.sprites:
        from smooth.sprite_spans import header
        manifest=json.loads(opt.sprites.read_text(encoding='utf8'))
        textures=(opt.sprites.parent/manifest['file']).read_bytes()
        spans=header(textures,manifest['offsets'],manifest['sizes'],manifest.get('frames',73))
        (out/'sprite_spans.inc').write_text(spans,encoding='ascii')
        info['sprite_spans']=dict(file='sprite_spans.inc',texture_sha256=hashlib.sha256(textures).hexdigest(),
                                  count=len(manifest['sizes']))
    info['master_sha256']=hashlib.sha256(src).hexdigest()
    info['budget_bytes']=opt.limit
    info['available_bytes']=opt.limit-len(blob)
    (out/'animation.bin').write_bytes(blob)
    if opt.scene21:
        info['scene21']=validate_bundle(out)
    for name,data in [('layout',layout),('runs',runs),('theme',info)]:
        (out/(name+'.json')).write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf8')
    print(json.dumps(info))


if __name__=='__main__':
    main()
