"""Render, check and package a still gallery from the round66 LVGL host test."""
from concurrent.futures import ProcessPoolExecutor
import json
from pathlib import Path
import struct
import sys
import zipfile

from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1]/'code/tools/theme_compiler'))
from preview_watermark import signed, dial_layout
sys.path.insert(0, str(HERE.parents[1]/'code/scripts'))
from pack_round66 import indexed
from bundle import OUT, extract_ap, sha

DEST = HERE/'gallery'
OLD = HERE.parent/'bk7258-round-ui-43-108-20261215'
ITEMS = json.loads((HERE/'gallery.json').read_text())
MANIFEST = json.loads((HERE/'manifest.json').read_text())
TITLES = ['启动加载','仪表首页','电池保护板','保护板连接','控制器连接','温度与故障','显示设置','动效满幅车速','驻车姿态']
MASK = Image.new('L',(360,360))
ImageDraw.Draw(MASK).ellipse((0,0,359,359),fill=255)
FULL = {46,61,82,98,106}


def boot(item):
    i = item['id']
    fw = OUT/str(i)
    app = (fw/'wb5e_lvgl_pcb1_2_bms_nor.bin').read_bytes()
    assert MANIFEST[i-43]['application'] == sha(app)
    table, pixels = indexed(HERE/'assets'/str(i),'boot',(240,240))
    palette = struct.pack('<256H', *table)
    ap = extract_ap(app)
    assert palette in ap and pixels in ap and (fw/'u2.bin').read_bytes()[:32] in ap
    (Path(sys.argv[2])/f'{i}.bin').write_bytes(palette+pixels)
    return i


def frames(item):
    i, name = item['id'], item['key']
    src = Path(sys.argv[2])/str(i)
    target = DEST/'单页 PNG'/name
    target.mkdir(parents=True,exist_ok=True)
    checks = DEST/'模拟对照'
    links = checks/'连接状态'
    links.mkdir(parents=True,exist_ok=True)

    def frame(j):
        data = (src/f'page{j}.raw').read_bytes()
        assert len(data)==360*360*2
        im = Image.frombytes('RGB',(360,360),data,'raw','BGR;16')
        im.putalpha(MASK)
        return signed(im, dial_layout(i) if j == 1 else 'page')

    def panel(path, ids, cols, size=360):
        assert len(ids)%cols==0
        out = Image.new('RGBA',(cols*size,len(ids)//cols*size),'#101623')
        for k,j in enumerate(ids):
            pic = frame(j)
            if size != 360:
                pic = pic.resize((size,size), Image.Resampling.LANCZOS)
            out.alpha_composite(pic,(k%cols*size,k//cols*size))
        out.save(path,compress_level=3)

    for pg, j in enumerate([0,1,2,3,4,5,6,26,7]):
        pic = frame(j)
        if j:
            with Image.open(HERE/'preview'/str(i)/f'{j}.png') as ref:
                assert pic.tobytes()==ref.tobytes(), (i,pg,'LVGL preview mismatch')
        pic.save(target/f'{pg:02d}-{TITLES[pg]}.png',compress_level=4)
    for first,reset in [(10,43),(11,53)]:
        assert frame(first).tobytes()==frame(reset).tobytes(), (i,'recovery')
    panel(links/(name+'.png'),[10,40,3,42,43,11,50,4,52,53],5,360 if i in FULL else 180)
    if i in FULL:
        panel(checks/(name+'-重试与解绑.png'),[41,21,51,24],2)
    if i==82:
        panel(checks/(name+'-组合倾角.png'),[35,36,37,80,81,82],3)
    if i==61:
        panel(checks/(name+'-驻车状态.png'),[8,83,84,39,9,38,85,7],4)
    if i==106:
        panel(checks/(name+'-转向与读数.png'),list(range(60,68)),4)
    return i


def package():
    for folder, suffix, count in [('单页 PNG','594-PNG',594),('分组图鉴','16-Sheets',16),('模拟对照','Checks',74)]:
        root = DEST/folder
        filename = 'BK7258-43-108-'+suffix+'.zip'
        originals = {p.relative_to(OLD/folder) for p in (OLD/folder).rglob('*.png')}
        actual = {p.relative_to(root) for p in root.rglob('*.png')}
        assert originals==actual and len(actual)==count, (folder,originals^actual)
        with zipfile.ZipFile(DEST/filename,'w',zipfile.ZIP_STORED) as z:
            for p in sorted(actual):
                with Image.open(OLD/folder/p) as ref, Image.open(root/p) as current:
                    assert current.size==ref.size and current.mode==ref.mode, p
                    if count==594:
                        assert current.getpixel((0,0))[3]==0 and current.getpixel((180,180))[3]==255
                z.write(root/p,p.as_posix())
        with zipfile.ZipFile(DEST/filename) as z, zipfile.ZipFile(OLD/filename) as ref:
            assert set(z.namelist())==set(ref.namelist())
            assert z.testzip() is None
        print('PASS',filename,count)
    for p in OLD.glob('*.png'):
        with Image.open(p) as a,Image.open(DEST/p.name) as b:
            assert a.size==b.size and a.mode==b.mode
    print('PASS all four overviews')


if __name__=='__main__':
    assert [row['id'] for row in ITEMS]==list(range(43,109))
    if sys.argv[1]=='package':
        package()
    else:
        if sys.argv[1]=='boot':
            Path(sys.argv[2]).mkdir(exist_ok=True)
        with ProcessPoolExecutor(max_workers=6) as pool:
            results=list(pool.map({'boot':boot,'frames':frames}[sys.argv[1]],ITEMS))
        assert results==list(range(43,109))
        print('PASS',sys.argv[1],len(results))
