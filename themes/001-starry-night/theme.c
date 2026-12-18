// Compiled into the LVGL simulator and the AP. See themes/README.md.
static inline bool project_paint(void){
 return false; // Scene21 owns the dual-player background and dial.
}

// Return true only after painting the complete main instrument, including alerts.
static bool project_home(void){return false;}

// Runs after the page background and before shared data, menus and alerts.
static void project_underlay(int screen){(void)screen;}
