#pragma once
#include <stdbool.h>
#include "health.h"
enum { THEME_MONO, THEME_STAR, THEME_WIFI };
bool theme_is_basic(void);
bool theme_installed(void);
bool theme_restart(unsigned mode);
