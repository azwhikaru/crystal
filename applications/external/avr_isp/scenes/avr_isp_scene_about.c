#include <locale/locale_strings.h>
#include "../avr_isp_app_i.h"
#include "../helpers/avr_isp_types.h"

void avr_isp_scene_about_widget_callback(GuiButtonType result, InputType type, void* context) {
    furi_assert(context);

    AvrIspApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void avr_isp_scene_about_on_enter(void* context) {
    furi_assert(context);

    AvrIspApp* app = context;
    FuriString* temp_str = furi_string_alloc();
    furi_string_printf(temp_str, "\e#%s\n", L10N(UiInformation));

    furi_string_cat_printf(temp_str, L10N(UiVersion), AVR_ISP_VERSION_APP);
    furi_string_cat_printf(temp_str, L10N(UiDevelopedBy), AVR_ISP_DEVELOPED);
    furi_string_cat_printf(temp_str, L10N(UiGithub), AVR_ISP_GITHUB);

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiDescription));
    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiThisApplicationIsAnAVRInSystem));

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiWhatItCanDo));
    furi_string_cat_printf(temp_str, "%s", L10N(UiCreateADumpOfYourChipOn));
    furi_string_cat_printf(temp_str, "%s", L10N(UiFlashYourChipFirmwareFromTheSD));
    furi_string_cat_printf(temp_str, "%s", L10N(UiActAsAWiredUSBISPUsing));

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiSupportedChipSeries));
    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiExampleCommandForAvrdudeFlashingAvrdudeExe));
    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiWherePM328pBrandOfYourChip));

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiInfo));
    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiATtinyXXXXATmegaXXXXAT43UxxxAT76C711AT86RF401AT9));

    furi_string_cat_printf(
        temp_str, "%s", L10N(UiForAMoreDetailedListOfSupported));

    widget_add_text_box_element(app->widget, 0, 0, 128, 14, AlignCenter, AlignBottom, L10N_VERBATIM("\e#\e!                                                      \e!\n"), false);
    widget_add_text_box_element_ref(app->widget, 0, 2, 128, 14, AlignCenter, AlignBottom, L10N_REF(UiISPProgrammer), true);
    widget_add_text_scroll_element(app->widget, 0, 16, 128, 48, furi_string_get_cstr(temp_str));
    furi_string_free(temp_str);

    view_dispatcher_switch_to_view(app->view_dispatcher, AvrIspViewWidget);
}

bool avr_isp_scene_about_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void avr_isp_scene_about_on_exit(void* context) {
    furi_assert(context);

    AvrIspApp* app = context;
    // Clear views
    widget_reset(app->widget);
}
