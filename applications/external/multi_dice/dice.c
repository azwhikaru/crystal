#include <furi.h>
#include <furi_hal.h>
#include <gui/elements.h>
#include <gui/gui.h>
#include <input/input.h>
#include <locale/locale.h>
#include <locale/locale_strings.h>

typedef enum {
    DiceModeD2,
    DiceModeD3,
    DiceModeD4,
    DiceModeD6,
    DiceModeD8,
    DiceModeD10,
    DiceModeD12,
    DiceModeD20,
    DiceModeD100,
    DiceModeWar,
    DiceModeFortune,
    DiceModeDevil,
    DiceModeParty,
    DiceModeD59,
    DiceModeD69,
    DiceModeCount,
} DiceMode;

static const uint8_t dice_sides[DiceModeCount] = {
    [DiceModeD2] = 2,
    [DiceModeD3] = 3,
    [DiceModeD4] = 4,
    [DiceModeD6] = 6,
    [DiceModeD8] = 8,
    [DiceModeD10] = 10,
    [DiceModeD12] = 12,
    [DiceModeD20] = 20,
    [DiceModeD100] = 100,
    [DiceModeD59] = 59,
    [DiceModeD69] = 69,
};

typedef struct {
    DiceMode mode;
    uint8_t quantity;
    uint8_t rolled_quantity;
    uint8_t rolls[6];
    uint16_t wins[2];
    DateTime rolled_at;
    bool has_result;
    bool show_time;
} DiceModel;

typedef struct {
    FuriMutex* mutex;
    FuriMessageQueue* inputs;
    FuriString* line;
    DiceModel model;
} DiceApp;

static const LocaleResource fortune_answers[] = {
    L10N_REF(Fortune1),  L10N_REF(Fortune2),  L10N_REF(Fortune3),  L10N_REF(Fortune4),
    L10N_REF(Fortune5),  L10N_REF(Fortune6),  L10N_REF(Fortune7),  L10N_REF(Fortune8),
    L10N_REF(Fortune9),  L10N_REF(Fortune10), L10N_REF(Fortune11), L10N_REF(Fortune12),
    L10N_REF(Fortune13), L10N_REF(Fortune14), L10N_REF(Fortune15), L10N_REF(Fortune16),
    L10N_REF(Fortune17), L10N_REF(Fortune18), L10N_REF(Fortune19), L10N_REF(Fortune20),
};

static const LocaleResource devil_answers[] = {
    L10N_REF(Devil1),  L10N_REF(Devil2),  L10N_REF(Devil3),  L10N_REF(Devil4),  L10N_REF(Devil5),
    L10N_REF(Devil6),  L10N_REF(Devil7),  L10N_REF(Devil8),  L10N_REF(Devil9),  L10N_REF(Devil10),
    L10N_REF(Devil11), L10N_REF(Devil12), L10N_REF(Devil13), L10N_REF(Devil14), L10N_REF(Devil15),
    L10N_REF(Devil16), L10N_REF(Devil17), L10N_REF(Devil18), L10N_REF(Devil19), L10N_REF(Devil20),
};

static const LocaleResource party_lines[][6] = {
    {L10N_REF(Person1), L10N_REF(Person2), L10N_REF(Person3),
     L10N_REF(Person4), L10N_REF(Person5), L10N_REF(Person6)},
    {L10N_REF(Action1), L10N_REF(Action2), L10N_REF(Action3),
     L10N_REF(Action4), L10N_REF(Action5), L10N_REF(Action6)},
    {L10N_REF(Manner1), L10N_REF(Manner2), L10N_REF(Manner3),
     L10N_REF(Manner4), L10N_REF(Manner5), L10N_REF(Manner6)},
    {L10N_REF(Followup1), L10N_REF(Followup2), L10N_REF(Followup3),
     L10N_REF(Followup4), L10N_REF(Followup5), L10N_REF(Followup6)},
};

