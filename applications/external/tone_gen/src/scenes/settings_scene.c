#include <locale/locale_strings.h>
#include <gui/modules/variable_item_list.h>

#include "settings_scene.h"
#include "../app_context.h"
#include "../tone_gen.h"
#include "../utils/linked_list.h"

// Not actively used in this instance.
void menu_callback_settings_scene(void* context, uint32_t index) {
    UNUSED(context);
    UNUSED(index);
}

static const LocaleResource wave_names[] = {[SINE] = L10N_REF(Sine), [SQUARE] = L10N_REF(Square)};
static void wave_type_option_change(VariableItem* item) {
    struct AppContext_t* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, wave_names[index]);
    ((struct ToneData_t*)app->additionalData)->waveType = index;
}

// Since the max number of options for variable item lists is
// the size of an 8-bit integer, we need to limit the max
// number of steps. In this case, we limit it to 241 total
// steps available, incrementing in steps of 10.
#define MIN_FREQ             100
#define MAX_FREQ             2500
#define FREQ_STEPS           10
#define INDEX_TO_FREQ(index) (uint16_t)((index * FREQ_STEPS) + MIN_FREQ)
#define FREQ_TO_INDEX(freq)  (uint8_t)((freq - MIN_FREQ) / FREQ_STEPS)
static void frequency_option_change(VariableItem* item) {
    struct AppContext_t* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    ((struct ToneData_t*)app->additionalData)->frequency = INDEX_TO_FREQ(index);
    char frequency_text[12];
    snprintf(frequency_text, sizeof(frequency_text), L10N(FrequencyValue),
             (unsigned)((struct ToneData_t*)app->additionalData)->frequency);
    variable_item_set_current_value_text(item, frequency_text);
}

static void volume_option_change(VariableItem* item) {
    struct AppContext_t* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    ((struct ToneData_t*)app->additionalData)->volume = ((float)(index)) / 10.0f;
    char volume_text[6];
    snprintf(volume_text, sizeof(volume_text), "%u%%", (unsigned)index * 10u);
    variable_item_set_current_value_text(item, volume_text);
}

/** resets the menu, gives it content, callbacks and selection enums */
void scene_on_enter_settings_scene(void* context) {
    FURI_LOG_I(TAG, "scene_on_enter_settings_scene");
    struct AppContext_t* app = (struct AppContext_t*)context;

    // Setup our menu
    FURI_LOG_D(TAG, "Adding view menu");
    struct View_t* variableItemListView = app->activeViews[ToneGenAppView_VariableItemList];

    // Set the currently active view
    variable_item_list_reset(variableItemListView->viewData);

    FURI_LOG_D(TAG, "Adding options for settings");
    // Wave type setting
    VariableItem* item = variable_item_list_add_ref(
        variableItemListView->viewData,
        L10N_REF(Waveform),
        COUNT_OF(wave_names),
        wave_type_option_change,
        app);
    variable_item_set_current_value_index(
        item, ((struct ToneData_t*)app->additionalData)->waveType);
    wave_type_option_change(item);

    // Frequency setting
    item = variable_item_list_add_ref(
        variableItemListView->viewData,
        L10N_REF(Frequency),
        FREQ_TO_INDEX(MAX_FREQ) + 1,
        frequency_option_change,
        app);
    variable_item_set_current_value_index(
        item, FREQ_TO_INDEX(((struct ToneData_t*)app->additionalData)->frequency));

    char frequency_text[12];
    snprintf(frequency_text, sizeof(frequency_text), L10N(FrequencyValue),
             (unsigned)((struct ToneData_t*)app->additionalData)->frequency);
    variable_item_set_current_value_text(item, frequency_text);

    // Volume setting
    item = variable_item_list_add_ref(
        variableItemListView->viewData, L10N_REF(Volume), 11, volume_option_change, app);
    variable_item_set_current_value_index(
        item, (uint8_t)(((struct ToneData_t*)app->additionalData)->volume * 10.0f));

    char volume_text[6];
    snprintf(volume_text, sizeof(volume_text), "%u%%",
             (unsigned)variable_item_get_current_value_index(item) * 10u);
    variable_item_set_current_value_text(item, volume_text);

    view_dispatcher_switch_to_view(app->view_dispatcher, ToneGenAppView_VariableItemList);
}

// Not actively used in this instance.
bool scene_on_event_settings_scene(void* context, SceneManagerEvent event) {
    FURI_LOG_I(TAG, "scene_on_event_settings_scene");
    UNUSED(context);
    UNUSED(event);
    return false;
}

void scene_on_exit_settings_scene(void* context) {
    FURI_LOG_I(TAG, "scene_on_exit_settings_scene");
    UNUSED(context);
}
