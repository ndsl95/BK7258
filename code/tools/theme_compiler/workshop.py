"""Index the checked-out BK7258 published artwork. No network, upload or flash."""
import argparse
import json
import os
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
DOC = ROOT/'doc'
ASSETS = DOC/'round66/assets'
SKILLS = {'round-dashboard-ui':'原画与五页设计','dashboard-theme-compiler':'主题编译',
          'bk7258-render-engine':'渲染引擎','bk7258-performance':'性能测试',
          'bk7258-firmware-architecture':'固件架构'}


def catalog():
    names = json.loads((DOC/'bk7258-free-dials-20261214/names.js').read_text('utf8').split('=',1)[1])
    # New user projects must not silently replace the published references.
    projects = {32:'032-fuchun',40:'040-kaifeng',1:'001-starry-night'}
    rows = []
    for i in [32,40,1]+[n for n in range(1,109) if n not in (1,32,40)]:
        asset = ASSETS/str(i)/'theme.json'
        name = json.loads(asset.read_text('utf8'))['name'] if asset.exists() else names[str(i)]
        folder = 'showcase/themes/gallery' if i<=42 else 'showcase/round66/home'
        stem = f'{folder}/{i:02}'
        pages = [stem+'.png']
        if i in (1,32,40):
            directory = 'starry-five/firmware' if i==1 else f'landscape-five/{i}'
            pages = [directory+('/scene21.webp' if i==1 else f'/{i}.png'),
                     directory+'/frames/2.png',directory+'/frames/3.png',
                     directory+'/attitude.png',directory+'/frames/5.png']
            if not (ROOT/'themes'/projects[i]/'theme.c').is_file():
                raise ValueError(i)
        thumb = (directory+('/scene21-home.png' if i==1 else '/frames/1.png')) if i in (1,32,40) else stem+'.webp'
        for path in [thumb,*pages]:
            if not (DOC/path).is_file():
                raise FileNotFoundError(path)
        rows.append([i,name,thumb,pages,projects.get(i,''),asset.exists()])
    return rows


def index_js():
    return 'const gallery='+json.dumps(catalog(),ensure_ascii=False,separators=(',',':'))+';\nconst skills='+json.dumps(SKILLS,ensure_ascii=False)+';\n'


def export(out):
    out.parent.mkdir(parents=True,exist_ok=True)
    html = (HERE/'theme.html').read_text('utf-8-sig')
    texts = {k:(DOC/'skills'/k/'SKILL.md').read_text('utf8') for k in SKILLS}
    texts['agent']=(HERE/'AGENT.md').read_text('utf8')
    data = index_js()+'window.manuals='+json.dumps(texts,ensure_ascii=False)+';'
    html = html.replace('<script src="references.js"></script>', '<script>'+data.replace('<','\\u003c')+'</script>')
    rel = Path(os.path.relpath(ROOT,out.parent)).as_posix()+'/'
    out.write_text(html.replace("const root='../../../'",f"const root={json.dumps(rel)}"),encoding='utf8')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--output',type=Path,default=ROOT/'build/native/index.html')
    cli.add_argument('--index',action='store_true',help='refresh the tracked direct-open index')
    args=cli.parse_args()
    if args.index:
        (HERE/'references.js').write_text(index_js(),encoding='utf8',newline='\n')
    export(args.output.resolve())
    print(args.output)
