/* Speed-saturated scenery. phase is advanced by the LVGL timer. */
#define TAU66 6.283185307f
static float wrap66(float t){return t-floorf(t);}
static void dab(int x,int y,pixel color,float opacity){
 if((unsigned)x>=360||(unsigned)y>=360||opacity<=0)return;
 pixel *p=&dst[360*y+x];
 *p=mix(*p,color,lroundf(32*clamp01(opacity)));
}
static void spark66(int x,int y,int r,pixel color,float energy){
 if(r<1||energy<.03f)return;
 glow(x,y,r+4,color,13*energy);
 for(int j=-r;j<=r;j++){
  float w=energy*(1-fabsf((float)j/r));
  dab(x,y+j,WHITE,w);dab(x+j,y,color,w);
  if(!(j%2)){dab(x+j/2,y+j/2,WHITE,w*.62f);dab(x+j/2,y-j/2,WHITE,w*.62f);}
 }
}
/* Oriented brush stroke with a tapered tail, used for rain, rays and trails. */
static void tail66(float x,float y,float dx,float dy,pixel c,float f){
 int n=1+(int)fmaxf(fabsf(dx),fabsf(dy));
 for(int j=0;j<=n;j++){
  float u=(float)j/n;
  int a=lroundf(x+u*dx),b=lroundf(y+u*dy);
  dab(a,b,c,f*(1-u));dab(a,b+1,c,.48f*f*(1-u));
 }
}
static void leaf66(int x,int y,float a,float r,pixel c,pixel tip,float f){
 float ca=cosf(a),sa=sinf(a);
 for(int i=-r;i<=r;i++){
  float w=.46f*r*(1-i*i/(r*r));
  for(int j=-w;j<=w;j++){
   dab(lroundf(x+ca*i-sa*j),lroundf(y+sa*i+ca*j),j<0?tip:c,f);
  }
 }
}
static void ripple66(int x,int y,int r,pixel c,float f){
 for(int i=-r;i<=r;i++){
  float h=sqrtf(r*r-i*i)*.17f;
  dab(x+i,y+lroundf(h),c,f);dab(x+i,y-lroundf(h),WHITE,.8f*f);
 }
}
static void sweep66(int x,int y,int r,float a,pixel c,float power){
 for(int j=0;j<86;j++){
  float t=a-j*.012f,f=power*(1-j/86.f);
  float ca=cosf(t),sa=sinf(t);
  for(int k=-2;k<=2;k++)dab(x+(r+k)*ca,y+(r+k)*sa,c,f*(1-.28f*abs(k)));
 }
 spark66(x+r*cosf(a),y+r*sinf(a),10,c,power);
}
/* Head and tail track the real instrument scale, independent of the
 * background saturation setting. Mirrored gauges have two simultaneous tips. */
static void scale_trail(int id,float f){
 int n=r_meta[MARKS];
 float s=clamp01((float)speed/(r_meta[MAX_KMH]?r_meta[MAX_KMH]:160));
 for(int side=0;side<1+(id==61||id==66);side++){
  pixel c=side?r_meta[HOT]:r_meta[TINT];
  for(int j=0;j<=32;j++){
   float u=s-j*.005f;
   if(u<0)break;
   int x,y;
   if(id==61){float p=20*u;x=p<6?38:38+(p-6)*6.65f;y=p<6?225-p*11:159-(p-6)*8.15f;}
   else if(id==66){x=48+54*u;y=159-89*u;}
   else{
    int k=(int)(n*u);if(k==n)k--;
    const uint16_t *p=&r_points[2*k];
    x=lroundf(p[0]+(p[2]-p[0])*(n*u-k));
    y=lroundf(p[1]+(p[3]-p[1])*(n*u-k));
   }
   if(side)x=360-x;
   float weight=(1-j/33.f)*(.44f+.56f*f);
   glow(x,y,7,c,9*weight);
   if(j==0){glow(x,y,16,c,15*weight);glow(x,y,8,WHITE,14*weight);}
  }
 }
}
#if defined(KF_HOST) || ROUND_THEME_ID==1
/* Two independent sets of curved brush marks. Keep the cypress, scale
 * and village on the original layer. One sine/cosine pair per strand,
 * then step along the spiral with an incremental rotation. */
