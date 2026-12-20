"""Export the actual RGB565 LVGL frames from the host tests."""
from pathlib import Path
import sys
from concurrent.futures import ProcessPoolExecutor
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'code/tools/theme_compiler'))
from preview_watermark import signed, dial_layout


root = Path(sys.argv[1])
mask = Image.new('L',(360,360))
ImageDraw.Draw(mask).ellipse((0,0,359,359),fill=255)
dest = Path('preview')


def convert(i):
    out = dest/str(i)
    out.mkdir(parents=True,exist_ok=True)
    states = [90,91,92,93]
    for j in [1,2,3,4,5,6,7,26,12,13,32,25,10,11,9,38]+states:
        raw = (root/str(i)/f'page{j}.raw').read_bytes()
        frame = Image.frombytes('RGB',(360,360),raw,'raw','BGR;16')
        frame.putalpha(mask)
        frame = signed(frame, dial_layout(i) if j == 1 else 'page')
        frame.save(out/f'{j}.png',compress_level=2)
    return i


def sheet(ids, filename, cols, side):
    ids = list(ids)
    image = Image.new('RGB',(side*cols,(side+24)*((len(ids)+cols-1)//cols)), '#10151f')
    for k,i in enumerate(ids):
        frame = Image.open(dest/str(i)/'1.png').resize((side,side), Image.Resampling.LANCZOS)
        x,y = (k%cols)*side,(k//cols)*(side+24)
        image.paste(frame,(x,y),frame)
        ImageDraw.Draw(image).text((x+side/2,y+side+10),str(i),fill='#f9dc99',anchor='mm',font_size=17)
    image.save(filename)


if __name__=='__main__':
    with ProcessPoolExecutor(max_workers=6) as workers:
        assert len(list(workers.map(convert,range(43,109))))==66
    sheet(range(43,61),'43-60.png',6,254)
    sheet(range(61,79),'61-78.png',6,254)
    sheet(range(79,109),'79-108.png',6,254)
    sheet([61,68,72],'updates.png',3,360)
