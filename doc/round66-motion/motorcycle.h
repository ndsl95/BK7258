/* Motorcycle bars cover the width of the scale, including the bend.
 * Normalize position along the printed scale, independently of page 7. */
static void bar_color(int x,int y,int id,float pos,float cross,float s){
 if(pos<0||pos>1)return;
 int division=id==77?40:64;
 float cell=pos*division,dist=fabsf(cell-roundf(cell));
 int major=(int)roundf(cell)%(division/8)==0;
 int on=s>0 && cell<=division*s;
 int red=pos>=.80f;
 pixel col;
 if(on){
  if(id==68||id==75)col=mix(RGB(0x27d8ff),RGB(0x145bff),pos*32);
  else if(id==77)col=mix(RGB(0xcba2ff),RGB(0x8e5eff),pos*32);
  else if(id==67)col=mix(RGB(0xfff3bd),RGB(0xff7828),pos*32);
  else col=mix(RGB(0xff674a),RGB(0xff1827),pos*32);
  if(red)col=RGB(0xff142e);
  col=mix(col,WHITE,1+3*(1+cross));
 }else col=red?RGB(0x872037):id==77?RGB(0x464268):RGB(0x3c485b);
 if(dist<.095f)col=mix(col,RGB(0x091324),major?0:21);
 if(major&&dist<.17f)col=WHITE;
 if(on&&s-pos<.006f)col=WHITE;
 dab(x,y,col,clamp01((1.05f-fabsf(cross))*10));
}
static void bar_labels(int id){
 for(int k=0;k<=8;k++){
  float q=k/8.f;
  int x,y;
  if(id==77){
   float a=(195+150*q)*TAU66/360;
   x=lroundf(180+162*cosf(a));y=lroundf(221+144*sinf(a));
  }else if(k<3){
   x=23+23*k;y=167-26*k;
  }else{x=108+35*(k-3);y=85;}
  char str[5];snprintf(str,sizeof str,"%d",k*20);
  text(x,y,14,k>=7?RGB(0xff3145):WHITE,RGB(0x091021),str);
 }
}
/* Replace the two skewed scales in the preview's instrument layer.
 * Keep the original badge, bezel, units and all lower readouts. */
