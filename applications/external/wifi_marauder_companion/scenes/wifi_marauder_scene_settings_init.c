#include <locale/locale_strings.h>
#include "../wifi_marauder_app_i.h"

const char* Y = "Y";
const char* N = "N";

#define PROMPT_PCAPS 0
#define PROMPT_LOGS  1

void wifi_marauder_scene_settings_init_widget_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    WifiMarauderApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void wifi_marauder_scene_settings_init_setup_widget(WifiMarauderApp* app) {
    Widget* widget = app->widget;

    widget_reset(widget);

    widget_add_button_element_ref(widget, GuiButtonTypeLeft, L10N_REF(UiNo), wifi_marauder_scene_settings_init_widget_callback, app);
    widget_add_button_element_ref(widget, GuiButtonTypeRight, L10N_REF(UiYes), wifi_marauder_scene_settings_init_widget_callback, app);

    if(app->which_prompt == PROMPT_PCAPS) {
        widget_add_string_element_ref(widget, 0, 0, AlignLeft, AlignTop, FontPrimary, L10N_REF(UiSavePcaps));
        do {
        FuriString* localized_text = furi_string_alloc_printf(L10N(UiWithCompatibleMarauderFirmwareCapturesPCAPsCan), MARAUDER_APP_FOLDER_USER_PCAPS);
        widget_add_text_scroll_element(widget, 0, 12, 128, 38, furi_string_get_cstr(localized_text));
        furi_string_free(localized_text);
    } while(false);
    } else {
        widget_add_string_element_ref(widget, 0, 0, AlignLeft, AlignTop, FontPrimary, L10N_REF(UiSaveLogs));
        do {
        FuriString* localized_text = furi_string_alloc_printf(L10N(UiThisAppCanSaveConsoleOutputLogs), MARAUDER_APP_FOLDER_USER_LOGS);
        widget_add_text_scroll_element(widget, 0, 12, 128, 38, furi_string_get_cstr(localized_text));
        furi_string_free(localized_text);
    } while(false);
    }
}

void wifi_marauder_scene_settings_init_on_enter(void* context) {
    WifiMarauderApp* app = context;

    app->which_prompt = PROMPT_PCAPS;
    wifi_marauder_scene_settings_init_setup_widget(app);

    view_dispatcher_switch_to_view(app->view_dispatcher, WifiMarauderAppViewWidget);
}

bool wifi_marauder_scene_settings_init_on_event(void* context, SceneManagerEvent event) {
    WifiMarauderApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        // get which button press: "Yes" or "No"
        if(event.event == GuiButtonTypeRight) {
            // Yes
            if(app->which_prompt == PROMPT_PCAPS) {
                app->ok_to_save_pcaps = true;
            } else {
                app->ok_to_save_logs = true;
            }
        } else if(event.event == GuiButtonTypeLeft) {
            // No
            if(app->which_prompt == PROMPT_PCAPS) {
                app->ok_to_save_pcaps = false;
            } else {
                app->ok_to_save_logs = false;
            }
        }

        // save setting to file, load next widget or scene
        if(app->which_prompt == PROMPT_PCAPS) {
            if(storage_file_open(
                   app->save_pcap_setting_file,
                   SAVE_PCAP_SETTING_FILEPATH,
                   FSAM_WRITE,
                   FSOM_CREATE_ALWAYS)) {
                const char* ok = app->ok_to_save_pcaps ? Y : N;
                storage_file_write(app->save_pcap_setting_file, ok, sizeof(ok));
            } else {
                dialog_message_show_storage_error_ref(app->dialogs, L10N_REF(UiCannotSaveSettings));
            }
            storage_file_close(app->save_pcap_setting_file);
            // same scene, different-looking widget
            app->which_prompt = PROMPT_LOGS;
            wifi_marauder_scene_settings_init_setup_widget(app);
        } else {
            if(storage_file_open(
                   app->save_logs_setting_file,
                   SAVE_LOGS_SETTING_FILEPATH,
                   FSAM_WRITE,
                   FSOM_CREATE_ALWAYS)) {
                const char* ok = app->ok_to_save_logs ? Y : N;
                storage_file_write(app->save_logs_setting_file, ok, sizeof(ok));
            } else {
                dialog_message_show_storage_error_ref(app->dialogs, L10N_REF(UiCannotSaveSettings));
            }
            storage_file_close(app->save_logs_setting_file);
            // go back to start scene (main menu)
            app->need_to_prompt_settings_init = false;
            scene_manager_previous_scene(app->scene_manager);
        }
        consumed = true;
    }

    return consumed;
}

void wifi_marauder_scene_settings_init_on_exit(void* context) {
    WifiMarauderApp* app = context;
    widget_reset(app->widget);
    if(storage_file_is_open(app->save_pcap_setting_file)) {
        storage_file_close(app->save_pcap_setting_file);
    }
    if(storage_file_is_open(app->save_logs_setting_file)) {
        storage_file_close(app->save_logs_setting_file);
    }
}
