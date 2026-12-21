#include <locale/locale_strings.h>
#include "../nfc_magic_app_i.h"

void nfc_magic_scene_write_confirm_widget_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    NfcMagicApp* instance = context;

    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(instance->view_dispatcher, result);
    }
}

void nfc_magic_scene_write_confirm_on_enter(void* context) {
    NfcMagicApp* instance = context;
    Widget* widget = instance->widget;

    widget_add_string_element_ref(widget, 3, 0, AlignLeft, AlignTop, FontPrimary, L10N_REF(UiRiskyOperation));
    widget_add_text_box_element_ref(widget, 0, 13, 128, 54, AlignLeft, AlignTop, L10N_REF(UiWritingToThisCardWillChangeManufacturer), true);
    widget_add_button_element_ref(widget, GuiButtonTypeCenter, L10N_REF(UiContinue), nfc_magic_scene_write_confirm_widget_callback, instance);
    widget_add_button_element_ref(widget, GuiButtonTypeLeft, L10N_REF(UiBack), nfc_magic_scene_write_confirm_widget_callback, instance);

    // Setup and start worker
    view_dispatcher_switch_to_view(instance->view_dispatcher, NfcMagicAppViewWidget);
}

bool nfc_magic_scene_write_confirm_on_event(void* context, SceneManagerEvent event) {
    NfcMagicApp* instance = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == GuiButtonTypeLeft) {
            consumed = scene_manager_previous_scene(instance->scene_manager);
        } else if(event.event == GuiButtonTypeCenter) {
            scene_manager_next_scene(instance->scene_manager, NfcMagicSceneWrite);
            consumed = true;
        }
    }
    return consumed;
}

void nfc_magic_scene_write_confirm_on_exit(void* context) {
    NfcMagicApp* instance = context;

    widget_reset(instance->widget);
}
