#pragma once
#ifdef WHOLE_OTA
#include "whole_ota/layout.h"
enum { DETAIL_SLOT=SCENE_SKY, PLANE_SLOT=SCENE_RIM };
#else
enum { DETAIL_SLOT=0x420000, PLANE_SLOT=0x5e2000 };
#endif
enum { SLOT=0x800000, TOTAL=6955944 };
enum { HEADER_BYTES=793704, STRIDE_BYTES=31440, ANCHORS=77, EXTRA=40,
       POOL_SIZE=HEADER_BYTES+(ANCHORS+EXTRA)*STRIDE_BYTES };
static unsigned levels[]={0,40,84,132,196};
static const unsigned first_slot[]={0,14,29,45};
static inline unsigned step_for(unsigned l){return l==3?2:3;}
