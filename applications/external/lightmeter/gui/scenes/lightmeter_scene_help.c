#include "../../lightmeter.h"

void lightmeter_scene_help_on_enter(void* context) {
    LightMeterApp* app = context;

    widget_add_text_scroll_element_ref(app->widget, 3, 2, 119, 62, L10N_REF(HelpBody));

    view_dispatcher_switch_to_view(app->view_dispatcher, LightMeterAppViewHelp);
}

bool lightmeter_scene_help_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void lightmeter_scene_help_on_exit(void* context) {
    LightMeterApp* app = context;

    widget_reset(app->widget);
}
