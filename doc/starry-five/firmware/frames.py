"""Export 360px LVGL captures and group them by the approved page tree."""
from pathlib import Path
from PIL import Image, ImageDraw
import sys, gzip
import os
sys.path.insert(0, str(Path(__file__).resolve().parents[3]/'code/tools/theme_compiler'))
from preview_watermark import signed, dial_layout
theme=os.environ.get("ROUND_HOST_ID","1")
folder=Path(__file__).resolve().parent
if theme in ("32","40"):
    folder=folder.parents[1]/"landscape-five"/theme
folder=Path(os.environ.get('ROUND_PREVIEW_DIR', folder))
out=folder/'frames'
out.mkdir(parents=True,exist_ok=True)
mask=Image.new('L',(360,360))
ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)
if sys.argv[2:] in (['--scene21'], ['--scene21-hero']):
    def capture(name, count):
        data=(Path(sys.argv[1])/(name+'.raw')).read_bytes()
        size=360*360*2
        if len(data)!=size*count:
            raise ValueError(f'Incomplete {name} capture')
        for i in range(count):
            image=Image.frombytes('RGB',(360,360),data[i*size:(i+1)*size],'raw','BGR;16')
            image.putalpha(mask)
            yield signed(image, 'page' if name == 'settings' else 'starry')
    hero=sys.argv[2]=='--scene21-hero'
    frames=list(capture('hero' if hero else 'home',96))
    if not hero:
        frames[0].save(folder/'scene21-home.png')
        next(capture('settings',1)).save(folder/'scene21-settings.png')
    target='scene21-2x.webp' if hero else 'scene21.webp'
    frames[0].save(folder/target,save_all=True,append_images=frames[1:],
                   duration=22 if hero else 44,loop=0,quality=95,method=4)
    sys.exit(0)
for name in ('startup','attitude'):
    raw=(Path(sys.argv[1])/(name+'.raw')).read_bytes()
    (out.parent/(name+'.raw.gz')).write_bytes(gzip.compress(raw,compresslevel=1))
for f in Path(sys.argv[1]).glob('page*.raw'):
    image=Image.frombytes('RGB',(360,360),f.read_bytes(),'raw','BGR;16')
    image.putalpha(mask)
    image = signed(image, dial_layout(theme) if f.stem == 'page1' else 'page')
    image.save(out/(f.stem[4:]+'.png'))
for key,ids in [('overview',[1,2,3,4,5,31,41,51,52,53,511,512,513,521,522]),('more',[50,32,42,43,531,541,551,561,532,542,552,562]),('lists',[541,581,542,582])]:
    cols={'overview':5,'more':4,'lists':2}[key]
    grid=Image.new('RGB',(cols*360,(len(ids)//cols)*360),'#0a1322')
    for j,i in enumerate(ids):
        im=Image.open(out/f'{i}.png')
        grid.paste(im,(360*(j%cols),360*(j//cols)),im)
    grid.save(out.parent/(key+'.png'))
