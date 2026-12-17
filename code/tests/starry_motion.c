/* Standalone renderer contract, no board SDK or LVGL headers. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "motion.h"

enum { SIDE = 360, AREA = SIDE * SIDE };
static uint16_t art[AREA], frame[AREA], first[AREA], saved[AREA];

static void render(float amount, float phase)
{
    memcpy(frame, art, sizeof art);
    starry_background(frame, art, amount, phase, 237, 93);
    assert(!memcmp(art, saved, sizeof art));
}

int main(void)
{
    for (int i = 0; i < AREA; ++i)
        art[i] = (uint16_t)(i * 7919u);
    memcpy(saved, art, sizeof art);
    render(0, 0);
    memcpy(first, frame, sizeof first);
    render(0, .5f);
    assert(!memcmp(first, frame, sizeof first));
    render(1, 0);
    memcpy(first, frame, sizeof first);
    int changed = 0;
    for (int n = 1; n <= 60; ++n) {
        render(1, n / 60.f);
        for (int y = 223; y <= 238; ++y)
            assert(!memcmp(frame + y * SIDE + 155, art + y * SIDE + 155, 51 * sizeof(*art)));
        for (int y = 239; y <= 282; ++y)
            assert(!memcmp(frame + y * SIDE + 215, art + y * SIDE + 215, 8 * sizeof(*art)));
        if (n == 15)
            for (int i = 0; i < 210 * SIDE; ++i)
                changed += frame[i] != first[i];
    }
    assert(changed > 10000);
    puts("PASS immutable painting, stationary frame, sky motion, unit and steeple masks");
    return 0;
}
