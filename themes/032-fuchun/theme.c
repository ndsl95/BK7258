// Compiled into the LVGL simulator and the AP. See themes/README.md.
static inline bool project_paint(void){
 if(speed>0)river_flow(clamp01((float)speed/vent_speed()),phase);
 river_scale();
 return true;
}

// Return true only after painting the complete main instrument, including alerts.
static bool project_home(void){return false;}

// Runs after the page background and before shared data, menus and alerts.
static void project_underlay(int screen){(void)screen;}
