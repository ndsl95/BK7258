"""Build one fixed-layout round dashboard U2 package and its paired AP header."""
import argparse
import json
from theme_catalog import metadata
import re
import struct
import zlib
from pathlib import Path

from PIL import Image
from pack_kaifeng_nor import BASE, END, STRIDE, FORMATS, numbers

ROOT = Path(__file__).resolve().parents[2]


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def indexed(folder, name, size, colors=256):
    with Image.open(folder / (name + '.png')) as im:
        rgba = im.convert("RGBA").resize(size, Image.Resampling.LANCZOS)
    pic = rgba.convert("RGB").quantize(colors)
    palette = bytes(pic.getpalette()).ljust(768, b'\0')
    table = [rgb565(*palette[i:i+3]) for i in range(0, colors*3, 3)]
    data = pic.tobytes()
    if colors == 15:
        idx = [v+1 if a >= 105 else 0 for v, a in zip(data, rgba.getchannel("A").tobytes())]
        data = bytes(a | b << 4 for a, b in zip(idx[::2], idx[1::2]))
        table.insert(0, 0)
    return table, data


def starry_archive(payload, folder, boot, image, ap):
    """Keep the exact OTA base size. The verified prefix is the temporary splash."""
    font = (ROOT/'code/projects/wb5e_lvgl/ap/ui/five_page/font.h').read_text()
    bitmaps, tables = font.split('};', 1)
    bits = bytes(int(v, 16) for v in re.findall(r'0x([0-9a-fA-F]{2})', bitmaps))
    small, large = tables.split('static const kf_glyph_t sf_glyphs22[]=')
    def offsets(text, size):
        for advance, pos in re.findall(r'\{\d+,(\d+),0x80000000u\+(\d+)\}', text):
            yield int(pos), int(pos) + (int(advance)+4)*(size+6)//2
    cutoff = max(end for _,end in offsets(small,16))
    if cutoff != min(pos for pos,_ in offsets(large,22)) or max(end for _,end in offsets(large,22)) != len(bits):
        raise ValueError('Unexpected five-page glyph layout')
    # BASIC forces 16 px, including the extra menu characters.
    ap.mkdir(parents=True, exist_ok=True)
    (ap/'u2_font.inc').write_text('static const uint8_t basic_extra[]={' +
                                 numbers(bits[:cutoff]) + '};\n' + tables)
    signals = (folder/'signals.rgb').read_bytes()
    if len(signals)!=14092 or signals[0]!=1 or signals[3] not in (22,29) or max(signals[6::3])>32:
        raise ValueError('Invalid Starry Night signals')
    prefix = struct.pack('<256H', *boot) + image
    raw = bytes(payload) + signals + bits
    encoder = zlib.compressobj(9, zlib.DEFLATED, -15)
    stream = encoder.compress(raw) + encoder.flush()
    if len(prefix)+len(stream)>len(payload) or len(payload)!=526848:
        raise ValueError('Compressed artwork exceeds v5 U2 slot')
    defines = [
        '#define KF_U2_ART 1',
        f'#define KF_SPLASH_BYTES {len(prefix)}u',
        f'#define KF_DEFLATE_BYTES {len(stream)}u',
        f'#define KF_EXPANDED_BYTES {len(raw)}u',
        f'#define KF_EXPANDED_CRC {zlib.crc32(raw):#010x}u',
        'static const uint8_t *kf_splash_art;',
        '#define boot_colors ((const uint16_t *)kf_splash_art)',
        '#define boot_pixels (kf_splash_art+512)',
        f'#define r_signals (*(const uint8_t (*)[{len(signals)}])(kf_bundle+KF_SIZE))',
        f'#define sf_bits (BASIC_ACTIVE ? basic_extra : kf_bundle+KF_SIZE+{len(signals)}u)',
    ]
    return (prefix+stream).ljust(len(payload), b'\xff'), defines


