#include "init_deinit.h"
#include "input_event.h"
#include <locale/locale_strings.h>

#include "diskop.h"

#define AUDIO_MODES_COUNT 2

static void tracker_redraw_update_model(void* context) {
    FlizzerTrackerApp* tracker = context;

    view_commit_model(tracker->tracker_view->view, true);
}

TrackerView* tracker_view_alloc(FlizzerTrackerApp* tracker) {
    TrackerView* tracker_view = malloc(sizeof(TrackerView));
    tracker_view->view = view_alloc();
    tracker_view->context = tracker;
    view_set_context(tracker_view->view, tracker_view);
    view_allocate_model(tracker_view->view, ViewModelTypeLockFree, sizeof(TrackerViewModel));
    view_set_draw_callback(tracker_view->view, draw_callback);
    view_set_input_callback(tracker_view->view, input_callback);

    view_dispatcher_set_event_callback_context(tracker->view_dispatcher, tracker);
    view_dispatcher_set_tick_event_callback(
        tracker->view_dispatcher, tracker_redraw_update_model, 250);

    return tracker_view;
}

void tracker_view_free(TrackerView* tracker_view) {
    furi_assert(tracker_view);
    view_free(tracker_view->view);
    free(tracker_view);
}

uint8_t my_value_index_bool(
    const bool value,
    const bool values[],
    uint8_t
        values_count) // why the fuck it gives unresolved symbol if I include it from toolbox???!!!
{
    uint8_t index = 0;

    for(uint8_t i = 0; i < values_count; i++) {
        if(value == values[i]) {
            index = i;
            break;
        }
    }

    return index;
}

static bool tracker_back(void* context) {
    FlizzerTrackerApp* tracker = context;
    if(!tracker->is_saving && !tracker->is_saving_instrument) return false;
    tracker->is_saving = false;
    tracker->is_saving_instrument = false;
    if(tracker->awaiting_overwrite) {
        furi_string_free(tracker->filepath);
        tracker->filepath = NULL;
        tracker->awaiting_overwrite = false;
    }
    view_dispatcher_switch_to_view(tracker->view_dispatcher, VIEW_TRACKER);
    return true;
}

