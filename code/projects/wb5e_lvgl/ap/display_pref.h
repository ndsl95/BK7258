#pragma once
#include <stdbool.h>
enum { PREF_DEFAULT, PREF_PENDING, PREF_SAVED, PREF_RAM };
bool display_soc(void);
unsigned display_save_state(void);
void display_choose(bool soc);
void display_pref_load(void);
void display_pref_flush(void);
