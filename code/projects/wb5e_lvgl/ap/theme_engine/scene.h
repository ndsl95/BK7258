#pragma once
#include "planes.h"
typedef struct { uint32_t pos; uint16_t source; uint8_t len,kind; } plane_run;
_Static_assert(sizeof(plane_run)==8,"plane record layout");

// Records do not overlap, and restore always precedes the sprite pass.
enum { HOT_TILES=1024 };
static inline void scene_order(plane_run *dest,const plane_run *source,unsigned order){
 static const unsigned sequence[][6]={{0,1,2,3,4,5},{4,2,3,0,1,5},{2,3,4,0,1,5}};
 unsigned section_id=0;

 unsigned at=0;
 for(unsigned group=0;group<6;group++){
  unsigned pick=sequence[order][group];
  for(unsigned j=0;j<PLANE_RECORDS;j++){
   plane_run r=source[j];
   unsigned g=r.kind==32?4:r.kind==64?5:r.pos<215*360?(r.kind==31?0:1):r.pos<270*360?2:3;
   if(g==pick)dest[at++]=r;
  }
#ifdef THEME_BENCH
  if(!pick)clean_end=at;
  else{
   phase_map[section_id]=pick-1;
   if(section_id<4)ends[section_id]=at;
   section_id++;
  }
#endif
 }
 (void)section_id;
}
// Owned exclusively by the worker. A cached key refers to decoded pixels,
// never to a streaming slot. k=31 stores the interpolator's next texture,
// k=15 stores clean source pixels underneath animated sprites.
typedef struct {
 const plane_run *runs;
 uint32_t *pairs;
 unsigned key;
 const pixel *rim_art;
 const uint16_t *history;
 unsigned flags,under_key,still,was_still;
 const uint8_t *warm;
 unsigned warm_key,partial,warmed_limit;
 uint32_t *local_pairs;
} sky_cache;
// Keep the intermediate RGB565 components separated between both mixes.
static inline uint32_t lanes565(uint32_t x){return (x|(x<<16))&0x07e0f81fu;}
static inline uint32_t lerp565(uint32_t x,uint32_t y,unsigned w){
 return (x+(((y-x)*w)>>5))&0x07e0f81fu;
}
static inline pixel rim_pixel(pixel a,pixel b,pixel art,unsigned w,unsigned alpha){
 uint32_t m=lerp565(lanes565(a),lanes565(b),w);
 if(alpha!=32)m=lerp565(lanes565(art),m,alpha);
 return wire((pixel)(m|(m>>16)));
}
// Specialize the whole run so endpoint weights avoid unused source reads.
static __attribute__((noinline)) void rim_span(pixel *d,const pixel *a,const pixel *b,
                                             const pixel *art,unsigned n,unsigned w,unsigned alpha){
#define DRAW_RIM(W,A) do { for(unsigned j=0;j<n;j++)d[j]=rim_pixel(a[j],b[j],art[j],W,A); } while(0)
 if(!alpha){
  for(unsigned j=0;j<n;j++)d[j]=wire(art[j]);
 }else if(alpha==32){
  if(!w)DRAW_RIM(0,32);else DRAW_RIM(w,32);
 }else if(!w)DRAW_RIM(0,alpha);
 else DRAW_RIM(w,alpha);
#undef DRAW_RIM
}
// The top 216 rows end on a complete 2x2 tile. Each background slot
// retains its own parked sky. Restore only the animated sprite bounds later.
static void park_sky(pixel *out,const pixel *parked,int initialized){
 if(!initialized){memcpy(out,parked,216*360*sizeof(pixel));return;}
#define SPRITE(x,y,r,phase) do{ \
 _Static_assert((y)+(r)<216,"sky bounds"); \
 for(unsigned row=(y)-(r);row<=(y)+(r);row++){ \
  unsigned p=row*360+(x)-(r);memcpy(out+p,parked+p,((r)*2+1)*sizeof(pixel)); \
 } \
}while(0);
#include "../themes/001-starry-night/sprites.def"
#undef SPRITE
}
static inline uint32_t pair_half(uint32_t l,uint32_t r){
 return __builtin_bswap32(__builtin_bswap32(l&r)+((__builtin_bswap32(l^r)&0xf7def7deu)>>1));
}
static void compose_cached(pixel *out,const pixel *previous,const pixel *art,
 const pixel *parked,const pixel *pal,const uint8_t *codes,const plane_run *list,
 float amount,float phase,const uint8_t *ahead,
 sky_cache *cache,unsigned key,unsigned next_key){
 unsigned flags=cache?cache->flags:0;
 int still=cache&&cache->still;
 if(still)park_sky(out,parked,cache->was_still);
 int cacheable=cache&&cache->pairs;
 int hit=cacheable&&cache->key==(ahead?next_key:key);
 unsigned t=(unsigned)(phase*512+.5f);
 const pixel *poses=(const pixel*)(list+PLANE_RECORDS);
 if(cache&&cache->runs)list=cache->runs;
 const pixel *a=poses+((t>>5)&15)*PLANE_N,*b=poses+(((t>>5)+1)&15)*PLANE_N;
 int w=t&31,alpha=lroundf(amount*32);
 unsigned local=0;
 for(unsigned j=0;j<PLANE_RECORDS;j++){
#ifdef THEME_BENCH
  if(cache && profiling && j==clean_end)clean_us=(unsigned)bk_aon_rtc_get_us()-mark;
  if(cache && profiling && section<4 && j==ends[section]){
   split_bg(phase_map[section]);section++;
  }
#endif
  unsigned p=list[j].pos,i=list[j].source,n=list[j].len,k=list[j].kind;
  if(still&&p<360*216)continue;
  pixel *d=out+p;
  if(k==32&&(flags&2)&&cache->rim_art){
   rim_span(d,a+i,b+i,cache->rim_art+i,n,w,alpha);
  }else if(k==32){
   for(unsigned x=0;x<n;x++,i++){
    pixel c=mix(a[i],b[i],w);
    d[x]=wire(alpha==32?c:mix(art[p+x],c,alpha));
   }
  }else if(k==64)memcpy(d,parked+p,n*2);
  else{
   const uint8_t *src=codes+i*2;
   const pixel *lut=pal+i*16;
   if((flags&128)&&cacheable&&k==15&&p<360*215){
    // This rectangle is covered by the moon/stars each frame. Keep clean
    // pairs in the unused k=15 portion of the prefetch cache.
    uint32_t *pair=cache->pairs+2*i;
    if(cache->local_pairs&&local+n<=HOT_TILES){
     pair=cache->local_pairs+2*local;local+=n;
    }
    if(cache->under_key==key){
     for(;n;n--,d+=2,pair+=2){
      *(uint32_t*)d=pair[0];*(uint32_t*)(d+360)=pair[1];
     }
    }else for(;n;n--,d+=2,lut+=16,src+=2,pair+=2){
     unsigned u=src[0],v=src[1];
     *(uint32_t*)d=pair[0]=lut[u&15]|((uint32_t)lut[u>>4]<<16);
     *(uint32_t*)(d+360)=pair[1]=lut[v&15]|((uint32_t)lut[v>>4]<<16);
    }
   }else if(previous&&k==31&&ahead&&p<360*215){
    // Repeated sky key. Halfway to the next texture, never sample a sprite.
    const uint8_t *next=ahead+i*2;
    const pixel *last=previous+p;
    uint32_t *pair=cacheable?cache->pairs+i*2:NULL;
    int ready=hit;
    if(cacheable&&cache->partial&&cache->partial==next_key&&i<cache->warmed_limit)ready=1;
    if((flags&128)&&ready){
     for(;n;n--,d+=2,last+=2,pair+=2){
      *(uint32_t*)d=pair_half(*(const uint32_t*)last,pair[0]);
      *(uint32_t*)(d+360)=pair_half(*(const uint32_t*)(last+360),pair[1]);
     }
     continue;
    }
    for(;n;n--,d+=2,last+=2,lut+=16,next+=2,src+=2){
     uint32_t old=*(const uint32_t*)last,old2=*(const uint32_t*)(last+360);
     uint32_t lo,hi;
     if(hit){lo=pair[0];hi=pair[1];}
     else if(cacheable&&*(const uint16_t*)src==*(const uint16_t*)next){
      // Same key and same next key throughout a run of repeats:
      // half-blending a constant tile leaves it unchanged.
      lo=old;hi=old2;
     }else{
      unsigned u=next[0],v=next[1];
      lo=lut[u&15]|((uint32_t)lut[u>>4]<<16);
      hi=lut[v&15]|((uint32_t)lut[v>>4]<<16);
     }
     if(pair){
      if(!hit){pair[0]=lo;pair[1]=hi;}
      pair+=2;
     }
     if((flags&8)&&lo==old&&hi==old2){
      *(uint32_t*)d=old;*(uint32_t*)(d+360)=old2;
      continue;
     }
     // Wire format is inverted byte-swapped RGB565. Avoid carry between channels.
     *(uint32_t*)d=__builtin_bswap32(__builtin_bswap32(old&lo)+((__builtin_bswap32(old^lo)&0xf7def7deu)>>1));
     *(uint32_t*)(d+360)=__builtin_bswap32(__builtin_bswap32(old2&hi)+((__builtin_bswap32(old2^hi)&0xf7def7deu)>>1));
    }
   }else if(previous&&k==31){
    memcpy(d,previous+p,4*n);memcpy(d+360,previous+p+360,4*n);
   }else if(hit&&!ahead&&k==31&&p<360*215){
    const uint32_t *pair=cache->pairs+i*2;
    for(;n;n--,d+=2,pair+=2){
     *(uint32_t*)d=pair[0];*(uint32_t*)(d+360)=pair[1];
    }
   }else if(k==31&&(flags&4)&&cache->history){
    // Compare against this destination's last pure key, not the preceding
    // displayed frame. Interpolated outputs and all sprites are excluded.
    const uint16_t *old=cache->history+i;
    for(;n;n--,d+=2,lut+=16,src+=2,old++){
     uint16_t uv;memcpy(&uv,src,2);
     if(uv==*old)continue;
     *(uint32_t*)d=lut[uv&15]|((uint32_t)lut[(uv>>4)&15]<<16);
     *(uint32_t*)(d+360)=lut[(uv>>8)&15]|((uint32_t)lut[uv>>12]<<16);
    }
   }else if((k&15)==15){
    for(;n;n--,d+=2,lut+=16,src+=2){
     unsigned u=src[0],v=src[1];
     *(uint32_t*)d=lut[u&15]|((uint32_t)lut[u>>4]<<16);
     *(uint32_t*)(d+360)=lut[v&15]|((uint32_t)lut[v>>4]<<16);
    }
   }else for(;n;n--,d+=2,lut+=16,src+=2){
    if(k&1)d[0]=lut[src[0]&15];
    if(k&2)d[1]=lut[src[0]>>4];
    if(k&4)d[360]=lut[src[1]&15];
    if(k&8)d[361]=lut[src[1]>>4];
   }
  }
 }
 if(cacheable){
  if(still)cache->key=0;
  else if(ahead&&previous)cache->key=next_key;
  cache->partial=0;
  // Match by run start and keep the producer's limit across scale changes.
  // A partial overwrite invalidates the previous full-key hit.
  if((flags&128)&&cache->warm&&!still&&!previous){
   cache->warmed_limit=amount>.72f?768u:4608u;
   for(unsigned j=0;j<PLANE_RECORDS;j++){
    unsigned i=list[j].source;
    if(list[j].kind!=31||list[j].pos>=215*360||i>=cache->warmed_limit)continue;
    for(unsigned x=0;x<list[j].len;x++,i++){
     const pixel *lut=pal+i*16;
     unsigned u=cache->warm[i*2],v=cache->warm[i*2+1];
     cache->pairs[2*i]=lut[u&15]|((uint32_t)lut[u>>4]<<16);
     cache->pairs[2*i+1]=lut[v&15]|((uint32_t)lut[v>>4]<<16);
    }
   }
   cache->key=0;cache->partial=cache->warm_key;
  }
  cache->under_key=(!still&&(flags&128))?key:0;
 }
}
static void compose_scene(pixel *out,const pixel *previous,const pixel *art,
 const pixel *parked,const pixel *pal,const uint8_t *codes,const plane_run *list,
 float amount,float phase,const uint8_t *ahead){
 compose_cached(out,previous,art,parked,pal,codes,list,amount,phase,ahead,NULL,0,0);
}
