#include <locale/locale_strings.h>
#include "../uart_terminal_app_i.h"

void uart_terminal_scene_help_widget_callback(GuiButtonType result, InputType type, void* context) {
    UART_TerminalApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void uart_terminal_scene_help_on_enter(void* context) {
    UART_TerminalApp* app = context;

    FuriString* temp_str;
    temp_str = furi_string_alloc();
    furi_string_printf(
        temp_str,
        "%s", L10N(UiUARTTerminalForFlipperATCommandIs));
    furi_string_cat_printf(temp_str, "%s", L10N(UiPressBACKToReturn));

    widget_add_text_box_element(app->widget, 0, 0, 128, 14, AlignCenter, AlignBottom, L10N_VERBATIM("\e#\e!                                                      \e!\n"), false);
    widget_add_text_box_element_ref(app->widget, 0, 2, 128, 14, AlignCenter, AlignBottom, L10N_REF(UiUARTTerminal), true);
    widget_add_text_scroll_element(app->widget, 0, 16, 128, 48, furi_string_get_cstr(temp_str));
    furi_string_free(temp_str);

    view_dispatcher_switch_to_view(app->view_dispatcher, UART_TerminalAppViewHelp);
}

bool uart_terminal_scene_help_on_event(void* context, SceneManagerEvent event) {
    UART_TerminalApp* app = context;
    bool consumed = false;
    UNUSED(app);
    UNUSED(event);
    return consumed;
}

void uart_terminal_scene_help_on_exit(void* context) {
    UART_TerminalApp* app = context;
    // Clear views
    widget_reset(app->widget);
}
