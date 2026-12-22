#include <toolbox/version.h>
#include <furi.h>
#include <furi_hal.h>
#include <gui/canvas_i.h>
#include <stdio.h>
#include <string.h>

#include "../desktop_i.h"
#include "../helpers/desktop_version.h"
#include "desktop_view_debug.h"

enum {
    DesktopDebugMargin = 4,
    DesktopDebugValueSize = 64,
};

void desktop_debug_set_callback(
    DesktopDebugView* debug_view,
    DesktopDebugViewCallback callback,
    void* context) {
    furi_assert(debug_view);
    furi_assert(callback);
    debug_view->callback = callback;
    debug_view->context = context;
}

static void desktop_debug_draw_heading(Canvas* canvas) {
    const int32_t center = canvas_width(canvas) / 2;
    const int32_t y = STATUS_BAR_Y_SHIFT + 4;
    const bool debug = furi_hal_rtc_is_flag_set(FuriHalRtcFlagDebug);
    const char* title = debug ? "BLACKWAVE DBG" : "BLACKWAVE";
    canvas_set_font(canvas, FontPrimary);
    const int32_t gap = (canvas_string_width(canvas, title) + 1) / 2 + 5;
    const int32_t right = canvas_width(canvas) - 1 - DesktopDebugMargin;

    canvas_draw_str_aligned(canvas, center, y, AlignCenter, AlignCenter, title);
    canvas_draw_line(canvas, DesktopDebugMargin, y, center - gap, y);
    canvas_draw_line(canvas, center + gap, y, right, y);
}

static void
    desktop_debug_draw_row(Canvas* canvas, uint8_t y, const char* label, const char* value) {
    const int32_t right = canvas_width(canvas) - DesktopDebugMargin;
    const size_t width = right - DesktopDebugMargin - canvas_string_width(canvas, label) - 5;
    canvas_draw_str(canvas, DesktopDebugMargin, y, label);
    if(canvas_string_width(canvas, value) <= width) {
        canvas_draw_str_aligned(canvas, right, y, AlignRight, AlignBottom, value);
        return;
    }

    char fitted[DesktopDebugValueSize];
    size_t end = strnlen(value, sizeof(fitted) - sizeof("..."));
    // Сохраняем границу символа UTF-8 при сокращении имени.
    while(end && ((uint8_t)value[end] & 0xC0) == 0x80)
        end--;
    memcpy(fitted, value, end);
    do {
        memcpy(fitted + end, "...", sizeof("..."));
        if(!end || canvas_string_width(canvas, fitted) <= width) break;
        do {
            end--;
        } while(end && ((uint8_t)fitted[end] & 0xC0) == 0x80);
    } while(true);
    canvas_draw_str_aligned(canvas, right, y, AlignRight, AlignBottom, fitted);
}

static void desktop_debug_render(Canvas* canvas, void* model) {
    UNUSED(model);
    canvas_clear(canvas);
    canvas->compact_status_bar = true;
    canvas_set_color(canvas, ColorBlack);
    desktop_debug_draw_heading(canvas);
    canvas_set_font(canvas, FontSecondary);

    const char* name = furi_hal_version_get_name_ptr();
    desktop_debug_draw_row(canvas, 33, "Device", name && *name ? name : "Flipper Zero");

    char buffer[DesktopDebugValueSize];
    const uint32_t uptime = furi_get_tick() / furi_kernel_get_tick_frequency();
    snprintf(
        buffer,
        sizeof(buffer),
        "%lu:%02lu:%02lu",
        (unsigned long)(uptime / 3600),
        (unsigned long)(uptime / 60 % 60),
        (unsigned long)(uptime % 60));
    desktop_debug_draw_row(canvas, 46, "Uptime", buffer);

    const Version* ver = furi_hal_version_get_firmware_version();
    const char* version = ver && !version_get_dirty_flag(ver) ? version_get_version(ver) : NULL;
    desktop_debug_draw_row(canvas, 59, "Version", desktop_version_label(version));
}

View* desktop_debug_get_view(DesktopDebugView* debug_view) {
    furi_assert(debug_view);
    return debug_view->view;
}

static bool desktop_debug_input(InputEvent* event, void* context) {
    furi_assert(event);
    furi_assert(context);

    DesktopDebugView* debug_view = context;

    if(event->key == InputKeyBack && event->type == InputTypeShort) {
        debug_view->callback(DesktopDebugEventExit, debug_view->context);
    }
    if(event->key == InputKeyOk && event->type == InputTypeLong) {
        debug_view->callback(DesktopDebugEventToggleDebugMode, debug_view->context);
    }

    return true;
}

static void desktop_debug_enter(void* context) {
    DesktopDebugView* debug_view = context;
    furi_timer_start(debug_view->timer, furi_ms_to_ticks(1000));
}

static void desktop_debug_exit(void* context) {
    DesktopDebugView* debug_view = context;
    furi_timer_stop(debug_view->timer);
}

static void desktop_debug_timer(void* context) {
    DesktopDebugView* debug_view = context;
    view_commit_model(debug_view->view, true);
}

DesktopDebugView* desktop_debug_alloc(void) {
    DesktopDebugView* debug_view = malloc(sizeof(DesktopDebugView));
    debug_view->view = view_alloc();
    debug_view->timer = furi_timer_alloc(desktop_debug_timer, FuriTimerTypePeriodic, debug_view);
    view_set_context(debug_view->view, debug_view);
    view_set_draw_callback(debug_view->view, desktop_debug_render);
    view_set_input_callback(debug_view->view, desktop_debug_input);
    view_set_enter_callback(debug_view->view, desktop_debug_enter);
    view_set_exit_callback(debug_view->view, desktop_debug_exit);

    return debug_view;
}

void desktop_debug_free(DesktopDebugView* debug_view) {
    furi_assert(debug_view);

    furi_timer_free(debug_view->timer);
    view_free(debug_view->view);
    free(debug_view);
}
