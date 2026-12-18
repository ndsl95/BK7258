// Store only the actual row width and skip transparent margins.
static unsigned glyph_offset(unsigned d){return (d<10?d*81:810+(d-10)*56)*87;}
static uint8_t *glyph_map;
static uint16_t glyph_colors[17];
static void prepare_digits(void){
 uint8_t *all=psram_malloc(glyph_offset(20));
 if(!all)return;
 for(unsigned i=1;i<16;i++)glyph_colors[i]=wire(kf_colors[i]);
 glyph_colors[16]=wire(INK);
 for(int d=0;d<20;d++){
  int w=d<10?75:50,s=w+4;
  uint8_t *a=all+glyph_offset(d);
  memset(a,0,s*87);
  for(int pass=0;pass<2;pass++)for(int j=0;j<83;j++)for(int i=0;i<w;i++){
   unsigned k=(j*100/83)*820+d%10*82+i*82/w;
   unsigned c=(kf_digits[k>>1]>>((k&1)*4))&15;
   if(!c)continue;
   uint8_t *q=a+(j+2)*s+i+2;
   if(pass)*q=c;
   else q[-2]=q[-1]=q[1]=q[2]=q[s]=q[-s]=q[2*s]=q[-2*s]=16;
  }
  for(int j=0;j<87;j++){
   uint8_t *row=a+j*s;
   int l=0,r=s;
   while(l<r&&!row[l])l++;
   while(r>l&&!row[r-1])r--;
   a[s*87+2*j]=l;a[s*87+2*j+1]=r;
  }
 }
 __atomic_store_n(&glyph_map,all,__ATOMIC_RELEASE);
}
static int put_digit(int x,int y,int w,int h,int d){
 uint8_t *a=__atomic_load_n(&glyph_map,__ATOMIC_ACQUIRE);
 if(!a||!panel||h!=83||(w!=75&&w!=50)||x<2||x+w+2>360||y!=177)return 0;
 if((unsigned)d>=10)return 0;
 a+=glyph_offset(d+(w==50?10:0));
 // One private drawing-thread scratchpad. Read the map sequentially.
 static uint8_t scratch[3][81*87+1] __attribute__((aligned(8)));
 static const uint8_t *last[3];
 unsigned slot=(unsigned)x/90%3;
 if(last[slot]!=a){
  memcpy(scratch[slot],a,(w+6)*87);
  last[slot]=a;
 }
 a=scratch[slot];
 const uint8_t *span=a+(w+4)*87;
 pixel *row=dst+(y-43)*360+x-2;
 for(int j=0;j<87;j++,row+=360){
  unsigned end=span[1];
  for(unsigned i=span[0];i<end;i++){unsigned c=a[i];if(c)row[i]=glyph_colors[c];}
  span+=2;a+=w+4;
 }
 return 1;
}