FlizzerTrackerApp* init_tracker(
    uint32_t sample_rate,
    uint8_t rate,
    bool external_audio_output,
    uint32_t audio_buffer_size) {
    FlizzerTrackerApp* tracker = malloc(sizeof(FlizzerTrackerApp));
    memset(tracker, 0, sizeof(FlizzerTrackerApp));

    tracker->external_audio = external_audio_output;
    tracker->caption = furi_string_alloc();

    sound_engine_init(
        &tracker->sound_engine, sample_rate, external_audio_output, audio_buffer_size);
    tracker_engine_init(&tracker->tracker_engine, rate, &tracker->sound_engine);

    tracker->tracker_engine.song = &tracker->song;

    tracker->current_note = MIDDLE_C;

    // Очередь событий на 8 элементов размера FlizzerTrackerEvent
    tracker->event_queue = furi_message_queue_alloc(8, sizeof(FlizzerTrackerEvent));

    tracker->gui = furi_record_open(RECORD_GUI);
    tracker->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_navigation_event_callback(tracker->view_dispatcher, tracker_back);

    tracker->tracker_view = tracker_view_alloc(tracker);

    with_view_model(
        tracker->tracker_view->view, TrackerViewModel * model, { model->tracker = tracker; }, true);

    view_dispatcher_add_view(tracker->view_dispatcher, VIEW_TRACKER, tracker->tracker_view->view);
    view_dispatcher_attach_to_gui(
        tracker->view_dispatcher, tracker->gui, ViewDispatcherTypeFullscreen);

    tracker->storage = furi_record_open(RECORD_STORAGE);
    tracker->stream = file_stream_alloc(tracker->storage);

    tracker->text_input = text_input_alloc();
    View* keyboard = text_input_get_view(tracker->text_input);
    view_dispatcher_add_view(tracker->view_dispatcher, VIEW_KEYBOARD, keyboard);

    tracker->pattern_submenu = submenu_alloc();
    tracker->pattern_copypaste_submenu = submenu_alloc();
    tracker->instrument_submenu = submenu_alloc();

    view_set_previous_callback(submenu_get_view(tracker->pattern_submenu), submenu_exit_callback);
    view_set_previous_callback(
        submenu_get_view(tracker->pattern_copypaste_submenu), submenu_exit_callback);
    view_set_previous_callback(
        submenu_get_view(tracker->instrument_submenu), submenu_exit_callback);

    submenu_add_item_ref(
        tracker->pattern_submenu,
        L10N_REF(LoadSong),
        SUBMENU_PATTERN_LOAD_SONG,
        submenu_callback,
        tracker);
    submenu_add_item_ref(
        tracker->pattern_submenu,
        L10N_REF(SaveSong),
        SUBMENU_PATTERN_SAVE_SONG,
        submenu_callback,
        tracker);
    submenu_add_item_ref(
        tracker->pattern_submenu, L10N_REF(Settings), SUBMENU_PATTERN_SETTINGS, submenu_callback, tracker);
    submenu_add_item_ref(
        tracker->pattern_submenu, L10N_REF(Help), SUBMENU_PATTERN_HELP, submenu_callback, tracker);
    submenu_add_item_ref(
        tracker->pattern_submenu, L10N_REF(Exit), SUBMENU_PATTERN_EXIT, submenu_callback, tracker);

    submenu_add_item_ref(
        tracker->instrument_submenu,
        L10N_REF(LoadInstrument),
        SUBMENU_INSTRUMENT_LOAD,
        submenu_callback,
        tracker);
    submenu_add_item_ref(
        tracker->instrument_submenu,
        L10N_REF(SaveInstrument),
        SUBMENU_INSTRUMENT_SAVE,
        submenu_callback,
        tracker);
    submenu_add_item_ref(
        tracker->instrument_submenu, L10N_REF(Exit), SUBMENU_INSTRUMENT_EXIT, submenu_callback, tracker);

    submenu_add_item_ref(
        tracker->pattern_copypaste_submenu,
        L10N_REF(Copy),
        SUBMENU_PATTERN_COPYPASTE_COPY,
        submenu_copypaste_callback,
        tracker);
    submenu_add_item_ref(
        tracker->pattern_copypaste_submenu,
        L10N_REF(Paste),
        SUBMENU_PATTERN_COPYPASTE_PASTE,
        submenu_copypaste_callback,
        tracker);
    submenu_add_item_ref(
        tracker->pattern_copypaste_submenu,
        L10N_REF(Cut),
        SUBMENU_PATTERN_COPYPASTE_CUT,
        submenu_copypaste_callback,
        tracker);
    submenu_add_item_ref(
        tracker->pattern_copypaste_submenu,
        L10N_REF(Clear),
        SUBMENU_PATTERN_COPYPASTE_CLEAR,
        submenu_copypaste_callback,
        tracker);

    view_dispatcher_add_view(
        tracker->view_dispatcher,
        VIEW_SUBMENU_PATTERN,
        submenu_get_view(tracker->pattern_submenu));
    view_dispatcher_add_view(
        tracker->view_dispatcher,
        VIEW_SUBMENU_PATTERN_COPYPASTE,
        submenu_get_view(tracker->pattern_copypaste_submenu));
    view_dispatcher_add_view(
        tracker->view_dispatcher,
        VIEW_SUBMENU_INSTRUMENT,
        submenu_get_view(tracker->instrument_submenu));

    load_config(tracker);

    tracker->settings_list = variable_item_list_alloc();
    View* view = variable_item_list_get_view(tracker->settings_list);
    view_set_previous_callback(view, submenu_settings_exit_callback);

    VariableItem* item;
    uint8_t value_index;

    item = variable_item_list_add_ref(
        tracker->settings_list,
        L10N_REF(AudioOutput),
        AUDIO_MODES_COUNT,
        audio_output_changed_callback,
        tracker);
    value_index =
        my_value_index_bool(tracker->external_audio, audio_modes_values, AUDIO_MODES_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, audio_modes_text[value_index]);

    view_dispatcher_add_view(tracker->view_dispatcher, VIEW_SETTINGS, view);

    tracker->overwrite_file_widget = widget_alloc();

    widget_add_button_element_ref(
        tracker->overwrite_file_widget,
        GuiButtonTypeLeft,
        L10N_REF(No),
        (ButtonCallback)overwrite_file_widget_no_input_callback,
        tracker);
    widget_add_button_element_ref(
        tracker->overwrite_file_widget,
        GuiButtonTypeRight,
        L10N_REF(Yes),
        (ButtonCallback)overwrite_file_widget_yes_input_callback,
        tracker);

    widget_add_text_scroll_element_ref(
        tracker->overwrite_file_widget,
        3,
        5,
        122,
        42,
        L10N_REF(OverwriteSong));

    view_dispatcher_add_view(
        tracker->view_dispatcher,
        VIEW_FILE_OVERWRITE,
        widget_get_view(tracker->overwrite_file_widget));

    tracker->overwrite_instrument_file_widget = widget_alloc();

    widget_add_button_element_ref(
        tracker->overwrite_instrument_file_widget,
        GuiButtonTypeLeft,
        L10N_REF(No),
        (ButtonCallback)overwrite_instrument_file_widget_no_input_callback,
        tracker);
    widget_add_button_element_ref(
        tracker->overwrite_instrument_file_widget,
        GuiButtonTypeRight,
        L10N_REF(Yes),
        (ButtonCallback)overwrite_instrument_file_widget_yes_input_callback,
        tracker);

    widget_add_text_scroll_element_ref(
        tracker->overwrite_instrument_file_widget,
        3,
        5,
        122,
        42,
        L10N_REF(OverwriteInstrument));

    view_dispatcher_add_view(
        tracker->view_dispatcher,
        VIEW_INSTRUMENT_FILE_OVERWRITE,
        widget_get_view(tracker->overwrite_instrument_file_widget));

    tracker->notification = furi_record_open(RECORD_NOTIFICATION);
    notification_message(tracker->notification, &sequence_display_backlight_enforce_on);

    set_default_song(tracker);

    tracker->focus = EDIT_SONGINFO;
    tracker->source_pattern_index = -1;

    return tracker;
}

