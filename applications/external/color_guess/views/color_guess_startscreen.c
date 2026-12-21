#include "../color_guess.h"
#include <furi.h>
#include <furi_hal.h>
#include <input/input.h>
#include <gui/elements.h>
#include "color_guess_icons.h"

struct ColorGuessStartscreen {
    View* view;
    ColorGuessStartscreenCallback callback;
    void* context;
};

typedef struct {
    FuriString* caption;
} ColorGuessStartscreenModel;

void color_guess_startscreen_set_callback(
    ColorGuessStartscreen* instance,
    ColorGuessStartscreenCallback callback,
    void* context) {
    furi_assert(instance);
    furi_assert(callback);
    instance->callback = callback;
    instance->context = context;
}

void color_guess_startscreen_draw(Canvas* canvas, ColorGuessStartscreenModel* model) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontCompact);
    canvas_draw_icon(canvas, 0, 3, &I_start_dolph_49x55);

    FuriString* caption = model->caption;
    static const LocaleResource text[] = {
        L10N_REF(Title), L10N_REF(GuessPrompt), L10N_REF(LedColor)};
    for(size_t row = 0; row < COUNT_OF(text); ++row) {
        furi_string_set(caption, locale_resource_text(text[row]));
        elements_scrollable_text_line(
            canvas, 54, 12 + row * 12, 72, caption, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }
    furi_string_printf(caption, L10N(Version), COLOR_GUESS_VERSION);
    elements_scrollable_text_line(canvas, 54, 48, 72, caption, ELEMENTS_TEXT_SCROLL_AUTO, false);

    canvas_draw_icon(canvas, 54, 53, &I_ButtonCenter_7x7);
    furi_string_set(caption, L10N(Start));
    elements_scrollable_text_line(canvas, 64, 61, 62, caption, ELEMENTS_TEXT_SCROLL_AUTO, false);
}

bool color_guess_startscreen_input(InputEvent* event, void* context) {
    furi_assert(context);
    ColorGuessStartscreen* instance = context;
    if(event->type == InputTypeRelease) {
        switch(event->key) {
        case InputKeyBack:
            with_view_model(
                instance->view,
                ColorGuessStartscreenModel * model,
                {
                    UNUSED(model);
                    instance->callback(ColorGuessCustomEventStartscreenBack, instance->context);
                },
                true);
            break;
        case InputKeyLeft:
        case InputKeyRight:
        case InputKeyUp:
        case InputKeyDown:
        case InputKeyOk:
            with_view_model(
                instance->view,
                ColorGuessStartscreenModel * model,
                {
                    UNUSED(model);
                    instance->callback(ColorGuessCustomEventStartscreenOk, instance->context);
                },
                true);
            break;
        case InputKeyMAX:
            break;
        }
    }
    return true;
}

ColorGuessStartscreen* color_guess_startscreen_alloc() {
    ColorGuessStartscreen* instance = malloc(sizeof(ColorGuessStartscreen));
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(ColorGuessStartscreenModel));
    view_set_context(instance->view, instance); // furi_assert crashes in events without this
    view_set_draw_callback(instance->view, (ViewDrawCallback)color_guess_startscreen_draw);
    view_set_input_callback(instance->view, color_guess_startscreen_input);

    with_view_model(
        instance->view,
        ColorGuessStartscreenModel * model,
        { model->caption = furi_string_alloc(); },
        true);

    return instance;
}

void color_guess_startscreen_free(ColorGuessStartscreen* instance) {
    furi_assert(instance);

    with_view_model(
        instance->view,
        ColorGuessStartscreenModel * model,
        { furi_string_free(model->caption); },
        false);
    view_free(instance->view);
    free(instance);
}

View* color_guess_startscreen_get_view(ColorGuessStartscreen* instance) {
    furi_assert(instance);
    return instance->view;
}
