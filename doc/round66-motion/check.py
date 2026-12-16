"""Decode and composite all APNG frames, including the last-to-first transition."""
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from PIL import Image, ImageChops
from tempfile import gettempdir
import sys

base = Path(__file__).resolve().parent.parent / "showcase/round66/home"

def check(i):
    with Image.open(base / f"{i}.png") as apng:
        assert apng.size == (360,360) and apng.info['loop'] == 0
        assert apng.is_animated and 2 <= apng.n_frames <= 72
        duration, diffs = 0, []
        captures = []
        for j in range(apng.n_frames):
            apng.seek(j)
            frame = apng.convert('RGBA')
            for x,y in ((0,0),(359,359),(0,359),(359,0)):
                assert not frame.getpixel((x,y))[3]
            assert frame.getpixel((180,180))[3] == 255
            small = frame.convert('RGB').resize((90,90))
            if j == 0:
                first = small
            else:
                diffs.append(sum(ImageChops.difference(small,prev).convert('L').histogram()[12:]))
            prev = small
            duration += apng.info['duration']
            if len(captures)<4 and duration > (len(captures)*1000+5):
                captures.append(frame.resize((168,168),Image.Resampling.LANCZOS))
        assert abs(duration-4000)<.01 and len(captures)==4
        seam = sum(ImageChops.difference(first,prev).convert('L').histogram()[12:])
        assert 0 < seam <= max(diffs)*1.4, (i,seam,max(diffs))
        assert len(diffs)>=64,(i,len(diffs))
        return captures

if __name__ == '__main__':
    dst=Path(sys.argv[1]) if len(sys.argv)>1 else Path(gettempdir())
    overview=Image.new('RGB',(9*168,8*168),'#111925')
    sample=Image.new('RGB',(4*168,6*168),'#111925')
    ids=[56,61,72,79,101,108]
    with ProcessPoolExecutor(6) as pool:
        for j,frames in enumerate(pool.map(check,range(43,109))):
            im=frames[1]
            overview.paste(im,(j%9*168,j//9*168),im)
            if j+43 in ids:
                for k,im in enumerate(frames):
                    sample.paste(im,(k*168,ids.index(j+43)*168),im)
    overview.save(dst/'max66.png')
    sample.save(dst/'stages66.png')
    print('PASS 66 transparent APNGs, 4 seconds, infinite loops, including seam')
