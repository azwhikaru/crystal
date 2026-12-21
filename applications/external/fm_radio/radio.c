#include <locale/locale_strings.h>
/**
 *
 * @author Coolshrimp - CoolshrimpModz.com
 *
 * @brief FM Radio using the TEA5767 FM radio chip.
 * @version 1.1
 * @date 2023-09-29
 * 
 * @copyright GPLv3
 */

#include <furi.h>
#include <furi_hal.h>
#include <stdint.h>
#include <gui/gui.h>
#include <gui/view.h>
#include <gui/elements.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/widget.h>
#include <gui/modules/variable_item_list.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <stdbool.h> // for true/false
#include <stdint.h> // for uint8_t, size_t
#include <stdio.h> // for snprintf
#include <math.h> // for fabsf
#include "TEA5767/TEA5767.h"
#include <gui/icon_i.h>
#include "fm_radio_icons.h"

// Define macros for easier management
#define BACKLIGHT_ALWAYS_ON
#define TAG "FM_Radio"

// Declare global variables
uint8_t volume_values[] = {0, 1};
static const LocaleResource volume_names[] = {L10N_REF(Playing), L10N_REF(Muted)};
bool current_volume = 0; // Receiver mute state
int* signal_strength; // Signal strength (unused, consider removing or implementing)
uint8_t tea5767_registers[5];
uint32_t current_station_index = 0; // Default to the first frequency

// Station struct to hold frequency and station name
struct Station {
    float frequency;
    char* name;
};

#define NUM_VOLUME_VALUES (sizeof(volume_values) / sizeof(volume_values[0]))
#define NUM_STATIONS      (sizeof(stations) / sizeof(stations[0]))

// Array of Stations
struct Station stations[] = {
    {88.1, "CIND Indie 88"},
    {88.9, "CIRV Portuguese"},
    {89.5, "CIUT FM"},
    {89.7, "89.7 K-Love"},
    {90.3, "Ici Musique"},
    {91.1, "JAZZ.FM91"},
    {92.3, "Zeta 92"},
    {92.5, "KiSS Radio"},
    {93.1, "Easy 93.1"},
    {93.5, "93.5 Today"},
    {93.9, "Urbana FM"},
    {94.1, "CBC Music"},
    {94.5, "Star 94.5"},
    {95.7, "Ritmo 95.7"},
    {95.9, "KX96"},
    {96.3, "Classical 96.3"},
    {96.5, "Power 96"},
    {97.3, "Hits 97.3"},
    {98.1, "CHFI"},
    {98.3, "Mix 98.3"},
    {98.7, "Flow 98.7"},
    {99.1, "99 Jamz"},
    {99.5, "Viva FM"},
    {99.9, "99.9 Kiss Country"},
    {100.3, "Rumba FM"},
    {100.7, "Y100.7"},
    {101.1, "The Rock Station"},
    {101.3, "CMR Diversity"},
    {101.5, "101.5 Lite FM"},
    {102.1, "102.1 Edge"},
    {102.7, "102.7 The Beach"},
    {103.5, "The Beat 103.5"},
    {103.9, "Proud FM"},
    {104.5, "CHUM"},
    {105.1, "HOT 105"},
    {105.5, "VIBE1055 FM"},
    {106.5, "106.5 Elmnt"},
    {106.7, "106.7 El Zol"},
    {107.1, "Q107"},
    {107.5, "Amor 107.5"},
};

// Enumerations for submenu and view indices
typedef enum {
    MyAppSubmenuIndexConfigure,
    MyAppSubmenuIndexFlipTheWorld,
    MyAppSubmenuIndexAbout,
} MyAppSubmenuIndex;

typedef enum {
    MyAppViewSubmenu,
    MyAppViewConfigure,
    MyAppViewFlipTheWorld,
    MyAppViewAbout,
} MyAppView;

// Define a struct to hold the application's components
typedef struct {
    ViewDispatcher* view_dispatcher;
    NotificationApp* notifications;
    Submenu* submenu;
    VariableItemList* variable_item_list_config;
    View* view_flip_the_world;
    Widget* widget_about;
} MyApp;

// Define a model struct for your application
typedef struct {
    uint32_t current_station_index;
    uint8_t volume_index;
} MyModel;

// Callback for navigation events

uint32_t my_app_navigation_exit_callback(void* context) {
    UNUSED(context);
    uint8_t buffer[5]; // Create a buffer to hold the TEA5767 register values
    tea5767_sleep(buffer); // Call the tea5767_sleep function, passing the buffer as an argument
    return VIEW_NONE;
}

// Callback for navigating to the submenu
uint32_t my_app_navigation_submenu_callback(void* context) {
    UNUSED(context);
    return MyAppViewSubmenu;
}

