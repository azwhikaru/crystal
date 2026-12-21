#include <locale/locale_strings.h>
#include "../pocsag_pager_app_i.h"
#include "../helpers/pocsag_pager_types.h"

void pocsag_pager_scene_about_widget_callback(GuiButtonType result, InputType type, void* context) {
    POCSAGPagerApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void pocsag_pager_scene_about_on_enter(void* context) {
    POCSAGPagerApp* app = context;

    FuriString* temp_str;
    temp_str = furi_string_alloc();
    furi_string_printf(temp_str, "\e#%s\n", L10N(UiInformation));

    furi_string_cat_printf(temp_str, L10N(UiVersion), PCSG_VERSION_APP);
    furi_string_cat_printf(temp_str, L10N(UiDevelopedBy), PCSG_DEVELOPED);
    furi_string_cat_printf(temp_str, L10N(UiGithub), PCSG_GITHUB);

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiDescription));
    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiReceivingPOCSAGPagerMessagesDefaultFrequencyIs));

    furi_string_cat_printf(
        temp_str, "%s", L10N(UiSupportedProtocolsPOCSAG512POCSAG1200POCSAG));

    widget_add_text_box_element(app->widget, 0, 0, 128, 14, AlignCenter, AlignBottom, L10N_VERBATIM("\e#\e!                                                      \e!\n"), false);
    widget_add_text_box_element_ref(app->widget, 0, 2, 128, 14, AlignCenter, AlignBottom, L10N_REF(UiPOCSAGPager), true);
    widget_add_text_scroll_element(app->widget, 0, 16, 128, 50, furi_string_get_cstr(temp_str));
    furi_string_free(temp_str);

    view_dispatcher_switch_to_view(app->view_dispatcher, POCSAGPagerViewWidget);
}

bool pocsag_pager_scene_about_on_event(void* context, SceneManagerEvent event) {
    POCSAGPagerApp* app = context;
    bool consumed = false;
    UNUSED(app);
    UNUSED(event);

    return consumed;
}

void pocsag_pager_scene_about_on_exit(void* context) {
    POCSAGPagerApp* app = context;

    // Clear views
    widget_reset(app->widget);
}
