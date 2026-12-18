"""Embed the same offline editor in the optional firmware."""
from pathlib import Path
import sys, gzip
data=Path(__file__).with_name('theme.html').read_bytes()
data=gzip.compress(data,compresslevel=9,mtime=0)
out=Path(sys.argv[1])
text='static const unsigned char theme_page[]={'+','.join(map(str,data))+'};\n'
if not out.exists() or out.read_text()!=text:
    out.write_text(text)
