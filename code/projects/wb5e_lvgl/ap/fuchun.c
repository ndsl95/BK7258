#include "fuchun.h"
#include "bms_page.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <components/system.h>
#include "fuchun_assets.inc"

static const lv_image_dsc_t painting = {
    .header = {.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_I8,.w=360,.h=360,.stride=360},
    .data_size=sizeof(fc_pixels), .data=fc_pixels
};

void fc_art(lv_obj_t *screen, lv_opa_t mist)
{
    lv_obj_t *art = lv_image_create(screen);
    lv_image_set_src(art, &painting);
    lv_obj_set_pos(art, 0, 0);
    /* Soften the whole landscape according to text density. No local panels. */
    if(mist<=FC_BASE_MIST) return;
    unsigned extra=(mist-FC_BASE_MIST)*255u/(255u-FC_BASE_MIST);
    lv_obj_set_style_radius(art,LV_RADIUS_CIRCLE,0);
    lv_obj_set_style_bg_color(art,lv_color_hex(0xf5e9d7),0);
    lv_obj_set_style_bg_opa(art,LV_OPA_COVER,0);
    lv_obj_set_style_image_opa(art,LV_OPA_COVER-extra,0);
}

lv_obj_t *fc_screen(lv_opa_t mist)
{
    lv_obj_t *s = lv_obj_create(NULL);
    lv_obj_remove_style_all(s);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    fc_art(s,mist);
    return s;
}

/* A one-pixel light edge follows the glyphs over trees and roofs. The SDK's
 * built-in text stroke only works on vector fonts, not these bitmap fonts. */
static void text_edge(lv_event_t *event)
{
    lv_obj_t *obj=lv_event_get_target_obj(event);
    lv_layer_t *layer=lv_event_get_layer(event);
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.base.layer=layer;
    d.text=lv_label_get_text(obj);
    if(!d.text[0]) return;
    lv_obj_init_draw_label_dsc(obj,LV_PART_MAIN,&d);
    d.color=lv_color_hex(0xfff5e1);
    d.opa=170;
    lv_area_t area;
    lv_obj_get_content_coords(obj,&area);
    static const int8_t offsets[][2]={{-1,0},{1,0},{0,-1},{0,1}};
    for(unsigned i=0;i<4;i++) {
        d.ofs_x=offsets[i][0];
        d.ofs_y=offsets[i][1];
        lv_draw_label(layer,&d,&area);
    }
}

void fc_legible(lv_obj_t *label)
{
    lv_obj_add_event_cb(label,text_edge,LV_EVENT_DRAW_MAIN_BEGIN,NULL);
}

lv_obj_t *fc_caption(lv_obj_t *parent,int x,int y,int w,const lv_font_t *font,uint32_t color,const char *text)
{
    lv_obj_t *o=lv_label_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y-font->line_height/2);
    lv_obj_set_width(o,w);
    lv_label_set_long_mode(o,LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_text_color(o,lv_color_hex(color),0);
    lv_obj_set_style_text_font(o,font,0);
    lv_label_set_text(o,text);
    if(font==&fc_text14 && color!=FC_PAPER) fc_legible(o);
    return o;
}

static lv_obj_t *layer_at(lv_obj_t *p,int x,int y,int w,int h)
{
    lv_obj_t *o=lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_size(o,w,h);
    return o;
}

static void line(lv_layer_t *layer,int x,int y,int xx,int yy,int w,uint32_t color)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1.x=x; d.p1.y=y; d.p2.x=xx; d.p2.y=yy;
    d.width=w; d.color=lv_color_hex(color);
    lv_draw_line(layer,&d);
}

/* One red tip follows the speed, with a jade trail and a pale unused arc.
 * Painting coordinates are in the same 360 x 360 space as the background. */
enum { BLADE_COUNT=sizeof bamboo/sizeof bamboo[0] };
static unsigned lit_leaves;

void fc_band_update(lv_obj_t *dial,unsigned kmh,unsigned full_scale)
{
    unsigned next=(kmh*BLADE_COUNT+full_scale/2)/full_scale;
    if(kmh && !next) next=1;
    if(next>BLADE_COUNT) next=BLADE_COUNT;
    if(next==lit_leaves) return;
    unsigned first=LV_MIN(next,lit_leaves);
    if(first) --first;
    unsigned end=LV_MAX(next,lit_leaves);
    lit_leaves=next;
    /* Invalidate the changed blades and the adjoining sections of stalk. */
    lv_area_t dirty={360,360,0,0},box;
    lv_obj_get_coords(dial,&box);
    for(unsigned i=first;i<end;i++){
        int x=box.x1+bamboo[i].x,y=box.y1+bamboo[i].y;
        dirty.x1=LV_MIN(dirty.x1,x-23);
        dirty.x2=LV_MAX(dirty.x2,x+3);
        dirty.y1=LV_MIN(dirty.y1,y-10);
        dirty.y2=LV_MAX(dirty.y2,y+15);
    }
    lv_obj_invalidate_area(dial,&dirty);
}

