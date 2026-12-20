#include <locale/locale_strings.h>
#include "../power_settings_app.h"

#include <lib/toolbox/value_index.h>

enum PowerSettingsSubmenuIndex {
    PowerSettingsSubmenuIndexBatteryInfo,
    PowerSettingsSubmenuIndexReboot,
    PowerSettingsSubmenuIndexOff,
    PowerSettingsSubmenuIndexAutoPowerOff,
};

#define AUTO_POWEROFF_DELAY_COUNT 13
const LocaleResource auto_poweroff_delay_text[AUTO_POWEROFF_DELAY_COUNT] = {
    L10N_REF(CommonOFF),
    L10N_REF(Common5min),
    L10N_REF(Common10min),
    L10N_REF(PowerSettingsApp15min),
    L10N_REF(NotificationSettings30min),
    L10N_REF(PowerSettingsApp45min),
    L10N_REF(PowerSettingsApp60min),
    L10N_REF(PowerSettingsApp90min),
    L10N_REF(PowerSettingsApp2h),
    L10N_REF(PowerSettingsApp6h),
    L10N_REF(System12h),
    L10N_REF(System24h),
    L10N_REF(PowerSettingsApp48h)};

const uint32_t auto_poweroff_delay_value[AUTO_POWEROFF_DELAY_COUNT] = {
    0,
    300000,
    600000,
    900000,
    1800000,
    2700000,
    3600000,
    5400000,
    7200000,
    21600000,
    43200000,
    86400000,
    172800000};

#define CHARGE_SUPRESS_STEP 5

// change variable_item_list visible text and charge_supress_percent_settings when user change item in variable_item_list
static void power_settings_scene_start_charge_supress_percent_changed(VariableItem* item) {
    PowerSettingsApp* app = variable_item_get_context(item);
    uint32_t value = (variable_item_get_current_value_index(item) + 1) * CHARGE_SUPRESS_STEP;
    char charge_supress_str[6];
    snprintf(charge_supress_str, sizeof(charge_supress_str), "%lu%%", value);

    variable_item_set_current_value_text(item, charge_supress_str);
    app->settings.charge_supress_percent = value == 100 ? 0 : value;
}

// change variable_item_list visible text and app_poweroff_delay_time_settings when user change item in variable_item_list
static void power_settings_scene_start_auto_poweroff_delay_changed(VariableItem* item) {
    PowerSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    variable_item_set_current_value_ref(item, auto_poweroff_delay_text[index]);
    app->settings.auto_poweroff_delay_ms = auto_poweroff_delay_value[index];
}

static void power_settings_scene_start_submenu_callback(void* context, uint32_t index) {
    //show selected menu screen by index
    furi_assert(context);
    PowerSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void power_settings_scene_start_on_enter(void* context) {
    PowerSettingsApp* app = context;
    VariableItemList* variable_item_list = app->variable_item_list;

    VariableItem* item;
    uint8_t value_index;

    variable_item_list_add_ref(variable_item_list, L10N_REF(PowerSettingsAppBatteryInfo), 1, NULL, NULL);

    variable_item_list_add_ref(variable_item_list, L10N_REF(CommonReboot), 1, NULL, NULL);

    variable_item_list_add_ref(variable_item_list, L10N_REF(PowerSettingsAppPowerOFF), 1, NULL, NULL);

    item = variable_item_list_add_ref(
        variable_item_list,
        L10N_REF(PowerSettingsAppAutoPowerOff),
        AUTO_POWEROFF_DELAY_COUNT,
        power_settings_scene_start_auto_poweroff_delay_changed,
        app);

    value_index = value_index_uint32(
        app->settings.auto_poweroff_delay_ms,
        auto_poweroff_delay_value,
        AUTO_POWEROFF_DELAY_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, auto_poweroff_delay_text[value_index]);

    item = variable_item_list_add_ref(
        variable_item_list,
        L10N_REF(PowerSettingsAppLimitCharge),
        100 / CHARGE_SUPRESS_STEP,
        power_settings_scene_start_charge_supress_percent_changed,
        app);

    uint8_t value =
        app->settings.charge_supress_percent == 0 ? 100 : app->settings.charge_supress_percent;
    value_index = (value / CHARGE_SUPRESS_STEP) - 1;
    char charge_supress_str[6];
    snprintf(charge_supress_str, sizeof(charge_supress_str), "%u%%", value);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_text(item, charge_supress_str);

    variable_item_list_set_selected_item(
        variable_item_list,
        scene_manager_get_scene_state(app->scene_manager, PowerSettingsAppSceneStart));
    variable_item_list_set_enter_callback(
        variable_item_list, power_settings_scene_start_submenu_callback, app);
    view_dispatcher_switch_to_view(app->view_dispatcher, PowerSettingsAppViewVariableItemList);
}

bool power_settings_scene_start_on_event(void* context, SceneManagerEvent event) {
    PowerSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == PowerSettingsSubmenuIndexBatteryInfo) {
            scene_manager_next_scene(app->scene_manager, PowerSettingsAppSceneBatteryInfo);
        } else if(event.event == PowerSettingsSubmenuIndexReboot) {
            scene_manager_next_scene(app->scene_manager, PowerSettingsAppSceneReboot);
        } else if(event.event == PowerSettingsSubmenuIndexOff) {
            scene_manager_next_scene(app->scene_manager, PowerSettingsAppScenePowerOff);
        }
        scene_manager_set_scene_state(app->scene_manager, PowerSettingsAppSceneStart, event.event);
        consumed = true;
    }
    return consumed;
}

void power_settings_scene_start_on_exit(void* context) {
    PowerSettingsApp* app = context;
    variable_item_list_reset(app->variable_item_list);
}
