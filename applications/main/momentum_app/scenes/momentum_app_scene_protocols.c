#include <locale/locale_strings.h>
#include "../momentum_app.h"

enum VarItemListIndex {
    VarItemListIndexSubghzFreqs,
    VarItemListIndexSubghzBypass,
    VarItemListIndexSubghzExtend,
    VarItemListIndexGpioPins,
    VarItemListIndexFileNamingPrefix,
};

void momentum_app_scene_protocols_var_item_list_callback(void* context, uint32_t index) {
    MomentumApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void momentum_app_scene_protocols_subghz_bypass_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    view_dispatcher_send_custom_event(app->view_dispatcher, VarItemListIndexSubghzBypass);
}

static void momentum_app_scene_protocols_subghz_extend_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    view_dispatcher_send_custom_event(app->view_dispatcher, VarItemListIndexSubghzExtend);
}

static void momentum_app_scene_protocols_file_naming_prefix_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(MomentumAppAfter) : L10N_REF(MomentumAppBefore));
    momentum_settings.file_naming_prefix_after = value;
    app->save_settings = true;
}

void momentum_app_scene_protocols_on_enter(void* context) {
    MomentumApp* app = context;
    VariableItemList* var_item_list = app->var_item_list;
    VariableItem* item;

    item = variable_item_list_add_ref(var_item_list, L10N_REF(MomentumAppSubGHzFreqs), 0, NULL, app);
    variable_item_set_current_value_ref(item, L10N_REF(GuiRightArrow));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppSubGHzBypassRegionLock),
        2,
        momentum_app_scene_protocols_subghz_bypass_changed,
        app);
    variable_item_set_current_value_index(item, app->subghz_bypass);
    variable_item_set_current_value_ref(item, app->subghz_bypass ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppSubGHzExtendFreqBands),
        2,
        momentum_app_scene_protocols_subghz_extend_changed,
        app);
    variable_item_set_current_value_index(item, app->subghz_extend);
    variable_item_set_current_value_ref(item, app->subghz_extend ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    variable_item_set_locked_ref(item, !app->subghz_bypass, L10N_REF(MomentumAppMustBypassRegionLockFirst));

    item = variable_item_list_add_ref(var_item_list, L10N_REF(MomentumAppGPIOPins), 0, NULL, app);
    variable_item_set_current_value_ref(item, L10N_REF(GuiRightArrow));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppFileNamingPrefix),
        2,
        momentum_app_scene_protocols_file_naming_prefix_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.file_naming_prefix_after);
    variable_item_set_current_value_ref(
        item, momentum_settings.file_naming_prefix_after ? L10N_REF(MomentumAppAfter) : L10N_REF(MomentumAppBefore));

    variable_item_list_set_enter_callback(
        var_item_list, momentum_app_scene_protocols_var_item_list_callback, app);

    variable_item_list_set_selected_item(
        var_item_list,
        scene_manager_get_scene_state(app->scene_manager, MomentumAppSceneProtocols));

    view_dispatcher_switch_to_view(app->view_dispatcher, MomentumAppViewVarItemList);
}

bool momentum_app_scene_protocols_on_event(void* context, SceneManagerEvent event) {
    MomentumApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, MomentumAppSceneProtocols, event.event);
        consumed = true;
        switch(event.event) {
        case VarItemListIndexSubghzFreqs:
            scene_manager_set_scene_state(app->scene_manager, MomentumAppSceneProtocolsFreqs, 0);
            scene_manager_next_scene(app->scene_manager, MomentumAppSceneProtocolsFreqs);
            break;
        case VarItemListIndexSubghzBypass:
        case VarItemListIndexSubghzExtend: {
            bool* setting = (event.event == VarItemListIndexSubghzBypass) ? &app->subghz_bypass :
                                                                            &app->subghz_extend;
            VariableItem* item = variable_item_list_get(app->var_item_list, event.event);
            bool value = variable_item_get_current_value_index(item);
            if(value == *setting) value = !value; // Invoked via click
            bool change = !value; // Change without confirm if going from ON to OFF
            if(value) {
                DialogMessage* msg = dialog_message_alloc();
                dialog_message_set_header_ref(msg, L10N_REF(MomentumAppAreYouSure), 64, 4, AlignCenter, AlignTop);
                dialog_message_set_buttons_ref(msg, L10N_REF(NfcNo), (LocaleResource){0}, L10N_REF(NfcYes));
                dialog_message_set_text_ref(
                    msg,
                    (event.event == VarItemListIndexSubghzBypass) ? L10N_REF(MomentumAppUnlocksTXTo300350387) :
                                                                    L10N_REF(MomentumAppExtendsTXTo281361378),
                    64,
                    36,
                    AlignCenter,
                    AlignCenter);
                if(dialog_message_show(app->dialogs, msg) == DialogMessageButtonRight) {
                    change = true;
                }
                dialog_message_free(msg);
            }
            if(change) {
                *setting = value;
                app->save_subghz = true;
                app->require_reboot = true;
                if(event.event == VarItemListIndexSubghzBypass) {
                    variable_item_set_locked(
                        variable_item_list_get(app->var_item_list, VarItemListIndexSubghzExtend),
                        !value,
                        NULL);
                }
            } else {
                value = !value;
            }
            variable_item_set_current_value_index(item, value);
            variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
            break;
        }
        case VarItemListIndexGpioPins:
            scene_manager_set_scene_state(app->scene_manager, MomentumAppSceneProtocolsGpio, 0);
            scene_manager_next_scene(app->scene_manager, MomentumAppSceneProtocolsGpio);
            break;
        default:
            break;
        }
    }

    return consumed;
}

void momentum_app_scene_protocols_on_exit(void* context) {
    MomentumApp* app = context;
    variable_item_list_reset(app->var_item_list);
}
