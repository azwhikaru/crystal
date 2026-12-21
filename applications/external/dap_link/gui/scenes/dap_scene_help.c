#include <locale/locale_strings.h>
#include "../dap_gui_i.h"

void dap_scene_help_on_enter(void* context) {
    DapGuiApp* app = context;
    DapConfig* config = dap_app_get_config(app->dap_app);
    FuriString* string = furi_string_alloc();

    furi_string_cat(string, L10N(UiCMSISDAPDAPLinkV2));
    furi_string_cat_printf(string, L10N(UiSerial), dap_app_get_serial(app->dap_app));
    furi_string_cat(
        string,
        L10N(UiPinoutSWD));

    switch(config->swd_pins) {
    case DapSwdPinsPA7PA6:
        furi_string_cat(
            string,
            L10N(UiSWC2A7SWD3A6));
        break;
    case DapSwdPinsPA14PA13:
        furi_string_cat(
            string,
            L10N(UiSWC10SWCSWD12SIO));
        break;
    default:
        break;
    }

    furi_string_cat(string, L10N_VERBATIM("\e#JTAG:\r\n"));
    switch(config->swd_pins) {
    case DapSwdPinsPA7PA6:
        furi_string_cat(
            string,
            L10N(UiTCK2A7TMS3A6RST));
        break;
    case DapSwdPinsPA14PA13:
        furi_string_cat(
            string,
            L10N(UiRST4A4TDO5B3TDI));
        break;
    default:
        break;
    }

    furi_string_cat(string, L10N_VERBATIM("\e#UART:\r\n"));
    switch(config->uart_pins) {
    case DapUartTypeUSART1:
        if(config->uart_swap == DapUartTXRXNormal) {
            furi_string_cat(
                string,
                L10N(UiTX13TXRX14RX));
        } else {
            furi_string_cat(
                string,
                L10N(UiRX13TXTX14RX));
        }
        break;
    case DapUartTypeLPUART1:
        if(config->uart_swap == DapUartTXRXNormal) {
            furi_string_cat(
                string,
                L10N(UiTX15C1RX16C0));
        } else {
            furi_string_cat(
                string,
                L10N(UiRX15C1TX16C0));
        }
        break;
    default:
        break;
    }

    widget_add_text_scroll_element(app->widget, 0, 0, 128, 64, furi_string_get_cstr(string));
    furi_string_free(string);
    view_dispatcher_switch_to_view(app->view_dispatcher, DapGuiAppViewWidget);
}

bool dap_scene_help_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void dap_scene_help_on_exit(void* context) {
    DapGuiApp* app = context;
    widget_reset(app->widget);
}
