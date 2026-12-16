"""Incremental single-theme builds in a dedicated SDK tree. No device access."""
from concurrent.futures import ProcessPoolExecutor
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from pack_round66 import ROOT, pack

SDK = Path(os.environ['BK7258_SDK_ROOT']).resolve()
OUT = ROOT / 'firmware/round66'
sys.path.insert(0, str(SDK/'tools/env_tools/bk_py_libs'))
import bk_packager

INSTALL = 'bk7258_bms_nor_install'
DASH = 'wb5e_lvgl_pcb1_2_bms_nor'


def package(project, theme, application):
    build = SDK/'build/bk7258'/project
    with tempfile.TemporaryDirectory() as tmp:
        stage = Path(tmp)
        for name in ('bootloader.bin', 'app.bin'):
            shutil.copyfile(build/'package/tmp'/name, stage/name)
        (stage/'app1.bin').write_bytes(application)
        target = stage/'all-app.bin'
        bk_packager.bk_packager_linear_crc(stage,build/'partitions/bk_package.json',target).pack()
        merged = target.read_bytes()
        # The SDK aligns the final flash image after linear CRC packaging.
        merged += b'\xff' * (-len(merged) % 32)
        if theme == 43 and merged != (build/'package/all-app.bin').read_bytes():
            raise RuntimeError('Incremental pack differs from full SDK package')
        if len(merged)>0x2fd000 or len(merged)<0x165000:
            raise RuntimeError('Partition overflow')
        (OUT/str(theme)/(project+'.bin')).write_bytes(merged)
        print(f'OK {project} {theme} {len(application)} {len(merged)}',flush=True)


def compile_one(project, theme, cmds):
    # Separate paths for all compiler outputs. Everything except the one
    # theme-dependent translation unit is read-only after the SDK build.
    installer = project == INSTALL
    ap = SDK/'projects'/project/'ap'
    work = SDK/'build/bk7258'/project/'bk7258_ap'
    name = 'ap_main.c' if installer else 'kaifeng.c'
    obj = 'armino/ap/CMakeFiles/__armino_ap.dir/'+name+'.obj'
    with tempfile.TemporaryDirectory() as temp:
        stage = Path(temp)
        source = stage/name
        shutil.copyfile(ap/name,source)
        image = stage/'u2.bin'
        pack(theme,image,stage,installer)
        blob = image.read_bytes()
        if installer:
            (OUT/str(theme)).mkdir(parents=True,exist_ok=True)
            (OUT/str(theme)/'u2.bin').write_bytes(blob)
        # Keep SDK file macros, flags, partition script, library order and
        # objcopy command. Only redirect the per-job input and output paths.
        cc, archive, link, binary = cmds
        cc = cc.replace(' -c '+str(ap/name),' -I'+str(ap)+' -c '+str(source))
        archive = archive.replace('armino/ap/libap.a',str(stage/'libap.a'))
        link = link.replace('armino/ap/libap.a',str(stage/'libap.a'))
        link = link.replace(' -o app.elf',' -o '+str(stage/'app.elf'))
        link = link.replace(str(work/'app.map'),str(stage/'app.map'))
        link = link.replace('>app_memory.txt','>'+str(stage/'app_memory.txt'))
        binary = binary.replace(str(work/'app.elf'),str(stage/'app.elf'))
        binary = binary.replace(str(work/'app.bin'),str(stage/'app.bin'))
        if not all(str(stage/file) in link for file in ('app.elf','app.map','app_memory.txt')):
            raise RuntimeError('Unsupported linker command')
        for cmd in (cc,archive,link,binary):
            subprocess.run(cmd.replace(obj,str(stage/(name+'.obj'))),shell=True,cwd=work,check=True)
        application = (stage/'app.bin').read_bytes()
        if application.count(blob[:32])!=1 or application.count(blob)!=int(installer):
            raise RuntimeError(f'Mismatched theme {theme}')
        if theme==43 and application != (work/'app.bin').read_bytes():
            raise RuntimeError('Isolated build differs from full SDK application')
        package(project,theme,application)


def build(project):
    os.environ.update(BK7258_THEME='kaifeng_nor', BK7258_ROUND_ID='43',
                      BK7258_FIRMWARE_OUTPUT=str(OUT/'43'/(project+'.bin')))
    subprocess.run(['bash', str(ROOT/'code/scripts/build.sh'), project], check=True)
    work = SDK/'build/bk7258'/project/'bk7258_ap'
    name = 'ap_main.c' if project==INSTALL else 'kaifeng.c'
    commands = subprocess.check_output(['ninja','-t','commands','gen_project_binary'],
                                       cwd=work,text=True).splitlines()
    cc, = [s for s in commands if s.endswith('/ap/'+name)]
    archive, = [s for s in commands if 'ar qc armino/ap/libap.a' in s]
    link = commands[-2]
    binary, = [s.strip() for s in commands[-1].split('&&') if 'objcopy -O binary' in s]
    cmds = cc,archive,link,binary
    compile_one(project,43,cmds)
    with ProcessPoolExecutor(max_workers=6) as pool:
        keep = (47,72,79,85) if os.getenv('ROUND_RETAIN_APPROVED')=='1' else ()
        for t in keep:
            if not (OUT/str(t)/(project+'.bin')).is_file():
                raise FileNotFoundError(f'Missing approved image {t}')
        jobs = [pool.submit(compile_one,project,t,cmds) for t in range(44,109) if t not in keep]
        for job in jobs:
            job.result()


if __name__=='__main__':
    for project in sys.argv[1:] or [INSTALL,DASH]:
        if project not in (INSTALL,DASH):
            raise ValueError(project)
        build(project)
