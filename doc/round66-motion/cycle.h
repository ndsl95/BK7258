/* Inserted inside the LVGL harness after the two mock links are online. */
assert(argc==3 && atoi(argv[2])==r_meta[ID66]);
char path[32];snprintf(path,sizeof path,"%d.raw",r_meta[ID66]);
FILE *out=fopen(path,"wb");assert(out);
const int top=r_meta[MAX_KMH]?r_meta[MAX_KMH]:110;
const int count=72;
for(int i=0;i<count;i++){
 float t=(float)i/count;
 float ramp=.5f-.5f*cosf(6.2831853f*t);
 int v=lroundf(top*ramp);
 /* The turn indicator cycles four times. Status 2 is independent of v.
    Slow down near the ends and keep all animation phases periodic. */
 elapsed=i*4240/count;
 preview_time=t-.085f*sinf(6.2831853f*t);
 phase=lroundf(12800*preview_time);
 hyperx_speedometer_set_speed(v);
 hyperx_speedometer_set_power(true,1053,true,lroundf(184*sinf(6.2831853f*t)*(.36f+.64f*ramp)));
 refresh(1);
 lv_refr_now(NULL);
 assert(speed==v && gear==2 && !memcmp(pixels,page[1].buf,sizeof pixels));
 assert(fwrite(pixels,1,sizeof pixels,out)==sizeof pixels);
}
assert(!fclose(out));
return 0;