// Callback for handling submenu selections
void my_app_submenu_callback(void* context, uint32_t index) {
    MyApp* app = (MyApp*)context;
    switch(index) {
    case MyAppSubmenuIndexConfigure:
        view_dispatcher_switch_to_view(app->view_dispatcher, MyAppViewConfigure);
        break;
    case MyAppSubmenuIndexFlipTheWorld:
        view_dispatcher_switch_to_view(app->view_dispatcher, MyAppViewFlipTheWorld);
        break;
    case MyAppSubmenuIndexAbout:
        view_dispatcher_switch_to_view(app->view_dispatcher, MyAppViewAbout);
        break;
    default:
        break;
    }
}

bool my_app_view_input_callback(InputEvent* event, void* context) {
    UNUSED(context);
    if(event->type == InputTypeShort && event->key == InputKeyLeft) {
        tea5767_seekDown();
        current_volume = 0;
        return true; // Event was handled
    } else if(event->type == InputTypeShort && event->key == InputKeyRight) {
        tea5767_seekUp();
        current_volume = 0;
        return true; // Event was handled
    } else if(event->type == InputTypeShort && event->key == InputKeyOk) {
        if(current_volume == 0) {
            tea5767_MuteOn();
            current_volume = 1;
        } else {
            tea5767_MuteOff();
            current_volume = 0;
        }
        return true; // Event was handled
    } else if(event->type == InputTypeShort && event->key == InputKeyUp) {
        // Increment the current station index and loop back if at the end
        current_station_index = (current_station_index + 1) % NUM_STATIONS;
        // Set the new frequency from the stations array
        tea5767_SetFreqMHz(stations[current_station_index].frequency);
        current_volume = 0;
        return true; // Event was handled
    } else if(event->type == InputTypeShort && event->key == InputKeyDown) {
        // Decrement the current station index and loop back if at the beginning
        if(current_station_index == 0) {
            current_station_index = NUM_STATIONS - 1;
        } else {
            current_station_index--;
        }
        // Set the new frequency from the stations array
        tea5767_SetFreqMHz(stations[current_station_index].frequency);
        current_volume = 0;
        return true; // Event was handled
    }
    return false; // Event was not handled
}

// Callback for handling frequency changes
void my_app_frequency_change(VariableItem* item) {
    MyApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    MyModel* model = view_get_model(app->view_flip_the_world);
    model->current_station_index = index;

    // Display the selected frequency value as text
    char frequency_display[16];
    snprintf(
        frequency_display,
        sizeof(frequency_display),
        L10N(FrequencyValue),
        (double)stations[(int)index].frequency);
    variable_item_set_current_value_text(item, frequency_display);
}

// Callback for handling volume changes
void my_app_volume_change(VariableItem* item) {
    MyApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(
        item, volume_names[index]); // Display the selected volume as text
    MyModel* model = view_get_model(app->view_flip_the_world);
    model->volume_index = index;
}

static const LocaleResource signal_quality[] = {
    L10N_REF(Poor), L10N_REF(Fair), L10N_REF(Good), L10N_REF(Excellent)};

void my_app_view_draw_callback(Canvas* canvas, void* model) {
    UNUSED(model);
    canvas_set_font(canvas, FontSecondary);
    elements_button_up(canvas, L10N(Presets));
    elements_button_down(canvas, L10N(Presets));
    elements_draw_fitted_text(canvas, 64, 1, AlignCenter, AlignTop, 48, L10N(Title));

    uint8_t registers[5];
    struct RADIO_INFO info;
    if(tea5767_get_radio_info(registers, &info)) {
        char text[64];
        const struct Station* station = &stations[current_station_index];
        if(fabsf(station->frequency - info.frequency) < 0.05f) {
            elements_draw_fitted_text(canvas, 64, 13, AlignCenter, AlignTop, 124, station->name);
        }

        snprintf(text, sizeof(text), L10N(FrequencyValue), (double)info.frequency);
        elements_draw_fitted_text(canvas, 64, 26, AlignCenter, AlignTop, 124, text);

        size_t quality = MIN((unsigned)info.signalLevel / 4U, COUNT_OF(signal_quality) - 1U);
        snprintf(
            text,
            sizeof(text),
            L10N(Signal),
            locale_resource_text(signal_quality[quality]),
            info.signalLevel);
        elements_draw_fitted_text(canvas, 2, 39, AlignLeft, AlignTop, 60, text);
        const char* muted = info.muted ? L10N(Muted) : L10N(Playing);
        const char* output = info.stereo ? L10N(Mono) : L10N(Stereo);
        snprintf(text, sizeof(text), "%s %s", muted, output);
        elements_draw_fitted_text(canvas, 126, 39, AlignRight, AlignTop, 60, text);
    } else {
        elements_draw_fitted_text(canvas, 64, 19, AlignCenter, AlignTop, 124, L10N(Missing));
        elements_draw_fitted_text(canvas, 64, 34, AlignCenter, AlignTop, 124, L10N(Wiring));
    }

    elements_button_bounded(canvas, L10N(SeekDown), AlignLeft, 43);
    elements_button_bounded(canvas, current_volume ? L10N(Unmute) : L10N(Mute), AlignCenter, 42);
    elements_button_bounded(canvas, L10N(SeekUp), AlignRight, 43);
}

