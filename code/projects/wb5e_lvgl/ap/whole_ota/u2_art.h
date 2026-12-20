#pragma once
#include "puff.h"
#include "theme_engine/asset_crc.h"

// The reader has verified the raw splash and the complete padded KF payload.
// start_local() initializes the CRC tables before either reader starts.
_Static_assert(KF_SPLASH_BYTES == 512 + 240*240, "indexed splash");
_Static_assert(KF_SPLASH_BYTES + KF_DEFLATE_BYTES <= KF_SIZE, "v5 U2 bounds");
static bool kf_expand_art(uint8_t *dst, const uint8_t *src){
    unsigned long out=KF_EXPANDED_BYTES, in=KF_DEFLATE_BYTES;
    return puff(dst,&out,src+KF_SPLASH_BYTES,&in)==0 &&
           in==KF_DEFLATE_BYTES && out==KF_EXPANDED_BYTES &&
           digest(dst,KF_EXPANDED_BYTES)==KF_EXPANDED_CRC;
}
