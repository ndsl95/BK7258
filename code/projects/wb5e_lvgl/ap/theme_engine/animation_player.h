#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// The caller owns the immutable, little-endian, aligned blob until unmount.
// Mount/unmount and render on the same UI thread. NULL detaches the asset.
bool theme_validate(const void *blob,size_t bytes);
bool theme_mount(const void *blob,size_t bytes);
bool theme_ready(void);
bool theme_render(uint16_t *dst,float amount,float phase);
bool theme_frame(uint16_t *dst,unsigned frame);
