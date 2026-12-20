static bool ota_receive(int fd,uint8_t *p,unsigned n,unsigned offset,unsigned total){
    unsigned last=101;
    while(n){
        int got=recv(fd,p,n>4096?4096:n,0);
        if(got<=0)return false;
        p+=got;n-=got;offset+=got;
        unsigned pct=offset*100/total;
        if(pct!=last){
            char note[60];
            snprintf(note,sizeof note,"Receiving  %u%%\nKeep power on",pct);
            ota_progress(note);last=pct;
        }
    }
    return true;
}
static bool ota_install(int fd,unsigned total){
    u2.failed=false;
    ota_manifest h;
    if(total<BASE_BYTES+80||!ota_receive(fd,(uint8_t*)&h,sizeof h,0,total)||!authorized(&h,total))return false;
    unsigned bytes=art_size(&h);
    frame_buffer_t *buf=frame_buffer_display_malloc(bytes);
    uint8_t *rbl=psram_malloc(h.rbl_size);
    bool ok=false;
    if(!buf||!rbl){LOGE("OTA no buffer\r\n");goto out;}
    if(!ota_receive(fd,buf->frame,bytes,80,total)||
       !ota_receive(fd,rbl,h.rbl_size,bytes+80,total))goto out;
    ota_progress("Checking file...");
    uint32_t cap=0;
    if(bms_spi_nor_open(6500000,&cap))goto out;
    if(cap==0x1000000){
        flash_protect_type_t protect=bk_flash_get_protect_type();
        if(!bk_flash_set_protect_type(FLASH_PROTECT_NONE))
            ok=ota_apply(&h,total,buf->frame,rbl);
        bk_flash_set_protect_type(protect);
    }
    bms_spi_nor_close();
out:
    if(buf)frame_buffer_display_free(buf);
    if(rbl)psram_free(rbl);
    LOGI("OTA_APPLY ok=%u\r\n",(unsigned)ok);
    return ok;
}
static void ota_send(int fd,const void *p,unsigned n){
    while(n){
        int sent=send(fd,p,n,0);
        if(sent<=0)return;
        p=(const char*)p+sent;n-=sent;
    }
}
static bool ota_client(int fd,const char *pin){
    struct timeval timeout={12,0};
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
    setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout);
    static char header[3072];
    unsigned len=0,total=0;
    // Read through the delimiter only, leaving the binary body on the socket.
    while(len<sizeof header-1){
        if(recv(fd,header+len,1,0)!=1||!header[len])return false;
        len++;
        if(len>=4&&!memcmp(header+len-4,"\r\n\r\n",4))break;
    }
    if(len<4||memcmp(header+len-4,"\r\n\r\n",4))return false;
    header[len]=0;
    enum request_type op=parse_request(header,pin,&total);
    bool page=op==EDITOR,ok=op==INSTALL&&ota_install(fd,total);
    const char *reply=ok?"OK":"请核对确认码、配套 OTA 包及设备状态。";
    if(op==INSTALL&&u2.failed)
        reply="外置存储读写失败，未提交升级。请保持供电并重新上传同一个包。";
    unsigned n=page?sizeof ota_page:strlen(reply);
    int size=snprintf(header,sizeof header,"HTTP/1.1 %s\r\nConnection: close\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\nContent-Type: text/%s; charset=utf-8\r\n%sContent-Length: %u\r\n\r\n",
        page||ok?"200 OK":"400 Bad Request",page?"html":"plain",page?"Content-Encoding: gzip\r\n":"",n);
    ota_send(fd,header,size);
    ota_send(fd,page?(const void*)ota_page:(const void*)reply,n);
    return ok;
}
