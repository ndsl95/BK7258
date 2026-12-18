"""Smoke-test the general master path without SDK, board, or existing assets."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import numpy as np

compiler=Path(__file__).resolve().parents[1]/'tools/theme_compiler/compile_theme.py'
with tempfile.TemporaryDirectory() as folder:
    root=Path(folder)
    master=root/'master.rgb565'
    frames=np.zeros((5,360,360),'<u2')
    frames[:,0,0]=np.arange(5)
    frames[1:,359,359]=65535
    frames.tofile(master)
    manifest=root/'sprites.json'
    manifest.write_text(json.dumps(dict(file='stars.bin',offsets=[0],sizes=[3],frames=1)))
    (root/'stars.bin').write_bytes(bytes(1024)+bytes([0,0,0,0,1,0,0,0,0]))

    def run(name,*args,error=None):
        output=root/name
        result=subprocess.run([sys.executable,'-B',str(compiler),'43','--master',str(master),
                               '--counts','1','1','1','1','--output',str(output),*args],
                               capture_output=True,text=True)
        if error:
            assert result.returncode and error in result.stderr,result.stderr
        else:
            assert result.returncode==0,result.stderr
        return output

    out=run('ok','--sprites',str(manifest),'--limit','259308')
    meta=json.loads((out/'theme.json').read_text(encoding='utf8'))
    assert meta['available_bytes']==0 and meta['quality']['frames']==5
    assert json.loads((out/'runs.json').read_text())==[[0,1],[32399,1]]
    assert meta['sha256']==hashlib.sha256((out/'animation.bin').read_bytes()).hexdigest()
    assert '512,512' in (out/'sprite_spans.inc').read_text()
    run('ok',error='empty output')
    run('small','--limit','259307',error='budget')
    (root/'stars.bin').write_bytes(bytes(1024))
    run('bad','--sprites',str(manifest),error='truncated sprite')
    master.write_bytes(b'X')
    run('short',error='dimensions mismatch')
    print('PASS imported master, row boundaries, budget, alpha edges and invalid inputs')
