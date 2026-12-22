#pragma once

#include <gui/canvas.h>

// Подпись заменяет логотип между системной панелью и часами, строки 13–21.
static inline void desktop_status_draw(Canvas* canvas, const char* text, int32_t inset) {
    const int32_t width = canvas_width(canvas);
    const int32_t center = width / 2;
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 13, width, 9);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, center, 20, AlignCenter, AlignBottom, text);
    const int32_t end = center - (int32_t)canvas_string_width(canvas, text) / 2 - 6;
    if(end > inset) {
        canvas_draw_line(canvas, inset, 17, end, 17);
        canvas_draw_line(canvas, width - 1 - end, 17, width - 1 - inset, 17);
    }
}
