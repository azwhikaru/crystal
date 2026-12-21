#include "yatzee_icons.h"

#include <furi.h>

#include <gui/gui.h>
#include <gui/elements.h>
#include <input/input.h>
#include <locale/locale_strings.h>

#include <stdlib.h>

#define MAX_DICE 5
#define NUM_SCORES 13
#define YATZEE_INDEX (NUM_SCORES - 1)
#define MAX_ROLLS 3
#define SCORE_ROWS 3
#define SCORE_ROW_HEIGHT 15

static bool new_game = true;
static bool game_over = false;
static unsigned upper_bonus;

typedef struct {
    bool used;
    unsigned value;
} Score;

typedef struct {
    uint8_t value;
    bool held;
} Die;

static Die dice[MAX_DICE] = {
    {.value = 1}, {.value = 1}, {.value = 1}, {.value = 1}, {.value = 1},
};

static Score scores[NUM_SCORES];
static size_t die_index;
static size_t score_index;
static size_t score_first;
static bool selecting_score;
static unsigned upper_score;
static int32_t total_score;
static uint8_t rolls;

typedef struct {
    FuriMutex* mutex;
    FuriString* line;
} YatzeeView;

// #############################################
// # The following methods add the score for   #
// # whichever number is mentioned.            #
// #############################################
static uint8_t ones() {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < 5; i++) {
        if(dice[i].value == 1) {
            sum++;
        }
    }
    return sum;
}

static uint8_t twos() {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < 5; i++) {
        if(dice[i].value == 2) {
            sum = sum + 2;
        }
    }
    return sum;
}

static uint8_t threes() {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < 5; i++) {
        if(dice[i].value == 3) {
            sum = sum + 3;
        }
    }
    return sum;
}

static uint8_t fours() {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < 5; i++) {
        if(dice[i].value == 4) {
            sum = sum + 4;
        }
    }
    return sum;
}

static uint8_t fives() {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < 5; i++) {
        if(dice[i].value == 5) {
            sum = sum + 5;
        }
    }
    return sum;
}

static uint8_t sixes() {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < 5; i++) {
        if(dice[i].value == 6) {
            sum = sum + 6;
        }
    }
    return sum;
}

static uint8_t add_dice(void) {
    uint8_t sum = 0;
    for(size_t i = 0; i < MAX_DICE; ++i) {
        sum += dice[i].value;
    }
    return sum;
}

static uint8_t threekind() {
    int8_t score = 0;
    for(int8_t num = 1; num < 7; num++) {
        int8_t sum = 0;

        for(int8_t i = 0; i < MAX_DICE; i++) {
            if(dice[i].value == num) {
                sum++;
            }
            if(sum > 2) {
                score = add_dice();
            }
        }
    }
    return score;
}

static uint8_t fourkind() {
    int8_t score = 0;
    for(int8_t num = 1; num < 7; num++) {
        int8_t sum = 0;

        for(int8_t i = 0; i < MAX_DICE; i++) {
            if(dice[i].value == num) {
                sum++;
            }
            if(sum > 3) {
                score = add_dice();
            }
        }
    }
    return score;
}

static uint8_t fullhouse() {
    bool check1 = false;
    bool check2 = false;
    int8_t val1 = 0;
    int8_t val2 = 0;
    UNUSED(val2);
    UNUSED(val1);

    //check 1 for three of a kind
    for(int8_t num = 1; num < 7; num++) {
        int8_t sum = 0;

        for(int8_t i = 0; i < MAX_DICE; i++) {
            if(dice[i].value == num) {
                sum++;
            }
            if(sum > 2) {
                val1 = dice[i].value;
                check1 = true;
            }
        }
    }

    // return if check 1 failed
    if(check1 == false) {
        return 0;
    }

    // check 2 for two of a kind.
    for(int8_t num = 1; num < 7; num++) {
        if(num == val1) {
            continue;
        }
        int8_t sum = 0;

        for(int8_t i = 0; i < MAX_DICE; i++) {
            if(dice[i].value == num) {
                sum++;
            }
            if(sum > 1) {
                val2 = dice[i].value;
                check2 = true;
            }
        }
        if(check1 && check2) {
            return 25;
        }
    }
    return 0;
}

