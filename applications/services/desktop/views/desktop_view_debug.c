#include <toolbox/version.h>
#include <furi.h>
#include <furi_hal.h>
#include <gui/canvas_i.h>
#include <stdio.h>
#include <string.h>

#include "../desktop_i.h"
#include "desktop_view_debug.h"

enum {
    DesktopDebugMargin = 4,
    DesktopDebugValueSize = 64,
};

typedef struct {
    bool details;
} DesktopDebugModel;

void desktop_debug_set_callback(
    DesktopDebugView* debug_view,
    DesktopDebugViewCallback callback,
    void* context) {
    furi_assert(debug_view);
    furi_assert(callback);
    debug_view->callback = callback;
    debug_view->context = context;
}

static void desktop_debug_draw_heading(Canvas* canvas, bool details) {
    const int32_t center = canvas_width(canvas) / 2;
    const int32_t y = STATUS_BAR_Y_SHIFT + 4;
    const char* title = details ? "DETAILS" : "BLACKWAVE";
    canvas_set_font(canvas, FontPrimary);
    const int32_t gap = (canvas_string_width(canvas, title) + 1) / 2 + 5;
    const int32_t right = canvas_width(canvas) - 1 - DesktopDebugMargin;

    canvas_draw_str_aligned(canvas, center, y, AlignCenter, AlignCenter, title);
    canvas_draw_line(canvas, DesktopDebugMargin, y, center - gap, y);
    canvas_draw_line(canvas, center + gap, y, right, y);
    const int32_t tip = details ? DesktopDebugMargin : right;
    const int32_t tail = tip + (details ? 3 : -3);
    canvas_draw_line(canvas, tip, y, tail, y - 3);
    canvas_draw_line(canvas, tip, y, tail, y + 3);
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
    // Сохраняем границу символа UTF-8 при сокращении имени или названия ветки.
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

static void desktop_debug_draw_overview(Canvas* canvas, const Version* ver) {
    char buffer[DesktopDebugValueSize];
    const char* name = furi_hal_version_get_name_ptr();
    const uint32_t uptime = furi_get_tick() / furi_kernel_get_tick_frequency();
    canvas_set_font(canvas, FontSecondary);
    desktop_debug_draw_row(canvas, 31, "Device", name && *name ? name : "Flipper Zero");
    snprintf(
        buffer,
        sizeof(buffer),
        "%lu:%02lu:%02lu",
        (unsigned long)(uptime / 3600),
        (unsigned long)(uptime / 60 % 60),
        (unsigned long)(uptime % 60));
    desktop_debug_draw_row(canvas, 41, "Uptime", buffer);
    const char* version = ver ? version_get_version(ver) : "-";
    const char prefix[] = "blackwave-";
    if(strncmp(version, prefix, sizeof(prefix) - 1) == 0) version += sizeof(prefix) - 1;
    desktop_debug_draw_row(canvas, 51, "Build", version);
    desktop_debug_draw_row(canvas, 61, "Date", ver ? version_get_builddate(ver) : "-");
}

static void desktop_debug_draw_details(Canvas* canvas, const Version* ver) {
    char buffer[DesktopDebugValueSize];
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(
        buffer,
        sizeof(buffer),
        "%u.F%uB%uC%u %s",
        furi_hal_version_get_hw_version(),
        furi_hal_version_get_hw_target(),
        furi_hal_version_get_hw_body(),
        furi_hal_version_get_hw_connect(),
        furi_hal_version_get_hw_region_name_otp());
    desktop_debug_draw_row(canvas, 29, "HW", buffer);
    if(ver) {
        snprintf(
            buffer,
            sizeof(buffer),
            "%s%s",
            version_get_githash(ver),
            version_get_dirty_flag(ver) ? " *" : "");
    }
    desktop_debug_draw_row(canvas, 37, "Git", ver ? buffer : "-");
    desktop_debug_draw_row(canvas, 45, "Ref", ver ? version_get_gitbranch(ver) : "-");

    const BleGlueC2Info* c2_ver = NULL;
#ifdef SRV_BT
    c2_ver = ble_glue_get_c2_info();
#endif
    uint16_t api_major, api_minor;
    furi_hal_info_get_api_version(&api_major, &api_minor);
    snprintf(
        buffer,
        sizeof(buffer),
        "%u.%u / %s",
        api_major,
        api_minor,
        c2_ver ? c2_ver->StackTypeString : "-");
    desktop_debug_draw_row(canvas, 53, "API", buffer);
    desktop_debug_draw_row(
        canvas, 61, "DBG", furi_hal_rtc_is_flag_set(FuriHalRtcFlagDebug) ? "ON" : "OFF");
}

static void desktop_debug_render(Canvas* canvas, void* model) {
    const DesktopDebugModel* state = model;
    const Version* ver = furi_hal_version_get_firmware_version();
    canvas_clear(canvas);
    canvas->compact_status_bar = true;
    canvas_set_color(canvas, ColorBlack);
    desktop_debug_draw_heading(canvas, state->details);
    if(state->details) {
        desktop_debug_draw_details(canvas, ver);
    } else {
        desktop_debug_draw_overview(canvas, ver);
    }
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
    if(event->type == InputTypeShort &&
       (event->key == InputKeyLeft || event->key == InputKeyRight)) {
        const bool details = event->key == InputKeyRight;
        DesktopDebugModel* model = view_get_model(debug_view->view);
        const bool changed = model->details != details;
        model->details = details;
        view_commit_model(debug_view->view, changed);
    }

    return true;
}

static void desktop_debug_enter(void* context) {
    DesktopDebugView* debug_view = context;
    DesktopDebugModel* model = view_get_model(debug_view->view);
    model->details = false;
    view_commit_model(debug_view->view, false);
    furi_timer_start(debug_view->timer, furi_ms_to_ticks(1000));
}

static void desktop_debug_exit(void* context) {
    DesktopDebugView* debug_view = context;
    furi_timer_stop(debug_view->timer);
}
static void desktop_debug_timer(void* context) {
    DesktopDebugView* debug_view = context;
    view_get_model(debug_view->view);
    view_commit_model(debug_view->view, true);
}

DesktopDebugView* desktop_debug_alloc(void) {
    DesktopDebugView* debug_view = malloc(sizeof(DesktopDebugView));
    debug_view->view = view_alloc();
    debug_view->timer = furi_timer_alloc(desktop_debug_timer, FuriTimerTypePeriodic, debug_view);
    view_set_context(debug_view->view, debug_view);
    view_allocate_model(debug_view->view, ViewModelTypeLocking, sizeof(DesktopDebugModel));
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
