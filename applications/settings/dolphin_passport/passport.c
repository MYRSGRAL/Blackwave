#include <furi.h>
#include <furi_hal_version.h>

#include <gui/elements.h>
#include <gui/gui.h>
#include <dolphin/dolphin.h>
#include <dolphin/helpers/dolphin_state.h>

#include <stdio.h>

enum {
    PassportMargin = 5,
    PassportProfileX = 41,
    PassportMaxLevel = 3,
};

static void input_callback(InputEvent* input, void* ctx) {
    FuriSemaphore* semaphore = ctx;

    if((input->type == InputTypeShort) && (input->key == InputKeyBack)) {
        furi_semaphore_release(semaphore);
    }
}

static void passport_draw_lighthouse(Canvas* canvas) {
    canvas_draw_box(canvas, 17, 15, 2, 2);
    canvas_draw_box(canvas, 14, 17, 8, 2);
    canvas_draw_box(canvas, 12, 19, 12, 2);
    canvas_draw_frame(canvas, 13, 21, 10, 6);
    canvas_draw_box(canvas, 11, 27, 14, 2);
    canvas_draw_box(canvas, 13, 29, 10, 10);
    canvas_draw_box(canvas, 10, 39, 16, 3);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 17, 34, 2, 5);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_line(canvas, 10, 23, 6, 21);
    canvas_draw_line(canvas, 10, 25, 6, 27);
    canvas_draw_line(canvas, 25, 23, 29, 21);
    canvas_draw_line(canvas, 25, 25, 29, 27);
    canvas_draw_line(canvas, 5, 44, 11, 44);
    canvas_draw_line(canvas, 12, 43, 23, 43);
    canvas_draw_line(canvas, 24, 44, 31, 44);
}

static void passport_draw_progress(Canvas* canvas, const DolphinStats* stats) {
    const uint32_t earned = dolphin_state_xp_above_last_levelup(stats->icounter);
    const uint32_t remaining = dolphin_state_xp_to_levelup(stats->icounter);
    const uint64_t total = (uint64_t)earned + remaining;
    const bool max_level = stats->level >= PassportMaxLevel;
    const unsigned percent = max_level ? 100 : (total ? 100ULL * earned / total : 0);
    const size_t width = canvas_width(canvas) - 2 * PassportMargin;
    const size_t fill = (width - 2) * percent / 100;
    char value[8];
    snprintf(value, sizeof(value), "%u%%", percent);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, PassportMargin, 53, "XP");
    canvas_draw_str_aligned(
        canvas,
        canvas_width(canvas) - PassportMargin,
        53,
        AlignRight,
        AlignBottom,
        max_level ? "MAX" : value);
    canvas_draw_frame(canvas, PassportMargin, 55, width, 6);
    if(fill) canvas_draw_box(canvas, PassportMargin + 1, 56, fill, 4);
}

static void render_callback(Canvas* canvas, void* ctx) {
    const DolphinStats* stats = ctx;
    const int32_t center = canvas_width(canvas) / 2;
    const int32_t right = canvas_width(canvas) - PassportMargin;
    const char* const heading = "BLACKWAVE";
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    const int32_t gap = (canvas_string_width(canvas, heading) + 1) / 2 + 5;
    canvas_draw_str_aligned(canvas, center, 7, AlignCenter, AlignCenter, heading);
    canvas_draw_line(canvas, PassportMargin, 7, center - gap, 7);
    canvas_draw_line(canvas, center + gap, 7, right - 1, 7);
    passport_draw_lighthouse(canvas);

    const char* name = furi_hal_version_get_name_ptr();
    if(!name || !*name) name = "Flipper Zero";
    const size_t name_width = right - PassportProfileX;
    if(canvas_string_width(canvas, name) <= name_width) {
        canvas_draw_str(canvas, PassportProfileX, 27, name);
    } else {
        FuriString* fitted = furi_string_alloc_set_str(name);
        elements_string_fit_width(canvas, fitted, name_width);
        canvas_draw_str(canvas, PassportProfileX, 27, furi_string_get_cstr(fitted));
        furi_string_free(fitted);
    }

    const char* mood = stats->butthurt <= 4 ? "Happy" : (stats->butthurt <= 9 ? "OK" : "Angry");
    char state[24];
    snprintf(state, sizeof(state), "Level %u / %s", (unsigned)stats->level, mood);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, PassportProfileX, 39, state);
    passport_draw_progress(canvas, stats);
}

int32_t passport_app(void* p) {
    UNUSED(p);
    FuriSemaphore* semaphore = furi_semaphore_alloc(1, 0);
    ViewPort* view_port = view_port_alloc();

    Dolphin* dolphin = furi_record_open(RECORD_DOLPHIN);
    DolphinStats stats = dolphin_stats(dolphin);
    furi_record_close(RECORD_DOLPHIN);
    view_port_draw_callback_set(view_port, render_callback, &stats);
    view_port_input_callback_set(view_port, input_callback, semaphore);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);
    view_port_update(view_port);

    furi_check(furi_semaphore_acquire(semaphore, FuriWaitForever) == FuriStatusOk);

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);
    furi_semaphore_free(semaphore);

    return 0;
}
