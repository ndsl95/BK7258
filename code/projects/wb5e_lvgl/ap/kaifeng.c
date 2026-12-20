/* Shared LVGL renderer for the round dashboards. All rendering and event dispatch happens on the LVGL thread. */
#if defined(DASHBOARD_DUAL_PLAYER) && defined(__GNUC__) && !defined(__clang__)
// The SDK defaults to -Os. Keep packed RGB565 loads alias-safe.
#pragma GCC optimize ("O3","no-strict-aliasing")
#endif
#include "kaifeng.h"
#include "bms_page.h"
#include "display_pref.h"
#include "hyperx_speedometer.h"
#include "sc7a20.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <components/system.h>
#ifndef KF_HOST
#include "frame_buffer.h"
#include "dashboard_slide_cache.h"
#endif

typedef struct { uint16_t ch,adv; uint32_t pos; } kf_glyph_t;
#ifdef DASHBOARD_KAIFENG_NOR
#include "nor_asset_loader.h"
#include "kaifeng_nor_pack.h"
#ifdef WHOLE_OTA
#include "whole_ota/choice.h"
#define BASIC_ACTIVE theme_is_basic()
#elif defined(DASHBOARD_NATIVE)
#define BASIC_ACTIVE (!native_id)
#include "theme_engine/native_format.h"
#endif
#ifdef BASIC_ACTIVE
#include "basic_font.inc"
// A zero-filled layout lets the normal pages run without a single U2 read.
static void basic_init(uint8_t *data,unsigned size){
 memset(data,0,size);
 kf_bundle=data;
 _Static_assert(sizeof basic_table==sizeof kf_glyphs16,"bitmap ABI");
 memcpy((void*)kf_glyphs16,basic_table,sizeof basic_table);
 uint8_t *bits=(uint8_t*)kf_bits16;
 for(unsigned i=0;i<sizeof kf_bits16;i++){
  unsigned v=basic_ink[i/4]>>(2*(i%4));
  bits[i]=(v&1?15:0)|(v&2?240:0);
 }
 uint16_t *m=(uint16_t*)r_meta;
 m[19]=116;m[20]=244;m[21]=304;
}
#endif
#ifdef DASHBOARD_NATIVE
#define boot_colors ((const uint16_t*)(native_art+NATIVE_BASE))
#define boot_pixels (native_art+NATIVE_BASE+512)
#define r_signals (native_art+NATIVE_BASE+NATIVE_BOOT)
#define r_pointer (r_signals+NATIVE_SIGNALS)
#define r_bar ((const uint16_t*)(native_art+NATIVE_FIXED))
#define r_bar_words (native_bar/2u)
#define ROUND_POINTER 1
#endif
#else
#include "kaifeng_assets.inc"
#endif
#define N(a) (sizeof(a)/sizeof((a)[0]))
#include "graphics/rgb565.h"
typedef struct {lv_obj_t *root,*image;lv_image_dsc_t desc;pixel *buf;} page_t;
static page_t page[9];
static pixel *dst,*paper;
static bms_page_navigate_t navigate;
static bms_sample_t pack;
static fd_sample_t motor;
static bool pref_dirty;
static int board=255,editing=-1,detail=-1;
static void touch(lv_event_t *);
static void refresh(int n);
static void (*imu_press)(unsigned);
void kf_navigation(bms_page_navigate_t cb,void (*press)(unsigned)){navigate=cb;imu_press=press;}
static pixel *allocate(void){
#ifdef KF_HOST
 return malloc(360*360*2);
#else
 frame_buffer_t *store=frame_buffer_display_malloc(360*360*2);
 return store?(pixel *)store->frame:NULL;
#endif
}
static lv_obj_t *create(int n,lv_obj_t *root){
 page_t *p=&page[n];
 if(!root)root=lv_obj_create(NULL);
 p->root=root;
 lv_obj_remove_style_all(root);
 lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_set_style_bg_color(root,lv_color_black(),0);
 lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
 if(!paper){
  paper=allocate();
  if(paper)for(int i=0;i<360*360;i++)paper[i]=kf_palette[kf_art[i]];
 }
 p->buf=allocate();
 if(!p->buf||!paper){BK_LOGI("kf","KF_BUFFER_FAIL page=%d\r\n",n);return root;}
 if(n==7)memcpy(p->buf,paper,360*360*2);
 p->desc=(lv_image_dsc_t){.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_RGB565,.w=360,.h=360,.stride=720},.data_size=360*720,.data=(const uint8_t *)p->buf};
 p->image=lv_image_create(root);lv_image_set_src(p->image,&p->desc);
 lv_obj_add_flag(p->image,LV_OBJ_FLAG_CLICKABLE);
#ifndef DASHBOARD_STARRY_FIVE
 if(n==7)
#endif
 lv_obj_add_event_cb(p->image,touch,LV_EVENT_PRESSED,(void *)(uintptr_t)n);
 lv_obj_add_event_cb(p->image,touch,LV_EVENT_CLICKED,(void *)(uintptr_t)n);
 BK_LOGI("kf","KF_READY page=%d\r\n",n);
 refresh(n);
 return root;
}
#ifdef DASHBOARD_DUAL_PLAYER
static unsigned panel;
static inline pixel hud(pixel);
static inline pixel hud_mix(pixel,pixel,int);
#endif
static inline void putpixel(int x,int y,pixel col){
#ifdef DASHBOARD_DUAL_PLAYER
 if((unsigned)x<360&&(unsigned)y<360)dst[y*360+x]=hud(col);
#else
 if((unsigned)x<360&&(unsigned)y<360)dst[y*360+x]=col;
#endif
}
static void rect(int x,int y,int w,int h,pixel col){
 for(int i=y;i<y+h;i++)for(int j=x;j<x+w;j++)putpixel(j,i,col);
}
static void disc(int x,int y,int r,pixel col){
 for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)if(i*i+j*j<=r*r)putpixel(x+j,y+i,col);
}
static void stroke(int x,int y,int u,int v,int w,pixel col){
 int dx=abs(u-x),dy=-abs(v-y),sx=x<u?1:-1,sy=y<v?1:-1,e=dx+dy;
 for(;;){
  if(w<=1)putpixel(x,y,col);else if(w==2)rect(x,y,2,2,col);else disc(x,y,w/2,col);
  if(x==u&&y==v)break;
  int d=e*2;if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}
 }
}
#ifdef DASHBOARD_KAIFENG_NOR
#ifdef KF_U2_ART
#include "whole_ota/u2_art.h"
static uint8_t *u2_staging;
#endif
#include "kf_boot.h"
#include "lv_vendor.h"
#include <os/os.h>
#ifdef DASHBOARD_DUAL_PLAYER
enum { SUNRISE_MS=0, PROGRESS_FRAME_MS=40 };
#else
enum { SUNRISE_MS=1200, PROGRESS_FRAME_MS=40 };
#endif
static lv_obj_t *splash;
static uint32_t verified_bytes, started, last_draw;
static lv_image_dsc_t splash_desc;
static void render_splash(bool error){
 dst=paper;
#ifdef WHOLE_OTA
 if(BASIC_ACTIVE
#ifdef KF_U2_ART
    || !kf_splash_art || error
#endif
 ){
  memset(dst,0,259200);
  for(int i=0;i<3;i++)disc(156+24*i,180,5,WHITE);
  lv_obj_invalidate(splash);return;
 }
#endif
#ifdef DASHBOARD_NATIVE
 if(!native_art){
  memset(dst,0,259200);
  for(int i=0;i<3;i++)disc(156+24*i,180,5,WHITE);
  lv_obj_invalidate(splash);return;
 }
#endif
 kf_boot_draw(verified_bytes*100u/KF_SIZE,lv_tick_elaps(started),error);
 lv_obj_invalidate(splash);
}
/* SPI0 RX can overflow while QSPI1 is sending a frame. Draw only between
 * verified blocks, then let the display DMA finish before resuming SPI0. */
static void verified(uint32_t n){
 if(n<=verified_bytes)return; /* A slow-clock retry can restart at zero. */
 verified_bytes=n;
#ifdef DASHBOARD_DUAL_PLAYER
#ifdef KF_U2_ART
 // Only expose the splash after the entire raw prefix passed the U2 block CRC.
 if(splash&&!kf_splash_art&&n>=KF_SPLASH_BYTES){
  kf_splash_art=u2_staging;
  lv_vendor_disp_lock();
  render_splash(false);
  lv_refr_now(NULL);
  kf_wait_splash_frame();
  lv_vendor_disp_unlock();
 }
#endif
 if(!splash||n<KF_SIZE)return;
#else
 if(!splash)return;
#endif
 /* Pace the sunrise across verified blocks. A slower read costs no extra
  * delay and the last frame hands off directly to the dashboard. */
 uint32_t target=n*SUNRISE_MS/KF_SIZE, elapsed_ms=lv_tick_elaps(started);
 if(elapsed_ms<target)rtos_delay_milliseconds(target-elapsed_ms);
 if(n==KF_SIZE||lv_tick_elaps(last_draw)<PROGRESS_FRAME_MS)return;
 last_draw=lv_tick_get();
 lv_vendor_disp_lock();
 render_splash(false);
 lv_refr_now(NULL);
#ifndef KF_HOST
 kf_wait_splash_frame();
#endif
 lv_vendor_disp_unlock();
}
bool kf_boot_begin(void){
 paper=allocate();
 if(!paper)return false;
 memset(paper,0,360*360*2);
 splash_desc=(lv_image_dsc_t){.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_RGB565,
  .w=360,.h=360,.stride=720},.data_size=360*720,.data=(const uint8_t *)paper};
 lv_obj_t *root=lv_screen_active();
 lv_obj_remove_style_all(root);
 lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
 splash=lv_image_create(root);
 lv_image_set_src(splash,&splash_desc);
 verified_bytes=0;
 started=last_draw=lv_tick_get();
 render_splash(false);
 return true;
}
#ifdef DASHBOARD_DUAL_PLAYER

