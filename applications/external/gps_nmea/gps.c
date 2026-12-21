#include "gps_uart.h"
#include "constants.h"

#include <furi.h>
#include <furi_hal_power.h>
#include <gui/gui.h>
#include <gui/elements.h>
#include <locale/locale_strings.h>
#include <string.h>
#include <expansion/expansion.h>

typedef enum {
    EventTypeTick,
    EventTypeKey,
} EventType;

typedef struct {
    EventType type;
    InputEvent input;
} PluginEvent;

typedef struct {
    GpsUart* uart;
    FuriString* text;
} GpsView;

static const char* gps_speed_unit(SpeedUnit unit) {
    switch(unit) {
    case KPH:
        return "km/h";
    case MPH:
        return "mi/h";
    default:
        return "kn";
    }
}

static void gps_draw_column(
    Canvas* canvas, uint8_t center, uint8_t baseline, uint8_t width, FuriString* text) {
    elements_scrollable_text_line_centered(
        canvas, center, baseline, width, text, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
}

static void gps_draw_label(
    Canvas* canvas,
    uint8_t center,
    uint8_t baseline,
    uint8_t width,
    FuriString* scratch,
    LocaleResource label) {
    furi_string_set(scratch, locale_resource_text(label));
    gps_draw_column(canvas, center, baseline, width, scratch);
}

static void gps_draw_dashboard(
    Canvas* canvas, FuriString* text, const GpsStatus* status, SpeedUnit speed_units) {
    // Give the signed longitude and the UTC time the wider columns.
    gps_draw_label(canvas, 31, 11, 60, text, L10N_REF(Latitude));
    gps_draw_label(canvas, 94, 11, 66, text, L10N_REF(Longitude));
    furi_string_printf(text, "%.6f", (double)status->latitude);
    gps_draw_column(canvas, 31, 23, 60, text);
    furi_string_printf(text, "%.6f", (double)status->longitude);
    gps_draw_column(canvas, 94, 23, 66, text);

    gps_draw_label(canvas, 19, 36, 36, text, L10N_REF(Course));
    gps_draw_label(canvas, 66, 36, 56, text, L10N_REF(Speed));
    gps_draw_label(canvas, 111, 36, 30, text, L10N_REF(Altitude));
    furi_string_printf(text, "%.1f", (double)status->course);
    gps_draw_column(canvas, 19, 48, 36, text);

    float speed = status->speed;
    if(speed_units == KPH) {
        speed *= KNOTS_TO_KPH;
    } else if(speed_units == MPH) {
        speed *= KNOTS_TO_MPH;
    }
    furi_string_printf(text, L10N(SpeedValue), (double)speed, gps_speed_unit(speed_units));
    gps_draw_column(canvas, 66, 48, 56, text);

    if(status->altitude_units) {
        furi_string_printf(
            text,
            L10N(AltitudeValue),
            (double)status->altitude,
            tolower((unsigned char)status->altitude_units));
    } else {
        furi_string_printf(text, "%.1f", (double)status->altitude);
    }
    gps_draw_column(canvas, 111, 48, 30, text);

    furi_string_printf(text, L10N(SatelliteCount), status->satellites_tracked);
    gps_draw_column(canvas, 26, 61, 50, text);
    furi_string_printf(
        text,
        L10N(UtcFixTime),
        status->time_hours,
        status->time_minutes,
        status->time_seconds);
    gps_draw_column(canvas, 90, 61, 72, text);
}

static void render_callback(Canvas* const canvas, void* context) {
    furi_assert(context);
    GpsView* view = context;
    GpsUart* uart = view->uart;

    furi_mutex_acquire(uart->mutex, FuriWaitForever);
    const ViewState state = uart->view_state;
    const GpsStatus status = uart->status;
    const SpeedUnit speed_units = uart->speed_units;
    const uint32_t baudrate = uart->baudrate;
    const bool backlight_on = uart->backlight_on;
    const bool deep_sleep_enabled = uart->deep_sleep_enabled;
    furi_mutex_release(uart->mutex);

    canvas_set_font(canvas, FontCompact);
    FuriString* text = view->text;
    switch(state) {
    case CHANGE_BAUDRATE:
        gps_draw_label(canvas, 64, 28, 120, text, L10N_REF(BaudRateTitle));
        furi_string_printf(text, L10N(BaudRateValue), (unsigned long)baudrate);
        gps_draw_column(canvas, 64, 44, 120, text);
        break;
    case CHANGE_BACKLIGHT:
        gps_draw_label(
            canvas,
            64,
            34,
            120,
            text,
            backlight_on ? L10N_REF(BacklightOn) : L10N_REF(BacklightOff));
        break;
    case CHANGE_DEEPSLEEP:
        gps_draw_label(
            canvas,
            64,
            34,
            120,
            text,
            deep_sleep_enabled ? L10N_REF(DeepSleepOn) : L10N_REF(DeepSleepOff));
        break;
    case CHANGE_SPEEDUNIT:
        gps_draw_label(canvas, 64, 28, 120, text, L10N_REF(SpeedUnitTitle));
        furi_string_set(text, gps_speed_unit(speed_units));
        gps_draw_column(canvas, 64, 44, 120, text);
        break;
    case NORMAL:
        gps_draw_dashboard(canvas, text, &status, speed_units);
        break;
    }
}

static void input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;

    PluginEvent event = {.type = EventTypeKey, .input = *input_event};
    furi_message_queue_put(event_queue, &event, FuriWaitForever);
}

