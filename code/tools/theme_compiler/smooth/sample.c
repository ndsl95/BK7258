#define STARRY_CLEAN_PLATE
#include "../../../projects/wb5e_lvgl/ap/themes/001-starry-night/motion.c"

void sample_light(pixel *buf, int index, float t){
 static const float size[]={0,9.2f,6.4f,4.6f,3.7f};
 if(!index)starry_sun(buf,180,180,1,t,.75f);
 else sky_star(buf,180,180,size[index],1,sinf(t*TAU66));
}
