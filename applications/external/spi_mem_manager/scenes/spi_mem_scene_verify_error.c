#include <locale/locale_strings.h>
#include "../spi_mem_app_i.h"

static void spi_mem_scene_verify_error_widget_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    SPIMemApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void spi_mem_scene_verify_error_on_enter(void* context) {
    SPIMemApp* app = context;
    widget_add_button_element_ref(app->widget, GuiButtonTypeLeft, L10N_REF(UiBack), spi_mem_scene_verify_error_widget_callback, app);
    widget_add_string_element_ref(app->widget, 64, 10, AlignCenter, AlignBottom, FontPrimary, L10N_REF(UiVerificationError));
    widget_add_string_element_ref(app->widget, 64, 22, AlignCenter, AlignBottom, FontSecondary, L10N_REF(UiDataMismatch));
    view_dispatcher_switch_to_view(app->view_dispatcher, SPIMemViewWidget);
}

bool spi_mem_scene_verify_error_on_event(void* context, SceneManagerEvent event) {
    SPIMemApp* app = context;
    bool success = false;
    if(event.type == SceneManagerEventTypeBack) {
        success = true;
        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, SPIMemSceneChipDetect);
    } else if(event.type == SceneManagerEventTypeCustom) {
        success = true;
        if(event.event == GuiButtonTypeLeft) {
            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, SPIMemSceneChipDetect);
        }
    }
    return success;
}
void spi_mem_scene_verify_error_on_exit(void* context) {
    SPIMemApp* app = context;
    widget_reset(app->widget);
}
