"""Native C themes. Preview untrusted code only after reviewing it."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import sys

from PIL import Image, ImageEnhance, ImageOps
from simulator import ROOT, preview

REFERENCES = {1:'001-starry-night',32:'032-fuchun',40:'040-kaifeng'}
ASSETS = ROOT/'doc/round66/assets'


def project_base(folder):
    spec = json.loads((folder/'project.json').read_text('utf-8-sig'))
    base = spec['base']
    if type(base) is not int or base not in REFERENCES or spec != {'api':1,'base':base}:
        raise ValueError('Expected project API 1 and base 1, 32 or 40')
    if not (folder/'theme.c').is_file():
        raise ValueError('Missing theme.c')
    if base == 1 and (folder/'assets').exists():
        raise ValueError('Scene21 requires the paired original assets and animation')
    return base


def init(folder, base, image):
    ref = ROOT/'themes'/REFERENCES[base]
    if base == 1 and image:
        raise ValueError('Use the Scene21 baking pipeline for custom 001 artwork')
    if image:
        with Image.open(image) as im:
            scene = ImageOps.fit(ImageOps.exif_transpose(im).convert('RGB'),(456,456),Image.Resampling.LANCZOS)
    folder.mkdir(parents=True, exist_ok=False)
    for f in ('project.json','theme.c'):
        shutil.copyfile(ref/f,folder/f)
    if base != 1:
        assets = folder/'assets'
        shutil.copytree(ASSETS/str(base),assets)
    if image:
        scene.save(assets/'scene.png')
        home = scene.crop((48,48,408,408))
        home.save(assets/'home.png')
        small = home.resize((240,240),Image.Resampling.LANCZOS)
        small.save(assets/'boot.png')
        ImageEnhance.Brightness(small).enhance(.55).save(assets/'page.png')
        # Keep the original instruments until the agent supplies composition-specific C.
        (folder/'theme.c').write_text(
            'static inline bool project_paint(void){gauge();return true;}\n'
            'static bool project_home(void){return false;}\n'
            'static void project_underlay(int screen){(void)screen;}\n',encoding='utf8')


def firmware(project, base, out):
    env = dict(os.environ, BK7258_PROJECT_THEME=str(project.resolve()), BK7258_ROUND_ID=str(base),
               BK7258_PSRAM_MIB='16', BK7258_THEME='kaifeng_nor', BK7258_THEME_NATIVE='0',
               BK7258_THEME_HTTP='0', BK7258_THEME_BENCH='0', BK7258_PROTOCOL_DIR='')
    for var in ('BK7258_WHOLE_OTA','BK7258_SERIAL_BRIDGE','BK7258_U2_ART'):
        env.pop(var,None)
    for name,target in [('installer','bk7258_bms_nor_install'),('app','wb5e_lvgl_pcb1_2_bms_nor')]:
        env['BK7258_DUAL_PLAYER'] = '1' if base == 1 and name=='app' else '0'
        env['BK7258_NOR_OUTPUT'] = str(out/(name+'.u2'))
        env['BK7258_FIRMWARE_OUTPUT'] = str(out/(name+'.bin'))
        subprocess.run(['bash','code/scripts/build.sh',target],cwd=ROOT,env=env,check=True)
    if (out/'app.u2').read_bytes() != (out/'installer.u2').read_bytes():
        raise ValueError('Installer and application asset mismatch')
    (out/'installer.u2').unlink()
    (out/'app.u2').rename(out/'u2.bin')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(dest='action',required=True)
    new = commands.add_parser('init',help='copy a reference into a new editable project')
    new.add_argument('folder',type=Path)
    new.add_argument('--base',type=int,choices=REFERENCES,default=32)
    new.add_argument('--image',type=Path)
    for action in ('preview','build'):
        cmd = commands.add_parser(action,help='five-page preview' if action=='preview' else 'preview and build offline firmware')
        cmd.add_argument('folder',type=Path)
        cmd.add_argument('--output',type=Path)
    commands.choices['build'].add_argument('--legacy',action='store_true',help='old installer/app format without OTA')
    args = cli.parse_args()
    try:
        if args.action=='init':
            init(args.folder,args.base,args.image)
            print(args.folder/'theme.c')
            return
        base = project_base(args.folder)
        dest = (args.output or ROOT/'build/projects'/args.folder.resolve().name/args.action).resolve()
        dest.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=dest) as tmp:
            tmp = Path(tmp)
            preview(args.folder,base,tmp)
            if args.action=='build':
                if args.legacy:
                    firmware(args.folder,base,tmp)
                else:
                    sys.path.insert(0,str(ROOT/'code/scripts'))
                    from theme_delivery import delivery
                    delivery(base,tmp,args.folder,announce=False)
            hashes = {p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(tmp.iterdir())}
            report = dict(base=base,mode=args.action,sha256=hashes)
            (tmp/'manifest.json').write_text(json.dumps(report,indent=2)+'\n')
            for p in sorted(tmp.iterdir(),key=lambda f:f.name=='manifest.json'):
                p.replace(dest/p.name)
        print(dest/'manifest.json')
    except (ValueError,KeyError,TypeError,OSError,subprocess.CalledProcessError) as error:
        cli.error(str(error))


if __name__=='__main__':
    main()
