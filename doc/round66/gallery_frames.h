/* Host-only stills for the existing 43–108 poster series. */
static void gallery_frames(void){
 int id=r_meta[0];
 char filename[512];
 snprintf(filename,sizeof filename,"%s/%d.bin",getenv("ROUND_BOOT_DIR"),id);
 FILE *f=fopen(filename,"rb");
 assert(f&&fread(boot_colors,1,sizeof boot_colors,f)==sizeof boot_colors);
 assert(fread(boot_pixels,1,sizeof boot_pixels,f)==sizeof boot_pixels&&fgetc(f)==EOF);
 fclose(f);
 dst=page[1].buf;
 kf_boot_draw(68,816,false);
 lv_obj_invalidate(page[1].image);
 frame(page[1].root,0);

 for(int fd=0;fd<2;fd++){
  int n=fd+3,start=40+fd*10;
  connection_t *u=&links[fd];
  *u=(connection_t){.view=MAIN};
  bms_ble_snapshot_t sample={.has_binding=true,.state=BMS_LINK_CONNECTING,
    .bound={.address={1,166}},.motor={.motion_valid=true,.rpm=2661,.gear=2,
    .voltage_valid=true,.decivolts=1053}};
  strcpy(sample.bound.name,fd?"FD 02":"ANT 01");
  bms_bluetooth_update(fd,&sample);
  refresh(n);frame(page[n].root,start);
  sample.state=BMS_LINK_FAILED;
  bms_bluetooth_update(fd,&sample);
  u->focus=true;u->index=2;
  refresh(n);frame(page[n].root,start+1);
  u->focus=false;u->index=0;
  sample=(bms_ble_snapshot_t){.job=BMS_JOB_UNAVAILABLE};
  bms_bluetooth_update(fd,&sample);refresh(n);frame(page[n].root,start+2);
  sample.job=BMS_JOB_NONE;
  bms_bluetooth_update(fd,&sample);refresh(n);frame(page[n].root,start+3);
  assert(choices(u)==1&&footer_clear(page[n].buf));
 }
 if(id==106){
  motor=(fd_sample_t){.motion_valid=true};
  elapsed=phase=0;speed=68;gear=2;soc=76;amps=184;has_a=true;
  status[0]=status[1]=1;
  for(int i=0;i<4;i++){
   hyperx_speedometer_set_lights(i==0||i==2,HYPERX_BEAM_LOW,i==1||i==2);
   refresh(1);frame(page[1].root,60+i);
  }
  hyperx_speedometer_set_lights(false,HYPERX_BEAM_OFF,false);
  status[0]=status[1]=0;speed=0;gear=0;amps=0;
  refresh(1);frame(page[1].root,64);
  status[1]=1;speed=138;gear=3;soc=100;amps=-1164;motor.faults=32;
  refresh(1);frame(page[1].root,65);
  status[0]=status[1]=2;speed=-1;gear=255;soc=-1;has_a=false;motor.faults=0;
  refresh(1);frame(page[1].root,66);
  status[1]=0;status[0]=1;speed=160;gear=3;soc=-2;volts=1053;has_v=true;amps=184;has_a=true;
  refresh(1);frame(page[1].root,67);
 }
}