static void reset_bar_art(int id){
 /* Derive the backing colour from the nearest unobstructed dial pixels.
    Compute once per single-theme process. Don't touch the patterned rim. */
 static unsigned char mask[360*360];
 static pixel plate[360*360];
 static int done;
 if(!done){
  for(int y=67;y<=208;y++)for(int x=10;x<350;x++){
   int p=y*360+x;pixel c=paper[p];
   int r=(c>>11)*8,g=((c>>5)&63)*4,b=(c&31)*8;
   if(hypotf(x-180,y-180)>170)continue;
   if(id==75){
    if(y>133&&x>117)continue;
    mask[p]=r>38||g>48||b>64;
   }else{
    if(y>137&&x>93&&x<263)continue;
    if(y<86&&(x<100||x>232))continue;
    mask[p]=r>47||g>52||b>72;
   }
  }
  for(int y=67;y<=208;y++)for(int x=10;x<350;x++){
   int p=y*360+x;if(!mask[p])continue;
   int sum[3]={0},count=0;
   for(int d=1;d<55&&count<12;d++){
    for(int j=-d;j<=d;j++)for(int k=-d;k<=d;k++){
     if(abs(j)!=d&&abs(k)!=d)continue;
     if(x+k<5||x+k>=355||y+j<67||hypotf(x+k-180,y+j-180)>170)continue;
     int u=p+360*j+k;if(mask[u])continue;
     pixel c=paper[u];
     if((c>>11)>5||((c>>5)&63)>13||(c&31)>9)continue;
     sum[0]+=c>>11;sum[1]+=(c>>5)&63;sum[2]+=c&31;count++;
    }
   }
   plate[p]=count?(((sum[0]+count/2)/count)<<11)|(((sum[1]+count/2)/count)<<5)|
                   ((sum[2]+count/2)/count):paper[p];
  }
  done=1;
 }
 for(int p=67*360;p<209*360;p++)if(mask[p])dst[p]=plate[p];
}
static void curved_bar(int id,float s){
 if(id==75||id==77)reset_bar_art(id);
 if(id==77){
  for(int y=88;y<=201;y++)for(int x=24;x<=336;x++){
   float dx=(x-180)/139.f,dy=(y-221)/120.f;
   float angle=atan2f(dy,dx)*360/TAU66+360;
   float cross=(hypotf(dx,dy)-1)*12;
   if(fabsf(cross)<1.06f)bar_color(x,y,id,(angle-195)/150,cross,s);
  }
  bar_labels(id);return;
 }
 if(id==75){
  for(int j=0;j<2;j++){
   pixel c=j?RGB(0x3193ff):RGB(0x64ccff);
   stroke(43+j*34,202-j*37,77+j*34,165-j*37,3,c);
  }
  for(int i=0;i<177;i++)rect(111+i,127,1,3,mix(RGB(0x1988ff),RGB(0xc80036),i*32/177));
 }
 /* Project pixels onto the closest centerline segment. The two endpoints
  * have flat caps perpendicular to the first and last segments. */
 int n=r_meta[MARKS];
 float half=id==72?12.2f:id==75?10.4f:9.4f;
 for(int y=87;y<212;y++)for(int x=21;x<298;x++){
  if(id==72&&(x>283||(x-35)*.6f-(y-178)*.8f<-.6f))continue;
  if(id==75&&(x>285||(x-39)*.67f-(y-183)*.74f<-.3f))continue;
  float best=9999,pos=0,side=0;
  for(int j=0;j<n;j++){
   const uint16_t *p=&r_points[2*j];
   float ax=p[0],ay=p[1],bx=p[2],by=p[3];
   if(id==75){
    ax=j==0?39:106;ay=j==0?183:108;bx=j==0?106:285;by=108;
    if(j>1)break;
   }
   float dx=bx-ax,dy=by-ay,xx=x-ax,yy=y-ay;
   float len2=dx*dx+dy*dy;
   if(len2==0)continue;
   float q=(xx*dx+yy*dy)/len2;
   int last=id==75?1:n-1;
   if(j==last&&q>1&&x<= (id==68?288:id==75?285:283))xx=dx;
   else if((j==0&&q<-.001f)||(j==last&&q>1.012f))continue;
   q=clamp01(q);
   float d=(xx-q*dx)*(xx-q*dx)+(yy-q*dy)*(yy-q*dy);
   if(d<best){
    best=d;side=xx*dy-yy*dx;
    pos=id==75?(j?.375f+.625f*q:.375f*q):(j+q)/n;
   }
  }
  if(best<half*half*1.12f)bar_color(x,y,id,pos,copysignf(sqrtf(best)/half,side),s);
 }
 if(id==75)bar_labels(id);
}
static void motorcycle_bar(int id){
 if(speed<0&&(id!=75&&id!=77))return;
 float s=clamp01((float)speed/(r_meta[MAX_KMH]?r_meta[MAX_KMH]:160));
 if(id==67||id==68||id==72||id==75||id==77){curved_bar(id,s);return;}
 /* Preserve the printed boundaries on the sculpted, split and diagonal
  * segmented displays. Only their inactive segment faces are lit. */
 for(int y=15;y<=345;y++)for(int x=15;x<=345;x++){
  float dx=x-179.5f,dy=y-179.5f,r=hypotf(dx,dy);
  pixel base=dst[360*y+x],col=r_meta[TINT];
  int red=(base>>11)*8,green=((base>>5)&63)*4,blue=(base&31)*8;
  float q;
  if(id==71){
   if(y<68||y>259||r<103||r>151||red<31||green<50||blue<64||green>115)continue;
   q=(259-y)/191.f;col=x<180?RGB(0x00f4de):RGB(0xacfbff);
  }else if(id==78){
   if(y<60||y>263||fabsf(x+.412f*y-146)>20||red<66||red>152||blue>76)continue;
   q=(263-y)/203.f;col=RGB(0xff8318);
  }else{
   float deg=atan2f(dy,dx)*360/TAU66;
   if(deg<90)deg+=360;
   if(id==70){
    if(r<100||r>114||green<43||blue<50||red>84)continue;
    q=(deg-135)/270;
   }else if(id==74){
    if(r<127||r>160||red<47||blue<70||green>200)continue;
    q=(deg-141)/174;col=mix(RGB(0xff9134),RGB(0xb797ff),32*clamp01(q));
   }else{
    float start=id==73?150:158;
    q=(deg-start)/(540-2*start);
    if(r<148||r>164||red<90)continue;
    if(id!=73&&q>.795f&&green>120)continue;
    if(id==69&&q>.8f)col=RGB(0xf62242);
    if(id==73)col=RGB(0xd66214);
    if(id==76)col=RGB(0xe90828);
   }
  }
  if(q>=0&&q<=1&&q<=s&&s>0)dab(x,y,s-q<.013f?mix(col,WHITE,18):col,.96f);
 }
}
