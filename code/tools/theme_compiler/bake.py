"""Render RGB565 masters with the exact C implementation used on the device."""
import ctypes as ct
import json
import os
from pathlib import Path
import subprocess
import sys
import numpy as np

CODE = Path(__file__).resolve().parents[2]
AP = CODE / 'projects/wb5e_lvgl/ap'
sys.path.insert(0, str(CODE / 'scripts'))
from pack_round66 import indexed, metadata

THEME = AP / 'themes/001-starry-night'
OUT = Path(os.environ.get('BK7258_SCENE_DIR', CODE.parent / 'build/themes/001-starry-night'))
LEVELS = [(0, 1), (.25, 40), (.5, 44), (.75, 48), (1, 64)]


def bake(out=OUT, levels=LEVELS):
    out.mkdir(parents=True, exist_ok=True)
    src, layout = metadata(1)
    colors, pixels = indexed(src, 'home', (360, 360))
    paper = np.array(colors, '<u2')[np.frombuffer(pixels, 'u1')]
    paper.tofile(out / 'background.bin')
    (out / 'layout.json').write_text(json.dumps(layout, ensure_ascii=False, indent=2), encoding='utf8')
    lib = out / 'motion.dll'
    subprocess.run(['gcc','-O3','-shared','-fPIC', str(THEME/'motion.c'), '-lm','-o',str(lib)],check=True)
    render = ct.CDLL(str(lib)).starry_background
    render.argtypes = [ct.c_void_p,ct.c_void_p,ct.c_float,ct.c_float,ct.c_int,ct.c_int]
    render.restype = None
    with (out/'master.rgb565').open('wb') as stream:
        for strength, count in levels:
            for j in range(count):
                frame = paper.copy()
                render(frame.ctypes.data,paper.ctypes.data,strength,j/count,*layout['focus'])
                stream.write(frame.tobytes())
    print(out)


if __name__ == '__main__':
    bake()