#include "theme_engine/resource_cache.inc"
#include "theme_engine/glyphs.inc"
#include "theme_engine/overlay.inc"
#include "theme_engine/prefetch.inc"
#include "theme_engine/tile_decoder.inc"
#include "theme_engine/background_worker.inc"
#include "theme_engine/performance.inc"
#endif
bool kf_boot_read(void){
#ifdef WHOLE_OTA
 if(BASIC_ACTIVE){
  frame_buffer_t *basic=frame_buffer_display_malloc(KF_SIZE);
  if(!basic)return false;
  basic_init(basic->frame,KF_SIZE);
  BK_LOGI("kf","BASIC_READY internal font, no U2\r\n");
  return true;
 }
#endif
#ifdef DASHBOARD_NATIVE
 if(!native_art){
  frame_buffer_t *basic=frame_buffer_display_malloc(NATIVE_FIXED);
  if(!basic)return false;
  native_art=basic->frame;native_id=native_bar=0;basic_init(native_art,NATIVE_FIXED);
  return true;
 }
 kf_bundle=native_art;
 if(r_meta[0]!=native_id)return false;
#ifdef DASHBOARD_DUAL_PLAYER
 if(native_id==1)init_crc();
#endif
 for(unsigned i=0;i<=10;i++){
  lv_vendor_disp_lock();
  verified_bytes=i*KF_SIZE/10;
  render_splash(false);lv_refr_now(NULL);
  lv_vendor_disp_unlock();
  rtos_delay_milliseconds(35);
 }
 return true;
#else
 static const nor_asset_t asset={.address=KF_BASE,.size=KF_SIZE,.header=kf_header,
   .prefix_crc=kf_checks,.verified=verified};
#ifdef KF_U2_ART
 // Allocate the persistent block first to avoid a hole before it in the display pool.
 frame_buffer_t *store=frame_buffer_display_malloc(KF_EXPANDED_BYTES);
 if(!store)return false;
 frame_buffer_t *packed=frame_buffer_display_malloc(KF_SIZE);
 if(!packed){frame_buffer_display_free(store);return false;}
 u2_staging=packed->frame;
#else
 frame_buffer_t *store=frame_buffer_display_malloc(KF_SIZE);
#endif
#ifdef DASHBOARD_DUAL_PLAYER
 // Start after panel wake-up. Starting before display_open slows flash IPC.
#ifdef DASHBOARD_THEME_HTTP
 if(!theme_ready())
#endif
 start_local();
#endif
 uint32_t clock=0;
#ifdef KF_U2_ART
 bk_err_t rc=nor_asset_load(&asset,u2_staging,NULL,&clock);
 if(rc==BK_OK&&!kf_expand_art(store->frame,u2_staging))rc=BK_FAIL;
 BK_LOGI("kf","U2_ART rc=%d packed=%u expanded=%u\r\n",rc,KF_DEFLATE_BYTES,KF_EXPANDED_BYTES);
#else
 bk_err_t rc=store?nor_asset_load(&asset,store->frame,NULL,&clock):BK_FAIL;
#endif
 lv_vendor_disp_lock();
 if(rc==BK_OK)kf_bundle=store->frame;
 else if(store)frame_buffer_display_free(store);
 render_splash(rc!=BK_OK);
 lv_refr_now(NULL);
 lv_vendor_disp_unlock();
#ifdef KF_U2_ART
 kf_splash_art=NULL;
 u2_staging=NULL;
 frame_buffer_display_free(packed);
#endif
 BK_LOGI("kf","KF_NOR rc=%d bytes=%u crc=%08x ms=%u hz=%u\r\n",rc,
         (unsigned)verified_bytes,KF_CRC,(unsigned)lv_tick_elaps(started),(unsigned)clock);
#ifdef DASHBOARD_DUAL_PLAYER
 if(rc!=BK_OK&&!theme_ready())drop_local();
#endif
 return rc==BK_OK;
#endif
}
void kf_boot_finish(void){
 lv_obj_delete(splash);
 splash=NULL;
 /* Reuse the splash frame for the normal background. */
 for(int i=0;i<360*360;i++)paper[i]=kf_palette[kf_art[i]];
}
#endif
static void roundbox(int x,int y,int w,int h,int r,pixel col){
 x-=w/2;y-=h/2;rect(x+r,y,w-2*r,h,col);rect(x,y+r,w,h-2*r,col);
 for(int i=0;i<4;i++)disc(x+(i&1?w-r-1:r),y+(i&2?h-r-1:r),r,col);
}
static unsigned nextchar(const char **p){
 unsigned a=(unsigned char)*(*p)++;
 if(a<128)return a;
 int count=a>=240?3:a>=224?2:1;
 a&=127>>(count+1);
 while(count--){unsigned b=(unsigned char)**p;if((b&192)!=128)return '?';a=(a<<6)|(b&63);++*p;}
 return a;
}
#ifdef DASHBOARD_STARRY_FIVE
#ifdef KF_U2_ART
#include "u2_font.inc"
#else
#include "ui/five_page/font.h"
#endif
#endif
static const kf_glyph_t *lookup(int sz,unsigned ch){
 const kf_glyph_t *g=sz==30?kf_glyphs30:sz==22?kf_glyphs22:kf_glyphs16;
 unsigned l=0,u=sz==30?N(kf_glyphs30):sz==22?N(kf_glyphs22):N(kf_glyphs16);
 while(l<u){unsigned m=(l+u)/2;if(g[m].ch==ch)return &g[m];if(g[m].ch<ch)l=m+1;else u=m;}
#ifdef DASHBOARD_STARRY_FIVE
 if(sz==16||sz==22){
  g=sz==16?sf_glyphs16:sf_glyphs22;
  l=0;u=sz==16?N(sf_glyphs16):N(sf_glyphs22);
  while(l<u){unsigned m=(l+u)/2;if(g[m].ch==ch)return &g[m];if(g[m].ch<ch)l=m+1;else u=m;}
 }
#endif
 return ch=='?'?NULL:lookup(16,'?');
}
static inline unsigned nib(const uint8_t *b,unsigned k){return (b[k/2]>>((k&1)*4))&15;}
static void text(int x,int y,int size,pixel fg,pixel edge,const char *s){
 int sz=size>=26?30:size>=21?22:16;
#ifdef BASIC_ACTIVE
 if(BASIC_ACTIVE){sz=16;fg=(edge==RED||edge==JADE)?0:WHITE;edge=0;}
#endif
 const char *p=s;
 int w=0;
 while(*p){unsigned ch=nextchar(&p);const kf_glyph_t *g=lookup(sz,ch);
  if(!g||g->ch!=ch){sz=16;break;}}
 for(p=s;*p;){const kf_glyph_t *g=lookup(sz,nextchar(&p));if(g)w+=g->adv;}
 if(!w)return;
 if(w*size>sz*300)size=300*sz/w;
 if(size<1)return;
 x-=w*size/(2*sz);
 int offset=0,h=(sz+6)*size/sz;
 const uint8_t *bits=sz==30?kf_bits30:sz==22?kf_bits22:kf_bits16;
#ifdef DASHBOARD_STARRY_FIVE
 // Select the internal or PSRAM glyph bank once per label, never per pixel.
 const uint8_t *extra_bits=sf_bits;
#endif
 pixel blend[16];
 for(int j=6;j<16;j++)blend[j]=mix(edge,fg,(j-6)*32/9);
 for(p=s;*p;){
  const kf_glyph_t *g=lookup(sz,nextchar(&p));if(!g)continue;
  int pitch=g->adv+4,start=x+(offset-2)*size/sz;
#ifdef DASHBOARD_DUAL_PLAYER
  // Precompute glyph coverage coordinates once for all rows.
  unsigned char columns[64];
  int width=pitch*size/sz;
  int mapped=panel&&(SCENE_FLAGS&32)&&width<=64&&pitch<=255;
  if(mapped)for(int i=0;i<width;i++)columns[i]=i*sz/size;
#endif
  for(int j=0;j<h;j++){
   int yy=y-h/2+j;if((unsigned)yy>=360)continue;
   unsigned row=j*sz/size*pitch;
   for(int i=0;i<pitch*size/sz;i++){
    int xx=start+i;if((unsigned)xx>=360)continue;
#ifdef DASHBOARD_STARRY_FIVE
#ifdef DASHBOARD_DUAL_PLAYER
    unsigned sample_x=mapped?columns[i]:(unsigned)(i*sz/size);
#else
    unsigned sample_x=i*sz/size;
#endif
    unsigned k=nib((g->pos & 0x80000000u ? extra_bits : bits)+(g->pos & 0x7fffffffu),row+sample_x);
#else
    unsigned k=nib(bits+g->pos,row+i*sz/size);
#endif
    if(!k)continue;
    pixel *d=&dst[yy*360+xx];
#ifdef DASHBOARD_DUAL_PLAYER
    *d=k<6?hud_mix(*d,edge,k*5):hud(blend[k]);
#else
    *d=k<6?mix(*d,edge,k*5):blend[k];
#endif
   }
  }
  offset+=g->adv;
 }
}
#define light(x,y,z,s) text(x,y,z,WHITE,INK,s)
#define dark(x,y,z,s) text(x,y,z,INK,WHITE,s)
#define gold(x,y,z,s) text(x,y,z,GOLD,INK,s)
static void number(int x,int y,int v,int w,int h){
 if(v<0){light(x,y,50,"--");return;}
 char buf[12];snprintf(buf,sizeof buf,"%d",v);
#ifdef BASIC_ACTIVE
 if(BASIC_ACTIVE){
  // Independent of both the uploaded sprite sheet and the small label font.
  static const uint8_t digits[]={63,6,91,79,102,109,125,7,127,111};
  int step=h*65/100,thick=LV_MAX(2,h/9),rx=(step-2*thick)/2,ry=(h-thick)/2;
  x-=(strlen(buf)-1)*step/2;
  for(char *p=buf;*p;p++,x+=step){
   unsigned mask=digits[*p-'0'];
   for(int i=0;i<3;i++)if(mask&(1u<<(i==0?0:i==1?6:3)))
    stroke(x-rx+thick/2,y+(i-1)*ry,x+rx-thick/2,y+(i-1)*ry,thick,WHITE);
   for(int i=0;i<4;i++)if(mask&(1u<<(i<2?i+1:i+2))){
    int u=x+(i<2?rx:-rx),sign=(i==0||i==3)?-1:1;
    stroke(u,y+sign*(thick/2+2),u,y+sign*(ry-thick/2-1),thick,WHITE);
   }
  }
  return;
 }
#endif
 x-=strlen(buf)*w/2;
 for(char *p=buf;*p;p++,x+=w){
#ifdef DASHBOARD_DUAL_PLAYER
  if(put_digit(x,y,w,h,*p-'0'))continue;
#endif
  int base=(*p-'0')*82;
#if defined(ROUND66) && (defined(KF_HOST) || ROUND_THEME_ID==1 || ROUND_THEME_ID==32)
  /* A thin ink contour keeps the light numerals clear of the painted stars. */
  if(r_meta[0]==1 || (r_meta[0]==32 && dst!=page[1].buf))for(int j=0;j<h;j++){
   int row=j*100/h*820+base;
   for(int i=0;i<w;i++)if(nib(kf_digits,row+i*82/w)){
    int u=x+i,v=y-h/2+j;
    pixel edge=r_meta[0]==32?WHITE:INK;
    putpixel(u-1,v,edge);putpixel(u+1,v,edge);putpixel(u,v-1,edge);putpixel(u,v+1,edge);
    if(h>60&&r_meta[0]==1){putpixel(u-2,v,INK);putpixel(u+2,v,INK);putpixel(u,v-2,INK);putpixel(u,v+2,INK);}
   }
  }
#endif
  for(int j=0;j<h;j++){
   int row=j*100/h*820+base;
   for(int i=0;i<w;i++){
    int index=nib(kf_digits,row+i*82/w);
    if(index)putpixel(x+i,y-h/2+j,kf_colors[index]);
   }
  }
 }
}
static void check(int x,int y,int mode){
 disc(x,y,11,WHITE);disc(x,y,9,mode==1?JADE:RED);
#ifdef BASIC_ACTIVE
 if(BASIC_ACTIVE)disc(x,y,9,0);
#endif
 if(mode==1){stroke(x-5,y,x-1,y+4,2,WHITE);stroke(x-1,y+4,x+5,y-4,2,WHITE);}
 else if(mode==2)disc(x,y,3,WHITE);
 else {stroke(x-4,y-4,x+4,y+4,2,WHITE);stroke(x-4,y+4,x+4,y-4,2,WHITE);}
}
static void title(int n){
#ifdef ROUND66
 static const char *const names[]={"","","电池保护板","保护板连接","控制器连接","温度与故障","显示设置","驻车姿态","速度设置"};
 light(180,41,22,names[n]);
 if(r_meta[0]==1){
  for(int x=144;x<=216;x+=72){
   for(int j=-5;j<=5;j++){
    int w=8/(abs(j)+2)-1;
    rect(x-w-1,58+j,2*w+3,1,INK);rect(x-w,58+j,2*w+1,1,GOLD);
   }
   disc(x,58,1,WHITE);
  }
 }
 stroke(155,58,205,58,3,INK);
 stroke(155,58,205,58,1,r_meta[2]);
#else
 static const char *const names[]={"","","电池保护板","保护板连接","控制器连接","温度与故障","显示设置","驻车姿态","喷发速度"};
 int x=n>=6?130:119;
 roundbox(x,41,24,24,3,WHITE);roundbox(x,41,22,22,3,RED);
 for(int j=0;j<11;j++)rect(x-2-j/2,36+j,5+2*(j/2),1,WHITE);
 stroke(x-3,40,x,38,1,RED);stroke(x,38,x+3,41,1,RED);
 light(195,41,22,names[n]);
#endif
}
static void button(int x,int y,int w,const char *name,bool alt,bool focus){
#ifdef ROUND66
 text(x,y,17,focus?MINT:alt?GOLD:WHITE,INK,name);
 if(focus)stroke(x-w/4,y+14,x+w/4,y+14,2,MINT);
#else
 if(focus)roundbox(x,y,w+8,46,10,GOLD);
 roundbox(x,y,w,38,7,alt?RED:WHITE);
 roundbox(x,y,w-3,35,6,focus?JADE:alt?WHITE:INK);
 if(focus||!alt)light(x,y,16,name);else text(x,y,16,RED,WHITE,name);
#endif
}
static void decimal(char *b,int value){
 snprintf(b,20,"%s%d.%d",value<0?"-":"",abs(value)/10,abs(value)%10);
}
static int speed,gear=255,soc=-2,volts,amps;
static bool left,right,has_v,has_a,paused,dirty=true;
static hyperx_beam_t beam;
static uint32_t elapsed;
#if !defined(ROUND66) || ROUND_THEME_ID==40 || defined(DASHBOARD_NATIVE)
static float pressure,history[80];
static unsigned hist;
#endif
static int status[2];


