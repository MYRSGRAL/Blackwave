#include "blackwave.h"
#include <stdbool.h>

#define ROW_BYTES (BLACKWAVE_WIDTH / 8)

static uint8_t pixels[BLACKWAVE_HEIGHT * ROW_BYTES];

static void dot(unsigned x, unsigned y) {
    if(x < BLACKWAVE_WIDTH && y < BLACKWAVE_HEIGHT) {
        pixels[y * ROW_BYTES + x / 8] |= 1U << (x % 8);
    }
}

static void draw_wordmark(void) {
    // Верхние 13 строк принадлежат системной панели Flipper.
    static const uint8_t letters[][5] = {
        {30, 17, 30, 17, 30}, // B
        {16, 16, 16, 16, 31}, // L
        {14, 17, 31, 17, 17}, // A
        {15, 16, 16, 16, 15}, // C
        {17, 18, 28, 18, 17}, // K
        {17, 17, 21, 21, 10}, // W
        {14, 17, 31, 17, 17}, // A
        {17, 17, 17, 10, 4}, // V
        {31, 16, 30, 16, 31}, // E
    };
    for(unsigned i = 0; i < sizeof(letters) / sizeof(letters[0]); ++i) {
        for(unsigned y = 0; y < 5; ++y) {
            for(unsigned x = 0; x < 5; ++x) {
                if(letters[i][y] & (16U >> x)) dot(34 + i * 7 + x, 14 + y);
            }
        }
    }
    for(unsigned x = 8; x < 29; ++x) {
        dot(x, 16);
        dot(127 - x, 16);
    }
}

static void draw_digit(unsigned left, uint8_t digit) {
    static const uint8_t digits[10][11] = {
        {0x3c, 0x7e, 0xe7, 0xc3, 0xc3, 0xc3, 0xc3, 0xc3, 0xe7, 0x7e, 0x3c},
        {0x0c, 0x1c, 0x3c, 0x7c, 0x4c, 0x0c, 0x0c, 0x0c, 0x0c, 0x7e, 0x7e},
        {0x7e, 0xff, 0xc3, 0x03, 0x07, 0x1e, 0x78, 0xe0, 0xc0, 0xff, 0xff},
        {0xfe, 0xff, 0x03, 0x03, 0x07, 0x3e, 0x07, 0x03, 0x03, 0xff, 0xfe},
        {0x06, 0x0e, 0x1e, 0x36, 0x66, 0xc6, 0xff, 0xff, 0x06, 0x06, 0x06},
        {0xff, 0xff, 0xc0, 0xc0, 0xfe, 0xff, 0x03, 0x03, 0x03, 0xff, 0xfe},
        {0x3e, 0x7e, 0xe0, 0xc0, 0xfe, 0xff, 0xc3, 0xc3, 0xc3, 0x7e, 0x3c},
        {0xff, 0xff, 0x03, 0x06, 0x0e, 0x1c, 0x18, 0x38, 0x30, 0x30, 0x30},
        {0x7e, 0xff, 0xc3, 0xc3, 0x66, 0x3c, 0x66, 0xc3, 0xc3, 0xff, 0x7e},
        {0x3c, 0x7e, 0xc3, 0xc3, 0xc3, 0xff, 0x7f, 0x03, 0x07, 0x7e, 0x7c},
    };
    for(unsigned y = 0; y < 22; ++y) {
        for(unsigned x = 0; x < 16; ++x) {
            if(digits[digit][y / 2] & (0x80U >> (x / 2))) dot(left + x, 22 + y);
        }
    }
}

// Две бегущие волны с разной скоростью. Целочисленная фаза замыкается каждые 8 с.
static int wave(uint32_t phase) {
    static const int8_t quarter[] = {0, 2, 3, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 15, 16, 16, 16};
    unsigned x = phase % 32;
    int value = quarter[x <= 16 ? x : 32 - x];
    return phase & 32 ? -value : value;
}

static void box(unsigned x, unsigned y, unsigned width, unsigned height, bool ink) {
    for(unsigned row = y; row < y + height && row < BLACKWAVE_HEIGHT; ++row) {
        for(unsigned col = x; col < x + width && col < BLACKWAVE_WIDTH; ++col) {
            uint8_t* byte = &pixels[row * ROW_BYTES + col / 8];
            uint8_t mask = 1U << (col % 8);
            if(ink) {
                *byte |= mask;
            } else {
                *byte &= ~mask;
            }
        }
    }
}

