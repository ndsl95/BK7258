#pragma once
#include <stdint.h>
// Deterministic 50 Hz bench workload. No controller writes or binding changes.
typedef struct {
 unsigned rng,seq,turn,soc,until,light_until,light_step,base_soc;
 int speed,dv,da,v100,accel,goal;
} ride_state;
static unsigned ride_random(ride_state *s){
 unsigned x=s->rng;
 x^=x<<13;x^=x>>17;x^=x<<5;
 return s->rng=x;
}
static ride_state ride_init(unsigned mode){
 int v=mode==2?850:280;
 return (ride_state){.rng=0x7258abcdu+mode,.soc=83,.v100=v*100,.speed=v,.goal=v};
}
static void ride_step(ride_state *s,unsigned mode){
 unsigned n=s->seq++;
 if(n>=s->until){
  s->goal=mode==2?650+ride_random(s)%480:100+ride_random(s)%510;
  s->until=n+85+ride_random(s)%145;
 }
 if(n>=s->light_until){
  s->turn=(unsigned[]){1,0,2,0,3,0}[s->light_step++%6];
  if(s->turn&&s->turn!=3&&mode==2)s->turn=3-s->turn;
  s->light_until=n+75+ride_random(s)%34;
 }
 int a=(s->goal*100-s->v100)/40;
 if(a>165)a=165;
 if(a< -245)a=-245;
 s->accel+=(a-s->accel)/5;
 s->v100+=s->accel;
 s->speed=(s->v100+50)/100;
 s->da=35+s->speed/9+s->accel*2+(int)(ride_random(s)%13)-6;
 s->dv=786-s->da/25+(int)(ride_random(s)%5)-2;
 if(!n)s->base_soc=53+ride_random(s)%42;
 s->soc=s->base_soc-n/1500;
}
