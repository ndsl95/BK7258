/* Validate every frame of both timed bench workloads. */
#include "ride_sim.h"
#include <assert.h>
#include <stdio.h>

int main(void){
 for(unsigned mode=1;mode<=2;mode++){
  ride_state s=ride_init(mode);
  unsigned lights=0;
  int min=2000,max=0,neg=0,pos=0;
  for(unsigned n=0;n<2250;n++){
   int old=s.speed;
   ride_step(&s,mode);
   assert(s.seq==n+1&&s.speed>=0&&s.speed<=1600);
   assert(s.speed-old<=2&&old-s.speed<=3);
   assert(s.turn<=3&&s.soc<=100&&s.dv>600&&s.dv<900);
   assert(s.da>-900&&s.da<900);
   lights|=1u<<s.turn;
   if(s.speed<min)min=s.speed;
   if(s.speed>max)max=s.speed;
   neg|=s.da<0;pos|=s.da>0;
  }
  assert(neg&&pos&&lights==15&&max-min>100);
  printf("PASS CPU0 ride %u, 2250 samples, %d..%d deci-km/h\n",mode,min,max);
 }
}
