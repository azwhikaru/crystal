#include <furi.h>
#include <gui/elements.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <locale/locale_strings.h>

#define UMPIRE_HISTORY_CAPACITY 32

typedef struct {
    uint8_t balls;
    uint8_t strikes;
    uint8_t outs;
} UmpireCount;

typedef struct {
    UmpireCount count;
    UmpireCount history[UMPIRE_HISTORY_CAPACITY];
    uint8_t history_head;
    uint8_t history_size;
    bool counting;
    FuriString* label;
} UmpireModel;

typedef struct {
    View* view;
    ViewDispatcher* dispatcher;
} UmpireApp;

static void umpire_draw_label(
    Canvas* canvas,
    FuriString* text,
    LocaleResource label,
    int32_t center,
    int32_t baseline,
    size_t width) {
    furi_string_set(text, locale_resource_text(label));
    elements_scrollable_text_line_centered(
        canvas, center, baseline, width, text, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
}

static void umpire_draw_count(
    Canvas* canvas, FuriString* text, int32_t x, LocaleResource label, uint8_t count, uint8_t pips) {
    const uint8_t width = 40;
    canvas_draw_frame(canvas, x, 5, width, 41);
    canvas_set_font(canvas, FontCompact);
    umpire_draw_label(canvas, text, label, x + width / 2, 18, width - 4);

    canvas_set_font(canvas, FontBigNumbers);
    char digit[] = {(char)('0' + count), '\0'};
    canvas_draw_str_aligned(canvas, x + width / 2, 39, AlignCenter, AlignBottom, digit);

    for(uint8_t i = 0; i < pips; ++i) {
        const int32_t pip_x = x + (i + 1) * width / (pips + 1);
        if(i < count) {
            canvas_draw_disc(canvas, pip_x, 54, 3);
        } else {
            canvas_draw_circle(canvas, pip_x, 54, 3);
        }
    }
}

static void umpire_draw(Canvas* canvas, void* context) {
    UmpireModel* model = context;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    if(model->counting) {
        umpire_draw_count(canvas, model->label, 1, L10N_REF(Ball), model->count.balls, 4);
        umpire_draw_count(canvas, model->label, 44, L10N_REF(Strike), model->count.strikes, 3);
        umpire_draw_count(canvas, model->label, 87, L10N_REF(Out), model->count.outs, 3);
        return;
    }

    static const LocaleResource guide[] = {
        L10N_REF(Title),
        L10N_REF(ControlsBallStrike),
        L10N_REF(ControlsOutUndo),
        L10N_REF(ControlsResetExit),
        L10N_REF(ControlsStart),
    };
    canvas_set_font(canvas, FontCompact);
    for(size_t row = 0; row < COUNT_OF(guide); ++row) {
        umpire_draw_label(canvas, model->label, guide[row], 64, 11 + 12 * row, 124);
    }
}

static void umpire_save_count(UmpireModel* model) {
    model->history[model->history_head] = model->count;
    model->history_head = (model->history_head + 1) % UMPIRE_HISTORY_CAPACITY;
    model->history_size = MIN(model->history_size + 1, UMPIRE_HISTORY_CAPACITY);
}

static void umpire_change_count(UmpireModel* model, InputKey key) {
    UmpireCount* count = &model->count;
    switch(key) {
    case InputKeyLeft:
        umpire_save_count(model);
        if(++count->balls == 4) {
            count->balls = 0;
            count->strikes = 0;
        }
        break;
    case InputKeyUp:
        umpire_save_count(model);
        if(++count->strikes == 3) {
            count->balls = 0;
            count->strikes = 0;
            count->outs = (count->outs + 1) % 3;
        }
        break;
    case InputKeyRight:
        umpire_save_count(model);
        if(++count->outs == 3) {
            *count = (UmpireCount){0};
        }
        break;
    case InputKeyDown:
        if(model->history_size) {
            model->history_head =
                (model->history_head + UMPIRE_HISTORY_CAPACITY - 1) % UMPIRE_HISTORY_CAPACITY;
            model->history_size--;
            *count = model->history[model->history_head];
        }
        break;
    case InputKeyBack:
        if(count->balls || count->strikes || count->outs) {
            umpire_save_count(model);
            *count = (UmpireCount){0};
        }
        break;
    default:
        break;
    }
}

static bool umpire_input(InputEvent* input, void* context) {
    UmpireApp* app = context;
    if(input->type == InputTypeLong && input->key == InputKeyBack) {
        view_dispatcher_stop(app->dispatcher);
        return true;
    }
    if(input->type != InputTypeShort) return false;

    with_view_model(
        app->view,
        UmpireModel * model,
        {
            if(model->counting) {
                umpire_change_count(model, input->key);
            } else if(input->key == InputKeyOk) {
                model->counting = true;
            }
        },
        true);
    return true;
}

int32_t umpire_indicator_app(void* context) {
    UNUSED(context);
    UmpireApp app = {.view = view_alloc(), .dispatcher = view_dispatcher_alloc()};
    view_allocate_model(app.view, ViewModelTypeLocking, sizeof(UmpireModel));
    with_view_model(
        app.view,
        UmpireModel * model,
        { *model = (UmpireModel){.label = furi_string_alloc()}; },
        false);
    view_set_context(app.view, &app);
    view_set_draw_callback(app.view, umpire_draw);
    view_set_input_callback(app.view, umpire_input);

    Gui* gui = furi_record_open(RECORD_GUI);
    view_dispatcher_add_view(app.dispatcher, 0, app.view);
    view_dispatcher_attach_to_gui(app.dispatcher, gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(app.dispatcher, 0);
    view_dispatcher_run(app.dispatcher);

    view_dispatcher_remove_view(app.dispatcher, 0);
    with_view_model(app.view, UmpireModel * model, { furi_string_free(model->label); }, false);
    view_free(app.view);
    view_dispatcher_free(app.dispatcher);
    furi_record_close(RECORD_GUI);
    return 0;
}
