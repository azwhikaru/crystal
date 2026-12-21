#include <locale/locale_strings.h>
#include "../nfc_magic_app_i.h"

enum SubmenuIndex {
    SubmenuIndexWrite,
    SubmenuIndexChangePassword,
    SubmenuIndexSetShadowMode,
    SubmenuIndexSetDirectWriteBlock0Mode,
    SubmenuIndexInfo,
    SubmenuIndexWipe,
};

void nfc_magic_scene_gen4_menu_submenu_callback(void* context, uint32_t index) {
    NfcMagicApp* instance = context;

    view_dispatcher_send_custom_event(instance->view_dispatcher, index);
}

void nfc_magic_scene_gen4_menu_on_enter(void* context) {
    NfcMagicApp* instance = context;

    Submenu* submenu = instance->submenu;
    submenu_add_item_ref(submenu, L10N_REF(UiWrite), SubmenuIndexWrite, nfc_magic_scene_gen4_menu_submenu_callback, instance);
    submenu_add_item_ref(submenu, L10N_REF(UiChangePassword), SubmenuIndexChangePassword, nfc_magic_scene_gen4_menu_submenu_callback, instance);
    submenu_add_item_ref(submenu, L10N_REF(UiSetShadowMode), SubmenuIndexSetShadowMode, nfc_magic_scene_gen4_menu_submenu_callback, instance);
    if(instance->gen4_data->config.data_parsed.direct_write_mode ==
       Gen4DirectWriteBlock0ModeEnabled) {
        submenu_add_item_ref(submenu, L10N_REF(UiDisableDirectWriteMode), SubmenuIndexSetDirectWriteBlock0Mode, nfc_magic_scene_gen4_menu_submenu_callback, instance);
        scene_manager_set_scene_state(
            instance->scene_manager,
            NfcMagicSceneGen4SetDirectWriteBlock0Mode,
            Gen4DirectWriteBlock0ModeDisabled);
    } else {
        submenu_add_item_ref(submenu, L10N_REF(UiEnableDirectWriteMode), SubmenuIndexSetDirectWriteBlock0Mode, nfc_magic_scene_gen4_menu_submenu_callback, instance);
        scene_manager_set_scene_state(
            instance->scene_manager,
            NfcMagicSceneGen4SetDirectWriteBlock0Mode,
            Gen4DirectWriteBlock0ModeEnabled);
    }

    submenu_add_item_ref(submenu, L10N_REF(UiWipe), SubmenuIndexWipe, nfc_magic_scene_gen4_menu_submenu_callback, instance);
    submenu_add_item_ref(submenu, L10N_REF(UiInfo), SubmenuIndexInfo, nfc_magic_scene_gen4_menu_submenu_callback, instance);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(instance->scene_manager, NfcMagicSceneGen4Menu));
    view_dispatcher_switch_to_view(instance->view_dispatcher, NfcMagicAppViewMenu);
}

bool nfc_magic_scene_gen4_menu_on_event(void* context, SceneManagerEvent event) {
    NfcMagicApp* instance = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == SubmenuIndexWrite) {
            scene_manager_next_scene(instance->scene_manager, NfcMagicSceneFileSelect);
            consumed = true;
        } else if(event.event == SubmenuIndexChangePassword) {
            scene_manager_next_scene(instance->scene_manager, NfcMagicSceneKeyInput);
            consumed = true;
        } else if(event.event == SubmenuIndexWipe) {
            scene_manager_next_scene(instance->scene_manager, NfcMagicSceneWipe);
            consumed = true;
        } else if(event.event == SubmenuIndexInfo) {
            scene_manager_next_scene(instance->scene_manager, NfcMagicSceneGen4GetInfo);
            consumed = true;
        } else if(event.event == SubmenuIndexSetShadowMode) {
            scene_manager_next_scene(instance->scene_manager, NfcMagicSceneGen4SelectShdMode);
            consumed = true;
        } else if(event.event == SubmenuIndexSetDirectWriteBlock0Mode) {
            scene_manager_next_scene(
                instance->scene_manager, NfcMagicSceneGen4SetDirectWriteBlock0Mode);
            consumed = true;
        }

        scene_manager_set_scene_state(instance->scene_manager, NfcMagicSceneGen4Menu, event.event);
    } else if(event.type == SceneManagerEventTypeBack) {
        if(gen4_password_is_set(&instance->gen4_password)) {
            consumed = scene_manager_search_and_switch_to_previous_scene(
                instance->scene_manager, NfcMagicSceneGen4ActionsMenu);
        } else {
            consumed = scene_manager_search_and_switch_to_previous_scene(
                instance->scene_manager, NfcMagicSceneStart);
        }
    }

    return consumed;
}

void nfc_magic_scene_gen4_menu_on_exit(void* context) {
    NfcMagicApp* instance = context;

    submenu_reset(instance->submenu);
}
