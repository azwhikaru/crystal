// insired by
// https://github.com/esphome/esphome/blob/ac0d921413c3884752193fe568fa82853f0f99e9/esphome/components/ultrasonic/ultrasonic_sensor.cpp
// Ported and modified by @xMasterX

#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_power.h>
#include <gui/gui.h>
#include <input/input.h>
#include <stdlib.h>
#include <gui/elements.h>
#include <locale/locale_strings.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <expansion/expansion.h>

typedef enum {
    MeasurementIdle,
    MeasurementActive,
    MeasurementReady,
    MeasurementTimedOut,
} MeasurementStatus;

typedef struct {
    FuriMutex* mutex;
    NotificationApp* notification;
    FuriString* line;
    bool have_5v;
    bool enabled_otg;
    MeasurementStatus measurement;
    uint32_t echo; // microseconds
    float distance; // meters
} PluginState;

const NotificationSequence sequence_done = {
    &message_display_backlight_on,
    &message_green_255,
    &message_note_c5,
    &message_delay_50,
    &message_sound_off,
    NULL,
};

static void render_callback(Canvas* canvas, void* ctx) {
    PluginState* state = ctx;
    furi_mutex_acquire(state->mutex, FuriWaitForever);

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 4, AlignCenter, AlignTop, L10N(Title));
    canvas_set_font(canvas, FontSecondary);

    if(!state->have_5v) {
        elements_multiline_text_aligned(
            canvas, 64, 30, AlignCenter, AlignTop, L10N(PowerRequired));
    } else {
        switch(state->measurement) {
        case MeasurementIdle:
            canvas_draw_str_aligned(canvas, 64, 24, AlignCenter, AlignTop, L10N(TriggerPin));
            canvas_draw_str_aligned(canvas, 64, 37, AlignCenter, AlignTop, L10N(EchoPin));
            break;
        case MeasurementActive:
            canvas_draw_str_aligned(canvas, 64, 35, AlignCenter, AlignTop, L10N(Measuring));
            break;
        case MeasurementReady:
            furi_string_printf(state->line, L10N(Echo), (unsigned long)state->echo);
            elements_scrollable_text_line_centered(
                canvas, 64, 36, 124, state->line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
            furi_string_printf(state->line, L10N(Distance), (double)state->distance);
            elements_scrollable_text_line_centered(
                canvas, 64, 49, 124, state->line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
            break;
        case MeasurementTimedOut:
            canvas_draw_str_aligned(canvas, 64, 34, AlignCenter, AlignTop, L10N(NoEcho));
            break;
        }

        if(state->measurement != MeasurementActive) elements_button_center(canvas, L10N(Measure));
    }

    furi_mutex_release(state->mutex);
}

static void input_callback(InputEvent* input_event, void* ctx) {
    FuriMessageQueue* event_queue = ctx;
    furi_message_queue_put(event_queue, input_event, FuriWaitForever);
}

static bool hc_sr04_has_power(void) {
    return furi_hal_power_is_otg_enabled() || furi_hal_power_is_charging();
}

static void hc_sr04_state_init(PluginState* state) {
    state->measurement = MeasurementIdle;
    state->enabled_otg = false;

    furi_hal_power_suppress_charge_enter();
    if(!hc_sr04_has_power()) {
        furi_hal_power_enable_otg();
        state->enabled_otg = furi_hal_power_is_otg_enabled();
    }
    state->have_5v = hc_sr04_has_power();
}

float hc_sr04_us_to_m(uint32_t us) {
    //speed of sound for 20°C, 50% relative humidity
    //331.3 + 20 * 0.606 + 50 * 0.0124 = 0.034404
    const float speed_sound_m_per_s = 344.04f;
    const float time_s = us / 1e6f;
    const float total_dist = time_s * speed_sound_m_per_s;
    return total_dist / 2.0f;
}

static void hc_sr04_measure(PluginState* plugin_state, ViewPort* view_port) {
    const bool have_power = hc_sr04_has_power();
    furi_mutex_acquire(plugin_state->mutex, FuriWaitForever);
    plugin_state->have_5v = have_power;
    plugin_state->measurement = have_power ? MeasurementActive : MeasurementIdle;
    furi_mutex_release(plugin_state->mutex);
    view_port_update(view_port);
    if(!have_power) return;

    notification_message(plugin_state->notification, &sequence_blink_start_yellow);

    const uint32_t timeout_ms = 2000;
    // Pin 13 / TX -> Trig
    furi_hal_gpio_write(&gpio_usart_tx, false);
    furi_hal_gpio_init(&gpio_usart_tx, GpioModeOutputPushPull, GpioPullNo, GpioSpeedVeryHigh);

    // Pin 14 / RX -> Echo
    furi_hal_gpio_write(&gpio_usart_rx, false);
    furi_hal_gpio_init(&gpio_usart_rx, GpioModeInput, GpioPullNo, GpioSpeedVeryHigh);

    //FURI_CRITICAL_ENTER();
    // 10 ms pulse on TX
    furi_hal_gpio_write(&gpio_usart_tx, true);
    furi_delay_ms(10);
    furi_hal_gpio_write(&gpio_usart_tx, false);

    const uint32_t start = furi_get_tick();

    while(furi_get_tick() - start < timeout_ms && furi_hal_gpio_read(&gpio_usart_rx))
        ;
    while(furi_get_tick() - start < timeout_ms && !furi_hal_gpio_read(&gpio_usart_rx))
        ;

    const uint32_t pulse_start = DWT->CYCCNT;

    while(furi_get_tick() - start < timeout_ms && furi_hal_gpio_read(&gpio_usart_rx))
        ;
    const uint32_t pulse_end = DWT->CYCCNT;

    const bool timed_out = furi_get_tick() - start >= timeout_ms;
    const uint32_t echo = (pulse_end - pulse_start) / furi_hal_cortex_instructions_per_microsecond();

    furi_mutex_acquire(plugin_state->mutex, FuriWaitForever);
    plugin_state->measurement = timed_out ? MeasurementTimedOut : MeasurementReady;
    if(!timed_out) {
        plugin_state->echo = echo;
        plugin_state->distance = hc_sr04_us_to_m(echo);
    }
    furi_mutex_release(plugin_state->mutex);

    notification_message(plugin_state->notification, &sequence_blink_stop);
    if(!timed_out) notification_message(plugin_state->notification, &sequence_done);
}

int32_t hc_sr04_app() {
    // Disable expansion protocol to avoid interference with UART Handle
    Expansion* expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(expansion);

    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));

    PluginState* plugin_state = malloc(sizeof(PluginState));

    hc_sr04_state_init(plugin_state);

    FuriHalSerialHandle* serial_handle = furi_hal_serial_control_acquire(FuriHalSerialIdUsart);

    plugin_state->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!plugin_state->mutex) {
        FURI_LOG_E("hc_sr04", "cannot create mutex\r\n");
        if(plugin_state->enabled_otg && furi_hal_power_is_otg_enabled()) {
            furi_hal_power_disable_otg();
        }
        furi_hal_serial_control_release(serial_handle);
        furi_hal_power_suppress_charge_exit();
        furi_message_queue_free(event_queue);
        free(plugin_state);
        // Return previous state of expansion
        expansion_enable(expansion);
        furi_record_close(RECORD_EXPANSION);
        return 255;
    }

    plugin_state->notification = furi_record_open(RECORD_NOTIFICATION);
    plugin_state->line = furi_string_alloc();

    // Set system callbacks
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, render_callback, plugin_state);
    view_port_input_callback_set(view_port, input_callback, event_queue);

    // Open GUI and register view_port
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    InputEvent input;
    while(furi_message_queue_get(event_queue, &input, FuriWaitForever) == FuriStatusOk) {
        if(input.type != InputTypePress) continue;
        if(input.key == InputKeyBack) break;
        if(input.key == InputKeyOk) {
            hc_sr04_measure(plugin_state, view_port);
            view_port_update(view_port);
        }
    }

    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    view_port_free(view_port);
    furi_message_queue_free(event_queue);
    furi_mutex_free(plugin_state->mutex);
    furi_string_free(plugin_state->line);
    free(plugin_state);

    // Return previous state of expansion
    expansion_enable(expansion);
    furi_record_close(RECORD_EXPANSION);

    return 0;
}