int32_t gps_app(void* p) {
    UNUSED(p);

    // Disable expansion protocol to avoid interference with UART Handle
    Expansion* expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(expansion);

    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(PluginEvent));

    GpsUart* gps_uart = gps_uart_enable();

    gps_uart->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!gps_uart->mutex) {
        FURI_LOG_E("GPS", "cannot create mutex\r\n");
        free(gps_uart);
        // Return previous state of expansion
        expansion_enable(expansion);
        furi_record_close(RECORD_EXPANSION);
        return 255;
    }

    uint8_t attempts = 0;
    bool otg_was_enabled = furi_hal_power_is_otg_enabled();
    while(!furi_hal_power_is_otg_enabled() && attempts++ < 5) {
        furi_hal_power_enable_otg();
        furi_delay_ms(10);
    }
    furi_delay_ms(200);

    // set system callbacks
    GpsView view = {.uart = gps_uart, .text = furi_string_alloc()};
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, render_callback, &view);
    view_port_input_callback_set(view_port, input_callback, event_queue);

    // open GUI and register view_port
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    PluginEvent event;
    for(bool processing = true; processing;) {
        FuriStatus event_status = furi_message_queue_get(event_queue, &event, 100);

        furi_mutex_acquire(gps_uart->mutex, FuriWaitForever);

        if(event_status == FuriStatusOk) {
            // press events
            if(event.type == EventTypeKey) {
                if(event.input.type == InputTypeShort) {
                    switch(event.input.key) {
                    case InputKeyBack:
                        processing = false;
                        break;
                    case InputKeyOk:
                        if(!gps_uart->backlight_on) {
                            notification_message_block(
                                gps_uart->notifications, &sequence_display_backlight_enforce_on);
                            gps_uart->backlight_on = true;
                        } else {
                            notification_message_block(
                                gps_uart->notifications, &sequence_display_backlight_enforce_auto);
                            notification_message(
                                gps_uart->notifications, &sequence_display_backlight_off);
                            gps_uart->backlight_on = false;
                        }

                        gps_uart->view_state = CHANGE_BACKLIGHT;
                        furi_mutex_release(gps_uart->mutex);
                        view_port_update(view_port);
                        furi_delay_ms(1000);
                        gps_uart->view_state = NORMAL;
                        break;
                    default:
                        break;
                    }
                } else if(event.input.type == InputTypeLong) {
                    switch(event.input.key) {
                    case InputKeyUp:
                        gps_uart_deinit_thread(gps_uart);
                        const int baudrate_length =
                            sizeof(gps_baudrates) / sizeof(gps_baudrates[0]);
                        current_gps_baudrate++;
                        if(current_gps_baudrate >= baudrate_length) {
                            current_gps_baudrate = 0;
                        }
                        gps_uart->baudrate = gps_baudrates[current_gps_baudrate];

                        gps_uart_init_thread(gps_uart);
                        gps_uart->view_state = CHANGE_BAUDRATE;
                        furi_mutex_release(gps_uart->mutex);
                        view_port_update(view_port);
                        furi_delay_ms(1000);
                        gps_uart->view_state = NORMAL;
                        break;
                    case InputKeyRight:
                        gps_uart->speed_units++;
                        if(gps_uart->speed_units == INVALID) {
                            gps_uart->speed_units = KNOTS;
                        }

                        gps_uart->view_state = CHANGE_SPEEDUNIT;
                        furi_mutex_release(gps_uart->mutex);
                        view_port_update(view_port);
                        furi_delay_ms(1000);
                        gps_uart->view_state = NORMAL;
                        break;
                    case InputKeyDown:
                        gps_uart->view_state = CHANGE_DEEPSLEEP;
                        gps_uart->deep_sleep_enabled = !gps_uart->deep_sleep_enabled;

                        // tested on Telit SE868-A and SL871L-S
                        furi_hal_serial_tx(
                            gps_uart->serial_handle,
                            (uint8_t*)"$PMTK161,0*28\r\n",
                            strlen("$PMTK161,0*28\r\n"));

                        furi_mutex_release(gps_uart->mutex);
                        view_port_update(view_port);
                        furi_delay_ms(1000);
                        gps_uart->view_state = NORMAL;
                        break;
                    case InputKeyBack:
                        processing = false;
                        break;
                    default:
                        break;
                    }
                }
            }
        }
        if(gps_uart->view_state == NORMAL) {
            furi_mutex_release(gps_uart->mutex);
            view_port_update(view_port);
        }
    }

    notification_message_block(gps_uart->notifications, &sequence_display_backlight_enforce_auto);
    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(view_port);
    furi_string_free(view.text);
    furi_message_queue_free(event_queue);
    furi_mutex_free(gps_uart->mutex);
    gps_uart_disable(gps_uart);

    if(furi_hal_power_is_otg_enabled() && !otg_was_enabled) {
        furi_hal_power_disable_otg();
    }

    // Return previous state of expansion
    expansion_enable(expansion);
    furi_record_close(RECORD_EXPANSION);

    return 0;
}
