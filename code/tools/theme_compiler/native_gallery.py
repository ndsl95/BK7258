"""Export captured firmware framebuffers as browser previews and bundle the local workshop."""
from pathlib import Path
import json,sys,shutil,base64,hashlib,zlib
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageDraw

HERE=Path(__file__).parent.resolve()
out=Path(sys.argv[1])
directory=out/'preview'
directory.mkdir(exist_ok=True)
catalog=json.loads((out/'catalog.json').read_text('utf8'))
if catalog!=json.loads((HERE/'native_catalog.json').read_text('utf8')):
    raise ValueError("Preview catalog differs from firmware")
mask=Image.new('L',(360,360))
ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)
def render(row):
    k=f"{row['id']:03}"
    frames=(out/'frames'/('basic.raw' if k=='000' else k+'.raw')).read_bytes()
    size=259200
    if len(frames)!=36*size:raise ValueError(k)
    def screen(i):
        image=Image.frombytes('RGB',(360,360),frames[i*size:(i+1)*size],'raw','BGR;16')
        image.putalpha(mask)
        return image
    for n,i in enumerate([2,32,33,34,35,0,3]):
        screen(i).save(directory/f'{k}-{n}.webp',quality=93,method=2)
    if row['id']:
        package=(out/f'{k}.bktheme').read_bytes()
        if len(package)!=row['size'] or hashlib.sha256(package[64:]).hexdigest()!=row['sha256']:
            raise ValueError(k)
        meta=json.loads((HERE.parents[2]/'doc/round66/assets'/str(row['id'])/'theme.json').read_text('utf8'))
        info={name:meta[name] for name in ('speed','light','accent','hot')}
        # Local file pages cannot fetch binaries. Load only the active editor's package.
        info['package']=base64.b64encode(package).decode('ascii')
        (directory/f'{k}-font.js').write_text('fontReady('+k.lstrip('0')+','+json.dumps(info)+')',encoding='utf8')
        frames=(out/'frames'/(k+'.raw.clean')).read_bytes()
        if len(frames)!=3*size:raise ValueError(k)
        for i in range(3):
            screen(i).save(directory/f'{k}-blank{i}.webp',quality=94,method=2)
        frames=(out/'frames'/(k+'.raw')).read_bytes()
    movie=directory/f'{k}.webp'
    if row['id']==1:
        shutil.copyfile(HERE.parents[2]/'doc/starry-five/firmware/scene21.webp',movie)
    else:
        burst=[screen(i) for i in range(4,28)]
        burst[0].save(movie,save_all=True,append_images=burst[1:],quality=88,method=1,loop=0,duration=120)
with ThreadPoolExecutor(5) as executor:
    list(executor.map(render,catalog+[dict(id=0)]))
# Preserve the 39 historical animation studies as previews only.
doc=HERE.parents[2]/'doc'
names=json.loads((doc/'bk7258-free-dials-20261214/names.js').read_text('utf8').split('=',1)[1])
for f in sorted((doc/'showcase/themes/gallery').glob('*.png')):
    k=int(f.stem)
    if any(row['id']==k for row in catalog):continue
    shutil.copyfile(f,directory/f'{k:03}.png')
    shutil.copyfile(f.with_suffix('.webp'),directory/f'{k:03}-0.webp')
    catalog.append(dict(id=k,name=names[str(k)],design=True))
if len(catalog)!=108:raise ValueError('Incomplete gallery')
masks=(out/'frames/043.raw.masks').read_bytes()
if len(masks)!=7*518420:raise ValueError("Re-run host.sh --native for photo previews")
photo=(HERE/'photo_editor.html').read_text('utf8').replace('__MASKS__',base64.b64encode(zlib.compress(masks,9)).decode('ascii'))
studio=(HERE/'theme.html').read_text('utf8').replace('</html>',(HERE/'digit_editor.html').read_text('utf8')+photo+'</html>')
(out/'index.html').write_text(studio.replace('/*CATALOG*/[]',json.dumps(catalog,ensure_ascii=False)),encoding='utf8')
print(len(catalog),'sets exported')
