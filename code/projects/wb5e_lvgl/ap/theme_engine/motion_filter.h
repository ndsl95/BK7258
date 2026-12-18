#pragma once
#include <math.h>
typedef struct { float aim,follow,value; } sky_filter;
static float sky_step(sky_filter *s,float amount,float dt){
    if(dt>.067f)dt=.067f;
    const float dead=.008f;
    if(amount<=0 || amount>=1)s->aim=amount;
    else if(amount>s->aim+dead)s->aim=amount-dead;
    else if(amount<s->aim-dead)s->aim=amount+dead;
    float w=dt/(.083f+dt);
    s->follow+=w*(s->aim-s->follow);
    float dx=w*(s->follow-s->value),limit=dt*.90f;
    s->value+=dx>limit?limit:dx<-limit?-limit:dx;
    if(fabsf(s->value-s->aim)<.0003f&&fabsf(s->follow-s->aim)<.0003f)s->value=s->aim;
    return s->value;
}

static unsigned sky_band(unsigned old,float f){
    const float margin=.008f;
    while(old<3 && f>=.375f+.25f*old+margin)old++;
    while(old>0 && f<.125f+.25f*old-margin)old--;
    return old;
}
