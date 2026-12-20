#include <locale/locale_strings.h>
#include "../momentum_app.h"

enum VarItemListIndex {
    VarItemListIndexLockOnBoot,
    VarItemListIndexFormatOn10BadPins,
    VarItemListIndexPinUnlockFromApp,
    VarItemListIndexShowTime,
    VarItemListIndexShowSeconds,
    VarItemListIndexShowDate,
    VarItemListIndexShowStatusbar,
    VarItemListIndexUnlockPrompt,
};

void momentum_app_scene_interface_lockscreen_var_item_list_callback(void* context, uint32_t index) {
    MomentumApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void momentum_app_scene_interface_lockscreen_lock_on_boot_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lock_on_boot = value;
    app->save_settings = true;
}

static void momentum_app_scene_interface_lockscreen_bad_pins_format_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.bad_pins_format = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_allow_locked_rpc_usb_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.allow_locked_rpc_usb = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_allow_locked_rpc_ble_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.allow_locked_rpc_ble = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_lockscreen_poweroff_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_poweroff = value;
    app->save_settings = true;
}

static void momentum_app_scene_interface_lockscreen_lockscreen_time_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_time = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_lockscreen_seconds_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_seconds = value;
    app->save_settings = true;
}

static void momentum_app_scene_interface_lockscreen_lockscreen_date_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_date = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_lockscreen_statusbar_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_statusbar = value;
    app->save_settings = true;
}

static void momentum_app_scene_interface_lockscreen_lockscreen_prompt_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_prompt = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_lockscreen_transparent_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_transparent = value;
    app->save_settings = true;
}

static void
    momentum_app_scene_interface_lockscreen_lockscreen_skip_animation_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.lockscreen_skip_animation = value;
    app->save_settings = true;
}

void momentum_app_scene_interface_lockscreen_on_enter(void* context) {
    MomentumApp* app = context;
    VariableItemList* var_item_list = app->var_item_list;
    VariableItem* item;

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppLockOnBootIfPINSet),
        2,
        momentum_app_scene_interface_lockscreen_lock_on_boot_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lock_on_boot);
    variable_item_set_current_value_ref(item, momentum_settings.lock_on_boot ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppFormatOn10BadPINs),
        2,
        momentum_app_scene_interface_lockscreen_bad_pins_format_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.bad_pins_format);
    variable_item_set_current_value_ref(item, momentum_settings.bad_pins_format ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppAllowUSBRPCWhileLocked),
        2,
        momentum_app_scene_interface_lockscreen_allow_locked_rpc_usb_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.allow_locked_rpc_usb);
    variable_item_set_current_value_ref(
        item, momentum_settings.allow_locked_rpc_usb ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppAllowBLERPCWhileLocked),
        2,
        momentum_app_scene_interface_lockscreen_allow_locked_rpc_ble_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.allow_locked_rpc_ble);
    variable_item_set_current_value_ref(
        item, momentum_settings.allow_locked_rpc_ble ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppAllowPoweroff),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_poweroff_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_poweroff);
    variable_item_set_current_value_ref(
        item, momentum_settings.lockscreen_poweroff ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppShowTime),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_time_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_time);
    variable_item_set_current_value_ref(item, momentum_settings.lockscreen_time ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppShowSeconds),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_seconds_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_seconds);
    variable_item_set_current_value_ref(
        item, momentum_settings.lockscreen_seconds ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppShowDate),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_date_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_date);
    variable_item_set_current_value_ref(item, momentum_settings.lockscreen_date ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppShowStatusbar),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_statusbar_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_statusbar);
    variable_item_set_current_value_ref(
        item, momentum_settings.lockscreen_statusbar ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppUnlockPrompt),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_prompt_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_prompt);
    variable_item_set_current_value_ref(item, momentum_settings.lockscreen_prompt ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppTransparentSeeAnimation),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_transparent_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_transparent);
    variable_item_set_current_value_ref(
        item, momentum_settings.lockscreen_transparent ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppSkipSlidingAnimation),
        2,
        momentum_app_scene_interface_lockscreen_lockscreen_skip_animation_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.lockscreen_skip_animation);
    variable_item_set_current_value_ref(
        item, momentum_settings.lockscreen_skip_animation ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    variable_item_list_set_enter_callback(
        var_item_list, momentum_app_scene_interface_lockscreen_var_item_list_callback, app);

    variable_item_list_set_selected_item(
        var_item_list,
        scene_manager_get_scene_state(app->scene_manager, MomentumAppSceneInterfaceLockscreen));

    view_dispatcher_switch_to_view(app->view_dispatcher, MomentumAppViewVarItemList);
}

bool momentum_app_scene_interface_lockscreen_on_event(void* context, SceneManagerEvent event) {
    MomentumApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(
            app->scene_manager, MomentumAppSceneInterfaceLockscreen, event.event);
        consumed = true;
        switch(event.event) {
        default:
            break;
        }
    }

    return consumed;
}

void momentum_app_scene_interface_lockscreen_on_exit(void* context) {
    MomentumApp* app = context;
    variable_item_list_reset(app->var_item_list);
}
