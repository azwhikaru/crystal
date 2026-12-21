#include "../color_guess.h"
#include "color_guess_icons.h"
#include "../helpers/color_guess_colors.h"
#include "../helpers/color_guess_haptic.h"
#include "../helpers/color_guess_led.h"
#include <furi.h>
#include <furi_hal.h>
#include <input/input.h>
#include <gui/elements.h>
#include <dolphin/dolphin.h>

struct ColorGuessPlay {
    View* view;
    ColorGuessPlayCallback callback;
    void* context;
};

typedef struct {
    ColorGuessPlayStatus status;
    int cursorpos;
    int digit[6];
    int color;
    uint32_t elapsed_ticks;
    uint32_t start_tick;
    FuriString* caption;
    int prev_closeness;
    int closeness;
    int difficulty;
    int success;
} ColorGuessPlayModel;

void color_guess_play_set_callback(
    ColorGuessPlay* instance,
    ColorGuessPlayCallback callback,
    void* context) {
    furi_assert(instance);
    furi_assert(callback);
    instance->callback = callback;
    instance->context = context;
}

void play_haptic(void* context, ColorGuessPlayModel* model) {
    ColorGuess* app = context;
    if(model->success == 1) {
        color_guess_play_long_bump(app);
    } else if(model->closeness > model->prev_closeness) {
        color_guess_play_happy_bump(app);
    } else if(model->closeness < model->prev_closeness) {
        color_guess_play_bad_bump(app);
    }
}

void color_guess_play_new_round(void* context, ColorGuessPlayModel* model) {
    furi_assert(context);
    ColorGuess* app = context;
    model->start_tick = furi_get_tick();
    model->elapsed_ticks = 0;
    model->success = 0;
    model->closeness = 0;
    model->prev_closeness = 0;

    if(model->difficulty == 0) {
        model->color = colorsEasy[rand() % ARR_SIZE(colorsEasy)];
    } else if(model->difficulty == 1) {
        model->color = colorsNormal[rand() % ARR_SIZE(colorsNormal)];
    } else if(model->difficulty == 2) {
        model->color = colorsHard[rand() % ARR_SIZE(colorsHard)];
    }

    color_guess_led_set_rgb(
        app, ((model->color >> 16) & 0xFF), ((model->color >> 8) & 0xFF), ((model->color) & 0xFF));
}

static void color_guess_play_calculate_closeness(ColorGuessPlayModel* model) {
    int userRed = (model->digit[0] * 16) + model->digit[1];
    int userGreen = (model->digit[2] * 16) + model->digit[3];
    int userBlue = (model->digit[4] * 16) + model->digit[5];
    int ledRed = ((model->color >> 16) & 0xFF);
    int ledGreen = ((model->color >> 8) & 0xFF);
    int ledBlue = ((model->color) & 0xFF);

    int distanceRed = abs(ledRed - userRed);
    int distanceGreen = abs(ledGreen - userGreen);
    int distanceBlue = abs(ledBlue - userBlue);
    float percentageRed = 100 - ((distanceRed / 255.0) *
                                 100); //make sure one number is float, otherwise C will calc wrong
    float percentageGreen = 100 - ((distanceGreen / 255.0) * 100);
    float percentageBlue = 100 - ((distanceBlue / 255.0) * 100);
    if(percentageRed == 100 && percentageGreen == 100 && percentageBlue == 100) {
        model->success = 1;
        model->elapsed_ticks = furi_get_tick() - model->start_tick;
        dolphin_deed(DolphinDeedPluginGameWin);
    }
    float fullPercentage = (percentageRed + percentageGreen + percentageBlue) / 3;
    model->prev_closeness = model->closeness;
    model->closeness = round(fullPercentage);
}

static void color_guess_draw_digits(Canvas* canvas, const ColorGuessPlayModel* model, uint8_t y) {
    canvas_draw_icon(canvas, 18, y, digits[16]);
    for(size_t index = 0; index < COUNT_OF(model->digit); ++index) {
        canvas_draw_icon(canvas, 30 + 12 * index, y, digits[model->digit[index]]);
    }
}

