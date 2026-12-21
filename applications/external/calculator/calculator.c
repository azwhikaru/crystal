#include <furi.h>
#include <gui/gui.h>
#include <locale/locale_strings.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "tinyexpr.h"

#define EXPRESSION_CAPACITY 20
#define GRID_TOP 43
#define CELL_SIZE 16

static const char keys[5][4] = {
    {'C', '<', '%', '/'},
    {'1', '2', '3', '*'},
    {'4', '5', '6', '-'},
    {'7', '8', '9', '+'},
    {'(', '0', '.', '='},
};

typedef struct {
    FuriMutex* mutex;
    int column;
    int row;
    char text[EXPRESSION_CAPACITY];
    size_t length;
    bool invalid;
} Calculator;

static void draw_key(Canvas* canvas, int x, int y, char key) {
    const char symbol[] = {key, '\0'};
    const char* label = symbol;
    switch(key) {
    case 'C':
        label = L10N(ClearKey);
        break;
    case '<':
        label = "←";
        break;
    case '(':
        label = "()";
        break;
    case '*':
        label = "×";
        break;
    }
    canvas_draw_str_aligned(canvas, x, y, AlignCenter, AlignCenter, label);
}

static void draw_expression(Canvas* canvas, const Calculator* app) {
    if(app->invalid) {
        canvas_draw_str_aligned(canvas, 32, 21, AlignCenter, AlignCenter, L10N(Invalid));
        return;
    }

    char line[EXPRESSION_CAPACITY];
    size_t length = 0;
    size_t width = 0;
    int top = 2;
    for(size_t i = 0; i < app->length; i++) {
        const size_t advance = canvas_glyph_width(canvas, app->text[i]);
        if(width + advance > 56) {
            line[length] = '\0';
            canvas_draw_str_aligned(canvas, 3, top, AlignLeft, AlignTop, line);
            top += 12;
            length = width = 0;
        }
        line[length++] = app->text[i];
        width += advance;
    }
    line[length] = '\0';
    canvas_draw_str_aligned(canvas, 3, top, AlignLeft, AlignTop, line);
    canvas_draw_line(canvas, 3 + width, top + 11, 5 + width, top + 11);
}

static void calculator_draw_callback(Canvas* canvas, void* context) {
    Calculator* app = context;
    furi_mutex_acquire(app->mutex, FuriWaitForever);
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    draw_expression(canvas, app);

    for(unsigned row = 0; row < COUNT_OF(keys); row++) {
        for(unsigned col = 0; col < COUNT_OF(keys[0]); col++) {
            const int x = col * CELL_SIZE;
            const int y = GRID_TOP + row * CELL_SIZE;
            const bool selected = (int)row == app->row && (int)col == app->column;
            canvas_set_color(canvas, ColorBlack);
            if(selected) {
                canvas_draw_box(canvas, x, y, CELL_SIZE, CELL_SIZE);
                canvas_set_color(canvas, ColorWhite);
            } else {
                canvas_draw_frame(canvas, x, y, CELL_SIZE, CELL_SIZE);
            }
            draw_key(canvas, x + CELL_SIZE / 2, y + CELL_SIZE / 2, keys[row][col]);
        }
    }
    canvas_set_color(canvas, ColorBlack);
    furi_mutex_release(app->mutex);
}

static void calculator_input_callback(InputEvent* input, void* context) {
    furi_message_queue_put(context, input, FuriWaitForever);
}

static void calculate(Calculator* app) {
    int error;
    const double result = te_interp(app->text, &error);
    if(error || !isfinite(result)) {
        app->invalid = true;
        return;
    }
    const int length = snprintf(app->text, sizeof(app->text), "%.2f", result);
    if(length < 0 || (size_t)length >= sizeof(app->text)) {
        snprintf(app->text, sizeof(app->text), "%.10g", result);
    } else {
        // The fixed-point result always ends in two decimal digits.
        char* end = app->text + length;
        while(end[-1] == '0') end--;
        if(end[-1] == '.') end--;
        *end = '\0';
    }
    app->length = strlen(app->text);
}

static void enter_key(Calculator* app, char key) {
    app->invalid = false;
    if(key == '=') {
        calculate(app);
    } else if(key == 'C') {
        app->length = 0;
        app->text[0] = '\0';
    } else if(key == '<') {
        if(app->length) app->text[--app->length] = '\0';
    } else if(app->length < sizeof(app->text) - 1) {
        app->text[app->length++] = key;
        app->text[app->length] = '\0';
    }
}

int32_t calculator_app(void* p) {
    UNUSED(p);
    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));

    Calculator* calculator_state = malloc(sizeof(Calculator));
    *calculator_state = (Calculator){.mutex = furi_mutex_alloc(FuriMutexTypeNormal)};

    // Configure view port
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, calculator_draw_callback, calculator_state);
    view_port_input_callback_set(view_port, calculator_input_callback, event_queue);
    view_port_set_orientation(view_port, ViewPortOrientationVertical);

    // Register view port in GUI
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    InputEvent event;
    while(furi_message_queue_get(event_queue, &event, FuriWaitForever) == FuriStatusOk) {
        if(event.type == InputTypeShort && event.key == InputKeyBack) break;
        if(event.type != InputTypeShort && event.type != InputTypeLong) continue;

        furi_mutex_acquire(calculator_state->mutex, FuriWaitForever);
        Calculator* app = calculator_state;
        const char key = keys[app->row][app->column];
        if(event.type == InputTypeLong) {
            if(event.key == InputKeyOk && key == '(') enter_key(app, ')');
        } else {
            switch(event.key) {
            case InputKeyUp:
                if(app->row > 0) app->row--;
                break;
            case InputKeyDown:
                if(app->row < 4) app->row++;
                break;
            case InputKeyLeft:
                if(app->column > 0) app->column--;
                break;
            case InputKeyRight:
                if(app->column < 3) app->column++;
                break;
            case InputKeyOk:
                enter_key(app, key);
                break;
            default:
                break;
            }
        }
        furi_mutex_release(calculator_state->mutex);
        view_port_update(view_port);
    }
    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_mutex_free(calculator_state->mutex);
    furi_message_queue_free(event_queue);

    furi_record_close(RECORD_GUI);
    free(calculator_state);

    return 0;
}
