#include "../weather_station_app_i.h"
#include "../helpers/weather_station_types.h"

void weather_station_scene_about_widget_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    WeatherStationApp* app = context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

void weather_station_scene_about_on_enter(void* context) {
    WeatherStationApp* app = context;

    FuriString* body = furi_string_alloc_printf("\e#%s\n", L10N(Information));
    furi_string_cat_printf(body, L10N(VersionLine), FAP_VERSION);
    furi_string_cat_printf(body, L10N(AuthorLine), WS_DEVELOPED);
    furi_string_cat_printf(body, L10N(ProjectLine), WS_GITHUB);
    furi_string_cat_printf(body, "\e#%s\n", L10N(Description));
    furi_string_cat(body, L10N(DescriptionBody));
    furi_string_cat_printf(body, "\e#%s\n", L10N(SupportedProtocols));

    for(size_t index = 0;; ++index) {
        const char* name =
            subghz_environment_get_protocol_name_registry(app->txrx->environment, index);
        if(!name) break;
        furi_string_cat_printf(body, "%s\n", name);
    }

    widget_add_string_element_ref(
        app->widget, 64, 2, AlignCenter, AlignTop, FontCompact, L10N_REF(Title));
    widget_add_line_element(app->widget, 3, 15, 124, 15);
    widget_add_text_scroll_element(app->widget, 3, 18, 119, 46, furi_string_get_cstr(body));
    furi_string_free(body);

    view_dispatcher_switch_to_view(app->view_dispatcher, WeatherStationViewWidget);
}

bool weather_station_scene_about_on_event(void* context, SceneManagerEvent event) {
    WeatherStationApp* app = context;
    bool consumed = false;
    UNUSED(app);
    UNUSED(event);

    return consumed;
}

void weather_station_scene_about_on_exit(void* context) {
    WeatherStationApp* app = context;

    // Clear views
    widget_reset(app->widget);
}