static float rise(float x){x=clamp01(x);return x*x*(3-2*x);}
static void glow(int x,int y,int r,pixel col,int weight){
 if(!weight)return;
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
  int d=r*r-j*j-i*i;
  if(d<=0||(unsigned)(x+i)>=360||(unsigned)(y+j)>=360)continue;
  int a=d*weight/(r*r);pixel *p=&dst[(y+j)*360+x+i];*p=mix(*p,col,a);
 }
}
static unsigned randomish(unsigned n){n=n*747796405u+2891336453u;n=((n>>((n>>28)+4))^n)*277803737u;return (n>>22)^n;}
#if !defined(ROUND66) || ROUND_THEME_ID==40 || defined(DASHBOARD_NATIVE)
static bool volcano_step(uint32_t dt){
 static bool latched,erupting;
 static unsigned tail,remain;
 if(speed<0){latched=false;pressure=0;tail=0;memset(history,0,sizeof history);}
#if ROUND_THEME_ID==40 || defined(DASHBOARD_NATIVE)
 if(speed<=0){latched=false;pressure=0;remain=tail=0;memset(history,0,sizeof history);return false;}
#endif
 bool prior=latched;
 static int last_limit;
 int limit=vent_speed();
 if(limit!=last_limit){latched=false;last_limit=limit;}
 latched=speed>=limit||(latched&&speed>limit-VENT_RELEASE);
 float goal=latched?1.08f+.27f*clamp01((speed-limit)/fminf(28.f,160.f-limit)):.98f*clamp01((float)speed/limit);

 remain+=dt;
 while(remain>=40){
  remain-=40;
  float delta=goal-pressure;
  pressure+=fminf(.0152f,fmaxf(-.0184f,delta*.31f));
  hist=(hist+1)%80;history[hist]=pressure;
 }
 if(pressure>.1f)tail=3100;else tail=tail>dt?tail-dt:0;
 if(prior!=latched)BK_LOGI("kf","KF_VENT target=%d speed=%d level=%d limit=%d\r\n",latched,speed,(int)(pressure*100),limit);
 if((pressure>=1)!=erupting){
  erupting=pressure>=1;
  BK_LOGI("kf","KF_ERUPTION active=%d level=%d speed=%d\r\n",erupting,(int)(pressure*100),speed);
 }
 return tail!=0;
}
static float past(int ms){return history[(hist+80-(ms/40)%80)%80];}
static void volcano(void){
 if(speed<0)return;
 float t=elapsed*.001f,front=clamp01((pressure-.2f)/.69f),hot=rise((pressure-.1f)/.4f);
 for(int i=0;i<6;i++){
  int n=0;while(n<14&&gullies[i][n][1]>=0)n++;
  for(int j=n-1;j>0;j--){
   float u=(float)j/(n-1);
   float heat=hot*rise((front+u-.89f-i%3*.05f)*4)*(.62f+.27f*cosf(5*t+u*13+i*4));
   float flow=rise((past(80+(1300+90*i)*sqrtf(u))-1-.19f*u-.03f*(i%3))/.14f);
   float level=fmaxf(heat,flow)*rise((1.14f-u)*4);
   if(level<.04f)continue;
   int x=254+gullies[i][j][0],y=110+gullies[i][j][1];
   int dx=254+gullies[i][j-1][0]-x,dy=110+gullies[i][j-1][1]-y;
   int len=abs(dx)+abs(dy);
   glow(x,y,9,RGB(0xff4610),level*10);
   for(int k=0;k<len;k++){
    int xx=x+dx*k/len,yy=y+dy*k/len;
    pixel *p=dst+360*yy+xx;
    int a=level*25;
    p[-1]=mix(p[-1],RGB(0xff5804),a);p[1]=mix(p[1],RGB(0xff5804),a);
    *p=mix(*p,RGB(0xffe55b),a+2);
   }
  }
 }
 for(int i=26;i>=0;i--){
  int age=(elapsed+i*109)%3000;float u=age/3000.f;
  float f=rise((past(age)-.77f)/.49f);
  int a=24*f*rise(age/350.f)*rise((1-u)*2.6f);
  if(a<1)continue;
  int x=254-23*u*u+((int)(randomish(i)%28)-14)*u,y=110-u*(52+39*f),r=6+u*22;
  glow(x,y,r,RGB(0x27253d),a);glow(x-4,y-5,r/2,RGB(0x84727a),a/2);
 }
 float fire=rise((pressure-.95f)/.4f);
 glow(254,107-12*fire,16+29*fire,RGB(0xff5414),rise((pressure-.66f)/.32f)*20);
 if(pressure>.71f)glow(254,110,9,RGB(0xffed65),rise((pressure-.71f)/.29f)*30);
 for(int i=0;i<145;i++){
  unsigned q=randomish(i+131);
  int ms=(elapsed+q%1510)%1510;
  float p=past(ms),gain=.09f*rise((p-1.f)/.06f)+.91f*rise((p-1.f)/.35f);
  if(gain<=0)continue;
  float dt=ms*.001f,scale=sqrtf(gain);
  float vy=(105+((q>>8)%106))*scale*(.86f+.12f*sinf((t-dt)*6));
  float vx=((int)((q>>16)%141)-70)*scale;
  float y=dt*(180*dt-vy);
  if(y>0)continue;
  int x=254+((int)(q%11)-5)+dt*vx;
  if(x<217||x>307)continue;
  int yy=110+y,r=i<95?1:2;
  glow(x,yy,2+r,RGB(0xff5b09),22);
  float u=fmaxf(0,dt-(i<95?.023f:.061f));
  stroke(x,yy,x-(dt-u)*vx,110+u*(180*u-vy),r,i%4?RGB(0xffec74):RGB(0xff7812));
 }
}
#endif
static void device(int x,int y,bool fd){
 for(int i=0;i<2;i++){
  pixel col=i?WHITE:INK;
  int w=i?2:4;
  for(int j=-1;j<=1;j+=2){
   stroke(x-12,y+j*10,x+12,y+j*10,w,col);stroke(x+j*12,y-10,x+j*12,y+10,w,col);
   if(fd)for(int k=-6;k<=6;k+=6)stroke(x+k,y+10*j,x+k,y+14*j,w,col);
  }
  if(fd){
   stroke(x+2,y-6,x-4,y+1,w,col);stroke(x-4,y+1,x+3,y+1,w,col);stroke(x+3,y+1,x-2,y+7,w,col);
  }else{
   stroke(x+15,y-3,x+15,y+3,w,col);
   for(int j=-6;j<=6;j+=6)stroke(x+j,y-5,x+j,y+5,w+1,col);
  }
 }
}
/* Mirror one silhouette around each lamp centre. Stop the shaft at
 * the base of the triangle so its corners cannot flatten the tip. */