void fc_speed_band(lv_event_t *event)
{
    lv_area_t a;
    lv_obj_get_coords(lv_event_get_target_obj(event),&a);
    lv_layer_t *layer=lv_event_get_layer(event);
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.recolor_opa=LV_OPA_COVER;
    for(unsigned i=0;i<BLADE_COUNT;i++){
        int x=a.x1+bamboo[i].x,y=a.y1+bamboo[i].y;
        bool active=i<lit_leaves;
        if(i){
            int left=LV_MIN(x,a.x1+bamboo[i-1].x)-1;
            lv_area_t stem={left,y-1,left+19,y+18};
            d.src=&stems[i-1];
            d.opa=LV_OPA_COVER;
            d.recolor=lv_color_hex(active?bamboo[i].ink:0xaaa08c);
            lv_draw_image(layer,&d,&stem);
        }
        d.src=&leaves[bamboo[i].blade];
        d.opa=active?LV_OPA_COVER:112;
        d.recolor=lv_color_hex(i+1==lit_leaves?0xca3118:active?bamboo[i].ink:0x5e5649);
        lv_area_t rect={x-22,y-9,x+1,y+14};
        lv_draw_image(layer,&d,&rect);
    }
}

static lv_obj_t *summary[3], *cell[32], *delta, *link;
void bms_page_update(const bms_sample_t *s)
{
    if(!link) return;
    char v[28];
    for(int j=0;j<3;j++){
        if(!s->count) strcpy(v,"--");
        else if(!j) snprintf(v,sizeof v,"%u.%02u",(unsigned)(s->pack_mv/1000),(unsigned)(s->pack_mv/10%100));
        else if(j==1) snprintf(v,sizeof v,"%u",s->soc);
        else snprintf(v,sizeof v,"%c%d.%d",s->deciamps<0?'-':'+',abs(s->deciamps)/10,abs(s->deciamps)%10);
        lv_label_set_text(summary[j],v);
    }
    for(unsigned i=0;i<32;i++){
        unsigned mv=s->cell_mv[i];
        bool lo=i<s->count && i==s->low_index, hi=i<s->count && i==s->high_index;
        if(i<s->count) snprintf(v,sizeof v,"%02u  %u.%03u",i+1,mv/1000,mv%1000);
        else snprintf(v,sizeof v,"%02u   --",i+1);
        lv_obj_set_style_bg_opa(cell[i],lo||hi?LV_OPA_COVER:LV_OPA_TRANSP,0);
        if(lo||hi) lv_obj_set_style_bg_color(cell[i],lv_color_hex(lo?0x145758:FC_SEAL),0);
        lv_obj_set_style_text_color(cell[i],lv_color_hex(lo||hi?FC_PAPER:FC_INK),0);
        lv_label_set_text(cell[i],v);
    }
    if(s->count) snprintf(v,sizeof v,"%u mV",s->spread_mv);
    else strcpy(v,"-- mV");
    lv_label_set_text(delta,v);
    lv_label_set_text(link,s->count?"在线":"离线");
    lv_obj_set_style_text_color(link,lv_color_hex(s->count?FC_JADE:FC_SEAL),0);
}

lv_obj_t *bms_page_create(const bms_sample_t *s)
{
    LV_FONT_DECLARE(bms_font_11);
    lv_obj_t *screen=fc_screen(151);
    fc_caption(screen,85,39,190,&fc_text22,FC_INK,"电池保护板");
    const char *titles[]={"总压 V","电量 %","电流 A"};
    for(int i=0;i<3;i++){
        int x=69+76*i;
        fc_caption(screen,x,69,70,&fc_text14,FC_EDGE,titles[i]);
        summary[i]=fc_caption(screen,x,89,70,&lv_font_montserrat_14,FC_INK,"--");
    }
    for(int i=0;i<32;i++){
        int y=118+20*(i/4)+(i>=16?23:0);
        cell[i]=fc_caption(screen,47+67*(i%4),y,65,&bms_font_11,FC_INK,"--");
        lv_obj_set_style_radius(cell[i],2,0);
    }
    fc_caption(screen,57,198,114,&fc_text14,FC_INK,"单体电压 / V");
    fc_caption(screen,175,198,43,&fc_text14,FC_INK,"压差");
    delta=fc_caption(screen,218,198,84,&lv_font_montserrat_14,FC_INK,"");
    link=fc_caption(screen,146,312,68,&fc_text14,FC_JADE,"");
    bms_page_update(s);
    return screen;
}

