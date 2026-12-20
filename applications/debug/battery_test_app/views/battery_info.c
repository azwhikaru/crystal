#include <locale/locale_strings.h>
#include "battery_info.h"
#include <furi.h>
#include <gui/elements.h>
#include <assets_icons.h>
#include <locale/locale.h>

#define LOW_CHARGE_THRESHOLD         10
#define HIGH_DRAIN_CURRENT_THRESHOLD (-100)

struct BatteryInfo {
    View* view;
};

static void draw_stat(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    const Icon* icon,
    const char* value) {
    canvas_draw_rframe(canvas, x, y, 30, 25, 2);
    canvas_draw_icon(canvas, x + 7, y, icon);

    FuriString* fitted = NULL;
    if(canvas_string_width(canvas, value) > 28) {
        fitted = furi_string_alloc_set_str(value);
        elements_string_fit_width(canvas, fitted, 28);
        value = furi_string_get_cstr(fitted);
    }
    canvas_draw_str_aligned(canvas, x + 15, y + 22, AlignCenter, AlignBottom, value);
    if(fitted) furi_string_free(fitted);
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

    const int32_t battery_y = 5;
    canvas_draw_icon(canvas, 0, battery_y, &I_BatteryBody_52x28);
    canvas_draw_icon(canvas, 16, battery_y + 7, face);

    const int32_t bubble_height = 38;
    elements_bubble(canvas, 53, 0, 71, bubble_height);

    const char* emote = NULL;
    const char* header;
    char value[24] = "";
    if(current > 0) {
        emote = L10N(PowerSettingsAppYummy);
        header = L10N(PowerSettingsAppChargingAt);
        snprintf(
            value,
            sizeof(value),
            L10N(PowerSettingsAppLuLuVLumA),
            (uint32_t)data->vbus_voltage,
            (uint32_t)(data->vbus_voltage * 10) % 10,
            (uint32_t)current);
    } else if(current < -5) {
        emote = high_drain ? L10N(PowerSettingsAppOhNo) : L10N(PowerSettingsAppOmNomNom);
        header = L10N(PowerSettingsAppConsumptionIs);
        snprintf(
            value,
            sizeof(value),
            high_drain ? L10N(PowerSettingsAppBatteryHighDrain) : L10N(PowerSettingsAppBatteryCurrent),
            ABS(current));
    } else if(data->vbus_voltage > 0) {
        if(data->charge_voltage_limit < 4.2f) {
            emote = L10N(PowerSettingsAppCharged);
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
    const int32_t y = 39;
    char value[24];
    snprintf(value, sizeof(value), L10N(PowerSettingsAppBatteryPercent), (unsigned)model->charge);
    draw_stat(canvas, 1, y, &I_Battery_16x16, value);

    const bool metric = locale_get_measurement_unit() == LocaleMeasurementUnitsMetric;
    const int32_t temperature = metric ? model->gauge_temperature :
                                         locale_celsius_to_fahrenheit(model->gauge_temperature);
    snprintf(value, sizeof(value), "%ld", temperature);
    draw_stat(canvas, 33, y, &I_Temperature_16x16, value);
    const char* unit = metric ? L10N(PowerSettingsAppBatteryCelsiusUnit) :
                                L10N(PowerSettingsAppBatteryFahrenheitUnit);
    canvas_draw_str_aligned(canvas, 60, y + 12, AlignRight, AlignBottom, unit);

    snprintf(
        value,
        sizeof(value),
        L10N(PowerSettingsAppBatteryVoltage),
        (uint32_t)model->gauge_voltage,
        (uint32_t)(model->gauge_voltage * 10) % 10);
    draw_stat(canvas, 65, y, &I_Voltage_16x16, value);
    snprintf(value, sizeof(value), L10N(PowerSettingsAppBatteryPercent), (unsigned)model->health);
    draw_stat(canvas, 97, y, &I_Health_16x16, value);
}

BatteryInfo* battery_info_alloc(void) {
    BatteryInfo* battery_info = malloc(sizeof(BatteryInfo));
    battery_info->view = view_alloc();
    view_set_context(battery_info->view, battery_info);
    view_allocate_model(battery_info->view, ViewModelTypeLocking, sizeof(BatteryInfoModel));
    view_set_draw_callback(battery_info->view, battery_info_draw_callback);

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
