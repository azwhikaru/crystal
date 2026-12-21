#include <locale/locale_strings.h>
#include "../nfc_maker.h"

void nfc_maker_scene_wifi_auth_submenu_callback(void* context, uint32_t index) {
    NfcMaker* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void nfc_maker_scene_wifi_auth_on_enter(void* context) {
    NfcMaker* app = context;
    Submenu* submenu = app->submenu;

    submenu_set_header_ref(submenu, L10N_REF(UiAuthenticationType));

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiOpen),
        WifiAuthenticationOpen,
        nfc_maker_scene_wifi_auth_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiWPA2Personal),
        WifiAuthenticationWpa2Personal,
        nfc_maker_scene_wifi_auth_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiWPA2Enterprise),
        WifiAuthenticationWpa2Enterprise,
        nfc_maker_scene_wifi_auth_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiWPAPersonal),
        WifiAuthenticationWpaPersonal,
        nfc_maker_scene_wifi_auth_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiWPAEnterprise),
        WifiAuthenticationWpaEnterprise,
        nfc_maker_scene_wifi_auth_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiShared),
        WifiAuthenticationShared,
        nfc_maker_scene_wifi_auth_submenu_callback,
        app);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, NfcMakerSceneWifiAuth));

    view_dispatcher_switch_to_view(app->view_dispatcher, NfcMakerViewSubmenu);
}

bool nfc_maker_scene_wifi_auth_on_event(void* context, SceneManagerEvent event) {
    NfcMaker* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, NfcMakerSceneWifiAuth, event.event);
        consumed = true;
        if(event.event == WifiAuthenticationOpen) {
            scene_manager_set_scene_state(
                app->scene_manager, NfcMakerSceneWifiEncr, WifiEncryptionNone);
            strlcpy(app->small_buf2, "", sizeof(app->small_buf2));
            scene_manager_next_scene(app->scene_manager, NfcMakerSceneSaveGenerate);
        } else {
            scene_manager_set_scene_state(
                app->scene_manager, NfcMakerSceneWifiEncr, WifiEncryptionAes);
            scene_manager_next_scene(app->scene_manager, NfcMakerSceneWifiEncr);
        }
    }

    return consumed;
}

void nfc_maker_scene_wifi_auth_on_exit(void* context) {
    NfcMaker* app = context;
    submenu_reset(app->submenu);
}
