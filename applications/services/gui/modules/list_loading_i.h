#pragma once

#include <gui/canvas.h>

enum {
    LoadingWaveWidth = 21,
    LoadingWaveHeight = 5
};

static inline void loading_wave_draw(Canvas* canvas, int32_t x, int32_t y, uint32_t frame) {
    static const uint8_t wave[] = {2, 1, 0, 0, 1, 2, 3, 4, 4, 3};
    for(unsigned i = 0; i < LoadingWaveWidth; ++i) {
        canvas_draw_dot(canvas, x + i, y + wave[(i + frame) % sizeof(wave)]);
    }
}

static inline void list_loading_draw(Canvas* canvas, uint8_t top) {
    const size_t width = canvas_width(canvas);
    const size_t height = canvas_height(canvas);
    const char* label = "Loading";

    if(width < LoadingWaveWidth || height <= top || height - top < LoadingWaveHeight) return;

    const size_t center = width / 2;
    const size_t wave_x = (width - LoadingWaveWidth) / 2;
    const size_t label_height = canvas_current_font_height(canvas);
    const bool show_label = height - top >= label_height + 8 &&
                            canvas_string_width(canvas, label) <= width;
    const size_t block_height = show_label ? label_height + 8 : LoadingWaveHeight;
    const size_t wave_y = top + (height - top - block_height) / 2;

    canvas_set_color(canvas, ColorBlack);
    loading_wave_draw(canvas, wave_x, wave_y, 0);
    if(show_label) {
        canvas_draw_str_aligned(canvas, center, wave_y + 8, AlignCenter, AlignTop, label);
    }
}
