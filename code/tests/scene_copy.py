"""Run the display port's actual copy paths with a deferred DMA mock."""
from pathlib import Path
import subprocess
import tempfile

port = Path('code/patches/lv_port_disp_v9.c').read_text()
copy = port[port.index('static void *prefill_src;'):port.index('void tap_submit(')]
program = r'''
#include <assert.h>
#define THEME_BENCH
unsigned trial_bus;
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef struct { uint16_t *frame; } frame_buffer_t;
static uint16_t src[360*360], dst[360*360];
static frame_buffer_t buf = {dst}, *copy_buf = &buf;
static bool lv_new_frame_flag=true, tap_unsynced=true;
static uint16_t *in, *out;
static unsigned width, height, pixels;

static void lv_dma2d_memcpy_wait_transfer_finish(void){
 if(!in)return;
 for(unsigned j=0;j<height;j++)
  memcpy(out+360*j,in+360*j,2*width);
 in=NULL;
}
static void lv_dma2d_memcpy_last_frame(void *s,void *d,unsigned w,unsigned h,unsigned a,unsigned b){
 assert(!in&&!a&&!b);
 pixels+=w*h;
 in=s;out=d;width=w;height=h;
}
static void wb5e_dma2d_sync_area(void *s,void *d,unsigned w,unsigned h,unsigned x,unsigned y,unsigned dx,unsigned dy){
 lv_dma2d_memcpy_wait_transfer_finish();
 assert(w==360&&h==360&&x+dx<=w&&y+dy<=h);
 lv_dma2d_memcpy_last_frame((uint16_t*)s+y*w+x,(uint16_t*)d+y*w+x,dx,dy,0,0);
}
''' + copy + r'''
static void paint(void *target,void *ctx){
 unsigned rows=*(unsigned *)ctx;
 assert(target==dst&&in&&out==dst+rows*360);
 assert(!memcmp(dst+80*360,src+80*360,(rows-80)*720));
 dst[rows*360-1]=0;
}
int main(void){
 for(int i=0;i<360*360;i++)src[i]=1+i%65534;
 for(trial_bus=0;trial_bus<=8;trial_bus+=8)
 for(int split=0;split<=1;split++)for(int crop=0;crop<=1;crop++)for(int early=0;early<=2;early++){
  memset(dst,0,sizeof(dst));
  if(early){
   tap_queue_copy(src,early);
   lv_dma2d_memcpy_wait_transfer_finish();
   if(early==2)memset(dst,0,sizeof(dst)); // stale generation
  }
  tap_copy_scene(src,1,split,crop);
  assert(tail_busy==(early==1||(split&&!crop)));
  if(tail_busy)assert(!memcmp(src,dst,2*360*DIAL_ROWS));
  tap_finish_tail();
  assert(!in&&!tail_busy);
  for(int y=0;y<360;y++)for(int x=0;x<360;x++){
   int dx=x-180,dy=y-180,i=360*y+x;
   if(!crop||early==1||dx*dx+dy*dy<=183*183)assert(src[i]==dst[i]);
  }
 }
 for(trial_bus=0;trial_bus<=8;trial_bus+=8)
 for(unsigned rows=140;rows<=168;rows+=28){
  memset(dst,0,sizeof(dst));
  pixels=0;
  tap_copy_round(src,rows,paint,&rows);
  assert(pixels==(trial_bus?115488:116288));
  for(int y=0;y<360;y++)for(int x=0;x<360;x++){
   int dx=x-180,dy=y-180,i=360*y+x;
   if(dx*dx+dy*dy<=183*183&&i!=(int)(rows*360-1))assert(src[i]==dst[i]);
  }
  assert(!in&&!dst[rows*360-1]);
  assert(!memcmp(dst+rows*360,src+rows*360,720*(280-rows)));
 }
 puts("PASS DMA copy, stale generation, tail fence and round display coverage");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'dma'
    subprocess.run(['cc','-std=c11','-O2','-Wall','-Werror','-x','c','-','-o',exe],
                   text=True,input=program,check=True)
    subprocess.run([exe],check=True)
