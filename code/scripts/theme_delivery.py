"""Build matched PCB1_2 serial / Wi-Fi packages. No serial access here."""
from pathlib import Path
import hashlib
import json
import os
import secrets
import shutil
import subprocess
import sys
import tempfile
import zipfile

from whole_ota import SIZES, bundle
from device_links import protocol_dir

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT/'code/tools/serial_install'
APP = 'wb5e_lvgl_pcb1_2_bms_nor'
BRIDGE = 'bk7258_bms_nor_install'


def check(ok, message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def environment():
    sdk = Path(os.environ['BK7258_SDK_ROOT']).resolve(strict=True)
    env = {k:v for k,v in os.environ.items() if not k.startswith('BK7258_')}
    env.update(BK7258_SDK_ROOT=str(sdk), BK7258_THEME='kaifeng_nor', BK7258_PSRAM_MIB='16')
    return sdk, env


def local_key():
    if os.environ.get('BK7258_OTA_KEY'):
        key = Path(os.environ['BK7258_OTA_KEY']).resolve(strict=True)
    else:
        key = Path.home()/'.local/share/bk7258/local-ota.key'
        key.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        try:
            with os.fdopen(os.open(key, os.O_CREAT|os.O_EXCL|os.O_WRONLY, 0o600),'wb') as f:
                f.write(secrets.token_bytes(32))
        except FileExistsError:
            pass
    check(key.is_file() and key.stat().st_size==32, 'Expected 32-byte local pairing file')
    return key


def build(target, env, log):
    with log.open('wb') as stream:
        print('Building',target,flush=True)
        result = subprocess.run(['bash','code/scripts/build.sh',target],cwd=ROOT,
                                env=env,stdout=stream,stderr=subprocess.STDOUT)
    if result.returncode:
        print(log.read_text(errors='replace')[-2200:],file=sys.stderr)
        raise ValueError(f'{target} build failed')
    return log.read_text(errors='replace')


def export(out, app, ota, bridge):
    check(app[:0x11000]==bridge[:0x11000], 'Bridge partition mismatch')
    check(0x165000<len(app)<=0x2fd000 and 0x165000<len(bridge)<=0x2fd000,'Bad flash size')
    files = {'app.bin':app,'bridge.bin':bridge,'WiFi-OTA.bin':ota}
    with zipfile.ZipFile(out/'Serial-Install.zip','w',zipfile.ZIP_DEFLATED) as z:
        for name,data in files.items():
            z.writestr(name,data)
        z.writestr('manifest.json',json.dumps({k:sha(v) for k,v in files.items()},indent=2))
        for name in ('install.py','README.txt','Install.cmd'):
            z.write(TOOLS/name,name)
    with tempfile.TemporaryDirectory() as td:
        with zipfile.ZipFile(out/'Serial-Install.zip') as z:
            z.extractall(td)
        subprocess.run([sys.executable,'-B',str(Path(td)/'install.py'),'--check'],check=True)
    (out/'WiFi-OTA.bin').write_bytes(ota)
    (out/'SHA256SUMS').write_text(''.join(f'{sha(p.read_bytes())}  {p.name}\n'
        for p in sorted(out.iterdir()) if p.suffix in ('.bin','.zip') and p.is_file()))


def add_serial(out, app, ota, work):
    sdk,env=environment()
    path=work/'bridge.bin'
    env.update(BK7258_SERIAL_BRIDGE='1',BK7258_FIRMWARE_OUTPUT=str(path))
    build(BRIDGE,env,work/'bridge.log')
    image=path.read_bytes()
    check(b'SERIAL_U2' in (sdk/'build/bk7258'/BRIDGE/'bk7258_ap/app.elf').read_bytes(),
          'Stale installer in SDK')
    export(out, app.read_bytes(), ota.read_bytes(), image)


def delivery(theme, out, project=None, announce=True):
    import fcntl
    sdk,env=environment()
    env['BK7258_PROTOCOL_DIR']=protocol_dir()
    env['BK7258_REQUIRE_RUST']=os.environ.get('BK7258_REQUIRE_RUST','0')
    backend='rust-low-stack' if env['BK7258_PROTOCOL_DIR'] else 'offline'
    print('Application backend:',backend,flush=True)
    key=local_key()
    env['BK7258_OTA_KEY']=str(key)
    with tempfile.TemporaryDirectory() as folder:
        work=Path(folder)
        stage=work/'ready'
        if theme==1:
            cmd=['bash','code/scripts/build_starry_r2.sh',str(work/'pair')]
            if project:
                cmd.append(str(project.resolve()))
            subprocess.run(cmd,check=True,cwd=ROOT,env=env)
            stage=work/'pair/ready'
        else:
            lock=(sdk/'.bk7258-r2.lock').open('a')
            fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
            stage.mkdir()
            if project:
                env['BK7258_PROJECT_THEME']=str(project.resolve())
            image=work/'app.bin'
            base=work/'base.bin'
            env.update(BK7258_WHOLE_OTA='compact',BK7258_ROUND_ID=str(theme),
                       BK7258_FIRMWARE_OUTPUT=str(image),BK7258_NOR_OUTPUT=str(base))
            log=build(APP,env,work/'app.log')
            check('>>> verified device backend: '+backend in log,'Device backend check failed')
            check(base.stat().st_size==SIZES[0],'Unexpected base size')
            rbl=(sdk/'build/bk7258'/APP/'package/app_pack.rbl').read_bytes()
            ota=work/'update.bin'
            ota.write_bytes(bundle(key.read_bytes(),[base.read_bytes()],rbl))
            subprocess.run(['cc','-std=gnu11','-O2','-Wno-deprecated-declarations',
                            '-Icode/projects/wb5e_lvgl/ap','-I'+str(sdk/'projects'/APP/'ap'),
                            'code/tests/whole_http.c','-lcrypto','-o',str(work/'http')],cwd=ROOT,check=True)
            subprocess.run([str(work/'http'),str(ota)],check=True)
            add_serial(stage,image,ota,work)
        out.mkdir(parents=True,exist_ok=True)
        for name in ('Serial-Install.zip','WiFi-OTA.bin','SHA256SUMS'):
            shutil.copyfile(stage/name,out/name)
        if theme==1:
            for name in ('Basic-v5-R2-Local-0x000000.bin','StarryNight-v5-R2-Local-OTA.bin'):
                shutil.copyfile(stage/name,out/name)
    if announce:
        print('Local pair:',out/'Serial-Install.zip',out/'WiFi-OTA.bin')


if __name__=='__main__':
    work=Path(sys.argv[1])
    add_serial(work/'staging',work/'starry.bin',work/'staging/StarryNight-v5-R2-Local-OTA.bin',work)
