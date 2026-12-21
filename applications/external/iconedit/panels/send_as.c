#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"
#include "../utils/draw.h"

typedef enum {
    Send_START,
    Send_PNG = Send_START,
    Send_C,
    Send_BMX,
    Send_COUNT,
    Send_NONE
} SendMode;

typedef enum {
    Send_Frame,
    Send_Anim,
} SendType;

static const LocaleResource SendModeStr[Send_COUNT] = {
    L10N_REF(FormatPNG),
    L10N_REF(FormatC),
    L10N_REF(FormatBMX),
};
const SendMode Send_UP[Send_COUNT] = {
    Send_NONE,
    Send_PNG,
    Send_C,
};
const SendMode Send_DOWN[Send_COUNT] = {Send_C, Send_BMX, Send_NONE};

static struct {
    SendMode send_mode;
    SendType send_type;
} sendModel = {.send_mode = Send_PNG};

bool send_as_anim_capable(SendMode mode) {
    return (mode == Send_PNG || mode == Send_C);
}

void send_as_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;
    const bool animated = app->icon->frame_count > 1;
    const SendMode selected = sendModel.send_mode;
    ie_draw_modal_panel_frame(canvas, 4, 4, 120, 55);
    canvas_set_font(canvas, FontSecondary);

    for(unsigned index = 0; index < Send_COUNT; ++index) {
        const int x = 5 + index * 29;
        if(index == (unsigned)selected) {
            canvas_draw_rbox(canvas, x, 5, 28, 14, 2);
            canvas_set_color(canvas, ColorWhite);
        }
        canvas_draw_str_aligned(canvas, x + 14, 6, AlignCenter, AlignTop, locale_resource_text(SendModeStr[index]));
        canvas_set_color(canvas, ColorBlack);
    }

    if(animated && send_as_anim_capable(selected)) {
        furi_string_printf(
            app->text_line, L10N(FrameOnly), (unsigned)(app->icon->current_frame + 1),
            (unsigned)app->icon->frame_count);
        const bool animation = sendModel.send_type == Send_Anim;
        for(int row = 0; row < 2; ++row) {
            const int y = 23 + row * 16;
            const bool active = animation == (row == 1);
            if(active) {
                canvas_draw_rbox(canvas, 8, y, 112, 14, 2);
                canvas_set_color(canvas, ColorWhite);
            }
            if(row) furi_string_set_str(app->text_line, L10N(Animation));
            elements_scrollable_text_line_centered(
                canvas, 64, y + 12, 104, app->text_line,
                active ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false, true);
            canvas_set_color(canvas, ColorBlack);
        }
    } else {
        furi_string_set_str(app->text_line, L10N(SendTo));
        elements_scrollable_text_line_centered(
            canvas, 64, 42, 110, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    }

}

bool send_as_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    bool is_anim = app->icon->frame_count > 1;

    bool consumed = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyUp: {
            if(send_as_anim_capable(sendModel.send_mode) && is_anim &&
               sendModel.send_type == Send_Anim) {
                sendModel.send_type = Send_Frame;
                break;
            }
            SendMode next_send = Send_UP[sendModel.send_mode];
            if(next_send != Send_NONE) {
                sendModel.send_mode = next_send;
                if(send_as_anim_capable(sendModel.send_mode) && is_anim) {
                    sendModel.send_type = Send_Anim;
                }
            }
            break;
        }
        case InputKeyDown: {
            if(send_as_anim_capable(sendModel.send_mode) && is_anim &&
               sendModel.send_type == Send_Frame) {
                sendModel.send_type = Send_Anim;
                break;
            }
            SendMode next_send = Send_DOWN[sendModel.send_mode];
            if(next_send != Send_NONE) {
                sendModel.send_mode = next_send;
                if(send_as_anim_capable(sendModel.send_mode) && is_anim) {
                    sendModel.send_type = Send_Frame;
                }
            }
            break;
        }
        case InputKeyLeft: {
            if(is_anim && send_as_anim_capable(sendModel.send_mode)) {
                app->icon->current_frame -= app->icon->current_frame > 0;
            }
            break;
        }
        case InputKeyRight: {
            if(is_anim && send_as_anim_capable(sendModel.send_mode)) {
                app->icon->current_frame += app->icon->current_frame < app->icon->frame_count - 1;
            }
            break;
        }
        case InputKeyBack: {
            consumed = false; // send control back to File panel
            app->panel = Panel_File;
            break;
        }
        case InputKeyOk: {
            switch(sendModel.send_mode) {
            case Send_PNG: {
                app->panel = Panel_SendUSB;
                if(!is_anim || sendModel.send_type == Send_Frame) {
                    send_usb_start(app->icon, SendAsPNG, true);
                } else {
                    send_usb_start(app->icon, SendAsPNG, false);
                }
                break;
            }
            case Send_C: {
                app->panel = Panel_SendUSB;
                if(!is_anim || sendModel.send_type == Send_Frame) {
                    send_usb_start(app->icon, SendAsC, true);
                } else {
                    send_usb_start(app->icon, SendAsC, false);
                }
                break;
            }
            case Send_BMX: {
                app->panel = Panel_SendUSB;
                send_usb_start(app->icon, SendAsBMX, true);
                break;
            }
            default:
                break;
            }
            consumed = false;
            break;
        }
        default:
            break;
        }
    }
    return consumed;
}
