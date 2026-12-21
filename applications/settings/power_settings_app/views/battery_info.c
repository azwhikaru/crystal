#include <locale/locale_strings.h>
#include "battery_info.h"
#include <furi.h>
#include <gui/elements.h>
#include <assets_icons.h>
#include <locale/locale.h>

#define LOW_CHARGE_THRESHOLD         (10)
#define HIGH_DRAIN_CURRENT_THRESHOLD (-100)

static void battery_draw_text(
    Canvas* canvas, int32_t x, int32_t baseline, size_t width, const char* text) {
    if(canvas_string_width(canvas, text) <= width) {
        canvas_draw_str_aligned(canvas, x, baseline, AlignCenter, AlignBottom, text);
    } else {
        FuriString* line = furi_string_alloc_set_str(text);
        elements_scrollable_text_line_centered(
            canvas, x, baseline, width, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
        furi_string_free(line);
    }
}

static void draw_stat(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t height,
    const Icon* icon,
    const char* value) {
    canvas_draw_rframe(canvas, x, y, 30, height, 2);
    canvas_draw_icon(canvas, x + 7, y, icon);

    battery_draw_text(canvas, x + 15, y + height - 3, 28, value);
}

static void draw_battery(Canvas* canvas, const BatteryInfoModel* data) {
    const int32_t current = 1000.0f * data->gauge_current;
    const bool high_drain = current < HIGH_DRAIN_CURRENT_THRESHOLD;
    const Icon* face;
    if(current > 0) {
        face = &I_FaceCharging_29x14;
    } else if(high_drain) {
        face = &I_FaceConfused_29x14;
    } else if(data->charge < LOW_CHARGE_THRESHOLD) {
        face = &I_FaceNopower_29x14;
    } else {
        face = &I_FaceNormal_29x14;
    }

    const int32_t battery_y = data->alt ? 0 : 5;
    canvas_draw_icon(canvas, 0, battery_y, &I_BatteryBody_52x28);
    canvas_draw_icon(canvas, 16, battery_y + 7, face);

    const int32_t bubble_height = data->alt ? 27 : 38;
    elements_bubble(canvas, 53, 0, 71, bubble_height);

    const char* emote = NULL;
    const char* header;
    char value[24] = "";
    if(current > 0) {
        if(!data->alt) emote = L10N(PowerSettingsAppYummy);
        header = L10N(PowerSettingsAppChargingAt);
        snprintf(
            value,
            sizeof(value),
            L10N(PowerSettingsAppLuLuVLumA),
            (uint32_t)data->vbus_voltage,
            (uint32_t)(data->vbus_voltage * 10) % 10,
            (uint32_t)current);
    } else if(current < -5) {
        if(!data->alt) {
            emote = high_drain ? L10N(PowerSettingsAppOhNo) : L10N(PowerSettingsAppOmNomNom);
        }
        header = L10N(PowerSettingsAppConsumptionIs);
        snprintf(
            value,
            sizeof(value),
            high_drain ? L10N(PowerSettingsAppBatteryHighDrain) : L10N(PowerSettingsAppBatteryCurrent),
            ABS(current));
    } else if(data->vbus_voltage > 0) {
        if(data->charge_voltage_limit < 4.2f) {
            if(!data->alt) emote = L10N(PowerSettingsAppCharged);
            header = L10N(PowerSettingsAppLimitedTo);
            snprintf(
                value,
                sizeof(value),
                L10N(PowerSettingsAppBatteryVoltage),
                (uint32_t)data->charge_voltage_limit,
                (uint32_t)(data->charge_voltage_limit * 10) % 10);
        } else {
            header = L10N(PowerSettingsAppCharged);
        }
    } else {
        header = L10N(PowerSettingsAppNapping);
        snprintf(value, sizeof(value), L10N(PowerSettingsAppLdMA), ABS(current));
    }

    // Keep each line inside the bubble so a long translation cannot reach the battery.
    const int32_t lines = 1 + (emote != NULL) + (value[0] != '\0');
    const int32_t line_height = (bubble_height - 2) / lines;
    int32_t y = 1;
    if(emote) {
        elements_text_box(canvas, 59, y, 67, line_height, AlignCenter, AlignCenter, emote, true);
        y += line_height;
    }
    elements_text_box(canvas, 59, y, 67, line_height, AlignCenter, AlignCenter, header, true);
    if(value[0]) {
        elements_text_box(
            canvas, 59, y + line_height, 67, line_height, AlignCenter, AlignCenter, value, true);
    }
}

static void battery_info_draw_callback(Canvas* canvas, void* context) {
    furi_assert(context);
    const BatteryInfoModel* model = context;

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    draw_battery(canvas, model);

    canvas_set_font(canvas, FontBatteryPercent);
    const int32_t y = model->alt ? 28 : 39;
    const size_t height = model->alt ? 22 : 25;
    char value[24];
    snprintf(value, sizeof(value), L10N(PowerSettingsAppBatteryPercent), (unsigned)model->charge);
    draw_stat(canvas, 1, y, height, &I_Battery_16x16, value);

    const bool metric = locale_get_measurement_unit() == LocaleMeasurementUnitsMetric;
    const int32_t temperature = metric ? model->gauge_temperature :
                                         locale_celsius_to_fahrenheit(model->gauge_temperature);
    snprintf(value, sizeof(value), "%ld", temperature);
    draw_stat(canvas, 33, y, height, &I_Temperature_16x16, value);
    const char* unit = metric ? L10N(PowerSettingsAppBatteryCelsiusUnit) :
                                L10N(PowerSettingsAppBatteryFahrenheitUnit);
    canvas_draw_str_aligned(canvas, 60, y + 12, AlignRight, AlignBottom, unit);

    snprintf(
        value,
        sizeof(value),
        L10N(PowerSettingsAppBatteryVoltage),
        (uint32_t)model->gauge_voltage,
        (uint32_t)(model->gauge_voltage * 10) % 10);
    draw_stat(canvas, 65, y, height, &I_Voltage_16x16, value);
    snprintf(value, sizeof(value), L10N(PowerSettingsAppBatteryPercent), (unsigned)model->health);
    draw_stat(canvas, 97, y, height, &I_Health_16x16, value);

    if(model->alt) {
        // Reserve the bottom 14 pixels for the navigation buttons and uptime.
        canvas_set_font(canvas, FontSecondary);
        const char* back = L10N(CommonBack);
        const char* next = L10N(PowerSettingsAppBatteryNext);
        elements_button_left(canvas, back);
        elements_button_right(canvas, next);
        const int32_t left = canvas_string_width(canvas, back) + 16;
        const int32_t right = canvas_width(canvas) - canvas_string_width(canvas, next) - 16;
        canvas_set_font(canvas, FontBatteryPercent);
        uint32_t sec = furi_get_tick() / furi_kernel_get_tick_frequency();
        snprintf(
            value,
            sizeof(value),
            L10N(PowerSettingsApp02luh02lum02lus),
            sec / 3600,
            sec / 60 % 60,
            sec % 60);
        const int32_t uptime_width = right - left;
        if(uptime_width > 0) {
            battery_draw_text(canvas, (left + right) / 2, 60, uptime_width, value);
        }
    }
}

static bool battery_info_input_callback(InputEvent* event, void* context) {
    furi_assert(event);
    furi_assert(context);

    BatteryInfo* battery_info = context;

    bool about_battery;
    with_view_model(
        battery_info->view, BatteryInfoModel * model, { about_battery = model->alt; }, false);
    if(about_battery && event->type == InputTypeShort) {
        if(event->key == InputKeyLeft) {
            event->key = InputKeyBack;
        } else if(event->key == InputKeyRight) {
            event->key = InputKeyBack;
            battery_info->exit_to_about = true;
        }
    }

    return false;
}

BatteryInfo* battery_info_alloc(void) {
    BatteryInfo* battery_info = malloc(sizeof(BatteryInfo));
    battery_info->view = view_alloc();
    view_set_context(battery_info->view, battery_info);
    view_allocate_model(battery_info->view, ViewModelTypeLocking, sizeof(BatteryInfoModel));
    view_set_draw_callback(battery_info->view, battery_info_draw_callback);
    view_set_input_callback(battery_info->view, battery_info_input_callback);

    return battery_info;
}

void battery_info_free(BatteryInfo* battery_info) {
    furi_assert(battery_info);
    view_free(battery_info->view);
    free(battery_info);
}

View* battery_info_get_view(BatteryInfo* battery_info) {
    furi_assert(battery_info);
    return battery_info->view;
}

void battery_info_set_data(BatteryInfo* battery_info, BatteryInfoModel* data) {
    furi_assert(battery_info);
    furi_assert(data);
    with_view_model(
        battery_info->view,
        BatteryInfoModel * model,
        { memcpy(model, data, sizeof(BatteryInfoModel)); },
        true);
}
