#include <locale/locale_strings.h>
#include "../dap_gui_i.h"

#define DAP_VERSION_APP "0.1.0"
#define DAP_DEVELOPED   "Dr_Zlo"
#define DAP_GITHUB      "https://github.com/flipperdevices/flipperzero-good-faps"

void dap_scene_about_on_enter(void* context) {
    DapGuiApp* app = context;

    FuriString* temp_str;
    temp_str = furi_string_alloc();
    furi_string_printf(temp_str, "\e#%s\n", L10N(UiInformation));

    furi_string_cat_printf(temp_str, L10N(UiVersion), DAP_VERSION_APP);
    furi_string_cat_printf(temp_str, L10N(UiDevelopedBy), DAP_DEVELOPED);
    furi_string_cat_printf(temp_str, L10N(UiGithub), DAP_GITHUB);

    furi_string_cat_printf(temp_str, "\e#%s\n", L10N(UiDescription));
    furi_string_cat_printf(
        temp_str, "%s", L10N(UiCMSISDAPDebuggerBasedOnFreeDAP));

    furi_string_cat_printf(
        temp_str,
        "%s", L10N(UiSupportedProtocolsSWDJTAGUARTDAPV1));

    widget_add_text_box_element(app->widget, 0, 0, 128, 14, AlignCenter, AlignBottom, L10N_VERBATIM("\e#\e!                                                      \e!\n"), false);
    widget_add_text_box_element_ref(app->widget, 0, 2, 128, 14, AlignCenter, AlignBottom, L10N_REF(UiDAPLink), true);
    widget_add_text_scroll_element(app->widget, 0, 16, 128, 48, furi_string_get_cstr(temp_str));
    furi_string_free(temp_str);

    view_dispatcher_switch_to_view(app->view_dispatcher, DapGuiAppViewWidget);
}

bool dap_scene_about_on_event(void* context, SceneManagerEvent event) {
    DapGuiApp* app = context;
    bool consumed = false;
    UNUSED(app);
    UNUSED(event);

    return consumed;
}

void dap_scene_about_on_exit(void* context) {
    DapGuiApp* app = context;

    // Clear views
    widget_reset(app->widget);
}
