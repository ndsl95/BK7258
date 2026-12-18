/* Check packed rows, outlines and untouched pixels independently of LVGL. */
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
typedef uint16_t pixel;
static pixel dst[360*360], ref[360*360], kf_colors[16];
static uint8_t kf_digits[41000];
static int panel=1;
#define INK 0x1fff
#define psram_malloc malloc
static pixel wire(pixel c){return (pixel)~__builtin_bswap16(c);}
#include "theme_engine/glyphs.inc"

int main(void){
 for(unsigned k=0;k<16;k++)kf_colors[k]=k*0x421;
 for(unsigned k=0;k<41000;k++)kf_digits[k]=(k%41<9||k<820||k>40500)?0:(uint8_t)(k*31);
 prepare_digits();
 assert(glyph_map);
 for(int d=0;d<10;d++)for(int w=50;w<=75;w+=25){
  memset(ref,0x5e,sizeof ref);
  memcpy(dst,ref,sizeof dst);
  int x=180-w/2;
  for(int pass=0;pass<2;pass++)for(int j=0;j<83;j++)for(int i=0;i<w;i++){
   unsigned k=j*100/83*820+d*82+i*82/w;
   unsigned c=kf_digits[k/2]>>((k%2)*4)&15;
   if(!c)continue;
   pixel *q=ref+(136+j)*360+x+i;
   if(pass)*q=wire(kf_colors[c]);
   else for(int n=-2;n<=2;n++)if(n)q[n]=q[n*360]=wire(INK);
  }
  assert(put_digit(x,177,w,83,d));
  assert(!memcmp(ref,dst,sizeof dst));
 }
 assert(!put_digit(0,177,75,83,1));
 assert(!put_digit(60,177,75,83,10));
 free(glyph_map);
 puts("PASS 20 packed glyphs including margins and outlines");
}
