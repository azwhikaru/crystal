#include "ui_drawing.h"
#include "calculator_state.h"
#include "utilities.h"
#include <gui/elements.h>
#include <locale/locale_strings.h>

static const LocaleResource mode_labels[ModeCount] = {
    [ModeNone] = L10N_REF(SelectMode),
    [ModeDecToBin] = L10N_REF(DecToBin),
    [ModeDecToHex] = L10N_REF(DecToHex),
    [ModeDecToChar] = L10N_REF(DecToChar),
    [ModeHexToBin] = L10N_REF(HexToBin),
    [ModeHexToDec] = L10N_REF(HexToDec),
    [ModeBinToDec] = L10N_REF(BinToDec),
    [ModeBinToHex] = L10N_REF(BinToHex),
};

static void scroll_text(Canvas* canvas, FuriString* buffer, int x, int y, int width, const char* text) {
    furi_string_set(buffer, text);
    elements_scrollable_text_line(canvas, x, y, width, buffer, ELEMENTS_TEXT_SCROLL_AUTO, false);
}

static void draw_result(Canvas* canvas, const Calculator* app, FuriString* buffer) {
    const char* results[ModeCount] = {
        [ModeDecToBin] = app->decToBinResult,
        [ModeDecToHex] = app->decToHexResult,
        [ModeDecToChar] = app->decToCharResult,
        [ModeHexToBin] = app->hexToBinResult,
        [ModeHexToDec] = app->hexToDecResult,
        [ModeBinToDec] = app->binToDecResult,
        [ModeBinToHex] = app->binToHexResult,
    };
    if(app->show_credit) {
        scroll_text(canvas, buffer, 4, 13, 56, L10N(Author));
        scroll_text(canvas, buffer, 4, 26, 56, "armixz");
    } else if(app->mode == ModeNone) {
        scroll_text(canvas, buffer, 4, 13, 56, L10N(SelectMode));
        scroll_text(canvas, buffer, 4, 26, 56, L10N(PressM));
    } else if(app->invalid[app->mode]) {
        scroll_text(canvas, buffer, 4, 13, 56, L10N(Invalid));
        if(app->mode == ModeDecToBin || app->mode == ModeDecToHex) {
            scroll_text(canvas, buffer, 4, 26, 56, L10N(DecimalOnly));
        } else if(app->mode == ModeDecToChar) {
            scroll_text(canvas, buffer, 4, 26, 56, L10N(ByteRange));
        } else if(app->mode == ModeBinToDec || app->mode == ModeBinToHex) {
            scroll_text(canvas, buffer, 4, 26, 56, L10N(BinaryOnly));
        }
    } else {
        scroll_text(canvas, buffer, 4, 20, 56, results[app->mode]);
    }
}

static void draw_keys(Canvas* canvas, const Calculator* app) {
    for(short row = 0; row < 5; row++) {
        const short count = row == 0 ? 1 : (row == 4 ? 4 : 5);
        for(short col = 0; col < count; col++) {
            const int x = 2 + 12 * col;
            const int y = 62 + 13 * row;
            const int width = row == 4 && col == 3 ? 24 : 12;
            const char key = row == 0 ? 'M' : getKeyAtPosition(col, row);
            const char symbol[] = {key, '\0'};
            const char* label = key == 'R' ? L10N(Clear) : (key == '<' ? "←" : symbol);
            canvas_set_color(canvas, ColorBlack);
            if(row == app->position.y && col == app->position.x) {
                canvas_draw_box(canvas, x, y, width, 13);
                canvas_set_color(canvas, ColorWhite);
            } else {
                canvas_draw_frame(canvas, x, y, width, 13);
            }
            canvas_draw_str_aligned(canvas, x + width / 2, y + 6, AlignCenter, AlignCenter, label);
        }
    }
    canvas_set_color(canvas, ColorBlack);
}

void calculator_draw_callback(Canvas* canvas, void* context) {
    Calculator* app = context;
    furi_mutex_acquire(app->mutex, FuriWaitForever);
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    FuriString* buffer = furi_string_alloc();
    canvas_draw_frame(canvas, 1, 0, 62, 40);
    draw_result(canvas, app, buffer);
    canvas_draw_frame(canvas, 1, 41, 62, 19);
    scroll_text(canvas, buffer, 4, 53, 56, app->text);
    draw_keys(canvas, app);
    scroll_text(canvas, buffer, 16, 72, 47, locale_resource_text(mode_labels[app->mode]));
    furi_string_free(buffer);
    furi_mutex_release(app->mutex);
}
