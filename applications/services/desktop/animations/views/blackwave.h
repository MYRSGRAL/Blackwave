#pragma once

#include <stdint.h>

#define BLACKWAVE_FPS    8
#define BLACKWAVE_WIDTH  128
#define BLACKWAVE_HEIGHT 64

/** Монохромный XBM. Буфер действителен до следующего кадра, вызов только из GUI. */
const uint8_t* blackwave_render(uint8_t hour, uint8_t minute, uint32_t frame, uint8_t charge);
