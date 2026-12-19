#pragma once
// A menu or slide can delay the first direct frame. Only a stalled loader
// times out. A measured pixel mismatch is an explicit failure.
enum theme_health {
    TH_LOADING, TH_LOADED, TH_PASSED, TH_SPLASH, TH_BASE, TH_MUTEX, TH_THREAD,
    TH_POOL, TH_NOR, TH_HEADER, TH_ANIMATION, TH_SKY, TH_RIM, TH_WORKER,
    TH_PIXELS, TH_TIMEOUT
};
enum { THEME_BOOT_LIMIT_MS=60000 };
void theme_report(enum theme_health result);