static void sky_brush(float x,float y,float w,pixel color,float opacity){
 int x0=(int)(x-w),y0=(int)(y-w),x1=(int)(x+w+1),y1=(int)(y+w+1);
 float inner=w*w-w+.25f,outer=inner+2*w;
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
  float d=(j-y)*(j-y)+(i-x)*(i-x);
  if(d<outer)dab(i,j,color,opacity*(d<inner?1:(outer-d)/(2*w)));
 }
}
#include "starry_flow.h"
/* A travelling brush leaves a broken, tapered band along each curve.
 * Shift by one brush spacing per cycle, not a whole trip across the sky. */
static void sky_streams(float f,float t){
 if(f<=0)return;
 for(unsigned k=0;k<sizeof sky_paths/sizeof *sky_paths;k++){
  const struct sky_path *path=sky_paths+k;
  const struct sky_knot *p=sky_knots+path->start;
  int end=2*(path->count-1);
  for(int lane=0;lane<(path->ground?4:6);lane++){
   int seed=(k*47+lane*31)%101;
   float offset=path->ground?(lane-1.5f)*1.45f:(lane-2.5f)*1.86f;
   int len=12+seed%16;
   int tone=(path->tone+(int[]){-1,1,-1,0,1,0}[lane]+8)%8;
   float origin=path->stride*wrap66(t+seed*.01f);
   for(float start=origin-path->stride;start<end;start+=path->stride){
    for(int j=0;j<len;j++){
     float s=start+j;
     if(s<0||s>=end)continue;
     int i=(int)s/2;
     float w=s*.5f-i;
     float fade=p[i].fade+w*(p[i+1].fade-p[i].fade);
     if(fade<1)continue;
     float u=(float)j/len,shape=4*u*(1-u);
     float across=(offset+.9f*(u-.5f)+((seed+j/3)%3)*.16f)/32;
     float x=.125f*(p[i].x+w*(p[i+1].x-p[i].x))+across*p[i].nx;
     float y=.125f*(p[i].y+w*(p[i+1].y-p[i].y))+across*p[i].ny;
     float a=f*(path->ground?.55f:1.f)*(fade/32)*shape*((seed+j/3)%5?.60f:.34f);
     sky_brush(x,y,.51f+shape*(.42f+.18f*(seed%4)),sky_blues[tone],a);
     if(lane==3&&j%6!=0)
      sky_brush(x+p[i].nx*.048f,y+p[i].ny*.048f,.68f,sky_blues[4],a*.78f);
    }
   }
  }
 }
}
/* A moving penumbra runs along the roof planes. Only their illumination
 * changes. The outline, window lights and steeple stay put. */
