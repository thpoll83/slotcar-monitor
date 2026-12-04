#pragma once
#include <stdint.h>

// Starts the panel, the touch controller and registers both with LVGL.
void boardInit();
void boardSetBrightness(uint8_t percent);
