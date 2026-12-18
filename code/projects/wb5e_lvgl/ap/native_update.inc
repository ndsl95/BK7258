// Boot with no external theme unless both the commit record and U2 digest pass.
bool native_photo;
uint8_t *native_art;
unsigned native_id,native_bar;

static bool native_open(void){
    uint32_t capacity=0;
    if(bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ,&capacity))return false;
    if(capacity==0x1000000&&!bms_spi_nor_set_clock(BMS_SPI_NOR_DATA_CLOCK_HZ))return true;
    bms_spi_nor_close();
    return false;
}
bool native_boot(void){
    native_photo=false;
    if(!native_open())return false;
    native_header h;
    if(native_header_read(&h)){
        frame_buffer_t *store=frame_buffer_display_malloc(NATIVE_FIXED+h.bar);
        if(store){
            if(native_check(&h,store->frame)){
                native_photo=h.flags==2;native_art=store->frame;
                native_id=h.id;native_bar=h.bar;
            }else frame_buffer_display_free(store);
        }
    }
    bms_spi_nor_close();
    return native_art!=NULL;
}

// Accumulate at most one sector. The first receive may include body bytes.
static bool native_receive(int fd,const uint8_t **src,unsigned *left,void *out,unsigned size){
    uint8_t *p=out;
    unsigned take=size<*left?size:*left;
    memcpy(p,*src,take);*src+=take;*left-=take;
    while(take<size){
        if(wifi_cancel||wifi_wait(fd,10,false)<=0)return false;
        int got=recv(fd,p+take,size-take,0);
        if(got<=0)return false;
        take+=got;
    }
    return !wifi_cancel;
}
static bool native_upload(int fd,bool restore,const uint8_t *src,unsigned left,unsigned size){
    native_header h;
    uint8_t key;
    if(restore){
        if(size!=1||!native_receive(fd,&src,&left,&key,1)||key!=1)return false;
    }else if(!native_receive(fd,&src,&left,&h,sizeof h)||!native_allowed(&h)||size!=h.size+64)return false;
    int bus=recovery||native_id!=1?0:theme_bus_state();
    if(bus<0||(bus&&!theme_pause_reader(true)))return false;
    if(!bus&&!native_open())return false;
    wifi_message("Checking U2...");
    bool ok=native_begin();
    if(ok&&!restore){
        static uint8_t sector[4096] __attribute__((aligned(32)));
        for(unsigned pos=0;pos<h.size;pos+=sizeof sector){
            unsigned n=h.size-pos;
            if(n>sizeof sector)n=sizeof sector;
            if(!(pos%262144)){
                char msg[80];
                snprintf(msg,sizeof msg,"Theme %03u   %u %%\nKeep power on",(unsigned)h.id,100u*pos/h.size);
                wifi_message(msg);
                wifi_start=rtos_get_time();
            }
            if(!native_receive(fd,&src,&left,sector,n)||!native_write(pos,sector,n)){ok=false;break;}
        }
        if(ok){
            wifi_message("Verifying theme...");
            ok=native_finish(&h);
        }
    }
    if(!bus)bms_spi_nor_close();
    else if(!native_dirty)theme_pause_reader(false);
    return ok;
}
