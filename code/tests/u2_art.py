"""Round-trip v5 U2 artwork through the SDK decoder used by the AP."""
from pathlib import Path
import os
import re
import struct
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
sdk = Path(os.environ['BK7258_SDK_ROOT'])
puff = sdk/'ap/components/bk_thirdparty/zlib/zlib_v1_3_1/contrib/puff'
ap = root/'code/projects/wb5e_lvgl/ap'
pack = root/'code/scripts/pack_round66.py'

with tempfile.TemporaryDirectory() as temp:
    d = Path(temp)
    for name, folder, args in [('plain', 'old', []), ('packed', 'new', ['--u2-art'])]:
        subprocess.run(['python3', pack, '1', d/name, d/folder, *args], check=True)
    (d/'test.c').write_text(r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint16_t ch,adv;uint32_t pos;} kf_glyph_t;
#define NOR_ASSET_CRC_STRIDE 512u
static bool basic;
#define BASIC_ACTIVE basic
#include "new/kaifeng_nor_pack.h"
#include "new/u2_font.inc"
#include "whole_ota/u2_art.h"
static const uint8_t *selected_font(void){return sf_bits;}
#undef sf_bits
#define sf_bits original_bits
#define sf_glyphs16 original16
#define sf_glyphs22 original22
#include "ui/five_page/font.h"
#undef sf_bits
#undef sf_glyphs16
#undef sf_glyphs22
static uint8_t src[KF_SIZE], ref[KF_SIZE], dst[KF_EXPANDED_BYTES];
static void read_file(const char *name,void *buf,unsigned size,unsigned skip){
    FILE *f=fopen(name,"rb");
    assert(f && !fseek(f,skip,SEEK_SET) && fread(buf,1,size,f)==size && fgetc(f)==EOF);
    fclose(f);
}
int main(void){
    init_crc();
    read_file("plain",ref,KF_SIZE,32);
    read_file("packed",src,KF_SIZE,32);
    assert(digest(src,KF_SIZE)==KF_CRC);
    assert(kf_expand_art(dst,src));
    kf_bundle=dst;
    assert(!memcmp(ref,dst,KF_SIZE));
    assert(!memcmp(original_bits,selected_font(),sizeof original_bits));
    basic=true;
    kf_bundle=NULL;
    assert(selected_font()==basic_extra);
    basic=false;
    kf_bundle=dst;
    assert(!memcmp(original16,sf_glyphs16,sizeof original16));
    assert(!memcmp(original22,sf_glyphs22,sizeof original22));
    assert(!memcmp(original_bits,basic_extra,sizeof basic_extra));
    for(unsigned i=0;i<sizeof original16/sizeof *original16;i++)
        assert((original16[i].pos&0x7fffffff)+(original16[i].adv+4)*11<=sizeof basic_extra);
    FILE *out=fopen("signals","wb");
    assert(out && fwrite(r_signals,1,sizeof r_signals,out)==sizeof r_signals);
    fclose(out);
    src[0]^=1;
    assert(digest(src,KF_SIZE)!=KF_CRC);
    src[0]^=1;
    src[KF_SPLASH_BYTES]|=6; /* illegal DEFLATE block */
    assert(!kf_expand_art(dst,src));
    return 0;
}
""")
    subprocess.run(['cc','-std=c11','-O2','-I',ap,'-I',puff,'test.c',puff/'puff.c','-o','test'],cwd=d,check=True)
    subprocess.run([d/'test'],cwd=d,check=True)
    legacy = (d/'old/kaifeng_nor_pack.h').read_text()
    def array(name):
        values = re.search(name + r'\[\] = \{(.*?)\};',legacy)[1]
        return [int(v) for v in values.split(',')]
    splash = struct.pack('<256H', *array('boot_colors')) + bytes(array('boot_pixels'))
    assert (d/'packed').read_bytes()[32:32+len(splash)] == splash
    assert (d/'signals').read_bytes()==(root/'doc/round66/assets/1/signals.rgb').read_bytes()
    print('PASS v5 U2 base, symbols, fonts, BASIC coverage and damaged archive')
