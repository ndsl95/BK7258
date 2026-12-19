#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <strings.h>

enum request_type { INVALID, EDITOR, INSTALL, RESTORE };
// Only a single, fixed-length, same-origin browser request per connection.
static enum request_type parse_request(char *buf,const char *pin,unsigned *size){
    char *end=strstr(buf,"\r\n");
    if(!end)return INVALID;
    *end=0;
    enum request_type op=!strcmp(buf,"GET / HTTP/1.1")?EDITOR:
#ifdef WHOLE_OTA
        !strcmp(buf,"POST /update HTTP/1.1")?INSTALL:INVALID;
#else
        !strcmp(buf,"POST /theme HTTP/1.1")?INSTALL:
        !strcmp(buf,"POST /restore HTTP/1.1")?RESTORE:INVALID;
#endif
    bool host=false,code=false,length=false;
    *size=0;
    for(char *line=end+2;*line;line=end+2){
        end=strstr(line,"\r\n");
        if(!end)return INVALID;
        if(end==line)break;
        *end=0;
        char *v=strchr(line,':');
        if(!v||v==line)return INVALID;
        *v++=0;
        while(*v==' ')v++;
        if(!strcasecmp(line,"Host")){
            if(host||strcmp(v,"192.168.10.1"))return INVALID;
            host=true;
        }else if(!strcasecmp(line,"Origin")){
            if(strcmp(v,"http://192.168.10.1"))return INVALID;
        }else if(!strcasecmp(line,"X-Theme-Pin")){
            if(code||strcmp(v,pin))return INVALID;
            code=true;
        }else if(!strcasecmp(line,"Content-Length")){
            if(length||!*v)return INVALID;
            length=true;
            for(;*v;v++){
                if(*v<'0'||*v>'9')return INVALID;
                *size=*size*10+(*v-'0');
                if(*size>WIFI_MAX)return INVALID;
            }
        }else if(!strcasecmp(line,"Transfer-Encoding"))return INVALID;
    }
    if(!host)return INVALID;
    if(op==EDITOR)return *size?INVALID:EDITOR;
    if(!code||!length)return INVALID;
    if(op==RESTORE)return *size==1?RESTORE:INVALID;
    return op==INSTALL&&*size>=259224?INSTALL:INVALID;
}
