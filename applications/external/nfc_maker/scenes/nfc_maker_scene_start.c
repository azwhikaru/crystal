#include <locale/locale_strings.h>
#include "../nfc_maker.h"

void nfc_maker_scene_start_submenu_callback(void* context, uint32_t index) {
    NfcMaker* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void nfc_maker_scene_start_on_enter(void* context) {
    NfcMaker* app = context;
    Submenu* submenu = app->submenu;

    do {
        FuriString* localized_text = furi_string_alloc_printf(L10N(UiNFCTagMakerV), FAP_VERSION);
        submenu_set_header(submenu, furi_string_get_cstr(localized_text));
        furi_string_free(localized_text);
    } while(false);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiBluetoothMAC),
        NfcMakerSceneBluetooth,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiContactVcard),
        NfcMakerSceneContact,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiEmpty),
        NfcMakerSceneSaveGenerate,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiHTTPSLink),
        NfcMakerSceneHttps,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiMailAddress),
        NfcMakerSceneMail,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiPhoneNumber),
        NfcMakerScenePhone,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiTextNote),
        NfcMakerSceneText,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiPlainURL),
        NfcMakerSceneUrl,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_add_item_ref(
        submenu,
        L10N_REF(UiWiFiLogin),
        NfcMakerSceneWifi,
        nfc_maker_scene_start_submenu_callback,
        app);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, NfcMakerSceneStart));

    view_dispatcher_switch_to_view(app->view_dispatcher, NfcMakerViewSubmenu);
}

bool nfc_maker_scene_start_on_event(void* context, SceneManagerEvent event) {
    NfcMaker* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, NfcMakerSceneStart, event.event);
        consumed = true;
        scene_manager_next_scene(app->scene_manager, event.event);
    }

    return consumed;
}

void nfc_maker_scene_start_on_exit(void* context) {
    NfcMaker* app = context;
    submenu_reset(app->submenu);
}