static void draw_beacon(uint32_t frame, uint8_t charge) {
    for(unsigned x = 0; x < 20; ++x) {
        unsigned top = 43 + x / 4 + (x > 14 ? x - 14 : 0);
        box(x, top, 1, 58 - top, true);
    }

    box(6, 32, 7, 14, true);
    box(5, 40, 9, 6, true);
    box(4, 32, 11, 2, true);
    box(6, 28, 7, 4, true);
    box(5, 27, 9, 1, true);
    box(7, 26, 5, 1, true);
    box(9, 24, 1, 2, true);
    box(7, 35, 5, 2, false);
    box(6, 40, 7, 2, false);
    box(9, 43, 2, 3, false);

    // Двойная вспышка каждые четыре секунды, при низком заряде огонь гаснет.
    unsigned phase = frame % (4 * BLACKWAVE_FPS);
    if(charge >= 15 && (phase < 3 || phase == 5 || phase == 6)) {
        box(7, 29, 5, 2, false);
        for(unsigned i = 0; i < 7; ++i) {
            unsigned spread = 1 + i / 3;
            dot(14 + i, 29 - spread);
            dot(14 + i, 30 + spread);
        }
    }
}

static void draw_buoy(uint32_t frame, uint8_t charge) {
    int drift = wave(frame * 2);
    unsigned x = 114 + (drift + (drift < 0 ? -4 : 4)) / 8;
    // Считываем уже нарисованный гребень, включая перекрытие двух волн.
    unsigned water = 44;
    while(water < BLACKWAVE_HEIGHT && !(pixels[water * ROW_BYTES + x / 8] & (1U << (x % 8)))) {
        ++water;
    }
    unsigned top = water - 4 - (charge + 5) / 10;
    static const struct {
        int8_t left;
        uint8_t offset;
        uint8_t width;
        uint8_t height;
        bool ink;
    } parts[] = {
        {-1, 0, 3, 2, true},
        {0, 2, 1, 4, true},
        {-3, 5, 7, 4, true},
        {-5, 8, 11, 6, true},
        {-4, 10, 9, 2, false},
        {-6, 13, 13, 2, true},
    };
    for(unsigned i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i) {
        unsigned y = top + parts[i].offset;
        if(y > water) break;
        unsigned height = parts[i].height;
        if(height > water + 1 - y) height = water + 1 - y;
        box(x + parts[i].left, y, parts[i].width, height, parts[i].ink);
    }
}

static void draw_waves(uint32_t frame) {
    for(unsigned x = 0; x < BLACKWAVE_WIDTH; ++x) {
        int swell = wave(x - frame);
        int ripple = wave(2 * x + frame);
        unsigned far = 50 + (swell * 3 + ripple) / 16;
        unsigned near = 55 + (wave(x + frame + 12) * 3 + ripple) / 16;
        for(unsigned y = far; y + 1 < near; ++y) {
            if(y == far || (x + y) % 2 == 0) dot(x, y);
        }
        for(unsigned y = near; y < BLACKWAVE_HEIGHT; ++y) {
            if(y != near + 2 || swell < -8) dot(x, y);
        }
    }
}

const uint8_t* blackwave_render(uint8_t hour, uint8_t minute, uint32_t frame, uint8_t charge) {
    for(unsigned i = 0; i < sizeof(pixels); ++i) {
        pixels[i] = 0;
    }
    hour %= 24;
    minute %= 60;
    draw_wordmark();
    draw_digit(23, hour / 10);
    draw_digit(42, hour % 10);
    draw_digit(70, minute / 10);
    draw_digit(89, minute % 10);
    for(unsigned x = 62; x < 66; ++x) {
        for(unsigned y = 27; y < 31; ++y) {
            dot(x, y);
            dot(x, y + 8);
        }
    }
    draw_waves(frame);
    if(charge > 100) charge = 100;
    draw_beacon(frame, charge);
    draw_buoy(frame, charge);
    return pixels;
}
