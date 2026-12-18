"""Bounded, declarative dashboard layout. Keep validation paired with native_format.h."""
import re
import struct

GAUGES = ('none', 'leaves', 'dots', 'line')
MOTIONS = ('still', 'river', 'ripple')


def validate(v):
    if len(v) != 224 or any(type(x) is not int or not 0 <= x <= 65535 for x in v):
        raise ValueError('Expected 224 unsigned 16-bit words')
    if (v[0] != 32 or v[1] > 1 or v[218] != 1 or v[219] >= len(GAUGES)
            or v[220] >= len(MOTIONS) or v[221] > 359 or v[222] > 359):
        raise ValueError('Unsupported agent layout')
    for i, name, low, high in ((6,'speed height',24,115), (7,'speed width',36,240),
                               (10,'lamp scale',100,100), (13,'gear size',12,40),
                               (18,'reading size',12,32), (24,'max_kmh',1,999),
                               (25,'point count minus one',1,95), (223,'unit size',12,32)):
        if not low <= v[i] <= high:
            raise ValueError(f'{name} must be in {low}..{high}')
    if any(v[i] > 359 for i in range(4,218) if i != 24):
        raise ValueError('Coordinates must be in 0..359')


def encode(m):
    def vector(name, values, n):
        if not isinstance(values, list) or len(values) != n or any(type(x) is not int for x in values):
            raise ValueError(f'{name} requires {n} integers')
        return values

    def color(name):
        if not re.fullmatch(r'#[0-9A-Fa-f]{6}', m[name]):
            raise ValueError(f'{name} requires #RRGGBB')
        r,g,b = bytes.fromhex(m[name][1:])
        return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)

    fields = {'speed':4, 'lamp':2, 'gear':3, 'read':5, 'devices':3, 'focus':2, 'unit':3}
    expected = set(fields) | {'version','light','accent','hot','gauge','motion','points','max_kmh'}
    if set(m) != expected:
        raise ValueError(f'Check missing or unexpected fields: {sorted(set(m)^expected)}')
    if type(m['light']) is not bool or m['version'] != 1:
        raise ValueError('Expected version 1 and boolean light')
    for k,n in fields.items():
        vector(k,m[k],n)
    if not 2 <= len(m['points']) <= 96:
        raise ValueError('Expected 2..96 ordered scale positions')
    points = [x for p in m['points'] for x in vector('point',p,2)]
    v = [32,int(m['light']),color('accent'),color('hot'),*m['speed'],*m['lamp'],100,
         *m['gear'],*m['read'],*m['devices'],*m['focus'],m['max_kmh'],len(points)//2-1,
         *points,*([0]*(192-len(points))),1,GAUGES.index(m['gauge']),MOTIONS.index(m['motion']),*m['unit']]
    validate(v)
    return struct.pack('<224H',*v)
