// Linux socket test: compile the firmware HTTP handler with in-memory flash.
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
#define main flash_tests
#include "whole_ota.c"
#undef main
typedef struct { uint8_t frame[ART_BYTES]; } frame_buffer_t;
typedef int flash_protect_type_t;
#define FLASH_PROTECT_NONE 0
#define LOGI(...) ((void)0)
#define LOGE(...) ((void)0)
#define frame_buffer_display_malloc(n) malloc(sizeof(frame_buffer_t))
#define frame_buffer_display_free free
#define psram_malloc malloc
#define psram_free free
static int bms_spi_nor_open(unsigned hz,uint32_t *cap){*cap=sizeof nor;return 0;}
static void bms_spi_nor_close(void){}
static int bk_flash_set_protect_type(int v){return 0;}
static int bk_flash_get_protect_type(void){return 1;}
#include "whole_ota/generated.inc"
#include "whole_ota/http.inc"
int main(int argc,char **argv){
    assert(argc==2);
    memcpy(key,ota_key,32);
    FILE *f=fopen(argv[1],"rb");assert(f);
    assert(!fseek(f,0,SEEK_END));long size=ftell(f);rewind(f);
    unsigned char *package=malloc(size);
    assert(fread(package,1,size,f)==(size_t)size);fclose(f);
    for(int i=0;i<4;i++){
        int fd[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,fd));
        pid_t child=fork();assert(child>=0);
        if(!child){
            close(fd[0]);
            if(!i)dprintf(fd[1],"GET / HTTP/1.1\r\nHost: 192.168.10.1\r\n\r\n");
            else{
                dprintf(fd[1],"POST /update HTTP/1.1\r\nHost: 192.168.10.1\r\nX-Theme-Pin: 123456\r\nOrigin: http://192.168.10.1\r\nContent-Length: %ld\r\n\r\n",size);
                if(i==2)package[size-20]^=1;
                long n=i==1?12345:size;
                for(long pos=0;pos<n;){
                    long k=n-pos>1399?1399:n-pos;
                    assert(write(fd[1],package+pos,k)==k);pos+=k;
                }
            }
            shutdown(fd[1],SHUT_WR);
            char reply[16384]={0};
            int got=recv(fd[1],reply,sizeof reply-1,MSG_WAITALL);
            assert(got>0&&strstr(reply,i==1||i==2?"400 Bad Request":"200 OK"));
            if(!i)assert(strstr(reply,"Content-Encoding: gzip")&&got>(int)sizeof ota_page);
            _exit(0);
        }
        close(fd[1]);
        assert(ota_client(fd[0],"123456")== (i==3));close(fd[0]);
        int status;waitpid(child,&status,0);assert(status==0);
        if(i<3)assert(writes==0);
    }
    unsigned bytes=art_size((const ota_manifest *)package);
    assert(!memcmp(flash+DOWNLOAD,package+80+bytes,size-80-bytes));
    assert(!memcmp(nor+0x600000,package+80,BASE_BYTES));
    if(bytes==BASE_BYTES){
        assert(u2.written+u2.skipped==129);
        for(unsigned i=0;i<ANIM_BYTES;i++)assert(!nor[0x800000+i]);
        for(unsigned i=SCENE_SKY;i<SCENE_END;i++)assert(!flash[i]);
    }
    puts("PASS HTTP GET gzip page, truncated POST, damaged POST, fragmented real BIN and RBL readback");
}
