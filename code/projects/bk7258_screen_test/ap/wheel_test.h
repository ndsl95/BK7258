#pragma once

#include <common/bk_err.h>

typedef void (*wheel_step_callback_t)(int step);
void wheel_set_press_callback(void (*callback)(unsigned duration_ms));

bk_err_t wheel_input_start(wheel_step_callback_t on_step);
bk_err_t wheel_test_start(void);