#ifdef ROUND66
#include "dashboard_speed.h"
#if ROUND_THEME_ID==1
#include "theme_engine/animation_player.h"
#endif
#include "round66.h"
#else
static void turn_arrow(int x,int dir){
 const int y=222;
 for(int outline=1;outline>=0;--outline){
  pixel color=outline?INK:MINT;
  int base=3-outline,tip=16+2*outline,half=11+2*outline;
  int tail=13+outline;
  rect(x-(dir<0?base:tail),y-4-outline,tail+base+1,9+2*outline,color);
  for(int d=base;d<=tip;d++){
   int h=((tip-d)*half+(tip-base)/2)/(tip-base);
   rect(x+dir*d,y-h,1,2*h+1,color);
  }
 }
}
static void home(void){
 volcano();
 int cx=speed>=100?132:126;
 number(cx,115,speed,speed>=100?60:82,speed>=100?86:100);
 light(cx,181,22,"km/h");
 if(elapsed%1060<590){
  if(left)turn_arrow(114,-1);
  if(right)turn_arrow(246,1);
 }
 if(beam)for(int i=0;i<2;i++){
  int w=i?2:4;pixel col=i?(beam==HYPERX_BEAM_HIGH?RGB(0x529aff):RGB(0x83ffff)):INK;
  for(int j=-7;j<=7;j+=7)stroke(143,222+j+(beam==HYPERX_BEAM_LOW?4:0),153,222+j,w,col);
  stroke(159,212,159,232,w,col);
  for(int j=-10;j<=10;j++)disc(159+(int)sqrtf(100-j*j),222+j,i?1:2,col);
 }
 light(202,222,24,gear>=0&&gear<4?((const char *[]){"P","1","2","3"})[gear]:"--");
 char b[20]="--";
 if(soc>=0)snprintf(b,sizeof b,"%d",soc);else if(soc==-2&&has_v)decimal(b,volts);
 dark(103,263,strlen(b)>5?25:30,b);
 dark(116+strlen(b)*8,267,18,soc==-2?"V":"%");
 if(has_a)decimal(b,amps);else strcpy(b,"--");
 dark(240,263,strlen(b)>5?25:30,b);
 dark(251+strlen(b)*8,267,18,"A");
 stroke(180,251,180,275,1,INK);
 for(int fd=0;fd<2;fd++){int x=fd?145:211;device(x,313,fd);check(x+14,321,status[fd]);}
}
static uint32_t last_tick;
static void tick(lv_timer_t *timer){
 (void)timer;
 if(paused)return;
 uint32_t dt=lv_tick_elaps(last_tick);last_tick=lv_tick_get();
 if(dt>160)dt=160;
 unsigned old=elapsed;elapsed+=dt;
 bool tail=volcano_step(dt);
 if(dirty||tail||((left||right)&&((old%1060<590)!=(elapsed%1060<590))))refresh(1);
 dirty=false;
}
#endif
#ifdef DASHBOARD_DUAL_PLAYER
void hyperx_speedometer_create(lv_obj_t *s){create(1,s);last_tick=lv_tick_get();lv_timer_create(tick,1,NULL);}
#else
void hyperx_speedometer_create(lv_obj_t *s){create(1,s);last_tick=lv_tick_get();lv_timer_create(tick,40,NULL);}
#endif
bool hyperx_speedometer_starting(void){return false;}
#ifdef DASHBOARD_DUAL_PLAYER
void hyperx_speedometer_pause_animations(bool pause){if(paused!=pause)reset_pipeline();
#ifdef THEME_BENCH
 if(pause){
  __atomic_store_n(&testreq,0,__ATOMIC_RELAXED);
  if(testmode)BK_LOGI("kf","TAP_ABORT mode=%u page change\r\n",testmode);
  testmode=measuring=0;tap_live=1;release_trace();
 }
#endif
 paused=pause;last_tick=lv_tick_get();dirty=true;}
#else
void hyperx_speedometer_pause_animations(bool pause){paused=pause;last_tick=lv_tick_get();dirty=true;}
#endif
void hyperx_speedometer_set_speed(int n){if(speed!=n){
#if defined(THEME_BENCH) && defined(DASHBOARD_DUAL_PLAYER)
 input_revision++;input_stamp=now_us();
#endif
 dirty=true;speed=n;}}
void hyperx_speedometer_set_speed_f(float v){hyperx_speedometer_set_speed(!isfinite(v)||v<0?-1:(int)fminf(999,v+.5f));}
void hyperx_speedometer_set_lights(bool l,hyperx_beam_t b,bool r){dirty|=l!=left||r!=right||beam!=b;left=l;right=r;beam=b;}
void hyperx_speedometer_set_status(uint8_t g,int s){dirty|=gear!=g||soc!=s;gear=g;soc=s;}
void hyperx_speedometer_set_power(bool v,uint16_t dv,bool a,int16_t da){
 dirty|=has_v!=v||volts!=dv||has_a!=a||amps!=da;
 has_v=v;has_a=a;volts=dv;amps=da;
}
void bms_bluetooth_home_icon_create(lv_obj_t *s){(void)s;}
void bms_bluetooth_home_icon_pause(bool pause){(void)pause;}


static void cells(void){
 char b[36];
#ifndef DASHBOARD_STARRY_FIVE
 if(pack.count&&detail>=0&&detail<pack.count){
  int v=pack.cell_mv[detail];
  snprintf(b,sizeof b,"第 %02d 串",detail+1);light(133,89,22,b);
  snprintf(b,sizeof b,"%d.%03d",v/1000,v%1000);light(124,135,42,b);light(205,145,20,"V");
  light(134,178,16,pack.high_index==detail?"最高电压":pack.low_index==detail?"最低电压":"单体电压");
  if(pack.low_index<pack.count){snprintf(b,sizeof b,"最低   %u mV",pack.cell_mv[pack.low_index]);dark(180,219,18,b);}
  if(pack.high_index<pack.count){snprintf(b,sizeof b,"最高   %u mV",pack.cell_mv[pack.high_index]);dark(180,249,18,b);}
  light(180,311,16,"上一串 · 总览 · 下一串");return;
 }
#endif
 const char *labels[]={"总压 V","电量 %","电流 A"};
 for(int i=0;i<3;i++){
  gold(90+90*i,73,15,labels[i]);
  if(!pack.count)strcpy(b,"--");
  else if(!i)snprintf(b,sizeof b,"%u.%02u",(unsigned)pack.pack_mv/1000,(unsigned)pack.pack_mv/10%100);
  else if(i==1)snprintf(b,sizeof b,"%u",pack.soc);
  else snprintf(b,sizeof b,"%c%d.%d",pack.deciamps<0?'-':'+',abs(pack.deciamps)/10,abs(pack.deciamps)%10);
  light(90+i*90,95,strlen(b)>5?19:22,b);
 }
 if(!pack.count){
  check(127,166,status[0]);light(193,166,22,status[0]==2?"重连中":status[0]?"已连接":"已离线");
  dark(180,216,18,"暂无单体电压");button(180,260,144,"保护板连接",false,false);
  light(180,311,16,"长按返回首页");return;
 }
 light(180,120,15,"单体电压 / mV");
 for(int i=0;i<32;i++){
  int x=45+i%4*68,y=141+(i/4)*39/2;
  bool lo=i<pack.count&&i==pack.low_index,hi=i<pack.count&&i==pack.high_index;
  pixel bg=lo?JADE:hi?RED:INK;
  if(lo||hi){roundbox(x+33,y,66,19,3,WHITE);roundbox(x+33,y,64,17,3,bg);}
  else rect(x+2,y-7,19,15,INK);
#ifdef BASIC_ACTIVE
  if(BASIC_ACTIVE&&lo){
   roundbox(x+33,y,64,17,3,0);bg=INK;
  }
#endif
  snprintf(b,sizeof b,"%02d",i+1);text(x+12,y,13,GOLD,bg,b);
  if(i<pack.count)snprintf(b,sizeof b,"%u",pack.cell_mv[i]);else strcpy(b,"--");
  text(x+44,y,16,WHITE,bg,b);
 }
 snprintf(b,sizeof b,"压差 %u mV",pack.spread_mv);
 light(145,310,17,b);check(218,310,1);light(249,310,15,"在线");
}
void bms_page_update(const bms_sample_t *s){
 pref_dirty |= pack.pack_mv!=s->pack_mv || pack.count!=s->count || pack.soc!=s->soc;
 pack=*s;if(pack.count>32)pack.count=32;
 if(detail>=pack.count)detail=-1;
 refresh(2);
}
lv_obj_t *bms_page_create(const bms_sample_t *s){bms_page_update(s);return create(2,NULL);}
static void choose_cell(int i){
 detail=i;
#ifndef KF_HOST
 dashboard_slide_cache_invalidate_bms();
#endif
 refresh(2);
}
void kf_cell_enter(void){if(detail!=-1)choose_cell(-1);}
bool kf_cell_wheel(int step,bool hold){
 if(hold){if(detail>=0)choose_cell(-1);else if(navigate)navigate(1,"hold");return true;}
 if(detail<0&&step)return false;
 if(!pack.count){if(navigate)navigate(3,"wheel");return true;}
 choose_cell(detail<0?0:step?(detail+step+pack.count)%pack.count:-1);return true;
}