def pack(theme, output, ap, installer=False, project=None, u2_art=False):
    if u2_art and (theme!=1 or installer or (project and (project/"assets").exists())):
        raise ValueError('U2 artwork requires the v5 Scene21 application')
    folder, m = metadata(theme)
    if project:
        spec=json.loads((project/'project.json').read_text(encoding='utf-8-sig'))
        if theme not in (1,32,40) or spec != {'api':1,'base':theme}:
            raise ValueError('Project and base mismatch')
        if (project/'assets').is_dir():
            folder=project/'assets'
            m=json.loads((folder/'theme.json').read_text(encoding='utf-8-sig'))
        if m['id']!=theme or (theme==32 and len(m['points'])!=24):
            raise ValueError('Do not change base ID or bamboo point count')
        if any(len(p)!=2 or any(not 0<=x<360 for x in p) for p in m['points']):
            raise ValueError('Scale coordinates outside 360 px')
        if not (24<=m['speed'][2]<=120 and 36<=m['speed'][3]<=240):
            raise ValueError('Invalid speed geometry')
    payload = bytearray()
    views = []

    def add(kind, name, values):
        fmt = FORMATS[kind]
        count = len(values) // len(fmt)
        payload.extend(bytes(-len(payload) % 4))
        offset = len(payload)
        payload.extend(values if isinstance(values, bytes) else struct.pack('<'+fmt*count, *values))
        views.append(f'#define {name} (*(const {kind} (*)[{count}])(kf_bundle + {offset}u))')
        views.append(f'_Static_assert(sizeof({name}) == {len(payload)-offset}, "{name} layout");')

    for art, side, pal, pixels in [('home',360,'kf_palette','kf_art'),
                                   ('scene',456,'r_scene_colors','r_scene'),
                                   ('page',240,'r_page_colors','r_page')]:
        table, data = indexed(folder, art, (side, side))
        add('uint16_t', pal, table)
        add('uint8_t', pixels, data)
    table, data = indexed(folder, 'nums', (820, 100), 15)
    add('uint16_t', 'kf_colors', table)
    add('uint8_t', 'kf_digits', data)
    fonts = (ROOT/'doc/bk7258-kaifeng-20261214/kaifeng_assets.inc').read_text()
    for bits in (16,22,30):
        for part, kind in [('bits','uint8_t'),('glyphs','kf_glyph_t')]:
            name = f'kf_{part}{bits}'
            body = re.search(rf'{name}\[\]\s*=\s*\{{(.*?)\}};', fonts, re.S)[1]
            add(kind, name, list(map(int, re.findall(r'\d+',body))))
    def color(key):
        return rgb565(*bytes.fromhex(m[key][1:7]))
    points = m['points']
    if not 2 <= len(points) <= 96:
        raise ValueError(len(points))
    if 'rpm' in m or ('max_kmh' in m and not 1 <= m['max_kmh'] <= 999):
        raise ValueError(f'Invalid vehicle speed scale for {theme}')
    fields = [theme, m['light'], color('accent'), color('hot'), *m['speed'],
              *m['lamp'][:2], m['lamp'][2]*100, *m['gear'], *m['read'], *m['devices'],
              *m['focus'], m.get('max_kmh', 0), len(points)-1]
    assert len(fields) == 26
    add('uint16_t', 'r_meta', list(map(round,fields)))
    xy = [round(v) for p in points for v in p]
    add('uint16_t', 'r_points', xy + [0]*(192-len(xy)))
    payload.extend(bytes(-len(payload) % STRIDE))
    if BASE+32+len(payload)>END:
        raise ValueError('U2 slot overflow')
    boot, image = indexed(folder, 'boot', (240,240))
    if u2_art:
        payload, art_defs = starry_archive(payload, folder, boot, image, ap)
    else:
        art_defs = ['static const uint16_t boot_colors[] = {'+numbers(boot)+'};',
                    'static const uint8_t boot_pixels[] = {'+numbers(image)+'};']
    checks, crc = [], 0
    for i in range(0,len(payload),STRIDE):
        crc = zlib.crc32(payload[i:i+STRIDE],crc)
        checks.append(crc)
    layout = zlib.crc32(('\n'.join(views)+str(theme)).encode())
    # Distinguish compressed U2 artwork from the legacy raw layout.
    if u2_art:
        layout = zlib.crc32(b'KF_U2_ART/1', layout)
    header = struct.pack('<4s7I',b'KFNR',1,len(payload),crc,layout,360,456,STRIDE)
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_bytes(header+payload)
    code = ['#pragma once','#define ROUND66 1',f'#define ROUND_THEME_ID {theme}',
            f'#define KF_BASE {BASE:#x}u',
            f'#define KF_END {END:#x}u',f'#define KF_SIZE {len(payload)}u',
            f'#define KF_CRC {crc:#010x}u','#ifndef KF_INSTALLER',
            f'_Static_assert(NOR_ASSET_CRC_STRIDE=={STRIDE},"CRC stride");',
            'static const uint8_t kf_header[] = {'+numbers(header)+'};',
            'static const uint32_t kf_checks[] = {'+numbers(checks)+'};',
            *art_defs,
            'static const uint8_t *kf_bundle;',*views,'#endif']
    code.append('#if defined(DASHBOARD_NATIVE) || ROUND_THEME_ID==40')
    if theme in (1,40):
        # Same six hand-traced lava channels as the original eight-page Fuji.
        code.append(next(line for line in fonts.splitlines() if line.startswith('static const int8_t gullies[')))
    code.append('#endif')
    if not installer and 67 <= theme <= 78:
        # The renderer precomputes transitions from the exact RGB565 paper.
        # These stay in the associated AP image. U2 layout is unchanged.
        bar = (folder / 'speed.bar').read_bytes()
        if bar[:32] != header or len(bar) <= 32 or (len(bar)-32) % 6:
            raise ValueError(f'Regenerate speed.bar for {theme} using render.sh --bars')
        last = 0
        for key, offset, color in struct.iter_unpack('<HHH', bar[32:]):
            if not last <= key//2 <= m['max_kmh'] or ((key & 1)<<16)+offset >= 360*360:
                raise ValueError(f'Invalid speed.bar event for {theme}')
            last = key//2
        code += ['#if !defined(KF_INSTALLER) && !defined(KF_HOST)',
                 'static const uint16_t r_bar[] = {']
        for i in range(32,len(bar),96):
            row = bar[i:i+96]
            code.append(numbers(struct.unpack('<'+'H'*(len(row)//2),row))+',')
        code += ['};', '#define r_bar_words (sizeof r_bar / sizeof *r_bar)', '#endif']
    if not installer and not u2_art and theme not in (47,72,79,85):
        data = (folder/'signals.rgb').read_bytes()
        if len(data)!=14092 or data[0]!=theme or data[3] not in (22,29) or max(data[6::3])>32:
            raise ValueError(f'Regenerate signals.rgb for {theme} using round66_signals.cjs')
        code += ['#if !defined(KF_INSTALLER) && !defined(KF_HOST)',
                 'static const uint8_t r_signals[] = {']
        for i in range(0,len(data),48):
            code.append(numbers(data[i:i+48])+',')
        code += ['};', '#endif']
    if not installer and (43 <= theme <= 60 or 62 <= theme <= 66 or 79 <= theme <= 108):
        data = (folder/'pointer.rgb').read_bytes()
        if len(data)!=7745 or data[0]!=theme or data[1]>1 or max(data[4::3])>32:
            raise ValueError(f'Regenerate pointer.rgb for {theme} using round66_pointers.cjs')
        code += ['#if !defined(KF_INSTALLER) && !defined(KF_HOST)',
                 '#define ROUND_POINTER 1','static const uint8_t r_pointer[] = {']
        for i in range(0,len(data),48):
            code.append(numbers(data[i:i+48])+',')
        code += ['};', '#endif']
    ap.mkdir(parents=True,exist_ok=True)
    if project:
        code.append('#define ROUND_PROJECT 1')
        (ap/'project_theme.inc').write_bytes((project/'theme.c').read_bytes())
    (ap/'kaifeng_nor_pack.h').write_text('\n'.join(code)+'\n')
    if installer:
        blob = header+payload
        (ap/'kaifeng_bytes.inc').write_text(''.join(numbers(blob[i:i+32])+',\n'
                                                   for i in range(0,len(blob),32)))
    print(f'Theme {theme} size={len(payload)} CRC32={crc:08x}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('theme',type=int)
    parser.add_argument('output',type=Path)
    parser.add_argument('ap',type=Path)
    parser.add_argument('--project',type=Path)
    parser.add_argument('--installer',action='store_true')
    parser.add_argument('--u2-art',action='store_true')
    pack(**vars(parser.parse_args()))
