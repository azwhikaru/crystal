#include <locale/locale_strings.h>
#include "../lfrfid_i.h"

void lfrfid_scene_raw_info_on_enter(void* context) {
    LfRfid* app = context;
    Widget* widget = app->widget;

    if(storage_sd_status(app->storage) != FSE_OK) {
        widget_add_icon_element(widget, 83, 22, &I_WarningDolphinFlip_45x42);
        widget_add_string_element_ref(
            widget, 64, 0, AlignCenter, AlignTop, FontPrimary, L10N_REF(LfrfidNoSDCard));
        widget_add_string_multiline_element_ref(
            widget,
            0,
            13,
            AlignLeft,
            AlignTop,
            FontSecondary,
            L10N_REF(LfrfidInsertAnSDCardToUseThis));

    } else {
        widget_add_text_box_element_ref(
            widget,
            0,
            0,
            128,
            64,
            AlignLeft,
            AlignTop,
            L10N_REF(LfrfidRAWRFIDDataReader1HoldCard),
            false);

        widget_add_button_element_ref(
            widget, GuiButtonTypeCenter, L10N_REF(CommonOK), lfrfid_widget_callback, app);
    }

    view_dispatcher_switch_to_view(app->view_dispatcher, LfRfidViewWidget);
}

bool lfrfid_scene_raw_info_on_event(void* context, SceneManagerEvent event) {
    LfRfid* app = context;
    SceneManager* scene_manager = app->scene_manager;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeBack) {
        consumed = true;
        scene_manager_search_and_switch_to_previous_scene(scene_manager, LfRfidSceneExtraActions);
    } else if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        if(event.event == GuiButtonTypeCenter) {
            scene_manager_next_scene(scene_manager, LfRfidSceneRawRead);
        } else if(event.event == GuiButtonTypeLeft) {
            scene_manager_search_and_switch_to_previous_scene(
                scene_manager, LfRfidSceneExtraActions);
        }
    }

    return consumed;
}

void lfrfid_scene_raw_info_on_exit(void* context) {
    LfRfid* app = context;
    widget_reset(app->widget);
}