static void dice_draw_line(Canvas* canvas, FuriString* buffer, int32_t y, const char* text) {
    const size_t width = 120;
    if(canvas_string_width(canvas, text) <= width) {
        canvas_draw_str_aligned(canvas, 64, y, AlignCenter, AlignTop, text);
    } else {
        furi_string_set_str(buffer, text);
        elements_scrollable_text_line_centered(
            canvas, 64, y + 10, width, buffer, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    }
}

static void dice_draw_time(Canvas* canvas, FuriString* line, int32_t y, const DateTime* time) {
    locale_format_time(line, time, locale_get_time_format(), true);
    canvas_draw_str_aligned(canvas, 64, y, AlignCenter, AlignTop, furi_string_get_cstr(line));
}

static const char* dice_mode_name(DiceMode mode, bool button) {
    switch(mode) {
    case DiceModeFortune:
        return button ? L10N(BallButton) : L10N(BallName);
    case DiceModeDevil:
        return button ? L10N(DevilButton) : L10N(DevilName);
    case DiceModeWar:
        return L10N(War);
    case DiceModeParty:
        return button ? L10N(PartyButton) : L10N(PartyName);
    default:
        return L10N(AppName);
    }
}

static void dice_draw_numbered(
    Canvas* canvas,
    FuriString* line,
    const DiceModel* model,
    uint8_t sides) {
    if(!model->has_result) {
        dice_draw_line(canvas, line, 12, L10N(AppName));
        return;
    }

    char label[8];
    snprintf(label, sizeof(label), "%ud%u", model->rolled_quantity, sides);
    dice_draw_line(canvas, line, 1, label);

    for(size_t start = 0; start < model->rolled_quantity; start += 3) {
        furi_string_reset(line);
        for(size_t i = start; i < MIN((size_t)model->rolled_quantity, start + 3); i++) {
            if(i != start) furi_string_push_back(line, ' ');
            furi_string_cat_printf(line, "%u", (unsigned)model->rolls[i]);
        }
        canvas_draw_str_aligned(
            canvas, 64, start == 0 ? 14 : 26, AlignCenter, AlignTop, furi_string_get_cstr(line));
    }
    dice_draw_time(canvas, line, 38, &model->rolled_at);
}

static void dice_draw_war(Canvas* canvas, FuriString* line, const DiceModel* model) {
    const char ranks[] = "23456789TJQKA";
    const char suits[] = "HCDS";
    const uint8_t a = model->rolls[0];
    const uint8_t b = model->rolls[1];
    const char order = a / 4 > b / 4 ? '>' : (a / 4 < b / 4 ? '<' : '=');
    char cards[20];
    const char faces[] = {ranks[a / 4], ranks[b / 4]};
    snprintf(
        cards,
        sizeof(cards),
        "%s%c %c %s%c",
        faces[0] == 'T' ? "10" : (char[]){faces[0], '\0'},
        suits[a % 4],
        order,
        faces[1] == 'T' ? "10" : (char[]){faces[1], '\0'},
        suits[b % 4]);
    dice_draw_line(canvas, line, 13, cards);

    char score[20];
    snprintf(score, sizeof(score), "%u : %u", model->wins[0], model->wins[1]);
    dice_draw_line(canvas, line, 25, score);
    dice_draw_time(canvas, line, 38, &model->rolled_at);
}

static void dice_draw_special(Canvas* canvas, FuriString* line, const DiceModel* model) {
    if(model->mode == DiceModeParty && model->has_result && !model->show_time) {
        for(size_t row = 0; row < COUNT_OF(party_lines); row++) {
            dice_draw_line(
                canvas, line, 1 + (int32_t)row * 12,
                locale_resource_text(party_lines[row][model->rolls[row]]));
        }
        return;
    }

    dice_draw_line(canvas, line, model->has_result ? 1 : 12, dice_mode_name(model->mode, false));
    if(!model->has_result) return;

    if(model->mode == DiceModeWar) {
        dice_draw_war(canvas, line, model);
    } else {
        if(model->mode != DiceModeParty) {
            const LocaleResource* answers =
                model->mode == DiceModeDevil ? devil_answers : fortune_answers;
            dice_draw_line(canvas, line, 19, locale_resource_text(answers[model->rolls[0]]));
        }
        dice_draw_time(canvas, line, 38, &model->rolled_at);
    }
}

static void dice_render_callback(Canvas* canvas, void* context) {
    DiceApp* app = context;
    furi_check(furi_mutex_acquire(app->mutex, FuriWaitForever) == FuriStatusOk);
    const DiceModel model = app->model;
    furi_mutex_release(app->mutex);

    canvas_clear(canvas);
    canvas_set_font(canvas, FontCompact);
    const uint8_t sides = dice_sides[model.mode];
    char label[8];
    if(sides) {
        dice_draw_numbered(canvas, app->line, &model, sides);
        snprintf(label, sizeof(label), "×%u", model.quantity);
        elements_button_left(canvas, label);
        elements_button_center(canvas, L10N(Roll));
        snprintf(label, sizeof(label), "d%u", sides);
        elements_button_right(canvas, label);
        return;
    }

    dice_draw_special(canvas, app->line, &model);
    if(model.mode == DiceModeParty && model.has_result) {
        elements_button_left(canvas, model.show_time ? L10N(Back) : L10N(Time));
    }
    if(model.mode == DiceModeWar) {
        elements_button_center(canvas, L10N(Draw));
    } else if(model.mode == DiceModeParty) {
        elements_button_center(canvas, L10N(Roll));
    } else {
        elements_button_center(canvas, L10N(Ask));
    }
    elements_button_right(canvas, dice_mode_name(model.mode, true));
}

static void dice_roll(DiceModel* model) {
    furi_hal_rtc_get_datetime(&model->rolled_at);
    model->has_result = true;
    model->show_time = false;
    const uint8_t sides = dice_sides[model->mode];

    if(sides) {
        model->rolled_quantity = model->quantity;
        for(size_t i = 0; i < model->quantity; i++) {
            model->rolls[i] = 1 + furi_hal_random_get() % sides;
        }
    } else if(model->mode == DiceModeWar) {
        const uint8_t first = furi_hal_random_get() % 52;
        uint8_t second = furi_hal_random_get() % 51;
        if(second >= first) second++;

        model->rolls[0] = first;
        model->rolls[1] = second;
        const uint8_t first_rank = first / 4;
        const uint8_t second_rank = second / 4;
        if(first_rank != second_rank) {
            uint16_t* score = &model->wins[first_rank > second_rank ? 0 : 1];
            if(*score < UINT16_MAX) (*score)++;
        }
    } else if(model->mode == DiceModeParty) {
        for(size_t i = 0; i < COUNT_OF(party_lines); i++) {
            model->rolls[i] = furi_hal_random_get() % COUNT_OF(party_lines[0]);
        }
    } else {
        const size_t count =
            model->mode == DiceModeDevil ? COUNT_OF(devil_answers) : COUNT_OF(fortune_answers);
        model->rolls[0] = furi_hal_random_get() % count;
    }
}

static void dice_input_callback(InputEvent* input, void* context) {
    DiceApp* app = context;
    if(input->type == InputTypeShort || input->type == InputTypeRepeat) {
        furi_message_queue_put(app->inputs, &input->key, 0);
    }
}

int32_t dice_app(void* context) {
    UNUSED(context);
    DiceApp app = {
        .mutex = furi_mutex_alloc(FuriMutexTypeNormal),
        .inputs = furi_message_queue_alloc(8, sizeof(InputKey)),
        .line = furi_string_alloc(),
        .model = {.mode = DiceModeD20, .quantity = 1},
    };
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, dice_render_callback, &app);
    view_port_input_callback_set(view_port, dice_input_callback, &app);

    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    InputKey key;
    while(furi_message_queue_get(app.inputs, &key, FuriWaitForever) == FuriStatusOk) {
        if(key == InputKeyBack) break;
        furi_check(furi_mutex_acquire(app.mutex, FuriWaitForever) == FuriStatusOk);
        if(key == InputKeyRight) {
            app.model.mode = (app.model.mode + 1) % DiceModeCount;
            app.model.has_result = false;
            app.model.show_time = false;
            if(app.model.mode == DiceModeWar) {
                app.model.wins[0] = 0;
                app.model.wins[1] = 0;
            }
        } else if(key == InputKeyLeft) {
            if(dice_sides[app.model.mode]) {
                app.model.quantity = 1 + app.model.quantity % COUNT_OF(app.model.rolls);
            } else if(app.model.mode == DiceModeParty && app.model.has_result) {
                app.model.show_time = !app.model.show_time;
            }
        } else if(key == InputKeyOk) {
            dice_roll(&app.model);
        }
        furi_mutex_release(app.mutex);
        view_port_update(view_port);
    }

    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(view_port);
    furi_string_free(app.line);
    furi_message_queue_free(app.inputs);
    furi_mutex_free(app.mutex);
    return 0;
}
