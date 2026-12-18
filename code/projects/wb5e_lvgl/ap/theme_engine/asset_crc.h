#pragma once
#include <stdint.h>
#include <string.h>

// CRC-32/ISO-HDLC, little-endian slicing by four. Publish the tables
// before launching either reader. The final check still reads back PSRAM.
static uint32_t lut[4][256];
static void init_crc(void){
 for(unsigned i=0;i<256;i++){
  unsigned x=i;
  for(int j=0;j<8;j++)x=(x>>1)^((x&1)?0xedb88320u:0);
  lut[0][i]=x;
 }
 for(unsigned n=1;n<4;n++)for(unsigned i=0;i<256;i++){
  unsigned x=lut[n-1][i];
  lut[n][i]=(x>>8)^lut[0][x&255];
 }
}
static uint32_t digest(const uint8_t *p,unsigned len){
 uint32_t v=~0u;
 while(len>=4){
  uint32_t word;
  memcpy(&word,p,4);
  v^=word;
  v=lut[3][v&255]^lut[2][(v>>8)&255]^lut[1][(v>>16)&255]^lut[0][v>>24];
  p+=4;len-=4;
 }
 while(len--)v=(v>>8)^lut[0][(v^*p++)&255];
 return ~v;
}
