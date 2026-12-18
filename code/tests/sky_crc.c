#include <assert.h>
#include <stdio.h>
#include "theme_engine/asset_crc.h"
int main(void){
 uint8_t block[2052];
 init_crc();
 assert(digest((const uint8_t*)"123456789",9)==0xcbf43926u);
 for(unsigned i=0;i<sizeof block;i++)block[i]=i*67u;
 for(unsigned skip=0;skip<4;skip++){
  uint32_t v=~0u;
  for(unsigned n=0;n<=2048;n++){
   assert(digest(block+skip,n)==~v);
   v^=block[skip+n];
   for(unsigned j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0);
  }
 }
 puts("PASS CRC lengths 0..2048 with all four alignments");
}
