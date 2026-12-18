// Benchmark-only, CPU2-local, permanently allocated tile pairs. Never map
// shared display buffers, heap metadata, task stacks or DMA sources.
#include "armstar.h"
static volatile unsigned trial_cache_state;
static void trial_cache(uint32_t *ptr,int on){
 static unsigned slot=16,orig_base,orig_limit;
 unsigned lo=(unsigned)(uintptr_t)ptr,hi=lo+15720*8;
 if(!on&&slot==16){trial_cache_state=0;return;}
 if(rtos_get_core_id()!=2||lo<0x60000020u||hi>0x61000000u||(lo&31)){
  trial_cache_state=2;return;
 }
 unsigned irq=__get_PRIMASK();__disable_irq();
 unsigned sel=MPU->RNR;
 if(on){
  trial_cache_state=3;
  if(!(SCB->CCR&SCB_CCR_DC_Msk)||!(MPU->CTRL&1)||((MPU->TYPE>>8)&255)!=16||
     (MPU->MAIR0>>24)!=0xff||((MPU->MAIR0>>8)&255)!=0x44)goto out;
  trial_cache_state=4;
  for(unsigned i=14;i<16;i++){MPU->RNR=i;if(MPU->RLAR&1)goto out;}
  for(unsigned i=0;i<14;i++){
   MPU->RNR=i;
   unsigned b=MPU->RBAR,l=MPU->RLAR;
   if((b&~31u)!=0x60000000u||l!=0x63ffffe3u)continue;
   // Limit changes to the CPU2-only allocation. Keep the active stack
   // on the original side of the split throughout the register updates.
   unsigned sp=__get_PSP();
   if(sp>=lo&&sp<hi)goto out;
   if(__get_MSP()>=lo)goto out;
   orig_base=b;orig_limit=l;slot=i;
   __DSB();
   if(sp>=hi){
    MPU->RBAR=hi|(b&31);
    ARM_MPU_SetRegion(14,b,(lo-32)|3);
   }else{
    MPU->RLAR=(lo-32)|3;
    ARM_MPU_SetRegion(14,hi|(b&31),l);
   }
   ARM_MPU_SetRegion(15,lo|(b&31),(hi-32)|7);
   __DSB();__ISB();
   trial_cache_state=1;
   break;
  }
 }else{
  SCB_CleanInvalidateDCache_by_Addr((void*)ptr,15720*8);
  __DSB();
  ARM_MPU_ClrRegion(15);
  ARM_MPU_ClrRegion(14);
  ARM_MPU_SetRegion(slot,orig_base,orig_limit);
  __DSB();__ISB();
  slot=16;trial_cache_state=0;
 }
out:
 MPU->RNR=sel;__set_PRIMASK(irq);
}
