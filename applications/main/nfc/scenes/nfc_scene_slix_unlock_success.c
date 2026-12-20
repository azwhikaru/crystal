#include <locale/locale_strings.h>
#include "../nfc_app_i.h"

static void nfc_scene_slix_unlock_success_widget_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    NfcApp* instance = context;

    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(instance->view_dispatcher, result);
    }
}

void nfc_scene_slix_unlock_success_on_enter(void* context) {
    NfcApp* instance = context;

    Widget* widget = instance->widget;
    widget_add_string_element_ref(
        widget, 0, 0, AlignLeft, AlignTop, FontPrimary, L10N_REF(NfcSLIXUnlocked));

    FuriString* temp_str = furi_string_alloc_set_str(L10N(NfcUID));
    size_t uid_len = 0;
    const uint8_t* uid = nfc_device_get_uid(instance->nfc_device, &uid_len);
    for(size_t i = 0; i < uid_len; i++) {
        furi_string_cat_printf(temp_str, " %02X", uid[i]);
    }
    furi_string_cat_printf(temp_str, "%s", L10N(NfcPrivacyModeDisabled));
    widget_add_string_multiline_element(
        widget, 0, 12, AlignLeft, AlignTop, FontSecondary, furi_string_get_cstr(temp_str));
    furi_string_free(temp_str);

    widget_add_button_element_ref(
        widget,
        GuiButtonTypeLeft,
        L10N_REF(CommonRetry),
        nfc_scene_slix_unlock_success_widget_callback,
        instance);
    widget_add_button_element_ref(
        widget,
        GuiButtonTypeRight,
        L10N_REF(CommonMore),
        nfc_scene_slix_unlock_success_widget_callback,
        instance);

    view_dispatcher_switch_to_view(instance->view_dispatcher, NfcViewWidget);
}

bool nfc_scene_slix_unlock_success_on_event(void* context, SceneManagerEvent event) {
    NfcApp* instance = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == GuiButtonTypeLeft) {
            scene_manager_next_scene(instance->scene_manager, NfcSceneRetryConfirm);
            consumed = true;
        } else if(event.event == GuiButtonTypeRight) {
            scene_manager_next_scene(instance->scene_manager, NfcSceneReadMenu);
            consumed = true;
        }
    } else if(event.type == SceneManagerEventTypeBack) {
        scene_manager_next_scene(instance->scene_manager, NfcSceneExitConfirm);
        consumed = true;
    }

    return consumed;
}

void nfc_scene_slix_unlock_success_on_exit(void* context) {
    NfcApp* instance = context;

    widget_reset(instance->widget);
}
