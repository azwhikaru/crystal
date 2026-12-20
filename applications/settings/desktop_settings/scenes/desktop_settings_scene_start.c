#include <locale/locale_strings.h>
#include <applications.h>
#include <lib/toolbox/value_index.h>

#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

typedef enum {
    DesktopSettingsPinSetup = 0,
    DesktopSettingsKeybindSetup,
    DesktopSettingsResetKeybinds,
    DesktopSettingsAutoLockDelay,
    DesktopSettingsAutoLockPin,
    DesktopSettingsAutoLockInhibit,
    DesktopSettingsClockDisplay,
    DesktopSettingsHappyMode,
} DesktopSettingsEntry;

#define AUTO_LOCK_DELAY_COUNT 9

static const LocaleResource auto_lock_delay_text[AUTO_LOCK_DELAY_COUNT] = {
    L10N_REF(CommonOFF),
    L10N_REF(NotificationSettings10s),
    L10N_REF(NotificationSettings15s),
    L10N_REF(Common30s),
    L10N_REF(Common60s),
    L10N_REF(NotificationSettings90s),
    L10N_REF(DesktopSettings2min),
    L10N_REF(Common5min),
    L10N_REF(Common10min),
};

static const uint32_t auto_lock_delay_value[AUTO_LOCK_DELAY_COUNT] =
    {0, 10000, 15000, 30000, 60000, 90000, 120000, 300000, 600000};

#define USB_INHIBIT_AUTO_LOCK_DELAY_COUNT 2

const LocaleResource usb_inhibit_auto_lock_delay_text[USB_INHIBIT_AUTO_LOCK_DELAY_COUNT] = {
    L10N_REF(CommonOFF),
    L10N_REF(CommonON),
};

const uint32_t usb_inhibit_auto_lock_delay_value[USB_INHIBIT_AUTO_LOCK_DELAY_COUNT] = {0, 1};

#define CLOCK_ENABLE_COUNT 2
const LocaleResource clock_enable_text[CLOCK_ENABLE_COUNT] = {
    L10N_REF(CommonOFF),
    L10N_REF(CommonON),
};

const uint32_t clock_enable_value[CLOCK_ENABLE_COUNT] = {0, 1};

static void desktop_settings_scene_start_var_list_enter_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void desktop_settings_scene_start_clock_enable_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    variable_item_set_current_value_ref(item, clock_enable_text[index]);
    app->settings.display_clock = index;
}

static void desktop_settings_scene_start_auto_lock_delay_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    variable_item_set_current_value_ref(item, auto_lock_delay_text[index]);
    app->settings.auto_lock_delay_ms = auto_lock_delay_value[index];
}

static void desktop_settings_scene_start_auto_lock_pin_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t value = variable_item_get_current_value_index(item);

    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    app->settings.auto_lock_with_pin = value;
}

static void desktop_settings_scene_start_usb_inhibit_auto_lock_delay_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    variable_item_set_current_value_ref(item, usb_inhibit_auto_lock_delay_text[index]);
    app->settings.usb_inhibit_auto_lock = usb_inhibit_auto_lock_delay_value[index];
}

void desktop_settings_scene_start_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    VariableItemList* variable_item_list = app->variable_item_list;

    VariableItem* item;
    uint8_t value_index;

    variable_item_list_add_ref(variable_item_list, L10N_REF(DesktopSettingsPINSetup), 1, NULL, NULL);

    variable_item_list_add_ref(variable_item_list, L10N_REF(DesktopSettingsKeybindsSetup), 1, NULL, NULL);

    variable_item_list_add_ref(variable_item_list, L10N_REF(DesktopSettingsResetKeybindsToDefault), 1, NULL, NULL);

    item = variable_item_list_add_ref(
        variable_item_list,
        L10N_REF(DesktopSettingsAutoLockTime),
        AUTO_LOCK_DELAY_COUNT,
        desktop_settings_scene_start_auto_lock_delay_changed,
        app);

    value_index = value_index_uint32(
        app->settings.auto_lock_delay_ms, auto_lock_delay_value, AUTO_LOCK_DELAY_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, auto_lock_delay_text[value_index]);

    item = variable_item_list_add_ref(
        variable_item_list,
        L10N_REF(DesktopSettingsAutoLockPin),
        2,
        desktop_settings_scene_start_auto_lock_pin_changed,
        app);

    variable_item_set_current_value_index(item, app->settings.auto_lock_with_pin);
    variable_item_set_current_value_ref(item, app->settings.auto_lock_with_pin ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    // USB connection Inhibit autolock OFF|ON|with opened RPC session
    item = variable_item_list_add_ref(
        variable_item_list,
        L10N_REF(DesktopSettingsPreventAutoLockWithUSBRPC),
        USB_INHIBIT_AUTO_LOCK_DELAY_COUNT,
        desktop_settings_scene_start_usb_inhibit_auto_lock_delay_changed,
        app);

    value_index = value_index_uint32(
        app->settings.usb_inhibit_auto_lock,
        usb_inhibit_auto_lock_delay_value,
        USB_INHIBIT_AUTO_LOCK_DELAY_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, usb_inhibit_auto_lock_delay_text[value_index]);

    item = variable_item_list_add_ref(
        variable_item_list,
        L10N_REF(DesktopSettingsShowClock),
        CLOCK_ENABLE_COUNT,
        desktop_settings_scene_start_clock_enable_changed,
        app);

    value_index =
        value_index_uint32(app->settings.display_clock, clock_enable_value, CLOCK_ENABLE_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, clock_enable_text[value_index]);

    variable_item_list_add_ref(variable_item_list, L10N_REF(DesktopSettingsHappyMode), 1, NULL, NULL);

    variable_item_list_set_enter_callback(
        variable_item_list, desktop_settings_scene_start_var_list_enter_callback, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewVarItemList);
}

bool desktop_settings_scene_start_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        switch(event.event) {
        case DesktopSettingsPinSetup:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppScenePinMenu);
            break;

        case DesktopSettingsKeybindSetup:
            scene_manager_set_scene_state(
                app->scene_manager, DesktopSettingsAppSceneKeybindsType, 0);
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneKeybindsType);
            consumed = true;
            break;

        case DesktopSettingsResetKeybinds:
            scene_manager_set_scene_state(
                app->scene_manager, DesktopSettingsAppSceneKeybindsType, 0);
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneKeybindsReset);
            consumed = true;
            break;

        case DesktopSettingsHappyMode:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneHappyMode);
            break;

        default:
            break;
        }
        consumed = true;
    }
    return consumed;
}

void desktop_settings_scene_start_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    variable_item_list_reset(app->variable_item_list);
}
