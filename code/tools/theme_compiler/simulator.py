"""Render the actual native project with the Linux LVGL harness."""
from pathlib import Path
import os
import subprocess
import tempfile
from PIL import Image, ImageDraw
from preview_watermark import dial_layout, signed

ROOT = Path(__file__).resolve().parents[3]
PAGES = ('home','cells','vehicle','imu','settings')


def preview(project, base, out):
    with tempfile.TemporaryDirectory() as tmp:
        raw = Path(tmp)/'capture.raw'
        env = dict(os.environ, ROUND_HOST_ID=str(base), SCENE21_PREVIEW='')
        subprocess.run(['bash','doc/round66/host.sh','--project',str(project.resolve()),str(raw)],
                       env=env,cwd=ROOT,check=True)
        data = raw.read_bytes()
    if len(data)!=36*259200:
        raise ValueError('Missing firmware frames')
    mask = Image.new('L',(360,360))
    ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)

    def frame(i):
        im = Image.frombytes('RGB',(360,360),data[i*259200:(i+1)*259200],'raw','BGR;16')
        im.putalpha(mask)
        return signed(im, "page" if i >= 32 else dial_layout(base))

    for name,i in zip((*PAGES,'park','fast'),(2,32,33,34,35,0,3)):
        frame(i).save(out/(name+'.png'))
    frames = [frame(i) for i in range(4,28)]
    frames[0].save(out/'motion.webp',save_all=True,append_images=frames[1:],duration=120,loop=0,quality=94)
