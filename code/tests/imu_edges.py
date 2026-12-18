"""Exercise actual IMU scanline code at all integer rolls and pitch limits."""
import subprocess, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=(root/'code/projects/wb5e_lvgl/ap/kaifeng.c').read_text()
init=src[src.index(' for(int y=0;y<360;y++){',src.index('static void unpack_terrain')):src.index(' BK_LOGI("kf","KF_TERRAIN side')]
body=src[src.index('static int shift;'):src.index('static void instrument_line')]
# For an affine scanline, endpoints bound all its texture samples.
body=body.replace('for(;x<end;x++,u+=dx,v+=dy)*p++=landscape[(v>>14)*SIDE+(u>>14)];','''
  assert(x>=0 && end<=360);
  for(int k=0;k<2;k++){
    int offset=k?end-x-1:0;
    assert((unsigned)((u+dx*offset)>>14)<SIDE);
    assert((unsigned)((v+dy*offset)>>14)<SIDE);
  }
''')
assert 'dx*offset' in body
program="""
#include <math.h>
#include <assert.h>
#include <string.h>
#define SIDE 456
#define LV_CLAMP(a,v,b) fmaxf(a,fminf(v,b))
typedef unsigned short pixel;
static pixel dst[360*360],paper[360*360],storage[SIDE*SIDE],*landscape=storage;
static int span[360],imu_note;
static float bank,pitch;
"""+body+'int main(void){'+init+"""
 for(int y=0;y<360;y++)for(int x=0;x<360;x++){
   int dx=2*x-359,dy=2*y-359;
   if(dx*dx+dy*dy<=360*360)assert(x>=180-span[y] && x<180+span[y]);
 }
 for(bank=-180;bank<=180;bank++)for(pitch=-20;pitch<=20;pitch+=20)terrain_draw();
}
"""
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'scan'
    subprocess.run(['cc','-xc','-','-O2','-lm','-o',str(exe)],input=program,text=True,check=True)
    subprocess.run([str(exe)],check=True)
print('PASS full IMU circle and 1083 transforms')
