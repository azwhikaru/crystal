#include <gui/elements.h>
#include <locale/locale_strings.h>
#include "sender_view.h"

void draw_sender_view(Canvas* canvas, i2cSender* i2c_sender) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, 0, 0, 128, 64, 3);

    if(!i2c_sender->scanner->scanned) {
        scan_i2c_bus(i2c_sender->scanner);
    }

    canvas_set_font(canvas, FontSecondary);
    if(i2c_sender->scanner->nb_found <= 0) {
        elements_draw_fitted_text(canvas, 20, 5, AlignLeft, AlignTop, 108, L10N(UiNoPeripheralsFound));
        return;
    }
    // Send Button
    canvas_draw_rbox(canvas, 45, 48, 45, 13, 3);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_icon(canvas, 50, 50, &I_Ok_btn_9x9);
    elements_draw_fitted_text(canvas, 62, 51, AlignLeft, AlignTop, 66, L10N(UiSend));
    // Addr
    canvas_set_color(canvas, ColorBlack);
    elements_draw_fitted_text(canvas, 3, 5, AlignLeft, AlignTop, 38, L10N(UiAddr));
    canvas_draw_icon(canvas, 33, 5, &I_ButtonLeft_4x7);
    canvas_draw_icon(canvas, 68, 5, &I_ButtonRight_4x7);
    char addr_text[8];
    snprintf(
        addr_text,
        sizeof(addr_text),
        "0x%02x",
        (int)i2c_sender->scanner->addresses[i2c_sender->address_idx]);
    canvas_draw_str_aligned(canvas, 43, 5, AlignLeft, AlignTop, addr_text);
    // Value
    elements_draw_fitted_text(canvas, 3, 18, AlignLeft, AlignTop, 34, L10N(UiValue));
    canvas_draw_icon(canvas, 38, 22, &I_ButtonUp_7x4);
    canvas_draw_icon(canvas, 78, 22, &I_ButtonDown_7x4);
    snprintf(addr_text, sizeof(addr_text), "0x%02x", (int)i2c_sender->value);
    canvas_draw_str_aligned(canvas, 48, 18, AlignLeft, AlignTop, addr_text);
    if(i2c_sender->must_send) {
        i2c_send(i2c_sender);
    }
    // Result
    elements_draw_fitted_text(canvas, 3, 33, AlignLeft, AlignTop, 125, L10N(UiResult));
    if(i2c_sender->sended) {
        uint8_t row = 1;
        uint8_t column = 1;
        const uint8_t x_min = 3;
        const uint8_t y_min = 25;
        uint8_t x_pos = 0;
        uint8_t y_pos = 0;
        for(uint8_t i = 0; i < sizeof(i2c_sender->recv); i++) {
            x_pos = x_min + (column - 1) * 35;
            if(row == 1) {
                x_pos += 40;
            }
            y_pos = y_min + (row - 1) * 10;
            snprintf(addr_text, sizeof(addr_text), "0x%02x", (int)i2c_sender->recv[i]);
            canvas_draw_str_aligned(canvas, x_pos, y_pos, AlignLeft, AlignTop, addr_text);
            column++;
            if((row > 1 && column > 3) || (row == 1 && column > 2)) {
                column = 1;
                row++;
            }
            if(row > 2) {
                break;
            }
        }
    }
}