void deinit_tracker(FlizzerTrackerApp* tracker) {
    notification_message(tracker->notification, &sequence_display_backlight_enforce_auto);
    furi_record_close(RECORD_NOTIFICATION);

    // Специальная очистка памяти, занимаемой очередью
    furi_message_queue_free(tracker->event_queue);

    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_SETTINGS);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_FILE_OVERWRITE);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_SUBMENU_INSTRUMENT);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_INSTRUMENT_FILE_OVERWRITE);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_SUBMENU_PATTERN_COPYPASTE);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_SUBMENU_PATTERN);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_KEYBOARD);
    view_dispatcher_remove_view(tracker->view_dispatcher, VIEW_TRACKER);

    text_input_free(tracker->text_input);

    variable_item_list_free(tracker->settings_list);

    submenu_free(tracker->pattern_submenu);
    submenu_free(tracker->pattern_copypaste_submenu);
    submenu_free(tracker->instrument_submenu);

    widget_free(tracker->overwrite_file_widget);
    widget_free(tracker->overwrite_instrument_file_widget);

    view_dispatcher_free(tracker->view_dispatcher);

    tracker_view_free(tracker->tracker_view);
    furi_record_close(RECORD_GUI);

    stream_free(tracker->stream);
    furi_record_close(RECORD_STORAGE);

    sound_engine_deinit(&tracker->sound_engine);

    if(tracker->tracker_engine.song == NULL) {
        tracker_engine_set_song(&tracker->tracker_engine, &tracker->song);
    }

    tracker_engine_deinit(&tracker->tracker_engine, false);

    furi_string_free(tracker->caption);
    free(tracker);
}