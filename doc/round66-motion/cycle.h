/* Inserted inside the LVGL harness after the two mock links are online. */
assert(argc==3 && atoi(argv[2])==r_meta[ID66]);
char path[32];snprintf(path,sizeof path,"%d.raw",r_meta[ID66]);
FILE *out=fopen(path,"wb");assert(out);
const int top=r_meta[MAX_KMH]?r_meta[MAX_KMH]:110;
const int count=72;
#if ROUND_THEME_ID==32 || ROUND_THEME_ID==40
 FILE *background=fopen("background.raw","wb");assert(background);
#endif
for(int i=0;i<count;i++){
 float t=(float)i/count;
 float ramp=.5f-.5f*cosf(6.2831853f*t);
 int v=lroundf(top*ramp);
 /* The turn indicator cycles four times. Status 2 is independent of v.
    Slow down near the ends and keep all animation phases periodic. */
 elapsed=i*4240/count;
 phase=t-.085f*sinf(6.2831853f*t);
 hyperx_speedometer_set_speed(v);
#if ROUND_THEME_ID==40
 // Four 40 ms simulation ticks per capture to include pressure build-up.
 for(int k=0;k<4;k++)volcano_step(40);
 elapsed=i*160;
#endif
#if ROUND_THEME_ID==32 || ROUND_THEME_ID==40
 dst=page[1].buf;memcpy(dst,paper,sizeof pixels);atmosphere();
 assert(fwrite(dst,1,sizeof pixels,background)==sizeof pixels);
 if(i==0)assert(!memcmp(dst,paper,sizeof pixels));
#endif
 hyperx_speedometer_set_power(true,1053,true,lroundf(184*sinf(6.2831853f*t)*(.36f+.64f*ramp)));
 refresh(1);
 lv_refr_now(NULL);
 assert(speed==v && gear==2 && !memcmp(pixels,page[1].buf,sizeof pixels));
 assert(fwrite(pixels,1,sizeof pixels,out)==sizeof pixels);
}
#if ROUND_THEME_ID==32 || ROUND_THEME_ID==40
 assert(!fclose(background));
#endif
assert(!fclose(out));
return 0;
