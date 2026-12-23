/* Host only. Render the actual background planes beneath the LVGL dashboard. */
#include "themes/001-starry-night/manifest.h"
static inline pixel wire(pixel v){return (pixel)~__builtin_bswap16(v);}
#include "theme_engine/scene.h"
#include "theme_engine/sprite_renderer.h"

static uint8_t *clip_data;
static plane_run *planes;
static pixel parked[129600],palette[15720*16];
static int preview_key;
static float preview_orbit;
static bool brushes=true;
static unsigned preview_rate=2;
unsigned animation_rate(void){return preview_rate;}
void animation_rate_choose(unsigned value){preview_rate=value;}
unsigned animation_rate_state(void){return 0;}
bool sky_enabled(void){return brushes;}
void sky_choose(bool enabled){brushes=enabled;}
unsigned sky_save_state(void){return PREF_DEFAULT;}

static void *read_resource(const char *name,size_t bytes){
 char path[4096];
 snprintf(path,sizeof path,"%s/%s",getenv("BK7258_SCENE_DIR"),name);
 FILE *in=fopen(path,"rb");void *data=malloc(bytes);
 assert(in&&data&&fread(data,1,bytes,in)==bytes&&fgetc(in)==EOF);
 fclose(in);return data;
}
bool preview_background(uint16_t *out,float amount,float t){
 if(!clip_data)return false;
 memcpy(out,parked,sizeof parked);
 compose_scene(out,NULL,paper,parked,palette,clip_data+HEADER_BYTES+preview_key*STRIDE_BYTES,
               planes,amount,t,NULL);
 sky_draw(out,NULL,amount,preview_orbit);
 for(int i=0;i<129600;i++)out[i]=wire(out[i]);
 return true;
}
static FILE *preview_file(const char *name){
 char path[4096];
 snprintf(path,sizeof path,"%s/%s",getenv("SCENE21_PREVIEW"),name);
 FILE *file=fopen(path,"wb");assert(file);return file;
}
static int export_scene21(void){
 clip_data=read_resource("animation.bin",TOTAL);
 uint8_t *sky=read_resource("smooth/smooth.bin",SKY_BYTES);
 planes=read_resource("smooth/planes.bin",PLANE_BYTES);
 sky_init(sky);
 const pixel *base=(const pixel*)(clip_data+24);
 for(int i=0;i<129600;i++)parked[i]=wire(base[i]);
 for(int i=0;i<15720*16;i++)palette[i]=wire(base[129600+15720+i]);
 const uint16_t *ids=(const uint16_t*)sky;
 for(unsigned i=0;i<SKY_TILES;i++){
  unsigned j=ids[i];
  for(int c=0;c<16;c++)palette[16*j+c]=wire(ids[SKY_TILES+i*16+c]);
  for(int f=0;f<196;f++)
   memcpy(clip_data+HEADER_BYTES+STRIDE_BYTES*f+2*j,sky+SKY_TILES*34+2*(f*SKY_TILES+i),2);
 }
 bool hero=getenv("SCENE21_HERO")!=NULL;
 if(hero)vent_choose(120);
 FILE *film=preview_file(hero?"hero.raw":"home.raw");
 for(int i=0;i<96;i++){
  phase=i/96.f;preview_orbit=phase;
  float wave=cosf(phase*6.2831853f);
  speed=lroundf(hero ? 60.f*(1.f-wave) : 55.f+20.f*wave);
  float f=clamp01(speed/(float)vent_speed());
  unsigned band=sky_band(0,f),n=levels[band+1]-levels[band];
  preview_key=levels[band]+((unsigned)(phase*n+.5f)%n);
  elapsed=i*44;
  refresh(1);
  assert(fwrite(page[1].buf,1,sizeof parked,film)==sizeof parked);
 }
 fclose(film);
 wheel(0);wheel(0);assert(sf.view==SF_DISPLAY);
 tap(120,display_row(SF_RATE_ROW));assert(sf.view==SF_RATE&&sf.rate==2&&animation_rate()==2);
 wheel(1);assert(sf.rate==3&&animation_rate()==2);
 FILE *rate=preview_file("animation-speed.raw");
 assert(fwrite(page[6].buf,1,sizeof parked,rate)==sizeof parked);
 fclose(rate);
 tap(224,302);assert(sf.view==SF_DISPLAY&&sf.focus==SF_RATE_ROW&&animation_rate()==2);
 wheel(0);wheel(1);wheel(0);assert(sf.view==SF_DISPLAY&&animation_rate()==3);
 FILE *settings=preview_file("settings.raw");
 assert(fwrite(page[6].buf,1,sizeof parked,settings)==sizeof parked);
 fclose(settings);
 wheel(0);tap(250,146);assert(sf.view==SF_RATE&&sf.rate==4&&animation_rate()==3);
 tap(136,302);assert(sf.view==SF_DISPLAY&&animation_rate()==4);
 wheel(0);tap(110,146);wheel(0);assert(sf.view==SF_DISPLAY&&animation_rate()==2);
 assert(display_row(SF_RATE_ROW)-display_row(3)==display_row(DISPLAY_SENS)-display_row(SF_RATE_ROW));
 tap(120,display_row(DISPLAY_SENS));assert(sf.view==SF_SENSITIVITY);
 tap(224,302);assert(sf.view==SF_DISPLAY&&sf.focus==DISPLAY_SENS);
 wheel(-1);assert(sf.focus==SF_RATE_ROW);
 wheel(-1);assert(sf.focus==3);
 wheel(0);assert(!sky_enabled());wheel(0);assert(sky_enabled());
 free(sky);free(planes);free(clip_data);
 return 0;
}