static void village_light(float f,float t){
 if(f<=0)return;
 int shift=lroundf(256*t);
 for(unsigned k=0;k<sizeof roofs/sizeof *roofs;k++){
  const struct roof_plane *r=roofs+k;
  int h=r->bottom-r->top;
  for(int y=r->top;y<r->bottom;y++){
   int dy=y-r->top;
   int left=(r->x0*(h-dy)+r->x2*dy)/h;
   int right=(r->x1*(h-dy)+r->x3*dy)/h;
   for(int x=left;x<=right;x++){
    pixel *p=&dst[y*360+x];
    int u=(4*x+2*y+3*dy-shift+256)&255;
    // Two lobes meet at zero, including across the phase wrap.
    int shade=104-abs(u-128),edge=abs(u-128)-104;
    // Keep ink strokes dark, including those within the roof mask.
    int light=(*p>>5)&63;
    if(light<6)continue;
    int weight=lroundf(f*r->light);
    if(shade>0)*p=mix(*p,RGB(0x031234),shade*weight/124);
    else if(edge>0)*p=mix(*p,RGB(0xaad5ee),edge*weight/78);
   }
  }
 }
}
static void sky_eddy(int cx,int cy,float radius,int hand,float f,float turn){
 static const pixel tones[]={RGB(0x103971),RGB(0x2877ac),RGB(0x79c9e4),RGB(0xfbf9d1),
                             RGB(0x4285b2),RGB(0xdff5ed),RGB(0xfffcde)};
 // Each strand has a different angular start, length, radius and pigment.
 static const struct {float angle,span,offset,width,alpha;int tone;} strand[]={
  {-.09f,5.10f,-.08f,2.20f,.32f,0},{.09f,4.35f,.05f,2.10f,.45f,1},
  {.10f,4.80f,.00f,1.65f,.55f,2},{.38f,3.46f,.04f,.90f,.68f,3},
  {1.23f,2.12f,-.04f,.80f,.70f,5},{2.64f,1.93f,.035f,.68f,.78f,6},
  {.20f,2.83f,.11f,.92f,.62f,4},{2.10f,2.27f,.12f,.63f,.68f,5},
  {.6f,1.65f,.15f,.55f,.66f,6},{1.85f,1.45f,-.13f,.75f,.54f,2},
  {2.3f,1.35f,.25f,.72f,.52f,5},{.65f,1.74f,-.09f,.68f,.68f,5}
 };
 for(int arm=0;arm<2;arm++)for(unsigned k=0;k<sizeof strand/sizeof *strand;k++){
  float u0=strand[k].angle+.36f*arm;
  float a=hand*(turn+u0+arm*2.86f);
  float cs=cosf(a),sn=sinf(a);
  int count=(int)(strand[k].span*20);
  unsigned seed=48317+arm*2131+k*487;
  for(int j=0;j<count;j++){
   if(!(j%5))seed=1664525u*seed+1013904223u;
   float noise=((int)(seed>>24)-128)/128.f;
   float u=(float)j/count,taper=4*u*(1-u);
   float r=radius*(.07f+.176f*(u0+j*.05f)+strand[k].offset+.016f*noise)*(arm?.86f:1.f);
   float x=cx+r*cs,y=cy+.93f*r*sn;
   float w=.46f+strand[k].width*taper*(1+.23f*noise);
   float alpha=f*strand[k].alpha*(.24f+.76f*taper)*(arm?.63f:1)*(.76f+.24f*noise);
   if(x<96)alpha*=clamp01((x-89)/7); /* The cypress is in front. */
   sky_brush(x,y,w,tones[strand[k].tone],alpha);
   float next=cs*.99875026f-hand*sn*.04997917f;
   sn=sn*.99875026f+hand*cs*.04997917f;cs=next;
  }
 }
}
static void sky_star(int x,int y,float size,float f,float pulse){
 float r=1.25f+size*f*(1+.055f*pulse),h=1.76f*r;
 int bound=(int)h+1;
 for(int j=-bound;j<=bound;j++)for(int i=-bound;i<=bound;i++){
  float d2=i*i+j*j;
  if(d2>=h*h)continue;
  float d=sqrtf(d2)/r;
  pixel col=d<.37f?RGB(0xfffee2):d<.8f?RGB(0xffdf69):RGB(0xffb62c);
  dab(x+i,y+j,col,f*(d<.37f?1.f:.78f*(1-d/1.76f)));
 }
 for(int k=0;k<28;k++){
  float a=k*2.39996f+.09f*pulse,cs=cosf(a),sn=sinf(a),rr=r*(.4f+(k%8)*.113f);
  for(int j=-2;j<=2;j++){
   float u=j*rr*.117f;
   sky_brush(x+rr*cs-u*sn,y+rr*sn+u*cs,.58f,
             k%3?RGB(0xffef98):RGB(0xffffe8),f*(.56f-.1f*abs(j)));
  }
 }
 for(int k=-bound;k<=bound;k++){
  float a=f*(1-(float)abs(k)/bound);
  dab(x+k,y,RGB(0xffffdc),a*.9f);dab(x,y+k,WHITE,a);
 }
}
static void star_sky(float f,float t){
 if(f<=0)return;
 float a=t*TAU66;
 sky_eddy(106,205,26,-1,f,a+.45f+.18f*sinf(a));
 sky_eddy(277,173,38, 1,f,a+2.15f);
 sky_star(108,119,9.2f,f,sinf(a));
 sky_star( 95, 75,6.4f,f,cosf(a));
 sky_star(136, 52,4.6f,f,-sinf(a));
 sky_star( 87,151,3.7f,f,-cosf(a));
}
#endif
#if ROUND_THEME_ID==32 || ROUND_THEME_ID==40
#include "landscape_five.h"
#endif
static void atmosphere(void){
#if ROUND_THEME_ID==32 || ROUND_THEME_ID==40
 if(speed>0)landscape_flow(clamp01((float)speed/vent_speed()),phase);
 return;
#endif
#if defined(KF_HOST) || ROUND_THEME_ID==1
 if(ROUND_ACTIVE_ID==1){
  float amount=clamp01((float)speed/vent_speed());
  sky_streams(amount,phase);
  village_light(amount,phase);
  star_sun(r_meta[FX],r_meta[FY],amount,phase);
  star_sky(amount,phase);
  return;
 }
#endif
 if(speed<=0)return;
 const uint16_t *m=r_meta;
 int id=ROUND_ACTIVE_ID,x=m[FX],y=m[FY];
 pixel tint=m[TINT],hot=m[HOT];
 float f=rise((float)speed/vent_speed()),t=phase,a=t*TAU66;
 if(id>=67&&id<=78)return;
 if(id>=61&&id<=66){
  for(int i=-1;i<=1;i+=2)for(int j=0;j<18*f;j++){
   float angle=j*.021f;
   int u=180+i*172*cosf(angle),v=180-172*sinf(angle);
   glow(u,v,5,i>0?m[HOT]:m[TINT],11*f);
  }
  scale_trail(id,f);
  return;
 }
 /* Landmark lighting is fixed to the illustration. Particles and
  * water highlights use their own trajectories, never a shifted bitmap. */
 switch(id){
 case 43: /* Forest canopy and shafts of light */
  for(int j=0;j<9;j++)tail66(116+j*13,38, -84+10*sinf(a),128,GOLD,.52f*f);
  glow(127,88,35,GOLD,10*f);break;
 case 44: /* Forks of lightning in the same patch of sky */
  for(int k=0;k<2;k++){
   float flash=f*(.5f+.5f*sinf(5*a+k));
   int u=288+k*31,v=81+k*25;
   glow(u-18,v+31,30,RGB(0xffdc43),15*flash);
   for(int j=0;j<5;j++){
    int dx=(j&1)?10:-22,dy=(j&1)?-3:20;
    tail66(u,v,dx,dy,GOLD,flash);tail66(u,v+1,dx,dy,WHITE,flash);
    u+=dx;v+=dy;
   }
  }break;
 case 45: /* Light travels down the brass bell */
  for(int j=0;j<3;j++)sweep66(121,248,45+j*4,-a*2+j*.09f,GOLD,f*.85f);
  break;
 case 46:
  for(int j=0;j<2;j++){int u=149+j*95,v=221+j*16;glow(u,v,26,RGB(0xffffc5),22*f);tail66(u,v,87,21,WHITE,f);}
  break;
 case 48:case 49:case 56:case 82:case 102:
  for(int j=0;j<7;j++){
   float q=wrap66(2*t+j*.387f);
   int u=id==82?113: id==48?68:id==49?112:id==56?233:95;
   int v=id==82?225:id==48?170:id==49?297:id==56?246:184;
   ripple66(u+(j*29)%91-40,v+5*j+9*q,5+34*q,id==49?GOLD:tint,sinf(q*3.14159f)*f);
  }
  if(id==56){
   int u=159-105*t,v=45+117*t;
   tail66(u,v,86,-69,RGB(0xff77db),f);tail66(u+2,v+3,92,-69,RGB(0x78dfff),f);
   spark66(u,v,12,WHITE,f);
  }
  if(id==49)for(int j=0;j<5;j++)glow(48+23*j,148-j*10,16,GOLD,(13+5*sinf(a*3+j))*f);
  if(id==48||id==82||id==102)return;
  break;
 case 51:for(int j=0;j<3;j++)sweep66(107,136,77,a*2+j*TAU66/3,GOLD,f);return;
 case 54:for(int j=0;j<3;j++)sweep66(246,150,40+j*23,-2*a+j*2.1f,RGB(0x9aff8c),f);return;
 case 58:for(int j=0;j<3;j++)sweep66(69,130,62+j*8,2*a+j*2.095f,RGB(0xe5a2ff),f);break;
 case 60:glow(200,135,42,GOLD,17*f);break;
 case 80:case 86:case 87:case 89:case 90:case 98:
  glow(x,y,28,hot,9*f);
  for(int j=0;j<4;j++)spark66(x+43*cosf(a+j*1.57f),y+32*sinf(a+j*1.57f),15,hot,f*(.68f+.32f*sinf(4*a+j)));
  return;
 case 81: /* A pair of smaller butterflies with independently folding wings */
  for(int j=0;j<2;j++){
   int u=100+51*sinf(a+j*2.8f),v=156+66*cosf(a+j*2.8f);
   float span=3+7*fabsf(sinf(a*6+j));
   for(int side=-1;side<=1;side+=2){
    leaf66(u+side*span*.7f,v-4,-side*.77f,span,RGB(0x632ab5),RGB(0xc3a0ff),f);
    leaf66(u+side*span*.54f,v+2,side*.66f,span*.66f,RGB(0x6e2896),WHITE,f);
   }
  }return;
 case 83:
  for(int j=0;j<14;j++){
   float b=j*TAU66/14+.17f*sinf(a);
   tail66(266+39*cosf(b),103+39*sinf(b),41*cosf(b),41*sinf(b),WHITE,f);
  }glow(266,103,38,GOLD,12*f);break;
 case 85:case 88:case 96:case 104:
  for(int j=0;j<2;j++){
   int u=id==104?333:180,v=id==104?175:id==96?181:180;
   float b=id==96?3.6f+2.2f*f:2*a+j*3.14159f;
   int r=id==104?98+j*24:id==96?133+j*7:133+j*14;
   sweep66(u,v,r,b,j?WHITE:hot,f);
  }return;
 case 100:case 108:{
  int u=id==100?266:71,v=id==100?55:63;
  glow(u,v,30+42*f,GOLD,14*f);spark66(u+21,v+37,14,GOLD,f);
  if(id==108){
   for(int j=0;j<2;j++)spark66(201+53*j,135-7*j,8,GOLD,.95f*f);
   sweep66(285,287,13,a*2,GOLD,f);
   for(int j=0;j<6;j++)spark66(45+j*16,92+17*sinf(a+2*j),5,GOLD,f*(.5f+.5f*sinf(a*2+j)));
   return;
  }
  break;
 }
 case 101:for(int j=0;j<6;j++){
  float q=wrap66(3*t+j*.55f);
  ripple66(104+31*j,267-11*j,4+16*q,WHITE,f*sinf(q*3.14159f));
  if(q<.55f)for(int k=-1;k<=1;k+=2)tail66(104+31*j+k*14*q,267-11*j-10*sinf(5.7f*q),-k*4,4,WHITE,f);
 }break;
 case 107:tail66(150-70*t,87+54*t,68,-51,WHITE,f);break;
 }
 /* Deterministic seeds give each particle its own travel and depth.
  * Fade at both ends of a path to avoid a jump at the loop boundary. */
 int count=id==101?44:id==46?27:16;
 for(int j=0;j<count;j++){
  unsigned seed=randomish(id*127+j);
  float q=wrap66((1+(j%3))*t+(seed%1009)/1009.f);
  float b=q*TAU66+(seed%31),w=sinf(q*3.14159f)*f;
  int u=x+(int)(seed%132)-66+11*sinf(b),v=y+83-166*q;
  int r=3+seed%5;
  switch(id){
  case 43:case 60:
   glow(u,v,9,GOLD,w*15);spark66(u,v,r,GOLD,w);break;
  case 45: /* Floating notes */
   if(j<7){
    for(int h=-2;h<=2;h++)for(int k=-3;k<=3;k++)dab(u+k,v+h,GOLD,w);
    tail66(u+3,v,0,-19,GOLD,w);tail66(u+3,v-11,7,3,WHITE,w);
   }break;
  case 46:case 103:
   u=350-309*q;v=id==46?234+seed%66+35*q:58+seed%243;
   if(id==103){u=24+seed%70+41*(1-q);v=296*q;tail66(u,v,26,-38,tint,w);}
   else tail66(u,v,46,13,WHITE,w);
   break;
  case 47:
   u=29+(seed%13)*9;v=254-(int)(q*27)*8;
   for(int i=0;i<6;i++){dab(u+i,v,tint,w);dab(u+i,v+5,WHITE,w);dab(u,v+i,WHITE,w);dab(u+5,v+i,tint,w);}
   break;
  case 49:case 55:case 105:
   tail66(u,v,-5,12,RGB(0xff7824),w);
   glow(u,v,r+2,RGB(0xff5309),w*18);spark66(u,v,3,GOLD,w);break;
  case 50:case 53:case 79:case 97:case 100:
   u=(id==79?35:x-49)+seed%94+51*q+22*sinf(b);
   v=(id==100?10:42)+q*213;
   leaf66(u,v,b*1.5f,r+1,id==79?RGB(0xf3578c):id==50?RGB(0xb82709):id==53?INK:GOLD,
          id==79?RGB(0xffc8da):id==53?RGB(0x605467):WHITE,w);break;
  case 52:case 57:
   u=218+q*102+12*sinf(b);v=216-131*sinf(q*2.37f)+seed%50;
   tail66(u,v,-12,16,tint,w);spark66(u,v,4,WHITE,w);break;
  case 84:
   u=77+184*q;v=189-132*q+(int)(seed%97)-48+12*sinf(b);
   tail66(u,v,-7,11,GOLD,w);
   for(int k=-2;k<=2;k++)tail66(u,v,k*3,-7+abs(k),WHITE,w);
   break;
  case 91:case 92:case 93:case 95:
   if(j<8){
    pixel c=id==92||id==91?RGB(0xff9a55):RGB(0xff6893);
    for(int k=0;k<16;k++){
     float p=k*TAU66/16,cs=cosf(p),sn=sinf(p);
     int i=u+r*sn*sn*sn,h=v-r*(.8f*cs-.32f*cosf(p*2)-.12f*cosf(p*3));
     dab(i,h,c,w);dab(i,h+1,c,w);
    }
    dab(u-2,v-2,WHITE,w);
   }break;
  case 94:
   for(int k=0;k<42;k++)dab(u+r*cosf(k*.15f),v+r*sinf(k*.15f),WHITE,w);
   spark66(u-r/2,v-r/2,3,WHITE,w);break;
  case 99:
   leaf66(85+54*cosf(b),206+52*sinf(b),b,r,RGB(0x164595),RGB(0x73c0ff),w);
   break;
  case 101:
   u=29+seed%306-34*q;v=32+267*q;
   tail66(u,v,6,-22,WHITE,w);break;
  case 106:
   for(int k=0;k<6;k++)tail66(u,65+185*q,r*cosf(b+k*TAU66/6),r*sinf(b+k*TAU66/6),WHITE,w);
   break;
  default:
   spark66(u,v,r+2,j%2?hot:WHITE,w);break;
  }
 }
}
