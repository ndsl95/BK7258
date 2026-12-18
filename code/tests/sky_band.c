#include <assert.h>
#include <stdio.h>
#include "motion_filter.h"

int main(void){
    for(unsigned i=0;i<3;i++){
        float q=.375f+.25f*i;
        sky_filter s={q,q,q};
        for(unsigned tick=0;tick<600;tick++){
            float v=sky_step(&s,q+(tick/6%2?.02f:-.02f),1.f/60);
            assert(sky_band(i,v)==i && sky_band(i+1,v)==i+1);
        }
        assert(sky_band(i,q+.01f)==i+1);
        assert(sky_band(i+1,q-.01f)==i);
    }
    assert(sky_band(0,1)==3 && sky_band(3,0)==0);
    puts("PASS sky hysteresis and bidirectional crossings");
    return 0;
}
