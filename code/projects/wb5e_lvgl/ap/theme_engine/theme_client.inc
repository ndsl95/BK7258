static bool send_bytes(int fd,const void *src,unsigned n){
    const char *p=src;
    while(n){
        if(wifi_wait(fd,3,true)<=0)return false;
        int sent=send(fd,p,n,0);
        if(sent<=0)return false;
        p+=sent;n-=sent;
    }
    return true;
}
static void wifi_reply(int fd,bool success,const void *body,unsigned n,bool page){
    char header[256];
    int len=snprintf(header,sizeof header,"HTTP/1.1 %s\r\n%sConnection: close\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\nContent-Type: text/%s; charset=utf-8\r\nContent-Length: %u\r\n\r\n",
        success?"200 OK":"400 Bad Request",page?"Content-Encoding: gzip\r\n":"",page?"html":"plain",n);
    if(len>0&&(unsigned)len<sizeof header&&send_bytes(fd,header,len))send_bytes(fd,body,n);
}
static bool wifi_client(int fd){
    static char head[2049];
    unsigned used=0,size=0;
    char *body=NULL;
    while(used<sizeof head-1&&wifi_active()){
        if(wifi_wait(fd,4,false)<=0)return false;
        int got=recv(fd,head+used,sizeof head-1-used,0);
        if(got<=0)return false;
        used+=got;head[used]=0;
        body=strstr(head,"\r\n\r\n");
        if(body){body+=4;break;}
    }
    const char *result="请检查文件大小、确认码和地址";
    bool ok=false;
    if(body){
        enum request_type op=parse_request(head,wifi_pin,&size);
        unsigned count=used-(body-head);
        if(op==EDITOR&&!count){
            wifi_reply(fd,true,theme_page,sizeof theme_page,true);
            return false;
        }
        if((op==INSTALL||op==RESTORE)&&count<=size){
#ifdef DASHBOARD_NATIVE
            ok=native_upload(fd,op==RESTORE,(const uint8_t*)body,count,size);
            result=ok?"OK":native_dirty?"更新中断，将重启到基础仪表":"请核对主题版本、U2 分区和剩余电量";
#else
            uint8_t *buf=psram_malloc(size);
            if(!buf)result="可用内存不足";
            else{
                memcpy(buf,body,count);
                while(count<size&&wifi_active()){
                    if(wifi_wait(fd,5,false)<=0)break;
                    int got=recv(fd,buf+count,size-count,0);
                    if(got<=0)break;
                    count+=got;
                }
                if(count==size&&wifi_active()&&
                   (op==RESTORE?buf[0]==1:theme_validate(buf,size))){
                    wifi_message("Writing theme...\nKeep power on");
                    ok=write_theme_bank(buf,op==RESTORE?0:size);
                    result=ok?"OK":"写入失败，请检查资源槽与 Flash";
                }
                psram_free(buf);
            }
#endif
        }
    }
    wifi_reply(fd,ok,result,strlen(result),false);
    return ok;
}
