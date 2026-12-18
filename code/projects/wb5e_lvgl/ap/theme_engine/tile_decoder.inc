static inline void row_copy(uint32_t *out,const uint32_t *in,unsigned n){
 while(n>=4){uint32_t a=in[0],b=in[1],c=in[2],d=in[3];
  out[0]=a;out[1]=b;out[2]=c;out[3]=d;n-=4;out+=4;in+=4;}
 while(n--)*out++=*in++;
}
static const uint8_t *active_codes;
static unsigned resolved_key;
static void decode_rows(pixel *target,const uint8_t *codes){
 const uint32_t *bg=(const uint32_t*)(pool+24);
 const uint16_t *ids=(const uint16_t*)(bg+64800),*pal=ids+15720;
 uint32_t *out=(uint32_t*)target;
 if(!codes){row_copy(out,bg,64800);return;}
 unsigned j=0;
 for(unsigned y=0;y<32400;y+=180){
  unsigned x=y;
  while(j<15720 && ids[j]<y+180){
   unsigned col=ids[j++];
   if(col>x){
    row_copy(out+(x-y),bg+(x-y),col-x);
    row_copy(out+(x-y)+180,bg+(x-y)+180,col-x);
   }
   unsigned a=codes[0],b=codes[1];
   out[col-y]=pal[a&15]|((uint32_t)pal[a>>4]<<16);
   out[col-y+180]=pal[b&15]|((uint32_t)pal[b>>4]<<16);
   x=col+1;pal+=16;codes+=2;
  }
  row_copy(out+(x-y),bg+(x-y),y+180-x);
  row_copy(out+(x-y)+180,bg+(x-y)+180,y+180-x);
  bg+=360;out+=360;
 }
}
static void select_codes(float f,float phase){
 if(checked!=3){
  active_codes=NULL;
  if(f>0){
   unsigned k=frame_key(f,phase),l=tier(f);
   resolved_key=k;
   unsigned near=0;
   static float previous;
   float trend=f-previous;previous=f;
   float predicted=f+trend*5;
   if(l>0&&trend<-.002f&&predicted<.25f*l+.165f)near=l;
   if(l<3&&trend>.002f&&predicted>.25f*l+.335f)near=l+2;
#ifdef THEME_BENCH
   if(!near&&(SCENE_FLAGS&64)){
    extern unsigned ride_prefetch_speed(void);
    unsigned dv=ride_prefetch_speed(),limit=vent_speed();
    if(dv&&limit){
     float forecast=dv/(10.f*limit);
     if(l>0&&forecast<.125f+.25f*l-.008f)near=l;
     if(l<3&&forecast>.375f+.25f*l+.008f)near=l+2;
    }
   }
#endif
   unsigned req=0x800000|(near<<18)|(l<<16)|((unsigned)(phase*65536.f)&65535);
   __atomic_store_n(&requested,req,__ATOMIC_RELEASE);
   if(fixed_key(l,k)&&anchor_ready(key_slot(l,k)))active_codes=slot_ptr(key_slot(l,k));
   else{
    int s=lookup_slot(l,k);
    if(s>=0){active_codes=slot_ptr(ANCHORS+s);cache_hits++;}
    else{
     cache_misses++;
     unsigned n=levels[l+1]-levels[l],pos=k-levels[l];
     for(unsigned d=1;d<=n&&!active_codes;d++)for(unsigned side=0;side<2;side++){
      unsigned key=levels[l]+(pos+(side?d:n-d))%n;
      if(fixed_key(l,key)){
       if(!anchor_ready(key_slot(l,key)))continue;
       active_codes=slot_ptr(key_slot(l,key));
      }else{
       int hit=lookup_slot(l,key);if(hit<0)continue;
       active_codes=slot_ptr(ANCHORS+hit);
      }
      resolved_key=key;break;
     }
    }
   }
  }else __atomic_store_n(&requested,0,__ATOMIC_RELEASE);
 }
}
