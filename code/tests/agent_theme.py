"""Regression checks for an agent project without SDK or board access."""
import json
from pathlib import Path
import sys
import tempfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/theme_compiler'))
import agent
from agent_layout import encode
from native_pack import verify, HEADER


def rejected(func, *args):
    try:
        func(*args)
    except ValueError:
        return
    raise AssertionError('invalid input accepted')


with tempfile.TemporaryDirectory() as tmp:
    project = Path(tmp)/'ink'
    agent.init(project,None)
    path = project/'layout.json'
    layout = json.loads(path.read_text())
    original = agent.compile_theme(project)
    assert HEADER.unpack_from(original)[7]==3
    for bad in (dict(points=[[1,1]]),dict(speed=[100,200,300,4]),dict(motion='unknown'),
                dict(unit=[361,1,16]),dict(light='yes'),dict(max_kmh=0),dict(unknown=True)):
        rejected(encode,dict(layout,**bad))
    path.write_text(json.dumps(dict(layout,motion='ripple',gauge='line',speed=[130,108,70,136])))
    changed = agent.compile_theme(project)
    assert changed[-448:]!=original[-448:]
    assert verify(changed,32)==verify(original,32)
    corrupt = bytearray(changed)
    corrupt[-1] ^= 1
    rejected(verify,corrupt,32)
    photo = Path(tmp)/'photo'
    agent.init(photo,project/'scene.png')
    assert json.loads((photo/'layout.json').read_text())['motion']=='still'
    assert verify(agent.compile_theme(photo),32)==verify(original,32)
    print('PASS agent project, layout, photo, valid and invalid extensions')
