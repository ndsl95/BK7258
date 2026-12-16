/* Host only. Compile the original bar painter into an ordered list of
 * RGB565 changes. Position uses 17 bits, the other 15 hold the speed. */
#include "motorcycle.h"
static int bake_bar(int id,const char *filename){
 assert(id>=67 && id<=78 && id==r_meta[ID66]);
 FILE *out=fopen(filename,"wb");assert(out);
 assert(fwrite(kf_bundle-32,1,32,out)==32);
 static pixel previous[360*360],surface[360*360],base[360*360];
 for(int i=0;i<360*360;i++)previous[i]=base[i]=kf_palette[kf_art[i]];
 paper=base;dst=surface;
 unsigned changes=0;
 for(speed=0;speed<=r_meta[MAX_KMH];speed++){
  memcpy(dst,paper,sizeof surface);
  motorcycle_bar(id);
  for(unsigned i=0;i<360*360;i++)if(dst[i]!=previous[i]){
   uint16_t entry[]={2*speed+(i>>16),i,dst[i]};
   assert(fwrite(entry,2,3,out)==3);
   previous[i]=dst[i];changes++;
  }
 }
 assert(changes && !fclose(out));
 printf("BAR %d %u events, %u bytes\n",id,changes,6*changes);
 return 0;
}
