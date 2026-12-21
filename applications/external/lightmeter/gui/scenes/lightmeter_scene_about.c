#include "../../lightmeter.h"

void lightmeter_scene_about_widget_callback(GuiButtonType result, InputType type, void* context) {
    LightMeterApp* app = context;

    UNUSED(app);
    UNUSED(result);
    UNUSED(type);
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void lightmeter_scene_about_on_enter(void* context) {
    LightMeterApp* app = context;

    FuriString* body = furi_string_alloc_printf("\e#%s\n", L10N(Information));
    furi_string_cat_printf(body, L10N(VersionLine), LM_VERSION_APP);
    furi_string_cat_printf(body, L10N(AuthorLine), LM_DEVELOPED);
    furi_string_cat_printf(body, L10N(ProjectLine), LM_GITHUB);
    furi_string_cat(body, L10N(Description));

    widget_add_string_element_ref(
        app->widget, 64, 2, AlignCenter, AlignTop, FontCompact, L10N_REF(Title));
    widget_add_line_element(app->widget, 3, 15, 124, 15);
    widget_add_text_scroll_element(app->widget, 3, 18, 119, 46, furi_string_get_cstr(body));
    furi_string_free(body);

    view_dispatcher_switch_to_view(app->view_dispatcher, LightMeterAppViewAbout);
}

bool lightmeter_scene_about_on_event(void* context, SceneManagerEvent event) {
    LightMeterApp* app = context;

    bool consumed = false;
    UNUSED(app);
    UNUSED(event);

    return consumed;
}

void lightmeter_scene_about_on_exit(void* context) {
    LightMeterApp* app = context;

    // Clear views
    widget_reset(app->widget);
}
