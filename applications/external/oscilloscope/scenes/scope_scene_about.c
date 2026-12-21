#include "../scope_app_i.h"

void scope_scene_about_widget_callback(GuiButtonType result, InputType type, void* context) {
    ScopeApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void scope_scene_about_on_enter(void* context) {
    ScopeApp* app = context;

    FuriString* text = furi_string_alloc_printf(
        L10N(Information), FAP_VERSION, S_DEVELOPED, S_GITHUB);
    widget_add_text_box_element_ref(
        app->widget, 2, 1, 124, 12, AlignCenter, AlignTop, L10N_REF(InfoTitle), false);
    widget_add_text_scroll_element(app->widget, 2, 15, 126, 49, furi_string_get_cstr(text));
    furi_string_free(text);

    view_dispatcher_switch_to_view(app->view_dispatcher, ScopeViewWidget);
}

bool scope_scene_about_on_event(void* context, SceneManagerEvent event) {
    ScopeApp* app = context;
    bool consumed = false;
    UNUSED(app);
    UNUSED(event);
    return consumed;
}

void scope_scene_about_on_exit(void* context) {
    ScopeApp* app = context;
    // Clear views
    widget_reset(app->widget);
}
