#pragma once
#include <stdbool.h>
enum { PREF_DEFAULT, PREF_PENDING, PREF_SAVED, PREF_RAM };
bool display_soc(void);
unsigned display_save_state(void);
void display_choose(bool soc);
void display_pref_load(void);
void display_pref_flush(void);

#ifdef DASHBOARD_STARRY_FIVE
enum { STAR_LIGHT_DEFAULT=85, STAR_LIGHT_MIN=10, STAR_LIGHT_MAX=100, STAR_LIGHT_STEP=5 };
bool sky_enabled(void);
void sky_choose(bool enabled);
unsigned sky_save_state(void);
unsigned star_light(void);
void star_light_choose(unsigned value);
unsigned star_light_state(void);
#endif
#ifdef DASHBOARD_KAIFENG
enum { VENT_MIN=30, VENT_MAX=140, VENT_STEP=5, VENT_DEFAULT=75, VENT_RELEASE=4 };
unsigned vent_speed(void);
unsigned vent_save_state(void);
void vent_choose(unsigned speed);
#endif
