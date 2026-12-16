#pragma once

/* Existing XE PRO estimate: 90/100-18 wheel, fixed 4.7:1 reduction.
 * The controller's P/1/2/3 state does not affect the wheel ratio. */
static inline float dashboard_kmh_from_rpm(int rpm)
{
    float magnitude = rpm < 0 ? -(float)rpm : (float)rpm;
    return magnitude * (2.001823f * 0.06f / 4.7f);
}