enum view {MAIN,LIST,BIND,REMOVE,BUSY,ERROR_VIEW};
typedef struct {
 bms_ble_snapshot_t data;
 bms_ble_peer_t choice;
 enum view view;
 int index,offset;
#ifdef DASHBOARD_STARRY_FIVE
 int selected_row;
#endif
 bool focus,pending;
 uint32_t revision;
} connection_t;
static connection_t links[2];
#ifdef DASHBOARD_STARRY_FIVE
enum { SF_ROWS=4 };
#endif
static int visible_peers(connection_t *u){
 if(u->pending||u->data.job!=BMS_JOB_SCAN_DONE)return 0;
 int left=(int)u->data.count-u->offset;
#ifdef DASHBOARD_STARRY_FIVE
 return left<0?0:left>SF_ROWS?SF_ROWS:left;
#else
 return left<0?0:left>3?3:left;
#endif
}
static int choices(connection_t *u){
#ifdef DASHBOARD_STARRY_FIVE
 if(u->view==LIST)return visible_peers(u)+1;
 if(u->view==MAIN)return 2+(int)u->data.has_binding+(int)(u->data.state==BMS_LINK_FAILED);
#endif
 if(u->view==MAIN)return 1+(int)u->data.has_binding+(int)(u->data.state==BMS_LINK_FAILED);
 if(u->view==LIST)return visible_peers(u)+1+(int)(visible_peers(u)>0&&u->data.count>3);
 return u->view==BUSY?0:u->view==ERROR_VIEW?1:2;
}
static void peer_text(char *b,const bms_ble_peer_t *p,bool addr){
 unsigned i=0;
 while(i<9&&p->name[i]>=32&&(unsigned char)p->name[i]<127){b[i]=p->name[i];i++;}
 if(!i||addr)snprintf(b+i,32-i,"%s%02X:%02X",i?"  ":"",p->address[1],p->address[0]);else b[i]=0;
}
/* Only the label and the wheel focus mark cover the landscape.
 * Touch targets are independent of the visible label width. */
static void link_action(int x,int y,const char *label,bool secondary,bool focused){
 pixel fg=focused?MINT:(secondary?GOLD:WHITE);
 text(x,y,18,fg,INK,label);
 if(focused){
  rect(x-19,y+13,38,4,INK);
  rect(x-18,y+14,36,2,MINT);
 }
}
static void link_page(int fd){
 connection_t *u=&links[fd];bms_ble_snapshot_t *s=&u->data;
 int focus=u->focus?u->index:-1;
 char b[40];
 if(u->view==MAIN){
#if defined(ROUND66) && (defined(KF_HOST) || ROUND_THEME_ID==1)
  if(ROUND_ACTIVE_ID==1){
   draw_signal(77,104,fd?SIG_FD:SIG_ANT,false);
  }else
#endif
  {
  disc(77,104,25,WHITE);disc(77,104,23,INK);
  if(fd)device(77,104,true);
  else {
   stroke(77,91,77,117,2,WHITE);stroke(77,91,84,98,2,WHITE);stroke(84,98,69,112,2,WHITE);
   stroke(69,96,84,110,2,WHITE);stroke(84,110,77,117,2,WHITE);
  }
  }
  if(s->has_binding)peer_text(b,&s->bound,false);else strcpy(b,"未绑定");
  light(172,104,strlen(b)>7?20:26,b);
  check(126,149,status[fd]);
  const char *state=s->state==BMS_LINK_FAILED?"连接失败":status[fd]==1?"已连接":status[fd]==2?"重连中":"离线";
  text(185,149,19,status[fd]==1?MINT:GOLD,INK,state);
  if(fd){
   const fd_sample_t *m=&s->motor;
#ifdef ROUND66
   const char *labels[]={"车速 km/h","电压 V","挡位"};
#else
   const char *labels[]={"转速 rpm","电压 V","挡位"};
#endif
   for(int j=0;j<3;j++){
    int x=82+98*j;gold(x,189,15,labels[j]);strcpy(b,"--");
    if(status[fd]==1){
#ifdef ROUND66
     if(j==0&&m->motion_valid)
      snprintf(b,sizeof b,"%d",(int)fminf(999,dashboard_kmh_from_rpm(m->rpm)+.5f));
#else
     if(j==0&&m->motion_valid)snprintf(b,sizeof b,"%d",m->rpm);
#endif
     if(j==1&&m->voltage_valid)decimal(b,m->decivolts);
     if(j==2&&m->motion_valid&&m->gear<4)strcpy(b,((const char *[]){"P","1","2","3"})[m->gear]);
    }
    light(x,213,22,b);
   }
  }else{
   light(107,193,16,"地址尾号");
   if(s->has_binding)snprintf(b,sizeof b,"%02X:%02X",s->bound.address[1],s->bound.address[0]);else strcpy(b,"--");
   light(207,193,22,b);
  }
  link_action(s->has_binding?116:180,256,fd?"搜索控制器":"搜索保护板",false,focus==0);
  if(s->has_binding)link_action(250,256,"取消绑定",true,focus==1);
  if(s->state==BMS_LINK_FAILED)link_action(180,307,"重新连接",false,focus==2);
  else{
   if(s->job==BMS_JOB_UNAVAILABLE)light(180,311,16,"蓝牙不可用");
   else if(s->storage_error)light(180,311,16,"存储异常");
   else if(s->state==BMS_LINK_WAITING){
    snprintf(b,sizeof b,"等待重连，%u 秒",s->seconds);
    light(180,311,16,b);
   }
  }
 }else if(u->view==LIST){
  int count=visible_peers(u);
  light(180,89,18,u->pending||s->job==BMS_JOB_SCANNING?"正在搜索":s->job==BMS_JOB_SCAN_ERROR?"搜索失败":count?"选择设备":"未找到设备");
  for(int i=0;i<count;i++){
   peer_text(b,&s->results[u->offset+i],true);button(180,135+i*47,246,b,false,focus==i);
  }
  link_action(128,278,"返回",false,focus==count);
  if(count&&s->count>3)link_action(234,278,"下一页",false,focus==count+1);
 }else if(u->view==BUSY||u->view==ERROR_VIEW){
  light(180,150,20,u->view==BUSY?"等待中":"操作失败，请重试");
  if(u->view==ERROR_VIEW)link_action(180,249,"返回",false,focus==0);
 }else{
  peer_text(b,u->view==BIND?&u->choice:&s->bound,true);light(180,135,20,b);
  light(180,195,20,u->view==BIND?"确认绑定？":"确认取消绑定？");
  link_action(118,255,"返回",false,focus==0);
  link_action(242,255,u->view==BIND?"确认绑定":"取消绑定",true,focus==1);
 }
}
static void redraw_link(int fd){links[fd].revision++;refresh(fd+3);}
static void activate(int fd,int i){
 connection_t *u=&links[fd];int a=-1;
 if(i<0||i>=choices(u))return;
 switch(u->view){
 case MAIN:
  if(i==0){u->offset=0;u->view=LIST;a=BMS_BLE_SCAN;}
#ifdef DASHBOARD_STARRY_FIVE
  else if(i==1&&u->data.has_binding)u->view=REMOVE;
#else
  else if(i==1)u->view=REMOVE;
#endif
  else a=BMS_BLE_RETRY;
  break;
 case LIST:{
  int n=visible_peers(u);
  if(i<n){u->choice=u->data.results[u->offset+i];u->view=BIND;}
  else if(i==n)u->view=MAIN;
#ifndef DASHBOARD_STARRY_FIVE
  else {u->offset+=3;if(u->offset>=u->data.count)u->offset=0;}
#endif
  break;}
 case BIND:case REMOVE:
  if(i){a=u->view==BIND?BMS_BLE_BIND:BMS_BLE_UNBIND;u->view=BUSY;}
  else u->view=u->view==BIND?LIST:MAIN;
  break;
 default:u->view=MAIN;break;
 }
 u->index=0;
 u->pending=false;
 if(a>=0){
#ifdef DASHBOARD_DUAL_PLAYER
  if(a==BMS_BLE_SCAN)theme_scan_hint(1000);
#endif
  bms_ble_peer_t *peer=a==BMS_BLE_BIND?&u->choice:NULL;
  if(!(fd?fd_ble_request(a,peer):bms_ble_request(a,peer)))u->view=ERROR_VIEW;
  else u->pending=a==BMS_BLE_SCAN;
 }
 if(u->view==MAIN)u->focus=false;
 redraw_link(fd);
}
bool bms_bluetooth_wheel(bool fd,int step,bool hold){
 connection_t *u=&links[fd];
 if(hold){bms_bluetooth_page_enter(fd);return true;}
 int n=choices(u);
 if(step&&(!u->focus||n<=1)){u->focus=false;redraw_link(fd);return false;}
 if(!n)return true;
 if(!u->focus){u->focus=true;u->index=0;}
 else if(step)u->index=(u->index+n+step)%n;
 else {activate(fd,u->index);return true;}
 redraw_link(fd);return true;
}
void bms_bluetooth_page_enter(bool fd){
 connection_t *u=&links[fd];
 if(u->view==MAIN&&!u->focus)return;
 if(u->view!=BUSY)u->view=MAIN;
 u->focus=u->pending=false;u->index=0;redraw_link(fd);
}
uint32_t bms_bluetooth_page_revision(bool fd){return links[fd].revision;}
void bms_bluetooth_update(bool fd,const bms_ble_snapshot_t *s){
 connection_t *u=&links[fd];
#ifdef DASHBOARD_STARRY_FIVE
 bool link_change=s->state!=u->data.state||s->has_binding!=u->data.has_binding;
#endif
 bool job=s->job_revision!=u->data.job_revision;
 bool repaint=job||s->job!=u->data.job||s->state!=u->data.state||s->seconds!=u->data.seconds||s->has_binding!=u->data.has_binding||
  s->count!=u->data.count||memcmp(&u->data.bound,&s->bound,sizeof s->bound)||
  (fd&&memcmp(&u->data.motor,&s->motor,sizeof s->motor))||s->storage_error!=u->data.storage_error;
 u->data=*s;if(u->data.count>BMS_BLE_RESULTS)u->data.count=BMS_BLE_RESULTS;
 int st=s->state==BMS_LINK_ONLINE?1:(s->state==BMS_LINK_WAITING||s->state==BMS_LINK_CONNECTING)?2:0;
 if(st!=status[fd]){status[fd]=st;dirty=true;if(!fd){refresh(2);
#ifndef KF_HOST
 dashboard_slide_cache_invalidate_bms();
#endif
 }}
 if(job){
  u->pending=false;
  if(u->view==BUSY){
   if(s->job==BMS_JOB_BOUND||s->job==BMS_JOB_UNBOUND){u->view=MAIN;u->focus=false;}
   else if(s->job==BMS_JOB_BIND_ERROR||s->job==BMS_JOB_UNBIND_ERROR||s->job==BMS_JOB_UNAVAILABLE)u->view=ERROR_VIEW;
  }
 }
#ifdef DASHBOARD_STARRY_FIVE
 if(u->view==LIST&&u->offset>=u->data.count)u->offset=u->index=0;
#endif
 if(u->index>=choices(u))u->index=0;
#ifdef DASHBOARD_STARRY_FIVE
 if(link_change){refresh(5);refresh(6);}
#endif
 if(repaint)redraw_link(fd);
}
void bms_bluetooth_unavailable(void){links[0].data.job=links[1].data.job=BMS_JOB_UNAVAILABLE;}
lv_obj_t *controller_page_create(bms_page_navigate_t cb){if(cb)navigate=cb;return create(4,NULL);}
lv_obj_t *bms_bluetooth_page_create(bms_page_navigate_t cb){if(cb)navigate=cb;return create(3,NULL);}


