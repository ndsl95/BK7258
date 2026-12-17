/* Starry Night, theme 01. The splash runs before U2 is available.
 * Draw directly into RGB565. No animation frames or additional LCD buffers. */
static void star_ray(int x,int y,int r,pixel light){
 for(int j=-r;j<=r;j++){
  int alpha=31-27*abs(j)/r;
  pixel *p=&dst[y*360+x+j],*q=&dst[(y+j)*360+x];
  *p=mix(*p,light,alpha);*q=mix(*q,light,alpha);
 }
 disc(x,y,1,WHITE);
}
static void star_sun(int x,int y,float f,float t){
 const pixel ochre=RGB(0xef9713),lemon=RGB(0xffd537),cream=RGB(0xfff6ac);
 const float th=t*6.2831853f;
 int radius=10+lroundf(25*f),halo=radius+6+lroundf(7*f);
 /* Concentric wash with individual tapered impasto strokes above it. */
 for(int j=-halo;j<=halo;j++)for(int i=-halo;i<=halo;i++){
  int d2=i*i+j*j;
  if(d2>halo*halo)continue;
  int d=(int)sqrtf(d2);
  pixel *p=&dst[(y+j)*360+x+i];
  if(d<=radius){
   int u=32*d/radius;
   *p=u<21?mix(cream,lemon,u):mix(lemon,ochre,(u-21)*2);
  }else *p=mix(*p,cream,25*(halo-d)/(halo-radius));
 }
 /* Precomputed directions let adjacent dabs follow the curvature of each orbit. */
 static const pixel pigment[]={RGB(0xffeca0),RGB(0xffc62f),RGB(0xf09c1b),RGB(0xffffcf),
                               RGB(0xffdb43),RGB(0xfffaae),RGB(0xffdc73),RGB(0xafe0cf)};
 unsigned seed=98411;
 float turn=.34f*f+.12f*sinf(th)*f;
 for(int k=0;k<240;k++){
  seed=1664525u*seed+1013904223u;
  float q=(seed&1023)/1024.f;
  float r=k<155?radius*sqrtf(q):radius+(halo-radius)*q;
  float angle=((seed>>10)&1023)*.006135923f+(k<155?turn:-turn);
  float cs=cosf(angle),sn=sinf(angle);
  pixel color=pigment[(seed>>24)%(k<155?7:8)];
  int half=1+(int)(r*(.075f+((seed>>20)&15)*.008f));
  int opacity=k<155?21:26-(int)(17*q);
  for(int j=-half;j<=half;j++){
   float dist=r-.5f*j*j/(r+1)+.12f*j;
   int i=x+lroundf(dist*cs-j*sn),v=y+lroundf(dist*sn+j*cs);
   int alpha=opacity*(2*half-abs(j))/(2*half);
   pixel *p=&dst[v*360+i];
   *p=mix(*p,color,alpha);
   if(abs(j)<half/2)p[360]=mix(p[360],color,alpha/2);
  }
 }
}
static void star_boot(unsigned percent,uint32_t elapsed){
 float f=percent*.01f;
 star_sun(237,93,f,(elapsed%1800)/1800.f);
 for(int i=0;i<5;i++){
  int x=(int[]){66,107,145,182,278}[i],y=(int[]){64,118,30,42,154}[i];
  if(percent>=15*(i+1))star_ray(x,y,3+((elapsed/180+i)%4),GOLD);
 }
}
static void star_gauge(float progress){
 const pixel gold=RGB(0xffd34a);
 int n=(int)(progress*80);
 for(int k=0;k<=n&&progress>0;k++){
  int x=r_points[2*k],y=r_points[2*k+1];
  if(k)stroke(r_points[2*k-2],r_points[2*k-1],x,y,3,gold);
  int len=k%10==0?13:k%5==0?8:4;
  stroke(x,y,x+(180-x)*len/161,y+(180-y)*len/161,2,gold);
 }
 float a=(151+238*progress)*.017453293f,dx=cosf(a),dy=sinf(a);
 for(int i=-6;i<=20;i++){
  int w=(20-i)/6;
  for(int j=-w-1;j<=w+1;j++){
   int x=180+lroundf((161-i)*dx-j*dy),y=180+lroundf((161-i)*dy+j*dx);
   putpixel(x,y,abs(j)>w||i==-6?WHITE:RGB(0xfb4127));
  }
 }
}
