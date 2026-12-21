#include <locale/locale_strings.h>
#include "uv_meter_app_i.hpp"

void uv_meter_scene_help_on_enter(void* context) {
    furi_assert(context);
    auto* app = static_cast<UVMeterApp*>(context);
    widget_reset(app->widget);
    FuriString* tmp_string = furi_string_alloc();

    furi_string_cat_str(tmp_string, L10N(UiWiring));
    furi_string_cat_str(
        tmp_string,
        L10N(UiSCL16C0SDA15C13V3));
    furi_string_cat_str(tmp_string, L10N(UiUsage));
    furi_string_cat_str(
        tmp_string,
        L10N(UiMainUVValuesShownWithRawValue));
    furi_string_cat_str(
        tmp_string,
        L10N(UiDisclaimerInfoProvidedAsIsNotLiable));

    widget_add_text_scroll_element(app->widget, 0, 0, 128, 64, furi_string_get_cstr(tmp_string));

    furi_string_free(tmp_string);
    view_dispatcher_switch_to_view(app->view_dispatcher, UVMeterViewWidget);
}

bool uv_meter_scene_help_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}
void uv_meter_scene_help_on_exit(void* context) {
    furi_assert(context);
    auto* app = static_cast<UVMeterApp*>(context);
    widget_reset(app->widget);
}