"""Offline checks for the native project interface and published reference library."""
import json
from pathlib import Path
import sys
import tempfile

tools=Path(__file__).resolve().parents[1]/'tools/theme_compiler'
sys.path.insert(0,str(tools))
from agent import ROOT, REFERENCES, ASSETS, project_base, init
from workshop import catalog, index_js, export

rows=catalog()
assert len({r[0] for r in rows})==108
assert [r[0] for r in rows[:3]]==[32,40,1]
assert all(len(r[3])==5 for r in rows[:3])
assert sum(r[5] for r in rows)==69
assert (tools/'references.js').read_text('utf8')==index_js()
with tempfile.TemporaryDirectory() as temp:
    d=Path(temp)
    for i,key in REFERENCES.items():
        assert project_base(ROOT/'themes'/key)==i
        init(d/key,i,None)
        assert project_base(d/key)==i
        try:
            init(d/key,i,None)
        except FileExistsError:
            pass
        else:
            raise AssertionError('init overwrote a project')
    init(d/'photo',32,ASSETS/'40/scene.png')
    assert (d/'photo/assets/home.png').exists()
    assert 'river_flow' not in (d/'photo/theme.c').read_text()
    (d/'photo/project.json').write_text(json.dumps({'api':1,'base':777}))
    try:
        project_base(d/'photo')
    except ValueError:
        pass
    else:
        raise AssertionError('invalid base accepted')
    export(d/'index.html')
    assert 'window.manuals=' in (d/'index.html').read_text('utf8')
print('PASS native project API, source isolation, 108 references and offline Skills')