void color_guess_play_draw(Canvas* canvas, ColorGuessPlayModel* model) {
    const uint32_t ticks = model->success ? model->elapsed_ticks : furi_get_tick() - model->start_tick;
    const uint32_t seconds = ticks / furi_kernel_get_tick_frequency();
    char timer[13];
    snprintf(
        timer,
        sizeof(timer),
        "%02lu:%02lu",
        (unsigned long)(seconds / 60),
        (unsigned long)(seconds % 60));

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontCompact);
    FuriString* caption = model->caption;
    if(model->success) {
        furi_string_set(caption, L10N(Win));
        elements_scrollable_text_line_centered(
            canvas, 64, 12, 122, caption, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
        furi_string_printf(caption, L10N(TimeSpent), timer);
        elements_scrollable_text_line_centered(
            canvas, 64, 26, 122, caption, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
        color_guess_draw_digits(canvas, model, 34);
        elements_button_center(canvas, L10N(NewRound));
        return;
    }

    furi_string_printf(caption, L10N(TimeSpent), timer);
    elements_scrollable_text_line(canvas, 2, 12, 61, caption, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_printf(caption, L10N(Closeness), (unsigned)model->closeness);
    elements_scrollable_text_line(canvas, 66, 12, 60, caption, ELEMENTS_TEXT_SCROLL_AUTO, false);

    const int cursor_x = 30 + 12 * model->cursorpos;
    canvas_draw_icon(canvas, cursor_x, 18, &I_ButtonUp_10x5);
    color_guess_draw_digits(canvas, model, 25);
    canvas_draw_icon(canvas, cursor_x, 41, &I_ButtonDown_10x5);

    static const LocaleResource difficulty[] = {
        L10N_REF(Easy), L10N_REF(Medium), L10N_REF(Hard)};
    elements_button_center(canvas, locale_resource_text(difficulty[model->difficulty]));
}

static void color_guess_play_model_init(ColorGuessPlayModel* const model) {
    model->cursorpos = 0;
    for(int i = 0; i < 6; i++) {
        model->digit[i] = 0;
    }
    model->closeness = 0;
    model->difficulty = 1;
}

bool color_guess_play_input(InputEvent* event, void* context) {
    furi_assert(context);
    ColorGuessPlay* instance = context;
    if(event->type == InputTypeRelease) {
        switch(event->key) {
        case InputKeyBack:
            with_view_model(
                instance->view,
                ColorGuessPlayModel * model,
                {
                    UNUSED(model);
                    instance->callback(ColorGuessCustomEventPlayBack, instance->context);
                },
                true);
            break;
        case InputKeyLeft:
            with_view_model(
                instance->view,
                ColorGuessPlayModel * model,
                {
                    if(model->success != 1) {
                        model->cursorpos--;
                        if(model->cursorpos < 0) {
                            model->cursorpos = 5;
                        }
                    }
                },
                true);
            break;
        case InputKeyRight:
            with_view_model(
                instance->view,
                ColorGuessPlayModel * model,
                {
                    if(model->success != 1) {
                        model->cursorpos++;
                        if(model->cursorpos > 5) {
                            model->cursorpos = 0;
                        }
                    }
                },
                true);
            break;
        case InputKeyUp:
            with_view_model(
                instance->view,
                ColorGuessPlayModel * model,
                {
                    if(model->success != 1) {
                        model->digit[model->cursorpos]++;
                        if(model->digit[model->cursorpos] > 15) {
                            model->digit[model->cursorpos] = 0;
                        }
                        color_guess_play_calculate_closeness(model);
                        play_haptic(instance->context, model);
                    }
                },
                true);
            break;
        case InputKeyDown:
            with_view_model(
                instance->view,
                ColorGuessPlayModel * model,
                {
                    if(model->success != 1) {
                        model->digit[model->cursorpos]--;
                        if(model->digit[model->cursorpos] < 0) {
                            model->digit[model->cursorpos] = 15;
                        }
                        color_guess_play_calculate_closeness(model);
                        play_haptic(instance->context, model);
                    }
                },
                true);
            break;
        case InputKeyOk:
            with_view_model(
                instance->view,
                ColorGuessPlayModel * model,
                {
                    if(model->success == 1) {
                        model->success = 0;
                    } else {
                        model->difficulty++;
                        if(model->difficulty > 2) {
                            model->difficulty = 0;
                        }
                    }
                    color_guess_play_new_round(instance->context, model);
                },
                true);
            break;
        case InputKeyMAX:
            break;
        }
    }
    return true;
}

void color_guess_play_exit(void* context) {
    furi_assert(context);
}

void color_guess_play_enter(void* context) {
    furi_assert(context);
    ColorGuessPlay* instance = (ColorGuessPlay*)context;
    dolphin_deed(DolphinDeedPluginGameStart);
    with_view_model(
        instance->view,
        ColorGuessPlayModel * model,
        {
            color_guess_play_model_init(model);
            color_guess_play_new_round(instance->context, model);
        },
        true);
}

ColorGuessPlay* color_guess_play_alloc() {
    ColorGuessPlay* instance = malloc(sizeof(ColorGuessPlay));
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(ColorGuessPlayModel));
    view_set_context(instance->view, instance); // furi_assert crashes in events without this
    view_set_draw_callback(instance->view, (ViewDrawCallback)color_guess_play_draw);
    view_set_input_callback(instance->view, color_guess_play_input);
    view_set_enter_callback(instance->view, color_guess_play_enter);
    //view_set_exit_callback(instance->view, color_guess_play_exit);

    with_view_model(
        instance->view,
        ColorGuessPlayModel * model,
        {
            model->caption = furi_string_alloc();
            color_guess_play_model_init(model);
        },
        true);

    return instance;
}

void color_guess_play_free(ColorGuessPlay* instance) {
    furi_assert(instance);

    with_view_model(
        instance->view, ColorGuessPlayModel * model, { furi_string_free(model->caption); }, false);
    view_free(instance->view);
    free(instance);
}

View* color_guess_play_get_view(ColorGuessPlay* instance) {
    furi_assert(instance);
    return instance->view;
}
