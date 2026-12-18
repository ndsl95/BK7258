"""Compile conservative row limits for bilinear, transparent-index-zero textures."""
def header(blob, offsets, sizes, frames=73):
    if not sizes or len(sizes)!=len(offsets) or not isinstance(frames,int) or not 1<=frames<=256:
        raise ValueError('sprite count or frame count')
    spans, bases = [], []
    previous = 0
    for start, pitch in zip(offsets, sizes, strict=True):
        if not isinstance(pitch,int) or not 3<=pitch<=255 or pitch%2==0:
            raise ValueError('expected an odd sprite diameter from 3 to 255')
        if not isinstance(start,int) or start<previous or start+1024+frames*pitch*pitch>len(blob):
            raise ValueError('overlapping or truncated sprite data')
        previous=start+1024+frames*pitch*pitch
        bases.append(len(spans))
        for f in range(frames):
            p = start + 1024 + f*pitch*pitch
            for y in range(pitch-1):
                row = blob[p+y*pitch:p+(y+2)*pitch]
                used = [x for x in range(pitch) if row[x] or row[x+pitch]]
                first, stop = (max(0, used[0]-1), min(pitch-1, used[-1]+1)) if used else (0, 0)
                spans.append(first | (stop<<8))
    data = [','.join(map(str, spans[i:i+20])) for i in range(0,len(spans),20)]
    return ('static const unsigned span_base[]={'+','.join(map(str,bases))+'};\n'
            'static const uint16_t span_rows[]={\n'+',\n'.join(data)+'};\n')
