"""Export unaltered 360px RGB565 LVGL captures, masked to the circular panel."""
from pathlib import Path
import sys, gzip
from PIL import Image, ImageDraw
root=Path(sys.argv[1])
dest=Path(__file__).parent/'pages'
dest.mkdir(exist_ok=True)
mask=Image.new('L',(360,360))
ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)
def frame(i):
    raw=(root/f'page{i}.raw').read_bytes()
    assert len(raw)==360*360*2
    im=Image.frombytes('RGB',(360,360),raw,'raw','BGR;16')
    im.putalpha(mask)
    return im
for i,p in enumerate([0,1,2,3,4,5,6,26,7]):
    frame(p).save(dest/f'{i:02}.png')
for p in (8,9,10,11,12,13,14,15,16,17,18,20,21,23,24,25,27,28,29,30,32,35,36,37,38,39,90,91,92,93,94,95):
    frame(p).save(dest/f'state-{p}.png')
for name in ('startup','attitude'):
    (dest.parent/(name+'.raw.gz')).write_bytes(gzip.compress((root/(name+'.raw')).read_bytes(),compresslevel=1))
print('Exported startup, eight pages and 32 state captures')
