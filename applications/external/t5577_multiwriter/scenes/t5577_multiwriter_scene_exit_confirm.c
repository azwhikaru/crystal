#include <locale/locale_strings.h>
#include "../t5577_multiwriter_i.h"

void t5577_multiwriter_scene_exit_confirm_on_enter(void* context) {
    LfRfid* app = context;
    Widget* widget = app->widget;

    widget_add_button_element_ref(widget, GuiButtonTypeLeft, L10N_REF(UiExit), t5577_multiwriter_widget_callback, app);
    widget_add_button_element_ref(widget, GuiButtonTypeRight, L10N_REF(UiStay), t5577_multiwriter_widget_callback, app);
    widget_add_string_element_ref(widget, 64, 19, AlignCenter, AlignBottom, FontPrimary, L10N_REF(UiExitToRFIDMenu));
    widget_add_string_element_ref(widget, 64, 31, AlignCenter, AlignBottom, FontSecondary, L10N_REF(UiAllUnsavedDataWillBeLost));

    view_dispatcher_switch_to_view(app->view_dispatcher, LfRfidViewWidget);
}

bool t5577_multiwriter_scene_exit_confirm_on_event(void* context, SceneManagerEvent event) {
    LfRfid* app = context;
    SceneManager* scene_manager = app->scene_manager;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeBack) {
        consumed = true; // Ignore Back button presses
    } else if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        if(event.event == GuiButtonTypeLeft) {
            scene_manager_search_and_switch_to_previous_scene(scene_manager, LfRfidSceneStart);
        } else if(event.event == GuiButtonTypeRight) {
            scene_manager_previous_scene(scene_manager);
        }
    }

    return consumed;
}

void t5577_multiwriter_scene_exit_confirm_on_exit(void* context) {
    LfRfid* app = context;
    widget_reset(app->widget);
}
