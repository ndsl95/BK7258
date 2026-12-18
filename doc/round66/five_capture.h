static int native_capture(const char *path){
 FILE *file=fopen(path,"wb");assert(file);
 bms_sample_t b={.count=32,.soc=76,.pack_mv=105250,.spread_mv=18,.deciamps=184,.low_index=17,.high_index=27};
 for(int i=0;i<32;i++)b.cell_mv[i]=3283+i*7%16;
 b.cell_mv[17]=3282;b.cell_mv[27]=3300;
 bms_page_create(&b);bms_bluetooth_page_create(NULL);controller_page_create(NULL);
 dashboard_diag_create();dashboard_settings_create(NULL);fc_imu_create();kf_vent_create();
 fd_sample_t m=motor;dashboard_utility_update(&m,&b);
 advance();
 for(int n=0;n<32;n++){
  speed=n==0?0:n==1?-1:n==2?68:n==3?138:n<28?104:0;
  elapsed=n*120;phase=(n%24)/24.f;
#if defined(DASHBOARD_NATIVE) || ROUND_THEME_ID==40
  if(ROUND_ACTIVE_ID==40)volcano_step(120);
#endif
  refresh(1);
  assert(fwrite(page[1].buf,1,259200,file)==259200);
 }
 for(int i=1;i<5;i++){
  wheel(1);assert(current==sf_order[i]);refresh(current);
  assert(fwrite(page[current].buf,1,259200,file)==259200);
 }
 fclose(file);return 0;
}
