"""Check cached theme 001 scale against the original, including DMA boundary."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/'code/scripts'))
from theme_catalog import metadata

ap = root/'code/projects/wb5e_lvgl/ap'
points = metadata(1)[1]['points']
assert len(points) == 81
coords = ','.join(str(round(c)) for xy in points for c in xy)
core = (ap/'kaifeng.c').read_text()
dial = (ap/'themes/001-starry-night/dial.h').read_text()
reading = (ap/'themes/001-starry-night/readings.h').read_text()
wash = reading[reading.index('#ifdef DASHBOARD_DUAL_PLAYER'):reading.index(' text(cx-9')]
program = '''
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "graphics/rgb565.h"
#define DASHBOARD_DUAL_PLAYER 1
#define psram_malloc malloc
#define psram_free free
static unsigned panel;
static pixel *dst, a[360*360], b[360*360];
static const uint16_t r_points[]={''' + coords + '''};
static inline pixel hud(pixel p){return p;}
''' + core[core.index('static inline void putpixel('):core.index('\n}',core.index('static void stroke('))+2] + '\n' + dial[dial.index('#ifdef DASHBOARD_DUAL_PLAYER'):] + '''
static inline pixel wire(pixel p){return (pixel)~__builtin_bswap16(p);}
static inline pixel hud_mix(pixel a,pixel c,int w){return mix(a,c,w);}
static void shade(int cx){
''' + wash + '''
}
int main(void){
 for(int i=0;i<360*360;i++){a[i]=(uint16_t)(i*263);b[i]=wire(a[i]);}
 panel=0;dst=a;shade(118);shade(240);
 panel=1;dst=b;shade(118);shade(240);
 for(int i=0;i<360*360;i++)assert(a[i]==wire(b[i]));
 puts("PASS wire-format reading wash");
 panel=0;
 bake_ticks();
 assert(dial_pos);
 for(unsigned i=0;i<=1600;i++){
  memset(a,0,sizeof a);memset(b,0,sizeof b);
  panel=0;dst=a;star_gauge(i/1600.f);
  panel=1;dst=b;star_gauge(i/1600.f);
  assert(!memcmp(a,b,sizeof a));
  for(unsigned j=272*360;j<360*360;j++)assert(!b[j]);
 }
 printf("PASS 1601 dial positions, %u cached writes, lower DMA strip clear\\n",dial_ends[80]);
 free(dial_pos);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'dial'
    subprocess.run(['cc','-std=c11','-O2','-I'+str(ap),'-xc','-','-lm','-o',str(exe)],
                   input=program, text=True, check=True)
    subprocess.run([str(exe)], check=True)
