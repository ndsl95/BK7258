"""Build catalog-native packages and pin the exact same catalog in firmware."""
from pathlib import Path
import re, argparse, hashlib, json, os, struct, sys, tempfile
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'code/scripts'))
from theme_catalog import THEMES, metadata

HEADER=struct.Struct('<4s7I32s')
FONT_EXT=32+32+820*100//2
EXTRA=(0,FONT_EXT,396672+FONT_EXT,396672+FONT_EXT+448)
BASE=526848
FIXED=BASE+58112+14092+7748
LIMIT=14*1024*1024-8192
DEFAULT=ROOT/'build/native'
SCENE=Path(os.getenv('BK7258_SCENE_DIR',ROOT/'build/themes/001-starry-night'))

def make(i,tmp):
    from pack_round66 import pack,indexed
    folder,m=metadata(i)
    output=tmp/'u2.bin'
    pack(i,output,tmp)
    raw=output.read_bytes()
    payload=raw[32:]
    assert len(payload)==BASE
    colors,boot=indexed(folder,'boot',(240,240))
    def asset(name,n,needed):
        if not needed:return bytes(n)
        b=(folder/name).read_bytes()
        if len(b)!=n or b[0]!=i:raise ValueError(name)
        return b
    sig=asset('signals.rgb',14092,i not in (47,72,79,85))
    pointer=asset('pointer.rgb',7745,43<=i<=60 or 62<=i<=66 or 79<=i<=108)
    data=payload+struct.pack('<256H',*colors)+boot+sig+pointer+bytes(3)
    assert len(data)==FIXED
    bar=(folder/'speed.bar').read_bytes()[32:] if 67<=i<=78 else b''
    data+=bar
    if i==1:
        for name,v in json.loads(Path(__file__).with_name('smooth').joinpath('scene21.json').read_text()).items():
            b=(SCENE/name).read_bytes()
            if len(b)!=v['size'] or hashlib.sha256(b).hexdigest()!=v['sha256']:raise ValueError(name)
        data+=b''.join((SCENE/name).read_bytes() for name in ('animation.bin','smooth/smooth.bin','smooth/planes.bin'))
    if len(data)>LIMIT:raise ValueError('native slot overflow')
    return HEADER.pack(b'BKN2',i,len(data),len(bar),BASE,360,360,0,hashlib.sha256(data).digest())+data

def verify(b,i):
    fields=HEADER.unpack_from(b)
    magic,k,n,bar,size,w,h,flags,digest=fields
    if flags not in (0,1,2,3) or (flags==3 and i!=32) or (flags==2 and i!=43) or (magic,k,n,size,w,h)!=(b'BKN2',i,len(b)-64,BASE,360,360):raise ValueError('bad header')
    if n!=EXTRA[flags]+FIXED+bar+(9335488 if i==1 else 0) or n>LIMIT or bar%6 or bool(bar)!=(67<=i<=78):raise ValueError('bad size')
    end=len(b)-EXTRA[flags]
    if flags and hashlib.sha256(b[end+32:]).digest()!=b[end:end+32]:raise ValueError('bad visual extension')
    if flags==3:
        from agent_layout import validate
        validate(struct.unpack('<224H',b[-448:]))
    if hashlib.sha256(b[64:end]).digest()!=digest:raise ValueError('bad digest')
    return digest

def basic_font(dest):
    # Reuse the public 16 px font. Keep one coverage bit per source pixel.
    src=(ROOT/'doc/bk7258-kaifeng-20261214/kaifeng_assets.inc').read_text()
    def values(part):
        body=re.search(rf'kf_{part}16\[\]\s*=\s*\{{(.*?)\}};',src,re.S)[1]
        return list(map(int,re.findall(r'\d+',body)))
    data=values('bits')
    mask=bytearray((len(data)*2+7)//8)
    for i,v in enumerate(data):
        for j in range(2):
            if ((v>>(4*j))&15)>=10:mask[i//4]|=1<<(2*(i%4)+j)
    table=values('glyphs')
    rows=','.join('{%d,%d,%d}'%tuple(table[i:i+3]) for i in range(0,len(table),3))
    text='static const uint8_t basic_ink[]={'+','.join(map(str,mask))+'};\n'
    text+='static const kf_glyph_t basic_table[]={'+rows+'};\n'
    if not dest.exists() or dest.read_text()!=text:dest.write_text(text)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output',type=Path,default=DEFAULT)
    p.add_argument('--sdk',type=Path,help='make firmware header from the compiled catalog')
    args=p.parse_args()
    out=args.output
    approved=json.loads(Path(__file__).with_name('native_catalog.json').read_text(encoding='utf8'))
    rows=[]
    if not args.sdk:
        out.mkdir(parents=True,exist_ok=True)
        if any(out.glob('*.bktheme')):p.error('Choose a fresh output directory')
    with tempfile.TemporaryDirectory() as d:
        for i in (() if args.sdk else THEMES):
            f=out/f'{i:03}.bktheme'
            if not args.sdk:
                data=make(i,Path(d))
                verify(data,i)
                with f.open('xb') as stream:stream.write(data)
            b=f.read_bytes()
            digest=verify(b,i)
            folder,m=metadata(i)
            rows.append(dict(id=i,name=m['name'],size=len(b),sha256=digest.hex(),bar=HEADER.unpack_from(b)[3]))
    if args.sdk:
        basic_font(args.sdk/"basic_font.inc")
        rows=approved
        dest=args.sdk/'native_index.inc'
        source='static const native_record native_index[]={\n'
        for row in rows:
            source+='{'+','.join(str(v) for v in (row['id'],row['size']-64,row['bar']))+',{'+','.join(map(str,bytes.fromhex(row['sha256'])))+'}},\n'
        source+='};\n'
        if not dest.exists() or dest.read_text()!=source:dest.write_text(source)
    else:
        if rows!=approved:
            raise ValueError('Native digest mismatch. Rebuild with the reference Pillow version.')
        (out/'catalog.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf8')
    print('Verified',len(rows),'native packages')
if __name__=='__main__':main()
