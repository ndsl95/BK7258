#include "animation_player.h"
#include <string.h>
#include <math.h>

enum { SIDE=360, HALF=180, HEADER=24, PIXELS=SIDE*SIDE };
static struct {
    const uint16_t *parked,*ids,*palette;
    const uint8_t *codes;
    unsigned tiles,counts[4],frames;
} clip;

static uint32_t crc32(const uint8_t *data,size_t size){
    uint32_t crc=~0u,table[256];
    for(unsigned i=0;i<256;i++){
        uint32_t v=i;
        for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0);
        table[i]=v;
    }
    while(size--)crc=(crc>>8)^table[(crc^*data++)&255];
    return ~crc;
}

bool theme_ready(void){return clip.parked!=NULL;}

static bool parse_theme(const void *blob,size_t bytes,bool mount){
    const uint8_t *p=blob;
    if(!p || ((uintptr_t)p&1) || bytes<HEADER || memcmp(p,"TAP1",4))return false;
    uint16_t dims[2],counts[4];
    uint32_t n,checksum;
    memcpy(dims,p+4,4);memcpy(&n,p+8,4);memcpy(&checksum,p+12,4);memcpy(counts,p+16,8);
    if(dims[0]!=SIDE || dims[1]!=SIDE || n>HALF*HALF)return false;
    unsigned frames=0;
    for(unsigned i=0;i<4;i++){
        if(!counts[i] || counts[i]>256)return false;
        frames+=counts[i];
    }
    if(bytes!=HEADER+2*PIXELS+n*(34+2*frames) || crc32(p+HEADER,bytes-HEADER)!=checksum)return false;
    const uint16_t *parked=(const uint16_t *)(p+HEADER),*ids=parked+PIXELS;
    for(unsigned i=0;i<n;i++)if(ids[i]>=HALF*HALF || (i && ids[i]<=ids[i-1]))return false;
    if(!mount)return true;
    clip.ids=ids;clip.palette=ids+n;
    clip.codes=(const uint8_t *)(clip.palette+n*16);
    clip.tiles=n;clip.frames=frames;
    for(int i=0;i<4;i++)clip.counts[i]=counts[i];
    clip.parked=parked;
    return true;
}

bool theme_validate(const void *blob,size_t bytes){
    return parse_theme(blob,bytes,false);
}
bool theme_mount(const void *blob,size_t bytes){
    memset(&clip,0,sizeof clip);
    return parse_theme(blob,bytes,true);
}

// Copy only gaps between animated blocks. No full background copy before decoding.
static void gap(uint16_t *dst,unsigned row,unsigned a,unsigned b){
    if(a>=b)return;
    unsigned off=row*2*SIDE+2*a;
    memcpy(dst+off,clip.parked+off,4*(b-a));
    memcpy(dst+off+SIDE,clip.parked+off+SIDE,4*(b-a));
}
bool theme_frame(uint16_t *dst,unsigned frame){
    if(!theme_ready() || !dst || frame>clip.frames)return false;
    if(!frame){memcpy(dst,clip.parked,2*PIXELS);return true;}
    const uint8_t *s=clip.codes+2*clip.tiles*(frame-1);
    const uint16_t *pal=clip.palette;
    unsigned j=0;
    for(unsigned y=0;y<HALF;y++){
        unsigned x=0;
        while(j<clip.tiles && clip.ids[j]<(y+1)*HALF){
            unsigned col=clip.ids[j++]-y*HALF;
            gap(dst,y,x,col);
            uint16_t *out=dst+2*(y*SIDE+col);
            out[0]=pal[s[0]&15];out[1]=pal[s[0]>>4];
            out[SIDE]=pal[s[1]&15];out[SIDE+1]=pal[s[1]>>4];
            s+=2;pal+=16;x=col+1;
        }
        gap(dst,y,x,HALF);
    }
    return true;
}

bool theme_render(uint16_t *dst,float amount,float phase){
    if(!theme_ready() || !isfinite(amount) || !isfinite(phase))return false;
    if(amount<=0)return theme_frame(dst,0);
    unsigned level=amount<.375f?0:amount<.625f?1:amount<.875f?2:3;
    unsigned base=1,n=clip.counts[level];
    for(unsigned i=0;i<level;i++)base+=clip.counts[i];
    float t=phase-floorf(phase);
    return theme_frame(dst,base+((unsigned)(t*n+.5f)%n));
}
