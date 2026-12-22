"""Compare the old and merged renderers including repeated keys and overlays."""
from reference import *
def check():
    src=HERE.parents[2]/'projects/wb5e_lvgl/ap'
    from sprite_spans import header
    from asset_contract import sprites
    blob=(DEST/'smooth.bin').read_bytes()
    offsets=json.loads((DEST/'smooth.json').read_text())['offsets']
    (DEST/'sprite_spans.inc').write_text(header(blob,offsets,[2*r+1 for _,_,r in sprites()]))
    code="""
#include <string.h>
#include <assert.h>
#include <math.h>
#include "graphics/rgb565.h"
static inline pixel wire(pixel v){return (pixel)~__builtin_bswap16(v);}
#include "themes/001-starry-night/rim.h"
#include "theme_engine/scene.h"
#define SPRITE_SPANS
#define SCENE_FLAGS 63
#include "theme_engine/sprite_renderer.h"
static pixel cache[RIM_N*RIM_POSES];
void start(pixel *art,const uint8_t *stars){rim_init(cache,art);sky_init(stars);}
static uint32_t pairs[15720*2];
static plane_run hot[PLANE_RECORDS];
static pixel rim[PLANE_N],slots[3][129600];
static uint16_t histories[3][15720];
static unsigned valid[3],counter,parked[3];

// An immediate repeat with an available neighbour exercises the warmed
// prefix, unlike a repeat that first has to wait for the next key.
static void check_warm(unsigned key,pixel *art,pixel *base,pixel *pal,
                       uint8_t *codes,plane_run *list,float f,float t){
 static uint32_t cold_pairs[31440],warm_pairs[31440],local[HOT_TILES*2];
 static pixel old[129600],a[129600],b[129600];
 uint8_t *neighbor=codes+15720*2;
 sky_cache cold={.runs=hot,.pairs=cold_pairs,.flags=175,.rim_art=rim};
 sky_cache warm={.runs=hot,.pairs=warm_pairs,.flags=175,.rim_art=rim,
                 .local_pairs=local,.warm=neighbor,.warm_key=key+1};
 memcpy(a,base,sizeof a);memcpy(b,base,sizeof b);
 compose_cached(a,NULL,art,base,pal,codes,list,f,t,NULL,&cold,key,0);
 compose_cached(b,NULL,art,base,pal,codes,list,f,t,NULL,&warm,key,0);
 assert(warm.partial==key+1&&!warm.key&&!memcmp(a,b,sizeof a));
 assert(warm.warmed_limit==(f>.72f?768u:4608u));
 warm.warm=NULL;
 // Cross the predecode threshold before consuming the cached prefix.
 f=f>.72f?.60f:.90f;
 for(int repeat=0;repeat<2;repeat++){
  memcpy(old,a,sizeof old);
  compose_cached(a,old,art,base,pal,codes,list,f,t,neighbor,&cold,key,key+1);
  compose_cached(b,old,art,base,pal,codes,list,f,t,neighbor,&warm,key,key+1);
  assert(!warm.partial&&warm.key==key+1&&!memcmp(a,b,sizeof a));
 }
}
static sky_cache decoded={.runs=hot,.pairs=pairs,.flags=191,.rim_art=rim};
void still_mode(int on){decoded.still=on;}
void play(unsigned key,unsigned next,pixel *out,pixel *prev,pixel *ref,pixel *art,pixel *base,pixel *pal,uint8_t *codes,plane_run *list,uint8_t *ahead,float f,float t,float o){
 rim_draw(ref,NULL,art,f,t);
 if(decoded.still)memcpy(ref,base,216*360*2);
 sky_draw(ref,NULL,f,o);
 // Exercise both reordered passes, partial look-ahead and local tile pairs.
 static uint32_t local[HOT_TILES*2];
 decoded.local_pairs=local;
 decoded.warm=(!prev&&key<196)?codes+15720*2:NULL;
 decoded.warm_key=key+1;
 if(counter==0||counter==392||counter==784)
  scene_order(hot,list,counter==392?2:1);
 unsigned id=counter++%3;
 if(counter<=3)memcpy(slots[id],base,sizeof slots[id]);
 if(counter==1)for(unsigned i=0;i<PLANE_RECORDS;i++)if(hot[i].kind==32)
   memcpy(rim+hot[i].source,art+hot[i].pos,hot[i].len*2);
 if(!prev&&key<196&&!decoded.still)check_warm(key,art,base,pal,codes,list,f,t);
 decoded.was_still=parked[id];parked[id]=decoded.still;
 decoded.history=valid[id]?histories[id]:NULL;
 compose_cached(slots[id],prev,art,base,pal,codes,list,f,t,ahead,&decoded,key,next);
 static sprite_scratch scratch,front;
 // Compare all ownership splits before retaining the selected worker buffer.
 static pixel full[129600],trial[129600];
 memcpy(full,slots[id],sizeof full);
 sky_draw_buffered(full,NULL,f,o,&scratch);
 unsigned cuts[]={0,1,2,SPRITE_COUNT};
 for(unsigned i=1;i<4;i++){
  unsigned n=cuts[i];
  memcpy(trial,slots[id],sizeof trial);
  sky_draw_range(trial,NULL,f,o,&scratch,n,SPRITE_COUNT,1);
  sky_draw_range(trial,NULL,f,o,&front,0,n,0);
  assert(!memcmp(full,trial,sizeof full));
  for(unsigned j=0;j<n;j++)assert(spec[j].y+spec[j].r<(n==1?140:168));
 }
 // Tap 27 draws moon + small stars over the two large stars. Check
 // the whole frame, including the adjacent star edges at full scale.
 memcpy(trial,slots[id],sizeof trial);
 sky_draw_range(trial,NULL,f,o,&scratch,1,3,1);
 sky_draw_range(trial,NULL,f,o,&front,0,1,0);
 sky_draw_range(trial,NULL,f,o,&front,3,SPRITE_COUNT,0);
 assert(!memcmp(full,trial,sizeof full));
 unsigned cut=cuts[(counter/3)%4];
 sky_draw_range(slots[id],NULL,f,o,&scratch,cut,SPRITE_COUNT,1);
 valid[id]=!prev&&!decoded.still;
 if(!prev)memcpy(histories[id],codes,sizeof histories[id]);
 memcpy(out,slots[id],sizeof slots[id]);
 sky_draw_range(out,NULL,f,o,&front,0,cut,0);
}
"""
    path=DEST/'scene.dll'
    subprocess.run(['gcc','-I'+str(src),'-I'+str(DEST),'-xc','-','-shared','-fPIC','-O3','-o',str(path),'-lm'],input=code,text=True,check=True)
    lib=c.CDLL(str(path))
    lib.start.argtypes=[c.c_void_p]*2
    lib.start.restype=lib.play.restype=None
    lib.play.argtypes=[c.c_uint,c.c_uint]+[c.c_void_p]*9+[c.c_float]*3
    b=(DEST/'smooth.bin').read_bytes()
    meta=json.loads((DEST/'smooth.json').read_text())
    raw=(OUT/'animation.bin').read_bytes()
    ids,pal,codes=unpack(raw)
    newpal=pal.copy()
    newcodes=codes.copy()
    n=meta['count']
    sel=np.frombuffer(b,'<u2',n)
    newpal[sel]=np.frombuffer(b,'<u2',16*n,n*2).reshape(n,16)
    newcodes[:,sel]=np.frombuffer(b,'u1',392*n,n*34).reshape(196,n,2)
    paper=np.fromfile(OUT/'background.bin','<u2').reshape(360,360)


    lib.start(paper.ctypes.data,b)
    wire=lambda p:(~p).byteswap()
    base=wire(np.frombuffer(raw,'<u2',129600,24).reshape(360,360))
    lut=wire(newpal)
    planes=(DEST/'planes.bin').read_bytes()
    out,prev=base.copy(),base.copy()
    spans=np.frombuffer(planes,dtype=[('p','<u4'),('i','<u2'),('n','u1'),('k','u1')],count=int((DEST/'planes.h').read_text().split('PLANE_RECORDS ')[1].split('u')[0]))
    interpolate=np.zeros(129600,bool)
    for pos,_,n,kind in spans.tolist():
        if kind==31 and pos<360*215:
            for offset in [pos,pos+360]:interpolate[offset:offset+2*n]=True
    interpolate=interpolate.reshape(360,360)
    for i in range(392):
        k=i//2
        f=(.25,.5,.75,1)[sum(k>=x for x in (40,84,132))]
        ref=wire(base)
        write(ref,ids,newpal,newcodes[k])
        ref=wire(ref)
        lib.play(k+1,0,out.ctypes.data,prev.ctypes.data if i%2 else None,ref.ctypes.data,paper.ctypes.data,base.ctypes.data,lut.ctypes.data,newcodes[k].ctypes.data,planes,None,f,i/392,(i*.019)%1)
        assert np.array_equal(out,ref),(i,np.sum(out!=ref))
        if i%2:
            other=out.copy()
            nxt=(k+1)%196
            lib.play(k+1,nxt+1,other.ctypes.data,prev.ctypes.data,ref.copy().ctypes.data,paper.ctypes.data,base.ctypes.data,lut.ctypes.data,newcodes[k].ctypes.data,planes,newcodes[nxt].ctypes.data,f,i/392,(i*.019)%1)
            bg=paper.copy()
            write(bg,ids,newpal,newcodes[nxt])
            left=wire(prev).astype(int)
            bg=bg.astype(int)
            mid=sum(((((left>>s)&m)+((bg>>s)&m)+1)//2)<<s for s,m in [(0,31),(5,63),(11,31)])
            ref[interpolate]=wire(mid.astype('<u2'))[interpolate]
            assert np.array_equal(other,ref),(i,np.sum(other!=ref))
            # A subsequent repeat must also be bit-exact when using the cached neighbor.
            again=other.copy()
            lib.play(k+1,nxt+1,again.ctypes.data,other.ctypes.data,ref.copy().ctypes.data,paper.ctypes.data,base.ctypes.data,lut.ctypes.data,newcodes[k].ctypes.data,planes,newcodes[nxt].ctypes.data,f,i/392,(i*.019)%1)
            left=wire(other).astype(int)
            mid=sum(((((left>>s)&m)+((bg>>s)&m)+1)//2)<<s for s,m in [(0,31),(5,63),(11,31)])
            ref[interpolate]=wire(mid.astype('<u2'))[interpolate]
            assert np.array_equal(again,ref),(i,np.sum(again!=ref))
        prev,out=out,prev
    for i in range(196+60):
        lib.still_mode(int(i>=196 and (i-196)%15<10))
        k=(i*3)%196
        f=((i%196)+.13)/196
        ref=wire(base)
        write(ref,ids,newpal,newcodes[k])
        ref=wire(ref)
        lib.play(k+1,0,out.ctypes.data,None,ref.ctypes.data,paper.ctypes.data,base.ctypes.data,lut.ctypes.data,newcodes[k].ctypes.data,planes,None,f,i/196,(i*.021)%1)
        assert np.array_equal(out,ref),(i,np.sum(out!=ref))
    print('PASS 60 parked sky / live sky transitions, including sprite edges')
    print('PASS 196 continuous scales with triple-buffer history')
    print('PASS 196 fresh, 196 reused and 392 interpolated backgrounds, exact 360x360')
if __name__=='__main__':check()
