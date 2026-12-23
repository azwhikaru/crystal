#include <locale/locale_strings.h>
#include "../flip_tdi_app_i.h"
#include "../helpers/flip_tdi_types.h"

void flip_tdi_scene_about_widget_callback(GuiButtonType result, InputType type, void* context) {
    furi_assert(context);

    FlipTDIApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void flip_tdi_scene_about_on_enter(void* context) {
    furi_assert(context);

    FlipTDIApp* app = context;
    FuriString* temp_str = furi_string_alloc();
    furi_string_printf(temp_str, "\e#%s\n", L10N(UiInformation));

    furi_string_cat_printf(temp_str, L10N(UiVersion), FAP_VERSION);
    furi_string_cat_printf(temp_str, L10N(UiDevelopedBy), FLIP_TDI_DEVELOPED);
    furi_string_cat_printf(temp_str, L10N(UiGithub), FLIP_TDI_GITHUB);

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiDescription));
    furi_string_cat_printf(temp_str, "%s", L10N(UiEmulatorFT232H));

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiWhatItCanDo));
    furi_string_cat_printf(temp_str, "%s", L10N(UiEmulateFT232HVCPMode));
    furi_string_cat_printf(temp_str, "%s", L10N(UiEmulateFT232HAsyncBitbangModeMaxFreq));
    furi_string_cat_printf(temp_str, "%s", L10N(UiEmulateFT232HSyncBitbangModeMaxFreq));
    furi_string_cat_printf(temp_str, "%s", L10N(UiEmulateFT232HMPSSEModeMaxFreq70kHz));
    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiEmulateFT232HSPIModeHalfDuplexFix));

    widget_add_text_box_element(app->widget, 0, 0, 128, 14, AlignCenter, AlignBottom, L10N_VERBATIM("\e#\e!                                                       \e!\n"), false);
    widget_add_text_box_element_ref(app->widget, 0, 2, 128, 14, AlignCenter, AlignBottom, L10N_REF(UiFlipTDI), true);
    widget_add_text_scroll_element(app->widget, 0, 16, 128, 48, furi_string_get_cstr(temp_str));
    furi_string_free(temp_str);

    view_dispatcher_switch_to_view(app->view_dispatcher, FlipTDIViewWidget);
}

bool flip_tdi_scene_about_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void flip_tdi_scene_about_on_exit(void* context) {
    furi_assert(context);

    FlipTDIApp* app = context;
    // Clear views
    widget_reset(app->widget);
}