MyApp* my_app_alloc() {
    MyApp* app = (MyApp*)malloc(sizeof(MyApp));
    Gui* gui = furi_record_open(RECORD_GUI);
    // Initialize the view dispatcher
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(app->view_dispatcher, gui, ViewDispatcherTypeFullscreen);

    // Initialize the submenu
    app->submenu = submenu_alloc();
    submenu_add_item_ref(
        app->submenu, L10N_REF(Listen), MyAppSubmenuIndexFlipTheWorld, my_app_submenu_callback, app);
    submenu_add_item_ref(app->submenu, L10N_REF(About), MyAppSubmenuIndexAbout, my_app_submenu_callback, app);
    view_set_previous_callback(submenu_get_view(app->submenu), my_app_navigation_exit_callback);
    view_dispatcher_add_view(
        app->view_dispatcher, MyAppViewSubmenu, submenu_get_view(app->submenu));
    view_dispatcher_switch_to_view(app->view_dispatcher, MyAppViewSubmenu);

    // Initialize the variable item list for configuration
    app->variable_item_list_config = variable_item_list_alloc();
    variable_item_list_reset(app->variable_item_list_config);

    // Add frequency configuration
    VariableItem* frequency_item = variable_item_list_add_ref(
        app->variable_item_list_config, L10N_REF(FrequencySetting), NUM_STATIONS, my_app_frequency_change, app);

    uint32_t current_station_index = 0;
    variable_item_set_current_value_index(frequency_item, current_station_index);
    // Add volume configuration
    VariableItem* volume_item = variable_item_list_add_ref(
        app->variable_item_list_config,
        L10N_REF(VolumeSetting),
        COUNT_OF(volume_values),
        my_app_volume_change,
        app);
    uint8_t volume_index = 0;
    variable_item_set_current_value_index(volume_item, volume_index);
    view_set_previous_callback(
        variable_item_list_get_view(app->variable_item_list_config),
        my_app_navigation_submenu_callback);
    view_dispatcher_add_view(
        app->view_dispatcher,
        MyAppViewConfigure,
        variable_item_list_get_view(app->variable_item_list_config));

    // Initialize the view for flipping the world
    app->view_flip_the_world = view_alloc();
    view_set_draw_callback(app->view_flip_the_world, my_app_view_draw_callback);
    view_set_input_callback(app->view_flip_the_world, my_app_view_input_callback);
    view_set_previous_callback(app->view_flip_the_world, my_app_navigation_submenu_callback);
    view_allocate_model(app->view_flip_the_world, ViewModelTypeLockFree, sizeof(MyModel));
    MyModel* model = view_get_model(app->view_flip_the_world);
    model->current_station_index = current_station_index;
    model->volume_index = volume_index;
    view_dispatcher_add_view(
        app->view_dispatcher, MyAppViewFlipTheWorld, app->view_flip_the_world);

    // Initialize the widget for displaying information about the app
    app->widget_about = widget_alloc();
    widget_add_text_scroll_element_ref(
        app->widget_about, 2, 1, 126, 63, L10N_REF(Instructions));

    view_set_previous_callback(
        widget_get_view(app->widget_about), my_app_navigation_submenu_callback);
    view_dispatcher_add_view(
        app->view_dispatcher, MyAppViewAbout, widget_get_view(app->widget_about));
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
#ifdef BACKLIGHT_ALWAYS_ON
    notification_message(app->notifications, &sequence_display_backlight_enforce_on);
#endif
    return app;
}
// Free memory used by the application
void my_app_free(MyApp* app) {
#ifdef BACKLIGHT_ALWAYS_ON
    notification_message(app->notifications, &sequence_display_backlight_enforce_auto);
#endif
    furi_record_close(RECORD_NOTIFICATION);
    view_dispatcher_remove_view(app->view_dispatcher, MyAppViewAbout);
    widget_free(app->widget_about);
    view_dispatcher_remove_view(app->view_dispatcher, MyAppViewFlipTheWorld);
    view_free(app->view_flip_the_world);
    view_dispatcher_remove_view(app->view_dispatcher, MyAppViewConfigure);
    variable_item_list_free(app->variable_item_list_config);
    view_dispatcher_remove_view(app->view_dispatcher, MyAppViewSubmenu);
    submenu_free(app->submenu);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_GUI);
    free(app);
}
// Main function to start the application
int32_t my_fm_radio(void* p) {
    UNUSED(p);
    MyApp* app = my_app_alloc();
    view_dispatcher_run(app->view_dispatcher);
    my_app_free(app);
    return 0;
}