/* Relative, quasi-static tilt in the board frame. X is the transverse axis.
 * Project X onto the reference plane, then derive the second tangent by
 * cross product so the reference can be vertical or face-up. */
typedef struct { float x,y,z; } vec;
static float dot(vec a, vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static vec scaled(vec v,float k){return (vec){v.x*k,v.y*k,v.z*k};}
static vec plus(vec a,vec b){return (vec){a.x+b.x,a.y+b.y,a.z+b.z};}
static vec unit(vec a){return scaled(a,1.0f/sqrtf(dot(a,a)));}
static lv_obj_t *sun, *tilt, *side, *pitch, *river, *degree;
static int slope;
static void water(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(lv_event_get_target_obj(e),&a);
    lv_layer_t *l=lv_event_get_layer(e);
    int x=a.x1+128,y=a.y1+40;
    line(l,x-116,y,x+116,y,1,0x958975);
    for(int i=-6;i<=6;i++) line(l,x+19*i,y-3,x+19*i,y+(i%3?3:7),1,FC_EDGE);
    line(l,x-110,y-slope,x+110,y+slope,4,FC_PAPER);
    line(l,x-110,y-slope,x+110,y+slope,2,FC_INK);
    line(l,x,y-10,x,y+10,2,FC_SEAL);
}

static void change(lv_obj_t *obj,const char *str)
{
    if(strcmp(lv_label_get_text(obj),str)) lv_label_set_text(obj,str);
}
void fc_imu_update(bool moving,bool zero)
{
    static vec avg,ref,right,forward;
    static uint32_t last;
    static int stable;
    static bool ready;
    sc7a20_sample_t sample;
    bool fresh=sc7a20_latest(&sample);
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
    if(!ok || stable<5 || ((!ready || zero) && fabsf(unit(avg).x)>=.94f)){
        change(side,!fresh?"传感异常":moving?"行驶中":"等待稳定");
        change(tilt,"");
        change(pitch,"静止时显示");
        lv_obj_add_flag(river,LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(sun,LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(degree,LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if(!ready || zero){
        ref=unit(avg);
        right=unit(plus((vec){1,0,0},scaled(ref,-ref.x)));
        forward=(vec){0,ref.z*right.x-ref.x*right.z,ref.x*right.y-ref.y*right.x};
        ready=true;
        BK_LOGI("fuchun","FC_IMU_ZERO manual=%u xyz=%d,%d,%d\r\n",zero,sample.x_mg,sample.y_mg,sample.z_mg);
    }
    int roll=lroundf(57.29578f*atan2f(dot(avg,right),dot(avg,ref)));
    int angle=lroundf(57.29578f*atan2f(dot(avg,forward),dot(avg,ref)));
    char buf[32];
    change(side,roll<0?"左倾":roll>0?"右倾":"水平");
    snprintf(buf,sizeof buf,"%d",abs(roll));
    change(tilt,buf);
    lv_obj_set_x(degree,180+20*(int)strlen(buf));
    snprintf(buf,sizeof buf,"%s  %d°",angle<0?"前俯":angle>0?"后仰":"前后水平",abs(angle));
    change(pitch,buf);
    int clamped=LV_CLAMP(-30,roll,30);
    if(clamped!=slope){slope=clamped;lv_obj_invalidate(river);}
    lv_obj_set_pos(sun,171+clamped*3,179+(clamped*clamped)/37);
    lv_obj_remove_flag(river,LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(sun,LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(degree,LV_OBJ_FLAG_HIDDEN);
}

lv_obj_t *fc_imu_create(void)
{
    lv_obj_t *s=fc_screen(FC_BASE_MIST);
    fc_caption(s,82,44,196,&fc_text22,FC_INK,"驻车姿态");
    side=fc_caption(s,92,77,176,&fc_text14,FC_SEAL,"等待稳定");
    tilt=fc_caption(s,74,117,212,&fc_num48,FC_INK,"");
    degree=fc_caption(s,202,105,18,&lv_font_montserrat_20,FC_INK,"°");
    river=layer_at(s,52,148,256,80);
    lv_obj_add_event_cb(river,water,LV_EVENT_DRAW_MAIN,NULL);
    sun=layer_at(s,171,179,18,18);
    lv_obj_set_style_bg_opa(sun,LV_OPA_COVER,0);
    lv_obj_set_style_radius(sun,LV_RADIUS_CIRCLE,0);
    lv_obj_set_style_bg_color(sun,lv_color_hex(FC_SEAL),0);
    pitch=fc_caption(s,117,233,126,&fc_text14,FC_INK,"");
    fc_caption(s,83,291,194,&fc_text14,FC_INK,"短按返回  ·  长按归零");
    lv_obj_add_flag(river,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(sun,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(degree,LV_OBJ_FLAG_HIDDEN);
    return s;
}