// # # # # # # # # # # # # # # # # # # # # # # # # # # #
// # I'm dumb so I asked ChatGPT to write the          #
// # smallstraight function for me. Then I adapted it  #
// # fo the largestraight function.                    #
// # # # # # # # # # # # # # # # # # # # # # # # # # # #
static uint8_t smallstraight() {
    // Create a new array with the frequencies of the different die faces
    int8_t frequencies[6] = {0};

    for(int8_t i = 0; i < 5; i++) {
        int8_t face = dice[i].value;
        frequencies[face - 1]++;
    }

    // Check if there is a sequence of 4 consecutive die faces with at least one die
    bool found_small_straight = false;
    for(int i = 0; i < 3 && !found_small_straight; i++) {
        if(frequencies[i] > 0 && frequencies[i + 1] > 0 && frequencies[i + 2] > 0 &&
           frequencies[i + 3] > 0) {
            found_small_straight = true;
        }
    }

    if(found_small_straight) {
        return 30;
    } else {
        return 0;
    }
}

static uint8_t largestraight() {
    // Create a new array with the frequencies of the different die faces
    int8_t frequencies[6] = {0};

    for(int8_t i = 0; i < 5; i++) {
        int8_t face = dice[i].value;
        frequencies[face - 1]++;
    }

    // Check if there is a sequence of 4 consecutive die faces with at least one die
    bool found_large_straight = false;
    for(int i = 0; i < 3 && !found_large_straight; i++) {
        if(frequencies[i] > 0 && frequencies[i + 1] > 0 && frequencies[i + 2] > 0 &&
           frequencies[i + 3] > 0 && frequencies[i + 4] > 0) {
            found_large_straight = true;
        }
    }

    if(found_large_straight) {
        return 40;
    } else {
        return 0;
    }
}

static uint8_t chance() {
    // chance allows your roll to count for the raw number of pips showing
    int8_t sum = 0;
    for(int8_t i = 0; i < MAX_DICE; i++) {
        sum += dice[i].value;
    }
    return sum;
}

static uint8_t yatzee() {
    // checks if all die.values are equal to the first die
    int8_t val = dice[0].value;
    for(int8_t i = 1; i < MAX_DICE; i++) {
        // if value is the same as the first die, continue to next
        if(dice[i].value == val) {
            continue;
        } else {
            // if any value is not equal to the first die,
            // this is not a yatzee and we return 0
            return 0;
        }
    }
    return 50;
}

typedef struct {
    LocaleResource label;
    uint8_t (*score)(void);
} Category;

static const Category categories[NUM_SCORES] = {
    {L10N_REF(Ones), ones},
    {L10N_REF(Twos), twos},
    {L10N_REF(Threes), threes},
    {L10N_REF(Fours), fours},
    {L10N_REF(Fives), fives},
    {L10N_REF(Sixes), sixes},
    {L10N_REF(ThreeKind), threekind},
    {L10N_REF(FourKind), fourkind},
    {L10N_REF(FullHouse), fullhouse},
    {L10N_REF(SmallStraight), smallstraight},
    {L10N_REF(LargeStraight), largestraight},
    {L10N_REF(Chance), chance},
    {L10N_REF(FiveKind), yatzee},
};

static void adjust_score_window(void) {
    if(score_index < score_first) {
        score_first = score_index;
    } else if(score_index >= score_first + SCORE_ROWS) {
        score_first = score_index - SCORE_ROWS + 1;
    }
}

static void begin_score_selection(size_t index) {
    score_index = index;
    selecting_score = true;
    adjust_score_window();
}

static bool can_record_score(size_t index, unsigned value) {
    return rolls && (!scores[index].used ||
                     (index == YATZEE_INDEX && scores[index].value >= 50 && value == 50));
}

static void record_score(void) {
    const unsigned value = categories[score_index].score();
    if(!can_record_score(score_index, value)) return;

    Score* score = &scores[score_index];
    const unsigned points = score->used ? 100 : value;
    score->used = true;
    score->value += points;
    total_score += points;
    if(score_index < 6) upper_score += points;

    rolls = 0;
    die_index = 0;
    selecting_score = false;
    for(size_t i = 0; i < MAX_DICE; ++i) dice[i].held = false;

    size_t recorded = 0;
    for(size_t i = 0; i < NUM_SCORES; ++i) recorded += scores[i].used;
    if(recorded == NUM_SCORES) {
        upper_bonus = upper_score >= 63 ? 35 : 0;
        total_score += upper_bonus;
        game_over = true;
    }
}

