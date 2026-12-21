#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"
#include "../utils/file_utils.h"
#include "../utils/draw.h"

typedef enum {
    Save_START,
    Save_PNG = Save_START,
    Save_C,
#ifdef ENABLE_XBM_SAVE
    Save_XBM,
#endif
    Save_BMX, // used for Asset Packs
    Save_COUNT,
    Save_NONE
} SaveMode;

typedef enum {
    Save_Frame,
    Save_Anim,
} SaveType;

static const LocaleResource SaveModeStr[Save_COUNT] = {
    L10N_REF(FormatPNG),
    L10N_REF(FormatC),
#ifdef ENABLE_XBM_SAVE
    L10N_REF(FormatXBM),
#endif
    L10N_REF(FormatBMX),
};
const SaveMode Save_UP[Save_COUNT] = {
    Save_NONE,
    Save_PNG,
    Save_C,
#ifdef ENABLE_XBM_SAVE
    Save_XBM,
#endif
};
const SaveMode Save_DOWN[Save_COUNT] = {
    Save_C,
#ifdef ENABLE_XBM_SAVE
    Save_XBM,
#endif
    Save_BMX,
    Save_NONE};

static struct {
    SaveMode save_mode;
    SaveType save_type;
} saveModel = {.save_mode = Save_PNG, .save_type = Save_Frame};

bool save_as_anim_capable(SaveMode mode) {
    return (mode == Save_PNG || mode == Save_C);
}

void save_as_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;
    const bool animated = app->icon->frame_count > 1;
    const SaveMode selected = saveModel.save_mode;
    ie_draw_modal_panel_frame(canvas, 4, 4, 120, 55);
    canvas_set_font(canvas, FontSecondary);

    for(unsigned index = 0; index < Save_COUNT; ++index) {
        const int x = 5 + index * 29;
        if(index == (unsigned)selected) {
            canvas_draw_rbox(canvas, x, 5, 28, 14, 2);
            canvas_set_color(canvas, ColorWhite);
        }
        canvas_draw_str_aligned(canvas, x + 14, 6, AlignCenter, AlignTop, locale_resource_text(SaveModeStr[index]));
        canvas_set_color(canvas, ColorBlack);
    }

    if(animated && save_as_anim_capable(selected)) {
        furi_string_printf(
            app->text_line, L10N(FrameOnly), (unsigned)(app->icon->current_frame + 1),
            (unsigned)app->icon->frame_count);
        const bool animation = saveModel.save_type == Save_Anim;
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
        furi_string_set_str(app->text_line, L10N(SaveTo));
        elements_scrollable_text_line_centered(
            canvas, 64, 42, 110, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    }

}

bool save_as_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    bool is_anim = app->icon->frame_count > 1;

    bool consumed = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyUp: {
            if(save_as_anim_capable(saveModel.save_mode) && is_anim &&
               saveModel.save_type == Save_Anim) {
                saveModel.save_type = Save_Frame;
                break;
            }
            SaveMode next_save = Save_UP[saveModel.save_mode];
            if(next_save != Save_NONE) {
                saveModel.save_mode = next_save;
                if(save_as_anim_capable(saveModel.save_mode) && is_anim) {
                    saveModel.save_type = Save_Anim;
                }
            }
            break;
        }
        case InputKeyDown: {
            if(save_as_anim_capable(saveModel.save_mode) && is_anim &&
               saveModel.save_type == Save_Frame) {
                saveModel.save_type = Save_Anim;
                break;
            }
            SaveMode next_save = Save_DOWN[saveModel.save_mode];
            if(next_save != Save_NONE) {
                saveModel.save_mode = next_save;
                if(save_as_anim_capable(saveModel.save_mode) && is_anim) {
                    saveModel.save_type = Save_Frame;
                }
            }
            break;
        }
        case InputKeyLeft: {
            if(is_anim && save_as_anim_capable(saveModel.save_mode)) {
                app->icon->current_frame -= app->icon->current_frame > 0;
            }
            break;
        }
        case InputKeyRight: {
            if(is_anim && save_as_anim_capable(saveModel.save_mode)) {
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
            bool save_successful = false;
            switch(saveModel.save_mode) {
            case Save_PNG: {
                if(!is_anim || saveModel.save_type == Save_Frame) {
                    save_successful = png_file_save(app->icon, true);
                } else {
                    save_successful = png_file_save(app->icon, false);
                }
                break;
            }
            case Save_BMX: {
                save_successful = bmx_file_save(app->icon);
                break;
            }
            case Save_C: {
                if(!is_anim || saveModel.save_type == Save_Frame) {
                    save_successful = c_file_save(app->icon, true);
                } else {
                    save_successful = c_file_save(app->icon, false);
                }
                break;
            }
            case Save_XBM: {
                save_successful = xbm_file_save(app->icon);
                break;
            }
            default:
                break;
            }
            if(save_successful) {
                dialog_info_dialog(app, L10N(Saved), Panel_File);
                app->dirty = false;
            } else {
                dialog_info_dialog(app, L10N(SaveFailed), Panel_File);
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