static void settings(void){
 char b[32];
 int sel=editing<0?display_soc():editing;
 for(int i=0;i<2;i++){
  int y=i?194:90;
  if(sel==i)check(66,y,1);
  else {disc(66,y,12,WHITE);disc(66,y,10,INK);disc(66,y,7,WHITE);disc(66,y,5,INK);}
  text(135,y,18,sel==i?MINT:WHITE,INK,i?"剩余电量":"电池电压");
  if(i){
   if(pack.count)snprintf(b,sizeof b,"%u %%",pack.soc);else strcpy(b,"-- %");
  }else if(pack.count||motor.voltage_valid){
   decimal(b,pack.count?(pack.pack_mv+50)/100:motor.decivolts);strcat(b," V");
  }else strcpy(b,"-- V");
  light(250,y,sel==i?23:20,b);
 }
 unsigned save=display_save_state();
 dark(180,254,17,editing>=0?"滚动切换首页读数":save==PREF_RAM?"仅本次有效":save==PREF_SAVED?"已保存":"短按选择");
 light(180,311,16,editing>=0?"短按保存 · 长按取消":"长按返回首页");
}
static void diagnosis(void){
 char b[32];light(124,79,16,"电机温度");
 int v=motor.motor_c;
 if(!motor.motor_valid)light(118,134,42,"--");
 else if(v<0||v>=100){snprintf(b,sizeof b,"%d",v);light(118,134,43,b);}
 else number(122,134,v,53,68);
 light(191,118,22,"°C");
 for(int i=0;i<2;i++){
  int x=i?253:103;
  gold(x,197,16,i?"主板":"控制器");
  int temp=i?board:motor.controller_valid?motor.controller_c:255;
  if(temp==255)strcpy(b,"-- °C");else snprintf(b,sizeof b,"%d °C",temp);
  light(x,224,25,b);
 }
 if(motor.motion_valid&&motor.faults){
  snprintf(b,sizeof b,"故障  FD 0x%04X",motor.faults);
  roundbox(180,266,182,36,6,WHITE);roundbox(180,266,179,33,5,RED);
  light(180,266,17,b);
 }else{
  check(136,265,motor.motion_valid);dark(195,265,19,motor.motion_valid?"无故障":"无数据");
 }
 light(180,311,16,"短按回首页");
}
static int vent_draft=-1;
static unsigned last_vent_state,last_vent_speed;
static void vent_page(void){
 bool edit=vent_draft>=0;
 int value=edit?vent_draft:(int)vent_speed();
#ifdef ROUND66
#if defined(KF_HOST) || ROUND_THEME_ID==1
 if(ROUND_ACTIVE_ID==1)star_sun(270,187,.63f*value/VENT_MAX,0);
#endif
 number(180,121,value,value<100?70:52,value<100?86:76);
 light(180,182,21,"km/h");
#else
 number(126,121,value,value<100?70:52,value<100?86:76);
 light(126,182,21,"km/h");
#endif
 /* 23 positions, one per wheel detent. No backplate over the mountain. */
 for(int v=VENT_MIN,x=92;v<=VENT_MAX;v+=VENT_STEP,x+=8){
  int r=v==VENT_DEFAULT?8:(v%25==0?6:3);
  rect(x-1,230-r,3,2*r+1,INK);
  rect(x,231-r,1,2*r-1,v==VENT_DEFAULT?GOLD:WHITE);
 }
 int pos=92+8*((value-VENT_MIN)/VENT_STEP);
 disc(pos,230,9,INK);disc(pos,230,7,WHITE);disc(pos,230,5,edit?JADE:RED);
 text(58,230,30,value>VENT_MIN?WHITE:GOLD,INK,"-");
 text(302,230,30,value<VENT_MAX?WHITE:GOLD,INK,"+");
 unsigned status=vent_save_state();
 if(edit){
  light(180,269,16,"每格 5 km/h");
  text(140,308,16,MINT,INK,"短按保存");
  light(220,308,16,"长按取消");
 }else{
  const char *info=status==PREF_PENDING?"保存中":status==PREF_RAM?"仅本次有效":
                   status==PREF_SAVED?"已保存":"30 - 140 km/h";
  light(180,269,16,info);
  light(180,308,16,"短按调节 · 长按返回");
 }
}
lv_obj_t *kf_vent_create(void){return create(8,NULL);}
void kf_vent_enter(void){vent_draft=-1;refresh(8);}
bool kf_vent_wheel(int step,bool hold){
 if(hold){
  if(vent_draft<0&&navigate)navigate(1,"hold");
  vent_draft=-1;
 }else if(step){
  if(vent_draft<0)return false;
  int next=vent_draft+step*VENT_STEP;
  if(next>=VENT_MIN&&next<=VENT_MAX)vent_draft=next;
 }else if(vent_draft<0)vent_draft=vent_speed();
 else{vent_choose(vent_draft);vent_draft=-1;}
 BK_LOGI("kf","KF_VENT_EDIT draft=%d speed=%u\r\n",vent_draft,vent_speed());
 refresh(8);return true;
}
static void vent_tap(int x,int y){
 if(abs(y-230)<=24){
  if(vent_draft<0)vent_draft=vent_speed();
  if(x<80||x>280)kf_vent_wheel(x<80?-1:1,false);
  else{
   int i=(x-92+4)/8;
   if(i<0)i=0;
   if(i>(VENT_MAX-VENT_MIN)/VENT_STEP)i=(VENT_MAX-VENT_MIN)/VENT_STEP;
   vent_draft=VENT_MIN+i*VENT_STEP;
   refresh(8);
  }
 }else if(vent_draft>=0&&y>=286)kf_vent_wheel(0,x>=180);
 else if(vent_draft<0&&((x<220&&y>70&&y<200)||y>=286))kf_vent_wheel(0,false);
}
static unsigned pref_state;
#ifdef DASHBOARD_STARRY_FIVE
static void star_pref_update(void);
#endif
void dashboard_utility_update(const fd_sample_t *fd,const bms_sample_t *s){
 if(page[8].image&&(last_vent_state!=vent_save_state()||last_vent_speed!=vent_speed())){
  last_vent_state=vent_save_state();last_vent_speed=vent_speed();refresh(8);
 }
#ifdef DASHBOARD_STARRY_FIVE
 star_pref_update();
#endif
 int temp=kf_board_temp();
 bool changed=temp!=board||memcmp(&motor,fd,sizeof motor);
 bool mode=pref_state!=display_save_state()||pack.pack_mv!=s->pack_mv||pack.soc!=s->soc;
 pref_state=display_save_state();board=temp;motor=*fd;
#ifdef ROUND66
 if(changed)dirty=true;
#endif
 if(changed)refresh(5);
 if(mode||changed||pref_dirty)refresh(6);
 pref_dirty=false;
}
lv_obj_t *dashboard_diag_create(void){return create(5,NULL);}
lv_obj_t *dashboard_settings_create(bms_page_navigate_t cb){if(cb)navigate=cb;return create(6,NULL);}
void dashboard_settings_enter(void){editing=-1;refresh(6);}
bool dashboard_settings_wheel(int step,bool hold){
 if(hold){
  if(editing<0&&navigate)navigate(1,"hold");
  editing=-1;
 }else if(step){
  if(editing<0)return false;
  editing=1-editing;
 }else if(editing<0)editing=display_soc();
 else {display_choose(editing!=0);editing=-1;}
 BK_LOGI("kf","DASH_PREF focus=%d\r\n",editing);refresh(6);return true;
}

