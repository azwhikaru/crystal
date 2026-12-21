#include "flizzer_tracker.h"
#include "diskop.h"
#include "init_deinit.h"
#include "input_event.h"
#include "util.h"
#include "view/instrument_editor.h"
#include "view/pattern_editor.h"

#include "font.h"
#include <flizzer_tracker_icons.h>
#include <gui/elements.h>
#include <stdio.h>
#include <locale/locale_strings.h>

static void tracker_caption(Canvas* canvas, FlizzerTrackerApp* tracker, const char* label) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 50, 128, 14);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_line(canvas, 0, 50, 127, 50);
    canvas_set_font(canvas, FontCompact);
    if(canvas_string_width(canvas, label) <= 124) {
        canvas_draw_str_aligned(canvas, 2, 52, AlignLeft, AlignTop, label);
    } else {
        furi_string_set_str(tracker->caption, label);
        elements_scrollable_text_line(
            canvas, 2, 62, 124, tracker->caption, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }
}

static const char* tracker_pattern_caption(FlizzerTrackerApp* tracker) {
    if(tracker->focus == EDIT_SEQUENCE) return L10N(Sequence);
    if(tracker->focus == EDIT_PATTERN) return L10N(Pattern);
    static const LocaleResource fields[] = {
        [SI_PATTERNPOS] = L10N_REF(PatternPosition),
        [SI_SEQUENCEPOS] = L10N_REF(SequencePosition),
        [SI_SONGSPEED] = L10N_REF(Speed),
        [SI_SONGRATE] = L10N_REF(Rate),
        [SI_MASTERVOL] = L10N_REF(Volume),
        [SI_SONGNAME] = L10N_REF(SongName),
        [SI_CURRENTINSTRUMENT] = L10N_REF(InstrumentNumber),
        [SI_INSTRUMENTNAME] = L10N_REF(InstrumentName),
    };
    return locale_resource_text(fields[tracker->selected_param]);
}

void draw_callback(Canvas* canvas, void* ctx) {
    TrackerViewModel* model = (TrackerViewModel*)ctx;
    FlizzerTrackerApp* tracker = (FlizzerTrackerApp*)(model->tracker);

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    if(tracker->is_loading || tracker->is_loading_instrument ||
       tracker->is_saving || tracker->is_saving_instrument) {
        const bool loading = tracker->is_loading || tracker->is_loading_instrument;
        canvas_set_font(canvas, FontCompact);
        canvas_draw_str_aligned(
            canvas, 64, 23, AlignCenter, AlignTop, loading ? L10N(Loading) : L10N(Saving));
        return;
    }

    if(tracker->showing_help) {
        canvas_draw_icon(canvas, 0, 0, &I_help);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, 62, 0, 66, 64);
        canvas_set_color(canvas, ColorBlack);
        canvas_set_font(canvas, FontCompact);
        canvas_draw_str_aligned(canvas, 95, 6, AlignCenter, AlignTop, L10N(HelpTitle));
        elements_multiline_text_aligned(
            canvas, 95, 23, AlignCenter, AlignTop, L10N(HelpPrompt));
        return;
    }

    canvas_set_color(canvas, ColorXOR);
    canvas_set_custom_u8g2_font(canvas, u8g2_font_tom_thumb_4x6_tr);

    switch(tracker->mode) {
    case PATTERN_VIEW: {
        if(tracker->tracker_engine.song == NULL) {
            stop();
            tracker_engine_set_song(&tracker->tracker_engine, &tracker->song);
        }

        if(tracker->focus != EDIT_PATTERN) {
            draw_songinfo_view(canvas, tracker);
        }

        if(tracker->focus != EDIT_PATTERN) {
            draw_sequence_view(canvas, tracker);
        }

        draw_pattern_view(canvas, tracker);
        tracker_caption(canvas, tracker, tracker_pattern_caption(tracker));
        break;
    }

    case INST_EDITOR_VIEW: {
        draw_instrument_view(canvas, tracker);
        draw_instrument_program_view(canvas, tracker);
        if(tracker->focus == EDIT_INSTRUMENT && tracker->selected_param == INST_PROGRAMEPERIOD) {
            char period[80];
            snprintf(
                period,
                sizeof(period),
                L10N(ProgramPeriodValue),
                tracker->song.instrument[tracker->current_instrument]->program_period);
            tracker_caption(canvas, tracker, period);
        } else {
            tracker_caption(canvas, tracker, instrument_caption(tracker));
        }
        break;
    }

    default:
        break;
    }
}

bool input_callback(InputEvent* input_event, void* ctx) {
    // Проверяем, что контекст не нулевой
    furi_assert(ctx);
    TrackerView* tracker_view = (TrackerView*)ctx;
    FlizzerTrackerApp* tracker = (FlizzerTrackerApp*)(tracker_view->context);

    bool consumed = false;

    if(input_event->key == InputKeyBack && input_event->type == InputTypeShort) {
        tracker->period = furi_get_tick() - tracker->current_time;
        tracker->current_time = furi_get_tick();

        tracker->was_it_back_keypress = true;
    }

    else if(input_event->type == InputTypeShort || input_event->type == InputTypeLong) {
        tracker->was_it_back_keypress = false;
        tracker->period = 0;
    }

    uint32_t final_period = (tracker->was_it_back_keypress ? tracker->period : 0);

    FlizzerTrackerEvent event = {
        .type = EventTypeInput, .input = *input_event, .period = final_period};

    if(!(tracker->is_loading) && !(tracker->is_saving)) {
        if(event.type == EventTypeInput) {
            process_input_event(tracker, &event);
        }
    }

    consumed = true;
    return consumed;
}

int32_t flizzer_tracker_app(void* p) {
    UNUSED(p);

    Storage* storage = furi_record_open(RECORD_STORAGE);
    bool st = storage_simply_mkdir(storage, APPSDATA_FOLDER);
    st = storage_simply_mkdir(storage, FLIZZER_TRACKER_FOLDER);
    st = storage_simply_mkdir(storage, FLIZZER_TRACKER_INSTRUMENTS_FOLDER);
    UNUSED(st);
    furi_record_close(RECORD_STORAGE);

    FlizzerTrackerApp* tracker = init_tracker(44100, 50, true, 1024);

    view_dispatcher_switch_to_view(tracker->view_dispatcher, VIEW_TRACKER);
    view_dispatcher_run(tracker->view_dispatcher);

    //here program hangs until view_dispatcher_stop() is called!

    stop();

    save_config(tracker);

    deinit_tracker(tracker);

    return 0;
}