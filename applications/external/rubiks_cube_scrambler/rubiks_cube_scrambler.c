#include "scrambler.h"

#include <furi.h>
#include <furi_hal.h>
#include <gui/elements.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <locale/locale_strings.h>

typedef struct {
    RubiksMove moves[RUBIKS_MOVE_COUNT];
    FuriString* title;
    bool vibration;
} RubiksModel;

static void rubiks_draw(Canvas* canvas, void* context) {
    const RubiksModel* model = context;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontCompact);

    furi_string_set(model->title, L10N(Title));
    elements_scrollable_text_line_centered(
        canvas, 64, 11, 124, model->title, ELEMENTS_TEXT_SCROLL_AUTO, false, true);

    const size_t columns = 7;
    for(size_t first = 0; first < RUBIKS_MOVE_COUNT; first += columns) {
        const size_t count = MIN(columns, RUBIKS_MOVE_COUNT - first);
        const int32_t row_center = 64 - (count - 1) * 9;
        const int32_t baseline = 23 + (first / columns) * 12;
        for(size_t index = 0; index < count; ++index) {
            const RubiksMove move = model->moves[first + index];
            const char text[] = {move.face, move.turn, '\0'};
            canvas_draw_str_aligned(
                canvas, row_center + index * 18, baseline, AlignCenter, AlignBottom, text);
        }
    }

    elements_button_left(canvas, model->vibration ? L10N(VibrateOn) : L10N(VibrateOff));
    canvas_draw_rbox(canvas, 76, 51, 52, 13, 2);
    canvas_set_color(canvas, ColorWhite);
    furi_string_set(model->title, L10N(New));
    elements_scrollable_text_line_centered(
        canvas, 102, 61, 48, model->title, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    canvas_set_color(canvas, ColorBlack);
}

static bool rubiks_input(InputEvent* input, void* context) {
    if(input->type != InputTypeShort || (input->key != InputKeyLeft && input->key != InputKeyOk)) {
        return false;
    }
    View* view = context;
    bool vibrate = false;
    with_view_model(
        view,
        RubiksModel * model,
        {
            if(input->key == InputKeyOk) {
                rubiks_generate_scramble(model->moves);
            } else {
                model->vibration = !model->vibration;
            }
            vibrate = model->vibration;
        },
        true);
    if(vibrate) {
        furi_hal_vibro_on(true);
        furi_delay_ms(50);
        furi_hal_vibro_on(false);
    }
    return true;
}

static uint32_t rubiks_back(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

int32_t rubiks_cube_scrambler_main(void* context) {
    UNUSED(context);
    View* view = view_alloc();
    view_allocate_model(view, ViewModelTypeLocking, sizeof(RubiksModel));
    with_view_model(
        view,
        RubiksModel * model,
        {
            model->title = furi_string_alloc();
            model->vibration = false;
            rubiks_generate_scramble(model->moves);
        },
        false);
    view_set_context(view, view);
    view_set_draw_callback(view, rubiks_draw);
    view_set_input_callback(view, rubiks_input);
    view_set_previous_callback(view, rubiks_back);

    Gui* gui = furi_record_open(RECORD_GUI);
    ViewDispatcher* dispatcher = view_dispatcher_alloc();
    view_dispatcher_add_view(dispatcher, 0, view);
    view_dispatcher_attach_to_gui(dispatcher, gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(dispatcher, 0);
    view_dispatcher_run(dispatcher);

    view_dispatcher_remove_view(dispatcher, 0);
    with_view_model(view, RubiksModel * model, { furi_string_free(model->title); }, false);
    view_free(view);
    view_dispatcher_free(dispatcher);
    furi_record_close(RECORD_GUI);
    return 0;
}