#ifndef DASHBOARD_KAIFENG_NOR
#include "kaifeng_terrain.inc"
#endif
enum { SIDE=456, WING=RGB(0xffce4a), SKY=RGB(0x87e5ff) };
static pixel *landscape;
static int roll_deg,pitch_deg;
static float bank,pitch;
static const char *imu_note="等待稳定";
static bool imu_fresh,zero_notice;
static int xyz[3];
static uint32_t zero_time;
static int span[360];
static uint32_t imu_frames;

void kf_imu_status(void){
 BK_LOGI("kf","KF_IMU frames=%u fresh=%d xyz=%d,%d,%d valid=%d roll=%d pitch=%d\r\n",
         (unsigned)imu_frames,imu_fresh,xyz[0],xyz[1],xyz[2],!imu_note,roll_deg,pitch_deg);
}

static void unpack_terrain(void){
#ifdef KF_HOST
 landscape=malloc(SIDE*SIDE*sizeof(pixel));
#else
 frame_buffer_t *store=frame_buffer_display_malloc(SIDE*SIDE*sizeof(pixel));
 if(store)landscape=(pixel *)store->frame;
#endif
 if(!landscape){BK_LOGI("kf","KF_TERRAIN_FAIL\r\n");return;}
#ifdef ROUND66
 for(int i=0;i<SIDE*SIDE;i++)landscape[i]=r_scene_colors[r_scene[i]];
#else
 for(int y=0;y<SIDE;y+=2)for(int x=0;x<SIDE;x+=3){
  const pixel *tile=kf_tiles+6*kf_map[y/2*(SIDE/3)+x/3];
  pixel *out=landscape+y*SIDE+x;
  for(int i=0;i<3;i++){out[i]=tile[i];out[SIDE+i]=tile[i+3];}
 }
#endif
 for(int y=0;y<360;y++){
  float dy=y-179.5f;
  span[y]=(int)ceilf(sqrtf(182*182-dy*dy));
  if(span[y]>180)span[y]=180;
 }
 BK_LOGI("kf","KF_TERRAIN side=456 bytes=%u\r\n",(unsigned)(SIDE*SIDE*sizeof(pixel)));
}

/* Inverse map pixel centres, undoing vertical pitch before roll. The disk
 * radius with overscan, rounding and maximum shift stays below 226 px, inside the 228 px half-width.
 * Q14 increments keep the scanline loop free of floating point operations. */
static int shift;
static float sn,cs;
static void terrain_draw(void){
 float a=imu_note?0:bank*.017453293f;
 sn=sinf(a);cs=cosf(a);
 shift=imu_note?0:lroundf(LV_CLAMP(-20.f,pitch,20.f)*2.15f);
 if(!landscape){memcpy(dst,paper,360*360*2);return;}
 const int scale=16384,dx=lroundf(cs*scale),dy=lroundf(sn*scale);
 for(int y=0;y<360;y++){
  int x=180-span[y],end=180+span[y];
  int u=SIDE/2*scale+dx*(x-180)-dy*(y-180-shift)+(dx-dy)/2;
  int v=SIDE/2*scale+dy*(x-180)+dx*(y-180-shift)+(dy+dx)/2;
  // Corners can become visible during a swipe. Sample the same transform
  // there with clamp-to-edge, retaining the unclamped fast path on-panel.
  for(int side=0;side<2;side++){
   int first=side?end:0,stop=side?360:x;
   int uu=u+dx*(first-x),vv=v+dy*(first-x);
   for(int col=first;col<stop;col++,uu+=dx,vv+=dy){
    int sx=LV_CLAMP(0,uu>>14,SIDE-1),sy=LV_CLAMP(0,vv>>14,SIDE-1);
    dst[y*360+col]=landscape[sy*SIDE+sx];
   }
  }
  pixel *p=dst+y*360+x;
  for(;x<end;x++,u+=dx,v+=dy)*p++=landscape[(v>>14)*SIDE+(u>>14)];
 }
}
static void instrument_line(int x,int y,int u,int v,int w,pixel color){
 stroke(x,y,u,v,w+2,INK);stroke(x,y,u,v,w,color);
}
static void ladder(int x,int y,int u,int v,int w){
 int x0=180+lroundf(cs*x+sn*y),y0=180+shift+lroundf(cs*y-sn*x);
 int x1=180+lroundf(cs*u+sn*v),y1=180+shift+lroundf(cs*v-sn*u);
 if((y0<135&&y1<135)||(y0>236&&y1>236))return;
 if(y0<135||y0>236){
  int edge=LV_CLAMP(135,y0,236);
  x0+=(edge-y0)*(x1-x0)/(y1-y0);y0=edge;
 }
 if(y1<135||y1>236){
  int edge=LV_CLAMP(135,y1,236);
  x1+=(edge-y1)*(x0-x1)/(y0-y1);y1=edge;
 }
 instrument_line(x0,y0,x1,y1,w,WHITE);
}
static void instrument(void){
 int px=135,py=102;
 for(int i=-30;i<=30;i+=5){
  float a=.017453293f*i,s=sinf(a),c=cosf(a);
  int x=180+lroundf(90*s),y=180-lroundf(90*c),r=i%10?94:100;
  instrument_line(px,py,x,y,2,WHITE);
  instrument_line(x,y,180+lroundf(r*s),180-lroundf(r*c),2,WHITE);
  px=x;py=y;
 }
 float a=LV_CLAMP(-30.f,bank,30.f)*.017453293f;
 for(int pass=0;pass<2;pass++)for(int j=0;j<=12;j++){
  int d=j/2,rad=89-j;
  int x=180+lroundf(rad*sinf(a)),y=180-lroundf(rad*cosf(a));
  int u=lroundf(d*cosf(a)),v=lroundf(d*sinf(a));
  stroke(x-u,y-v,x+u,y+v,pass?2:4,pass?WING:INK);
  stroke(180-d,86-j,180+d,86-j,pass?1:4,pass?WHITE:INK);
 }
 ladder(-136,0,136,0,3);
 for(int k=-3;k<=3;k++){
  int y=lroundf(k*10.75f);
  if(!k||abs(y+shift)>43)continue;
  int end=abs(k)==2?34:21;
  for(int sign=-1;sign<=1;sign+=2){
   if(k<0)ladder(8*sign,y,end*sign,y,2);
   else for(int i=8;i<end;i+=9)ladder(i*sign,y,LV_MIN(i+4,end)*sign,y,2);
   if(end==34)ladder(end*sign,y,end*sign,y+(k>0?-4:4),2);
  }
 }
 for(int sign=-1;sign<=1;sign+=2){
  for(int j=0;j<2;j++){
   int x=180+sign*31,w=j?5:9;
   stroke(x,180,180+sign*84,180,w,j?WING:INK);
   stroke(x,180,x,187,w,j?WING:INK);
  }
 }
 disc(180,180,9,INK);disc(180,180,7,WING);disc(180,180,5,RED);
}
static void angle_reading(int x,int deg){
 int value=abs(deg),w=value>=100?23:35;
 number(x-9,115,value,w,44);
 light(x+(value>=10?35:18),105,22,"°");
}
static void attitude(void){
 if(imu_note){
  light(180,143,24,imu_note);
  light(113,192,19,"横倾  --°");light(247,192,19,"俯仰  --°");
 }else{
  instrument();
  light(83,81,18,roll_deg<0?"左倾":roll_deg>0?"右倾":pitch_deg?"横倾":"水平");
  angle_reading(86,roll_deg);
  light(277,81,18,pitch_deg<0?"前俯":pitch_deg>0?"后仰":"俯仰");
  angle_reading(285,pitch_deg);
 }
 static const pixel colors[]={MINT,GOLD,SKY};
 for(int i=0;i<3;i++){
  int x=87+93*i;
  char b[12]={(char)('X'+i),0};
  text(x-13,256,19,colors[i],INK,b);text(x+10,258,14,colors[i],INK,"mg");
  if(imu_fresh)snprintf(b,sizeof b,xyz[i]>0?"+%d":"%d",xyz[i]);
  else strcpy(b,"--");
  light(x,281,22,b);
 }
#ifdef DASHBOARD_STARRY_FIVE
 light(180,308,16,imu_note?(!imu_fresh?"等待传感器恢复":"静止时显示"):zero_notice?"角度已归零":"短按校准");
#else
 light(180,317,16,imu_note?(!imu_fresh?"等待传感器恢复":"静止时显示"):zero_notice?"角度已归零":"长按归零");
#endif
}
lv_obj_t *fc_imu_create(void){
 unpack_terrain();
 return create(7,NULL);
}

/* Relative, quasi-static tilt in the board frame. X is the transverse axis.
 * Project X onto the reference plane, then derive the second tangent by
 * cross product so the reference can be vertical or face-up. */
