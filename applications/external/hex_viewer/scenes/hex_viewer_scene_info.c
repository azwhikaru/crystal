#include "../hex_viewer.h"

static void hex_viewer_scene_info_back(GuiButtonType button, InputType type, void* context) {
    HexViewer* app = context;
    if(button == GuiButtonTypeLeft && type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, GuiButtonTypeLeft);
    }
}

void hex_viewer_scene_info_on_enter(void* context) {
    HexViewer* app = context;
    FuriString* details = furi_string_alloc_printf(
        L10N(Info),
        (unsigned long)app->model->file_size,
        (unsigned long)app->model->file_size,
        furi_string_get_cstr(app->file_path));

    widget_add_icon_element(app->info, 3, 1, &I_hex_10px);
    widget_add_string_element_ref(app->info, 17, 1, AlignLeft, AlignTop, FontPrimary, L10N_REF(InfoHeading));
    widget_add_text_scroll_element(app->info, 3, 14, 122, 35, furi_string_get_cstr(details));
    widget_add_button_element_ref(
        app->info, GuiButtonTypeLeft, L10N_REF(Back), hex_viewer_scene_info_back, app);
    furi_string_free(details);

    view_dispatcher_switch_to_view(app->view_dispatcher, HexViewerViewIdInfo);
}

bool hex_viewer_scene_info_on_event(void* context, SceneManagerEvent event) {
    HexViewer* app = context;
    if(event.type == SceneManagerEventTypeCustom && event.event == GuiButtonTypeLeft) {
        return scene_manager_previous_scene(app->scene_manager);
    }
    return false;
}

void hex_viewer_scene_info_on_exit(void* context) {
    HexViewer* app = context;
    widget_reset(app->info);
}
