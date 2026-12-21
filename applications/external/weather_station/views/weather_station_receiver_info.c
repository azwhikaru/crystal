#include "weather_station_receiver.h"
#include "../weather_station_app_i.h"
#include "weather_station_icons.h"
#include "../protocols/ws_generic.h"
#include <input/input.h>
#include <gui/elements.h>
#include <float_tools.h>

struct WSReceiverInfo {
    View* view;
    FuriTimer* timer;
};

typedef struct {
    uint32_t curr_ts;
    FuriString* protocol_name;
    FuriString* text;
    WSBlockGeneric* generic;
} WSReceiverInfoModel;

void ws_view_receiver_info_update(WSReceiverInfo* ws_receiver_info, FlipperFormat* fff) {
    furi_assert(ws_receiver_info);
    furi_assert(fff);

    with_view_model(
        ws_receiver_info->view,
        WSReceiverInfoModel * model,
        {
            flipper_format_rewind(fff);
            flipper_format_read_string(fff, "Protocol", model->protocol_name);

            ws_block_generic_deserialize(model->generic, fff);

            model->curr_ts = furi_hal_rtc_get_timestamp();
        },
        true);
}

void ws_view_receiver_info_draw(Canvas* canvas, WSReceiverInfoModel* model) {
    FuriString* text = model->text;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontCompact);

    furi_string_printf(
        text,
        L10N(ProtocolBits),
        furi_string_get_cstr(model->protocol_name),
        model->generic->data_count_bit);
    elements_scrollable_text_line(canvas, 2, 11, 81, text, ELEMENTS_TEXT_SCROLL_AUTO, false);

    if(model->generic->channel != WS_NO_CHANNEL) {
        furi_string_printf(text, L10N(Channel), model->generic->channel);
        elements_scrollable_text_line(canvas, 85, 11, 41, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }

    if(model->generic->id != WS_NO_ID) {
        furi_string_printf(text, L10N(SensorSerial), model->generic->id);
        elements_scrollable_text_line(canvas, 2, 24, 57, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }

    if(model->generic->btn != WS_NO_BTN) {
        furi_string_printf(text, L10N(SensorButton), model->generic->btn);
        elements_scrollable_text_line(canvas, 61, 24, 23, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }

    if(model->generic->battery_low != WS_NO_BATT) {
        furi_string_set(text, model->generic->battery_low ? L10N(BatteryLow) : L10N(BatteryOk));
        elements_scrollable_text_line(canvas, 86, 24, 40, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }

    furi_string_printf(text, L10N(SensorData), model->generic->data);
    elements_scrollable_text_line(canvas, 2, 36, 124, text, ELEMENTS_TEXT_SCROLL_AUTO, false);

    elements_bold_rounded_frame(canvas, 1, 40, 126, 23);
    if(!float_is_equal(model->generic->temp, WS_NO_TEMPERATURE)) {
        canvas_draw_icon(canvas, 5, 43, &I_Therm_7x16);
        if(furi_hal_rtc_get_locale_units() == FuriHalRtcLocaleUnitsMetric) {
            furi_string_printf(text, "%.1f °C", (double)model->generic->temp);
        } else {
            furi_string_printf(
                text, "%.1f °F", (double)locale_celsius_to_fahrenheit(model->generic->temp));
        }
        elements_scrollable_text_line(canvas, 13, 55, 40, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }

    if(model->generic->humidity != WS_NO_HUMIDITY) {
        canvas_draw_icon(canvas, 54, 44, &I_Humid_8x13);
        furi_string_printf(text, "%d%%", model->generic->humidity);
        elements_scrollable_text_line(canvas, 63, 55, 24, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }

    if((int)model->generic->timestamp > 0 && model->curr_ts) {
        const int elapsed = (int)model->curr_ts - (int)model->generic->timestamp;
        canvas_draw_icon(canvas, 87, 46, &I_Timer_11x11);
        if(elapsed > 60) {
            const int minutes = (elapsed - 1) / 60;
            if(model->curr_ts % 2 == 0 || minutes >= 59) {
                furi_string_set(text, L10N(Stale));
            } else {
                furi_string_printf(text, L10N(AgeMinutes), minutes);
            }
        } else {
            furi_string_printf(text, "%d", elapsed);
        }
        elements_scrollable_text_line(canvas, 98, 55, 28, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }
}

bool ws_view_receiver_info_input(InputEvent* event, void* context) {
    furi_assert(context);
    //WSReceiverInfo* ws_receiver_info = context;

    if(event->key == InputKeyBack) {
        return false;
    }

    return true;
}

static void ws_view_receiver_info_enter(void* context) {
    furi_assert(context);
    WSReceiverInfo* ws_receiver_info = context;

    furi_timer_start(ws_receiver_info->timer, 1000);
}

static void ws_view_receiver_info_exit(void* context) {
    furi_assert(context);
    WSReceiverInfo* ws_receiver_info = context;

    furi_timer_stop(ws_receiver_info->timer);

    with_view_model(
        ws_receiver_info->view,
        WSReceiverInfoModel * model,
        { furi_string_reset(model->protocol_name); },
        false);
}

static void ws_view_receiver_info_timer(void* context) {
    WSReceiverInfo* ws_receiver_info = context;
    // Force redraw
    with_view_model(
        ws_receiver_info->view,
        WSReceiverInfoModel * model,
        { model->curr_ts = furi_hal_rtc_get_timestamp(); },
        true);
}

WSReceiverInfo* ws_view_receiver_info_alloc() {
    WSReceiverInfo* ws_receiver_info = malloc(sizeof(WSReceiverInfo));

    // View allocation and configuration
    ws_receiver_info->view = view_alloc();

    view_allocate_model(ws_receiver_info->view, ViewModelTypeLocking, sizeof(WSReceiverInfoModel));
    view_set_context(ws_receiver_info->view, ws_receiver_info);
    view_set_draw_callback(ws_receiver_info->view, (ViewDrawCallback)ws_view_receiver_info_draw);
    view_set_input_callback(ws_receiver_info->view, ws_view_receiver_info_input);
    view_set_enter_callback(ws_receiver_info->view, ws_view_receiver_info_enter);
    view_set_exit_callback(ws_receiver_info->view, ws_view_receiver_info_exit);

    with_view_model(
        ws_receiver_info->view,
        WSReceiverInfoModel * model,
        {
            model->generic = malloc(sizeof(WSBlockGeneric));
            model->protocol_name = furi_string_alloc();
            model->text = furi_string_alloc();
        },
        true);

    ws_receiver_info->timer =
        furi_timer_alloc(ws_view_receiver_info_timer, FuriTimerTypePeriodic, ws_receiver_info);

    return ws_receiver_info;
}

void ws_view_receiver_info_free(WSReceiverInfo* ws_receiver_info) {
    furi_assert(ws_receiver_info);

    furi_timer_free(ws_receiver_info->timer);

    with_view_model(
        ws_receiver_info->view,
        WSReceiverInfoModel * model,
        {
            furi_string_free(model->protocol_name);
            furi_string_free(model->text);
            free(model->generic);
        },
        false);

    view_free(ws_receiver_info->view);
    free(ws_receiver_info);
}

View* ws_view_receiver_info_get_view(WSReceiverInfo* ws_receiver_info) {
    furi_assert(ws_receiver_info);
    return ws_receiver_info->view;
}