typedef struct { float x,y,z; } vec;
static float dot(vec a, vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static vec scaled(vec v,float k){return (vec){v.x*k,v.y*k,v.z*k};}
static vec plus(vec a,vec b){return (vec){a.x+b.x,a.y+b.y,a.z+b.z};}
static vec unit(vec a){return scaled(a,1.0f/sqrtf(dot(a,a)));}
void fc_imu_update(bool moving,bool zero)
{
    static vec avg,ref,right,forward;
    static uint32_t last;
    static int stable;
    static bool ready;
    sc7a20_sample_t sample={0};
    bool fresh=sc7a20_latest(&sample);
    bool changed=imu_fresh!=fresh;
    imu_fresh=fresh;
    if(fresh){
        changed|=xyz[0]!=sample.x_mg||xyz[1]!=sample.y_mg||xyz[2]!=sample.z_mg;
        xyz[0]=sample.x_mg;xyz[1]=sample.y_mg;xyz[2]=sample.z_mg;
    }
    if(zero_notice && lv_tick_elaps(zero_time)>=1600){zero_notice=false;changed=true;}
    vec v={sample.x_mg,sample.y_mg,sample.z_mg};
    float mag=dot(v,v);
    bool ok=fresh && !moving && mag>780*780 && mag<1220*1220;
    if(!ok || sample.timestamp_ms-last>450){
        stable=0;
        avg=v;
    }
    if(ok && last!=sample.timestamp_ms){
        vec diff=plus(v,scaled(avg,-1));
        if(dot(diff,diff)>65*65){ stable=0; avg=v; }
        else if(stable<8) ++stable;
        avg=plus(scaled(avg,0.67f),scaled(v,0.33f));
    }
    last=sample.timestamp_ms;
    if(!ok || (!ready && (stable<5 || fabsf(unit(avg).x)>=.94f))){
        const char *reason=!fresh?"传感异常":moving?"行驶中":"等待稳定";
        zero_notice=false;
        if(changed||imu_note!=reason){imu_note=reason;refresh(7);}
        return;
    }
    /* Lock a stable reference, then keep tracking through normal tilt changes. */
    if(zero && (stable<5 || fabsf(unit(avg).x)>=.94f))zero=false;
    if(!ready || zero){
        zero_notice=zero;zero_time=lv_tick_get();
        ref=unit(avg);
        right=unit(plus((vec){1,0,0},scaled(ref,-ref.x)));
        forward=(vec){0,ref.z*right.x-ref.x*right.z,ref.x*right.y-ref.y*right.x};
        ready=true;
        BK_LOGI("kf","FC_IMU_ZERO manual=%u xyz=%d,%d,%d\r\n",zero,sample.x_mg,sample.y_mg,sample.z_mg);
    }
    float r=57.29578f*atan2f(dot(avg,right),dot(avg,ref));
    float p=57.29578f*atan2f(dot(avg,forward),dot(avg,ref));
    if(changed||imu_note||zero||lroundf(r)!=roll_deg||lroundf(p)!=pitch_deg||
       fabsf(bank-r)>.15f||fabsf(pitch-p)>.15f){
        imu_note=NULL;bank=r;pitch=p;roll_deg=lroundf(r);pitch_deg=lroundf(p);refresh(7);
    }
}

#ifdef DASHBOARD_STARRY_FIVE
#include "ui/five_page/navigation.h"
#endif
static void refresh(int n){
 page_t *p=&page[n];if(!p->image)return;
 dst=p->buf;
#ifdef DASHBOARD_DUAL_PLAYER
 if(n==1&&measuring)startdraw=now_us();
 panel=0;prepared=0;
 if(n==1&&tap_live&&loaded()&&!paused&&checked!=2&&lv_screen_active()==p->root){
  pixel *raw=tap_acquire(p->root);
#ifdef THEME_BENCH
  if(measuring){last_hud=startdraw;split_fg(0);acquire_stamp=last_hud;}
#endif
  if(raw&&checked==1&&worker_ok&&moon.value>0){get_bg(moon.value,phase,raw);}
#ifdef THEME_BENCH
  if(measuring){split_fg(1);scene_stamp=last_hud;}
#endif
  if(raw){panel=1;dst=raw;}
 }
#endif
#ifdef ROUND66
 if(n!=1&&n!=7){
  for(int y=0;y<360;y++)for(int x=0;x<360;x++)
   dst[y*360+x]=r_page_colors[r_page[y*2/3*240+x*2/3]];
 }else
#endif
 if(n==7)terrain_draw();
#if defined(ROUND66) && ROUND_THEME_ID==1
#ifdef DASHBOARD_DUAL_PLAYER
 else if(n==1 && loaded()){ /* atmosphere fills every pixel */ }
#else
 else if(n==1 && theme_ready()){ /* atmosphere fills every pixel */ }
#endif
#endif
 else memcpy(dst,paper,360*360*2);
#ifdef DASHBOARD_STARRY_FIVE
 star_draw(n);
#ifdef BASIC_ACTIVE
 if(BASIC_ACTIVE)for(unsigned j=0;j<129600;j++){
  unsigned c=dst[j];
  dst[j]=((c>>11)+((c>>5)&63)+(c&31)>31)?0xffff:0;
 }
#endif
#else
 if(n>1)title(n);
 switch(n){
 case 1:home();break;
 case 2:cells();break;
 case 3:case 4:link_page(n==4);break;
 case 5:diagnosis();break;
 case 6:settings();break;
 case 7:attitude();imu_frames++;break;
 case 8:vent_page();break;
 }
#endif
#ifdef DASHBOARD_DUAL_PLAYER
 if(panel){
  panel=0;
  if(!checked){
   pixel *enc=dst;
   checked=3;dst=p->buf;star_draw(1);
   unsigned mismatch=0;
   for(int i=0;i<129600;i++)if(wire(dst[i])!=enc[i])mismatch++;
   checked=mismatch?2:1;
#ifdef WHOLE_OTA
   theme_report(mismatch?TH_PIXELS:TH_PASSED);
#endif
   BK_LOGI("kf","TAP_CHECK mismatch=%u\r\n",mismatch);
  }
  if(checked!=2){
#ifdef THEME_BENCH
   split_fg(11);
#endif
   stamp=now_us();fg_us+=stamp-startdraw;tap_submit(p->root);
#ifdef THEME_BENCH
   split_fg(12);record_submit(dst,speed);
#endif
   prefill_next();
#ifdef THEME_BENCH
   split_fg(13);
#endif
   sub_us+=now_us()-stamp;direct_count++;}
  else lv_obj_invalidate(p->image);
  dst=p->buf;
 }else lv_obj_invalidate(p->image);
 if(n==1&&measuring){
  unsigned duration=now_us()-startdraw;
#ifdef THEME_BENCH
  note_duration(fg_hist,duration);
#endif
  draw_us+=duration;count++;
 }
#else
 lv_obj_invalidate(p->image);
#endif
}
static void touch(lv_event_t *e){
 int n=(int)(uintptr_t)lv_event_get_user_data(e);
#ifdef DASHBOARD_STARRY_FIVE
 static uint32_t started;
 if(lv_event_get_code(e)==LV_EVENT_PRESSED){started=lv_tick_get();return;}
 lv_indev_t *input=lv_indev_active();if(!input)return;
 lv_point_t point;lv_indev_get_point(input,&point);
 star_queue_touch(n,point.x,point.y,lv_tick_elaps(started)>=700);
 return;
#else
 if(n==7){
  static uint32_t pressed_at;
  if(lv_event_get_code(e)==LV_EVENT_PRESSED)pressed_at=lv_tick_get();
  else if(imu_press)imu_press(lv_tick_elaps(pressed_at));
  return;
 }
 lv_indev_t *dev=lv_indev_active();if(!dev)return;
 lv_point_t p;lv_indev_get_point(dev,&p);
 int x=p.x,y=p.y;
#ifdef ROUND66
 if(n==1&&abs(y-link_row66())<25&&navigate){
  if(abs(x-link_col66(true))<27)navigate(4,"tap");
  if(abs(x-link_col66(false))<27)navigate(3,"tap");
#else
 if(n==1&&abs(y-313)<25&&navigate){
  if(abs(x-145)<27)navigate(4,"tap");
  if(abs(x-211)<27)navigate(3,"tap");
#endif
 }else if(n==2){
  if(detail>=0){
   int step=y>283?(x<147?-1:x>213?1:0):0;kf_cell_wheel(step,false);
  }else if(!pack.count){if(navigate&&abs(y-260)<23)navigate(3,"tap");}
  else if(x>=45&&x<317&&y>=131&&y<287){
   int i=(y-131)*2/39*4+(x-45)/68;
   if(i<pack.count)choose_cell(i);
  }
 }else if(n==3||n==4){
  int fd=n==4;connection_t *u=&links[fd];int i=-1;
  if(u->view==MAIN){
   if(abs(y-256)<=22){
    if(!u->data.has_binding){if(abs(x-180)<78)i=0;}
    else if(abs(x-116)<67)i=0;
    else if(abs(x-250)<58)i=1;
   }else if(abs(y-307)<21&&abs(x-180)<60)i=2;
  }else if(u->view==LIST){
   for(int j=0;j<visible_peers(u);j++)if(abs(y-135-47*j)<21&&abs(x-180)<126)i=j;
   if(abs(y-278)<21)i=visible_peers(u)+(x>=181);
  }else if(u->view==ERROR_VIEW){if(abs(y-249)<22)i=0;}
  else if(abs(y-255)<21){
   if(abs(x-118)<56)i=0;
   else if(abs(x-242)<56)i=1;
  }
  if(i>=0)activate(fd,i);
 }else if(n==8)vent_tap(x,y);
 else if(n==6){
  if(abs(y-90)<30||abs(y-194)<30){editing=y>142;refresh(6);}
  else if(y>288&&editing>=0)dashboard_settings_wheel(0,x>=180);
 }else if(navigate&&n==5)navigate(1,"tap");
#endif
}
