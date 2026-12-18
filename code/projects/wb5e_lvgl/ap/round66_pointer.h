/* The packer links only the matching theme's RGB565 masks into its AP.
 * Two header bytes (theme, radial flag), 50x50 head and 9x9 passed mark.
 * Rotation uses the vector from the dial centre, never the direction of
 * acceleration. Upright silhouettes stay legible on either side of a dial. */
enum { POINTER_BYTES=2+3*(50*50+9*9) };
#if defined(KF_HOST) && !defined(DASHBOARD_NATIVE)
static const uint8_t *r_pointer;
#elif defined(ROUND_POINTER) && !defined(DASHBOARD_NATIVE)
_Static_assert(sizeof r_pointer==POINTER_BYTES,"Pointer asset size");
#endif

#if defined(KF_HOST) || defined(ROUND_POINTER)
static void passed_mark(int x,int y){
 const uint8_t *p=r_pointer+2+3*50*50;
 for(int v=-4;v<=4;v++)for(int u=-4;u<=4;u++,p+=3){
  if(!p[2]||(unsigned)(x+u)>=360||(unsigned)(y+v)>=360)continue;
  pixel *q=dst+(y+v)*360+x+u;
  *q=mix(*q,p[0]|(p[1]<<8),p[2]);
 }
}
static void pointer_head(int x,int y){
 int cs=256,sn=0;
 bool mirror=ROUND_ACTIVE_ID==66&&x>180;
 if(r_pointer[1]){
  float u=x-180,v=y-180,mag=sqrtf(u*u+v*v);
  if(mag>0){cs=lroundf(-v*256/mag);sn=lroundf(u*256/mag);}
 }
 /* Average a 2x2 neighbourhood with premultiplied opacity. */
 for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){
  int px=x+(mirror?-i:i),py=y+j;
  if((unsigned)px>=360||(unsigned)py>=360)continue;
  int u=24+((i*cs+j*sn+64)>>7),v=24+((j*cs-i*sn+64)>>7);
  if((unsigned)u>=49||(unsigned)v>=49)continue;
  const uint8_t *p=r_pointer+2+3*(50*v+u);
  int a=0,r=0,g=0,b=0;
  for(int k=0;k<4;k++){
   const uint8_t *s=p+3*((k&1)+50*(k/2));
   int w=s[2],col=s[0]|s[1]<<8;
   a+=w;r+=w*(col>>11);g+=w*((col>>5)&63);b+=w*(col&31);
  }
  if(!a)continue;
  pixel *q=dst+py*360+px,base=*q;
  r=(r+(128-a)*(base>>11)+64)>>7;
  g=(g+(128-a)*((base>>5)&63)+64)>>7;
  b=(b+(128-a)*(base&31)+64)>>7;
  *q=(r<<11)|(g<<5)|b;
 }
}
#endif
