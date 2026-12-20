"""Exercise extracted packages without opening COM or invoking BKFIL."""
from pathlib import Path
import ctypes
import importlib.util
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib
from unittest.mock import patch, Mock
from types import SimpleNamespace

ROOT=Path(__file__).resolve().parents[2]
if not __debug__ or not sys.argv[1:]:
    raise SystemExit('python3 code/tests/serial_delivery.py Serial-Install.zip [...]')

def reject(fn,*args):
    try:
        fn(*args)
    except (TimeoutError,ValueError):
        return
    raise AssertionError('expected rejection')

def port_dialog(mod,root):
    # Exercise the actual dialog and BKFIL adapter without opening a device.
    device=SimpleNamespace(device='COM17',hwid='USB-TEST',description='Test UART')
    ports=Mock(return_value=[device])
    modules={'serial':Mock(),'serial.tools':Mock(),
             'serial.tools.list_ports':SimpleNamespace(comports=ports)}
    tool=root/'bk_loader.exe'
    tool.touch()
    with patch.dict(sys.modules,modules), patch.object(sys,'argv',['install.py','--loader',str(tool)]), \
         patch.object(mod,'install') as invoke, patch.object(mod.tempfile,'mkdtemp',return_value=str(root)):
        with patch('builtins.input',side_effect=['1','cancel']):
            mod.main()
            invoke.assert_not_called()
        with patch('builtins.input',side_effect=['com17','COM17']):
            mod.main()
        invoke.assert_called_once()
        io=invoke.call_args.args[0]
        with patch.object(subprocess,'run') as run:
            run.return_value=SimpleNamespace(returncode=0,stdout=b'Download complete, all pass.')
            io.write(mod.STAGE,b'X'*4096)
            cmd=run.call_args.args[0]
            assert cmd[1:6]==['download','-p','COM17','-b','921600']
            assert cmd[-5:]==['-s',hex(mod.STAGE),'-e','0','-r']
            run.return_value.stdout=b'error'
            reject(io.write,0,b'X'*4096)
            ports.return_value=[]
            reject(io.read,'backup',mod.FLASH)
            assert run.call_count==2
        io.lines=lambda timeout:iter([b'THEME_CHECK ok ms=1234'])
        io.wait_boot()
        io.lines=lambda timeout:iter([b'THEME_FALLBACK BASIC'])
        reject(io.wait_boot)
    print('PASS COM selection, cancel, BKFIL result, detached port and boot log')

def verify(path,stage):
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        with zipfile.ZipFile(path) as z:
            assert z.testzip() is None
            z.extractall(root)
        spec=importlib.util.spec_from_file_location('installer',root/'install.py')
        mod=importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        port_dialog(mod,root)
        pkg=mod.package(root)
        app,bridge,parts,scenes=pkg
        assert (root/'WiFi-OTA.bin').read_bytes()==(path.parent/'WiFi-OTA.bin').read_bytes()
        first,block=next(mod.batches(parts))
        bad=bytearray(block)
        bad[4097]^=1
        assert not stage(bytes(bad),len(bad))
        struct.pack_into('<I',bad,4,0x1000)
        struct.pack_into('<I',bad,16,zlib.crc32(bad[:16]))
        assert not stage(bytes(bad),len(bad))

        class Board:
            def __init__(self,fail=False):
                self.mem=bytearray(b'\xff'*mod.FLASH)
                self.mem[0x4ff000:0x510000]=b'P'*0x11000
                self.mem[0x7fa000:]=b'Z'*0x6000
                self.fail=fail
                self.writes=self.passed=0
            def read(self,name,n):
                return bytes(self.mem[:n])
            def write(self,a,data):
                assert not a%4096 and not len(data)%4096
                if not self.writes:
                    assert data.startswith(bridge)
                if a==0 and self.writes:
                    assert self.passed==(7 if scenes else 1)
                self.writes+=1
                self.mem[a:a+len(data)]=data
            def wait_batch(self,expected):
                if self.fail:raise TimeoutError()
                h=self.mem[mod.STAGE:mod.STAGE+20]
                assert struct.unpack_from('<III',h,4)==expected
                length=4096+((expected[1]+4095)&~4095)
                assert stage(bytes(self.mem[mod.STAGE:mod.STAGE+length]),length)
                self.passed+=1
            def wait_boot(self):
                assert self.mem[:len(app)]==app
                assert self.mem[mod.DOWNLOAD:0x4fd000]==b'\xff'*0x200000
                assert struct.unpack_from('<I',self.mem,0x4fd008)[0]==5
                assert self.mem[0x4ff000:0x510000]==b'P'*0x11000
                assert self.mem[0x7fa000:]==b'Z'*0x6000
                mod.check_board(bytes(self.mem),app)
        b=Board()
        mod.install(b,pkg)
        b=Board(True)
        reject(mod.install,b,pkg)
        assert b.writes==1
        b=Board()
        b.mem[mod.DOWNLOAD]=0
        reject(mod.install,b,pkg)
        assert not b.writes
        b=Board()
        b.mem[0x4fd000]=0
        reject(mod.install,b,pkg)
        assert not b.writes
        io=mod.Loader('',None,None)
        io.lines=lambda timeout:iter([b'SERIAL_U2 PASS 600000 526880 deadbeef\n'])
        reject(io.wait_batch,first)
        (root/'app.bin').write_bytes(b'bad')
        reject(mod.package,root)
        print('PASS staged transfer, readback, reserved ranges, abort, bad ACK and tamper:',path)

with tempfile.TemporaryDirectory() as td:
    so=Path(td)/'stage.so'
    subprocess.run(['cc','-std=c11','-O2','-DSERIAL_HOST_TEST','-fPIC','-shared',
                    '-Icode/projects/wb5e_lvgl/ap/whole_ota','code/tests/serial_stage.c','-o',str(so)],
                   cwd=ROOT,check=True)
    receive=ctypes.CDLL(str(so)).receive
    receive.argtypes=[ctypes.c_char_p,ctypes.c_uint]
    for arg in sys.argv[1:]:
        verify(Path(arg),receive)
