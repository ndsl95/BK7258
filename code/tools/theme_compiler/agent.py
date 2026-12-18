"""Create, edit and compile a five-page BK7258 theme. No network or device access."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from PIL import Image, ImageDraw, ImageEnhance, ImageOps
from agent_layout import encode
from native_pack import ROOT, DEFAULT, HEADER, EXTRA, make, metadata, verify
from pack_round66 import indexed

SHEETS = (('home',360), ('scene',456), ('page',240))
PAGES = ('home','cells','vehicle','imu','settings')


def init(folder, source):
    assets, m = metadata(32)
    for k in ('id','name'):
        del m[k]
    m.update(version=1, unit=[181,132,17], lamp=m['lamp'][:2], gauge='leaves', motion='river')
    if source:
        with Image.open(source) as im:
            scene = ImageOps.fit(ImageOps.exif_transpose(im).convert('RGB'),(456,456),Image.Resampling.LANCZOS)
        m.update(motion='still',gauge='dots')
    folder.mkdir(parents=True, exist_ok=False)
    if source:
        scene.save(folder/'scene.png')
        home = scene.crop((48,48,408,408))
        home.save(folder/'home.png')
        ImageEnhance.Brightness(home.resize((240,240))).enhance(.55).save(folder/'page.png')
    else:
        for key,_ in SHEETS:
            shutil.copyfile(assets/(key+'.png'),folder/(key+'.png'))
    shutil.copyfile(assets/'nums.png',folder/'nums.png')
    (folder/'layout.json').write_text(json.dumps(m,indent=2)+'\n',encoding='utf8')


def compile_theme(folder):
    layout = encode(json.loads((folder/'layout.json').read_text('utf-8-sig')))
    extension = bytearray()
    for key,side in SHEETS:
        with Image.open(folder/(key+'.png')) as im:
            if im.size != (side,side):
                raise ValueError(f'{key}.png must be {side} x {side}')
        palette,pixels = indexed(folder,key,(side,side))
        extension += struct.pack('<256H',*palette)+pixels
    with Image.open(folder/'nums.png') as im:
        if im.size != (820,100):
            raise ValueError('nums.png must contain 10 transparent 82 x 100 cells')
        alpha = im.convert('RGBA').getchannel('A')
        for i in range(10):
            lo,hi = alpha.crop((82*i,0,82*i+82,100)).getextrema()
            if not lo < 105 <= hi:
                raise ValueError(f'Check ink and transparency for digit {i}')
    palette,pixels = indexed(folder,'nums',(820,100),15)
    extension += struct.pack('<16H',*palette)+pixels+layout
    pinned = next(r for r in json.loads(Path(__file__).with_name('native_catalog.json').read_text('utf8')) if r['id']==32)
    cached = DEFAULT/'032.bktheme'
    with tempfile.TemporaryDirectory() as tmp:
        base = cached.read_bytes() if cached.exists() else make(32,Path(tmp))
    if verify(base,32).hex()!=pinned['sha256'] or len(base)!=pinned['size']:
        raise ValueError('Expected the original pinned 032 base, check Pillow version')
    header = list(HEADER.unpack_from(base))
    header[7] = 3
    header[2] += EXTRA[3]
    data = HEADER.pack(*header)+base[64:]+hashlib.sha256(extension).digest()+extension
    verify(data,32)
    return data


def preview(package):
    out = package.parent
    with tempfile.TemporaryDirectory() as tmp:
        raw = Path(tmp)/'capture.raw'
        subprocess.run(['bash','doc/round66/host.sh','--native',str(package.resolve()),str(raw)],
                       env=dict(os.environ, ROUND_HOST_ID='1'),cwd=ROOT,check=True)
        data = raw.read_bytes()
    if len(data)!=36*259200:
        raise ValueError('Missing firmware frames')
    mask = Image.new('L',(360,360))
    ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)

    def frame(i):
        im = Image.frombytes('RGB',(360,360),data[i*259200:(i+1)*259200],'raw','BGR;16')
        im.putalpha(mask)
        return im

    for name,i in zip((*PAGES,'park','fast'),(2,32,33,34,35,0,3)):
        frame(i).save(out/(name+'.png'))
    frames = [frame(i) for i in range(4,28)]
    frames[0].save(out/'motion.webp',save_all=True,append_images=frames[1:],duration=120,loop=0,quality=94)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(dest='action',required=True)
    new = commands.add_parser('init',help='create an editable project from 032 or a local image')
    new.add_argument('folder',type=Path)
    new.add_argument('--image',type=Path)
    build = commands.add_parser('build',help='compile the edited project into a BKN2 package')
    build.add_argument('folder',type=Path)
    build.add_argument('--preview',action='store_true',help='also render 5 pages with the Linux LVGL harness')
    args = cli.parse_args()
    try:
        if args.action=='init':
            init(args.folder,args.image)
            print(args.folder/'layout.json')
            return
        data = compile_theme(args.folder)
        out = args.folder/'out'
        out.mkdir(exist_ok=True)
        package = out/'theme.bktheme'
        with tempfile.TemporaryDirectory(dir=out) as tmp:
            temp = Path(tmp)/package.name
            temp.write_bytes(data)
            if args.preview:
                preview(temp)
            for entry in sorted(Path(tmp).iterdir(),key=lambda p:p==temp):
                entry.replace(out/entry.name)
        print(json.dumps(dict(package=str(package),bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),
                              preview=args.preview)))
    except (ValueError,KeyError,TypeError,OSError,subprocess.CalledProcessError) as error:
        cli.error(str(error))


if __name__=='__main__':
    main()