static void draw_help(Canvas* canvas, FuriString* line) {
    static const LocaleResource controls[] = {
        L10N_REF(HelpRoll), L10N_REF(HelpMove), L10N_REF(HelpHold),
    };
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 0, AlignCenter, AlignTop, L10N(AppName));
    canvas_set_font(canvas, FontSecondary);
    for(size_t i = 0; i < COUNT_OF(controls); ++i) {
        furi_string_set_str(line, locale_resource_text(controls[i]));
        elements_scrollable_text_line(
            canvas, 3, 22 + i * 13, 122, line, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }
    elements_button_center(canvas, L10N(Start));
}

static void draw_game(Canvas* canvas, FuriString* line) {
    static const Icon* faces[] = {&I_die_1, &I_die_2, &I_die_3, &I_die_4, &I_die_5, &I_die_6};

    canvas_set_font(canvas, FontSecondary);
    furi_string_printf(line, L10N(Total), (long)total_score);
    elements_scrollable_text_line(canvas, 2, 12, 68, line, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_printf(line, L10N(Rolls), (unsigned)rolls);
    elements_scrollable_text_line(canvas, 72, 12, 54, line, ELEMENTS_TEXT_SCROLL_AUTO, false);

    for(size_t i = 0; i < MAX_DICE; ++i) {
        const uint8_t x = 8 + 24 * i;
        canvas_draw_icon(canvas, x, 18, faces[dice[i].value - 1]);
        if(i == die_index) canvas_draw_frame(canvas, x - 2, 16, 20, 20);
        if(dice[i].held) canvas_draw_box(canvas, x + 5, 38, 6, 2);
    }

    furi_string_set_str(line, L10N(HoldOrRoll));
    elements_scrollable_text_line_centered(
        canvas, 64, 50, 124, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    furi_string_set_str(line, L10N(ChooseScore));
    elements_scrollable_text_line_centered(
        canvas, 64, 62, 124, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
}

static void draw_scorecard(Canvas* canvas, FuriString* line) {
    canvas_set_font(canvas, FontSecondary);
    furi_string_printf(line, L10N(ScoreTitle), (unsigned)score_index + 1, (unsigned)NUM_SCORES);
    elements_scrollable_text_line(canvas, 3, 11, 120, line, ELEMENTS_TEXT_SCROLL_AUTO, false);

    for(size_t row = 0; row < SCORE_ROWS; ++row) {
        const size_t index = score_first + row;
        const bool selected = index == score_index;
        const uint8_t y = 15 + row * SCORE_ROW_HEIGHT;
        if(selected) {
            canvas_set_color(canvas, ColorBlack);
            canvas_draw_rbox(canvas, 0, y, 124, SCORE_ROW_HEIGHT - 1, 2);
            canvas_set_color(canvas, ColorWhite);
        }
        const unsigned preview = selected ? categories[index].score() : 0;
        furi_string_set_str(line, locale_resource_text(categories[index].label));
        elements_scrollable_text_line(
            canvas, 3, y + 12, 83, line, selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false);
        if(selected && can_record_score(index, preview)) {
            furi_string_printf(line, L10N(ScoreCandidate), scores[index].used ? 100u : preview);
        } else if(scores[index].used) {
            furi_string_printf(line, L10N(ScoreUsed), scores[index].value);
        } else {
            furi_string_set_str(line, L10N(ScoreEmpty));
        }
        elements_scrollable_text_line(
            canvas, 89, y + 12, 32, line, ELEMENTS_TEXT_SCROLL_AUTO, false);
        canvas_set_color(canvas, ColorBlack);
    }
    elements_scrollbar_pos(canvas, 127, 15, 45, score_index, NUM_SCORES);
}

static void draw_result(Canvas* canvas, FuriString* line) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 0, AlignCenter, AlignTop, L10N(GameOver));
    canvas_set_font(canvas, FontSecondary);
    furi_string_printf(line, L10N(Total), (long)total_score);
    elements_scrollable_text_line_centered(
        canvas, 64, 24, 122, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    furi_string_printf(line, L10N(Subtotal), upper_score);
    elements_scrollable_text_line_centered(
        canvas, 64, 36, 122, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    furi_string_printf(line, L10N(Bonus), upper_bonus);
    elements_scrollable_text_line_centered(
        canvas, 64, 48, 122, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    elements_button_center(canvas, L10N(Done));
}

static void app_draw_callback(Canvas* canvas, void* context) {
    YatzeeView* view = context;
    furi_mutex_acquire(view->mutex, FuriWaitForever);
    canvas_clear(canvas);
    if(new_game) {
        draw_help(canvas, view->line);
    } else if(game_over) {
        draw_result(canvas, view->line);
    } else if(selecting_score) {
        draw_scorecard(canvas, view->line);
    } else {
        draw_game(canvas, view->line);
    }
    furi_mutex_release(view->mutex);
}

static void app_input_callback(InputEvent* input, void* context) {
    if(input->type == InputTypePress ||
       (input->type == InputTypeRepeat && (input->key == InputKeyLeft || input->key == InputKeyRight))) {
        furi_message_queue_put(context, input, 0);
    }
}

static void roll_dice(void) {
    if(rolls >= MAX_ROLLS) return;
    ++rolls;
    for(size_t i = 0; i < MAX_DICE; ++i) {
        if(!dice[i].held) dice[i].value = 1 + rand() % 6;
    }
    if(rolls == MAX_ROLLS) begin_score_selection(0);
}

static void move_selection(bool right) {
    if(selecting_score) {
        if(right && score_index + 1 < NUM_SCORES) {
            ++score_index;
        } else if(!right && score_index) {
            --score_index;
        } else if(rolls >= MAX_ROLLS) {
            score_index = right ? 0 : YATZEE_INDEX;
        } else {
            selecting_score = false;
            die_index = right ? 0 : MAX_DICE - 1;
        }
        adjust_score_window();
    } else if(right && die_index + 1 < MAX_DICE) {
        ++die_index;
    } else if(!right && die_index) {
        --die_index;
    } else {
        begin_score_selection(right ? 0 : YATZEE_INDEX);
    }
}

static bool handle_key(InputKey key) {
    if(new_game) {
        if(key == InputKeyOk) new_game = false;
        return key != InputKeyBack;
    }
    if(game_over) return key != InputKeyOk && key != InputKeyBack;

    switch(key) {
    case InputKeyBack:
        if(!selecting_score) return false;
        selecting_score = false;
        break;
    case InputKeyLeft:
    case InputKeyRight:
        move_selection(key == InputKeyRight);
        break;
    case InputKeyUp:
        roll_dice();
        break;
    case InputKeyDown:
        if(selecting_score) {
            record_score();
        } else {
            begin_score_selection(0);
        }
        break;
    case InputKeyOk:
        if(!selecting_score && rolls) dice[die_index].held = !dice[die_index].held;
        break;
    default:
        break;
    }
    return true;
}

int32_t yatzee_main(void* context) {
    UNUSED(context);
    FuriMessageQueue* queue = furi_message_queue_alloc(8, sizeof(InputEvent));
    YatzeeView view = {
        .mutex = furi_mutex_alloc(FuriMutexTypeNormal),
        .line = furi_string_alloc(),
    };
    ViewPort* port = view_port_alloc();
    view_port_draw_callback_set(port, app_draw_callback, &view);
    view_port_input_callback_set(port, app_input_callback, queue);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, port, GuiLayerFullscreen);

    InputEvent input;
    for(bool running = true; running;) {
        if(furi_message_queue_get(queue, &input, FuriWaitForever) != FuriStatusOk) continue;
        furi_mutex_acquire(view.mutex, FuriWaitForever);
        running = handle_key(input.key);
        furi_mutex_release(view.mutex);
        if(running) view_port_update(port);
    }

    view_port_enabled_set(port, false);
    gui_remove_view_port(gui, port);
    view_port_free(port);
    furi_record_close(RECORD_GUI);
    furi_message_queue_free(queue);
    furi_string_free(view.line);
    furi_mutex_free(view.mutex);
    return 0;
}
