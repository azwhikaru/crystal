#include <locale/locale_strings.h>
#include "subghz_read_raw.h"

#include <furi.h>
#include <furi_hal.h>
#include <input/input.h>
#include <gui/elements_i.h>

#include <assets_icons.h>

#define TAG "SubGhzReadRaw"

#define SUBGHZ_READ_RAW_RSSI_HISTORY_SIZE 100
#define SUBGHZ_RAW_GRAPH_RIGHT            112
#define SUBGHZ_RAW_GRAPH_BOTTOM           47
#define SUBGHZ_RAW_RSSI_LEVELS             33

struct SubGhzReadRAW {
    View* view;
    SubGhzReadRAWCallback callback;
    void* context;
};

typedef struct {
    FuriString* frequency_str;
    FuriString* preset_str;
    FuriString* sample_write;
    FuriString* file_name;
    uint8_t* rssi_history;
    uint8_t rssi_current;
    bool rssi_history_end;
    uint8_t ind_write;
    uint8_t ind_sin;
    SubGhzReadRAWStatus status;
    bool raw_send_only;
    float raw_threshold_rssi;
    SubGhzRadioDeviceType device_type;
} SubGhzReadRAWModel;

void subghz_read_raw_set_callback(
    SubGhzReadRAW* subghz_read_raw,
    SubGhzReadRAWCallback callback,
    void* context) {
    furi_assert(subghz_read_raw);
    furi_assert(callback);
    subghz_read_raw->callback = callback;
    subghz_read_raw->context = context;
}

void subghz_read_raw_add_data_statusbar(
    SubGhzReadRAW* instance,
    const char* frequency_str,
    const char* preset_str) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            furi_string_set(model->frequency_str, frequency_str);
            furi_string_set(model->preset_str, preset_str);
        },
        true);
}

void subghz_read_raw_set_radio_device_type(
    SubGhzReadRAW* instance,
    SubGhzRadioDeviceType device_type) {
    furi_assert(instance);
    with_view_model(
        instance->view, SubGhzReadRAWModel * model, { model->device_type = device_type; }, true);
}

void subghz_read_raw_add_data_rssi(SubGhzReadRAW* instance, float rssi, bool trace) {
    furi_assert(instance);
    uint8_t u_rssi = 0;

    if(rssi < SUBGHZ_RAW_THRESHOLD_MIN) {
        u_rssi = 0;
    } else {
        u_rssi = (uint8_t)((rssi - SUBGHZ_RAW_THRESHOLD_MIN) / 2.7f);
    }

    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            model->rssi_current = u_rssi;
            if(trace) {
                model->rssi_history[model->ind_write++] = u_rssi;
            } else {
                model->rssi_history[model->ind_write] = u_rssi;
            }

            if(model->ind_write >= SUBGHZ_READ_RAW_RSSI_HISTORY_SIZE) {
                model->rssi_history_end = true;
                model->ind_write = 0;
            }
        },
        true);
}

void subghz_read_raw_update_sample_write(SubGhzReadRAW* instance, size_t sample) {
    furi_assert(instance);

    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            furi_string_printf(model->sample_write, L10N(SubghzZuSpl), sample);
        },
        false);
}

void subghz_read_raw_stop_send(SubGhzReadRAW* instance) {
    furi_assert(instance);

    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            switch(model->status) {
            case SubGhzReadRAWStatusTXRepeat:
            case SubGhzReadRAWStatusLoadKeyTXRepeat:
                instance->callback(SubGhzCustomEventViewReadRAWSendStart, instance->context);
                break;
            case SubGhzReadRAWStatusTX:
                model->status = SubGhzReadRAWStatusIDLE;
                break;
            case SubGhzReadRAWStatusLoadKeyTX:
                model->status = SubGhzReadRAWStatusLoadKeyIDLE;
                break;

            default:
                FURI_LOG_W(TAG, "unknown status");
                model->status = SubGhzReadRAWStatusIDLE;
                break;
            }
        },
        true);
}

void subghz_read_raw_update_sin(SubGhzReadRAW* instance) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            if(model->ind_sin++ > 62) {
                model->ind_sin = 0;
            }
        },
        true);
}

static int8_t subghz_read_raw_tab_sin(uint8_t x) {
    const uint8_t tab_sin[64] = {0,   3,   6,   9,   12,  16,  19,  22,  25,  28,  31,  34,  37,
                                 40,  43,  46,  49,  51,  54,  57,  60,  63,  65,  68,  71,  73,
                                 76,  78,  81,  83,  85,  88,  90,  92,  94,  96,  98,  100, 102,
                                 104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121,
                                 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127};

    int8_t r = tab_sin[((x & 0x40) ? -x - 1 : x) & 0x3f];
    if(x & 0x80) return -r;
    return r;
}

static void subghz_read_raw_draw_sin(Canvas* canvas, SubGhzReadRAWModel* model, int32_t top) {
    const int32_t center = (top + SUBGHZ_RAW_GRAPH_BOTTOM) / 2;
    const int32_t amplitude = center - top - 1;
    for(int32_t x = SUBGHZ_RAW_GRAPH_RIGHT - 2; x > 0; x--) {
        const uint8_t phase = x + model->ind_sin * 16;
        const int32_t y1 = center - subghz_read_raw_tab_sin(phase) * amplitude / 127;
        const int32_t y2 = center + subghz_read_raw_tab_sin((phase + 1) * 2) * amplitude / 127;
        canvas_draw_line(canvas, x, y1, x + 1, y2);
        canvas_draw_line(canvas, x + 1, y1, x + 2, y2);
    }
}

static void subghz_read_raw_draw_scale(Canvas* canvas, SubGhzReadRAWModel* model, int32_t top) {
    const int32_t phase = model->rssi_history_end ? model->ind_write % 15 : 0;
    const int32_t major_tick = SUBGHZ_RAW_GRAPH_RIGHT - phase;
    for(int32_t x = major_tick + 10; x >= 0; x -= 5) {
        if(x <= SUBGHZ_RAW_GRAPH_RIGHT) {
            const int32_t length = (x - major_tick) % 15 == 0 ? 4 : 2;
            canvas_draw_line(canvas, x, top, x, top + length);
        }
    }
}

static int32_t subghz_read_raw_rssi_y(int32_t top, uint8_t level) {
    const int32_t base = SUBGHZ_RAW_GRAPH_BOTTOM - 1;
    const int32_t height = base - top - 2;
    return base - MIN(level, SUBGHZ_RAW_RSSI_LEVELS) * height / SUBGHZ_RAW_RSSI_LEVELS;
}

static void subghz_read_raw_draw_rssi(Canvas* canvas, SubGhzReadRAWModel* model, int32_t top) {
    const int32_t history_size = SUBGHZ_READ_RAW_RSSI_HISTORY_SIZE;
    const int32_t cursor = model->rssi_history_end ? history_size : model->ind_write;
    const int32_t first = model->rssi_history_end ? 1 : 0;
    const int32_t offset = model->rssi_history_end ? model->ind_write : 0;
    const int32_t base = SUBGHZ_RAW_GRAPH_BOTTOM - 1;
    for(int32_t x = first; x <= cursor; x++) {
        const int32_t index = (x + offset) % history_size;
        canvas_draw_line(canvas, x, base, x, subghz_read_raw_rssi_y(top, model->rssi_history[index]));
    }

    const int32_t current = subghz_read_raw_rssi_y(top, model->rssi_current);
    canvas_draw_line(canvas, cursor + 1, base, cursor + 1, current);
    if(cursor > 3) {
        canvas_draw_line(canvas, cursor - 1, base, cursor - 1, current);
        for(int32_t y = top + 2; y < base; y += 4) {
            canvas_draw_line(canvas, cursor, y, cursor, MIN(y + 2, base));
        }
        canvas_draw_line(canvas, cursor - 2, top + 1, cursor + 2, top + 1);
    }
}

static void
    subghz_read_raw_draw_threshold_rssi(Canvas* canvas, SubGhzReadRAWModel* model, int32_t top) {
    const int32_t x = SUBGHZ_RAW_GRAPH_RIGHT + 2;
    int32_t y = SUBGHZ_RAW_GRAPH_BOTTOM;
    if(model->raw_threshold_rssi > SUBGHZ_RAW_THRESHOLD_MIN) {
        const uint8_t level = (model->raw_threshold_rssi - SUBGHZ_RAW_THRESHOLD_MIN) / 2.7f;
        y = subghz_read_raw_rssi_y(top, level);
        for(int32_t dash = 0; dash < SUBGHZ_RAW_GRAPH_RIGHT; dash += 6) {
            canvas_draw_line(canvas, dash, y, MIN(dash + 3, SUBGHZ_RAW_GRAPH_RIGHT), y);
        }
    }
    canvas_draw_line(canvas, x, y - 2, x, y + 2);
    canvas_draw_line(canvas, x - 1, y - 1, x - 1, y + 1);
    canvas_draw_dot(canvas, x - 2, y);
}

static void subghz_read_raw_draw_header_row(
    Canvas* canvas,
    int32_t y,
    const char* left,
    const char* right,
    Align right_alignment) {
    const int32_t margin = 1;
    const int32_t gap = 4;
    const int32_t width = canvas_width(canvas) - margin * 2;
    const int32_t left_width = MIN(canvas_string_width(canvas, left), (width - gap) / 2);
    const int32_t right_x = margin + left_width + gap;
    const int32_t right_width = width - left_width - gap;
    elements_draw_fitted_text(canvas, margin, y, AlignLeft, AlignTop, left_width, left);
    elements_draw_fitted_text(
        canvas,
        right_alignment == AlignRight ? width + margin : right_x,
        y,
        right_alignment,
        AlignTop,
        right_width,
        right);
}

static void subghz_read_raw_draw(Canvas* canvas, SubGhzReadRAWModel* model) {
    bool show_rssi = true;
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontCompact);

    const int32_t header_line = canvas_current_font_height(canvas) + 1;
    const int32_t top = 1 + header_line * 2;
    subghz_read_raw_draw_header_row(
        canvas,
        1,
        furi_string_get_cstr(model->frequency_str),
        furi_string_get_cstr(model->preset_str),
        AlignLeft);
    subghz_read_raw_draw_header_row(
        canvas,
        1 + header_line,
        model->device_type == SubGhzRadioDeviceTypeInternal ? L10N(SubghzInternal) :
                                                             L10N(SubghzExternal),
        furi_string_get_cstr(model->sample_write),
        AlignRight);

    canvas_draw_line(canvas, 0, top, SUBGHZ_RAW_GRAPH_RIGHT, top);
    canvas_draw_line(
        canvas, 0, SUBGHZ_RAW_GRAPH_BOTTOM, SUBGHZ_RAW_GRAPH_RIGHT, SUBGHZ_RAW_GRAPH_BOTTOM);
    canvas_draw_line(
        canvas, SUBGHZ_RAW_GRAPH_RIGHT, top, SUBGHZ_RAW_GRAPH_RIGHT, SUBGHZ_RAW_GRAPH_BOTTOM);

    switch(model->status) {
    case SubGhzReadRAWStatusIDLE:
        elements_button_left(canvas, L10N(CommonErase));
        elements_button_center(canvas, L10N(CommonSend));
        elements_button_right(canvas, L10N(CommonSave));
        break;
    case SubGhzReadRAWStatusLoadKeyIDLE:
        if(!model->raw_send_only) {
            elements_button_bounded(canvas, L10N(SubghzNew), AlignLeft, 41);
            elements_button_bounded(canvas, L10N(CommonMore), AlignRight, 41);
        }
        elements_button_bounded(canvas, L10N(CommonSend), AlignCenter, 42);
        break;

    case SubGhzReadRAWStatusTX:
    case SubGhzReadRAWStatusTXRepeat:
    case SubGhzReadRAWStatusLoadKeyTX:
    case SubGhzReadRAWStatusLoadKeyTXRepeat:
        show_rssi = false;
        elements_button_center(canvas, L10N(SubghzHoldToRepeat));
        break;

    case SubGhzReadRAWStatusStart:
        elements_button_bounded(canvas, L10N(CommonConfig), AlignLeft, 50);
        elements_button_bounded(canvas, L10N(SubghzREC), AlignCenter, 42);
        break;

    default:
        elements_button_center(canvas, L10N(CommonStop));
        break;
    }

    if(!show_rssi) {
        subghz_read_raw_draw_sin(canvas, model, top);
    } else if(
        model->status == SubGhzReadRAWStatusLoadKeyIDLE && !furi_string_empty(model->file_name)) {
        elements_draw_fitted_text(
            canvas,
            SUBGHZ_RAW_GRAPH_RIGHT / 2,
            (top + SUBGHZ_RAW_GRAPH_BOTTOM) / 2,
            AlignCenter,
            AlignCenter,
            SUBGHZ_RAW_GRAPH_RIGHT - 8,
            furi_string_get_cstr(model->file_name));
    } else {
        subghz_read_raw_draw_rssi(canvas, model, top);
        subghz_read_raw_draw_scale(canvas, model, top);
        subghz_read_raw_draw_threshold_rssi(canvas, model, top);

        const char* axis = L10N(SubghzRssi);
        const int32_t baseline =
            (top + SUBGHZ_RAW_GRAPH_BOTTOM + canvas_string_width(canvas, axis)) / 2;
        canvas_set_font_direction(canvas, CanvasDirectionBottomToTop);
        canvas_draw_str(canvas, canvas_width(canvas) - 2, baseline, axis);
        canvas_set_font_direction(canvas, CanvasDirectionLeftToRight);
    }
}

bool subghz_read_raw_input(InputEvent* event, void* context) {
    furi_assert(context);
    SubGhzReadRAW* instance = context;

    if((event->key == InputKeyOk) &&
       (event->type == InputTypeLong || event->type == InputTypeRepeat)) {
        //we check that if we hold the transfer button,
        //further check of events is not needed, we exit
        return false;
    } else if(event->key == InputKeyOk && event->type == InputTypePress) {
        uint8_t ret = false;
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                switch(model->status) {
                case SubGhzReadRAWStatusIDLE:
                    // Start TX
                    instance->callback(SubGhzCustomEventViewReadRAWSendStart, instance->context);
                    model->status = SubGhzReadRAWStatusTXRepeat;
                    ret = true;
                    break;
                case SubGhzReadRAWStatusTX:
                    // Start TXRepeat
                    model->status = SubGhzReadRAWStatusTXRepeat;
                    break;
                case SubGhzReadRAWStatusLoadKeyIDLE:
                    // Start Load Key TX
                    instance->callback(SubGhzCustomEventViewReadRAWSendStart, instance->context);
                    model->status = SubGhzReadRAWStatusLoadKeyTXRepeat;
                    ret = true;
                    break;
                case SubGhzReadRAWStatusLoadKeyTX:
                    // Start Load Key TXRepeat
                    model->status = SubGhzReadRAWStatusLoadKeyTXRepeat;
                    break;

                default:
                    break;
                }
            },
            ret);
    } else if(event->key == InputKeyOk && event->type == InputTypeRelease) {
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                if(model->status == SubGhzReadRAWStatusTXRepeat) {
                    // Stop repeat TX
                    model->status = SubGhzReadRAWStatusTX;
                } else if(model->status == SubGhzReadRAWStatusLoadKeyTXRepeat) {
                    // Stop repeat TX
                    model->status = SubGhzReadRAWStatusLoadKeyTX;
                }
            },
            false);
    } else if(event->key == InputKeyBack && event->type == InputTypeShort) {
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                switch(model->status) {
                case SubGhzReadRAWStatusREC:
                    //Stop REC
                    instance->callback(SubGhzCustomEventViewReadRAWIDLE, instance->context);
                    model->status = SubGhzReadRAWStatusIDLE;
                    break;
                case SubGhzReadRAWStatusLoadKeyTX:
                    //Stop TxRx
                    instance->callback(SubGhzCustomEventViewReadRAWTXRXStop, instance->context);
                    model->status = SubGhzReadRAWStatusLoadKeyIDLE;
                    break;
                case SubGhzReadRAWStatusTX:
                    //Stop TxRx
                    instance->callback(SubGhzCustomEventViewReadRAWTXRXStop, instance->context);
                    model->status = SubGhzReadRAWStatusIDLE;
                    break;
                case SubGhzReadRAWStatusLoadKeyIDLE:
                    //Exit
                    instance->callback(SubGhzCustomEventViewReadRAWBack, instance->context);
                    break;

                default:
                    //Exit
                    instance->callback(SubGhzCustomEventViewReadRAWBack, instance->context);
                    break;
                }
            },
            true);
    } else if(event->key == InputKeyLeft && event->type == InputTypeShort) {
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                if(!model->raw_send_only) {
                    if(model->status == SubGhzReadRAWStatusStart) {
                        //Config
                        instance->callback(SubGhzCustomEventViewReadRAWConfig, instance->context);
                    } else if(
                        (model->status == SubGhzReadRAWStatusIDLE) ||
                        (model->status == SubGhzReadRAWStatusLoadKeyIDLE)) {
                        //Erase
                        model->status = SubGhzReadRAWStatusStart;
                        model->rssi_history_end = false;
                        model->ind_write = 0;
                        furi_string_set(model->sample_write, L10N(Subghz0Spl));
                        furi_string_reset(model->file_name);
                        instance->callback(SubGhzCustomEventViewReadRAWErase, instance->context);
                    }
                }
            },
            true);
    } else if(event->key == InputKeyRight && event->type == InputTypeShort) {
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                if(!model->raw_send_only) {
                    if(model->status == SubGhzReadRAWStatusIDLE) {
                        //Save
                        instance->callback(SubGhzCustomEventViewReadRAWSave, instance->context);
                    } else if(model->status == SubGhzReadRAWStatusLoadKeyIDLE) {
                        //More
                        instance->callback(SubGhzCustomEventViewReadRAWMore, instance->context);
                    }
                }
            },
            true);
    } else if(event->key == InputKeyOk && event->type == InputTypeShort) {
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                if(model->status == SubGhzReadRAWStatusStart) {
                    //Record
                    instance->callback(SubGhzCustomEventViewReadRAWREC, instance->context);
                    model->status = SubGhzReadRAWStatusREC;
                    model->ind_write = 0;
                    model->rssi_history_end = false;
                } else if(model->status == SubGhzReadRAWStatusREC) {
                    //Stop
                    instance->callback(SubGhzCustomEventViewReadRAWIDLE, instance->context);
                    model->status = SubGhzReadRAWStatusIDLE;
                }
            },
            true);
    }
    return true;
}

void subghz_read_raw_set_status(
    SubGhzReadRAW* instance,
    SubGhzReadRAWStatus status,
    const char* file_name,
    float raw_threshold_rssi) {
    furi_assert(instance);

    switch(status) {
    case SubGhzReadRAWStatusStart:
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                model->status = SubGhzReadRAWStatusStart;
                model->rssi_history_end = false;
                model->ind_write = 0;
                furi_string_reset(model->file_name);
                furi_string_set(model->sample_write, L10N(Subghz0Spl));
                model->raw_threshold_rssi = raw_threshold_rssi;
            },
            true);
        break;
    case SubGhzReadRAWStatusIDLE:
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            { model->status = SubGhzReadRAWStatusIDLE; },
            true);
        break;
    case SubGhzReadRAWStatusLoadKeyTX:
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                model->status = SubGhzReadRAWStatusLoadKeyIDLE;
                model->rssi_history_end = false;
                model->ind_write = 0;
                furi_string_set(model->file_name, file_name);
                furi_string_set(model->sample_write, L10N(SubghzRAW));
            },
            true);
        break;
    case SubGhzReadRAWStatusSaveKey:
        with_view_model(
            instance->view,
            SubGhzReadRAWModel * model,
            {
                model->status = SubGhzReadRAWStatusLoadKeyIDLE;
                if(!model->ind_write) {
                    furi_string_set(model->file_name, file_name);
                    furi_string_set(model->sample_write, L10N(SubghzRAW));
                } else {
                    furi_string_reset(model->file_name);
                }
            },
            true);
        break;

    default:
        FURI_LOG_W(TAG, "unknown status");
        break;
    }
}

void subghz_read_raw_enter(void* context) {
    furi_assert(context);
    //SubGhzReadRAW* instance = context;
}

void subghz_read_raw_exit(void* context) {
    furi_assert(context);
    SubGhzReadRAW* instance = context;

    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            if(model->status != SubGhzReadRAWStatusIDLE &&
               model->status != SubGhzReadRAWStatusStart &&
               model->status != SubGhzReadRAWStatusLoadKeyIDLE) {
                instance->callback(SubGhzCustomEventViewReadRAWIDLE, instance->context);
                model->status = SubGhzReadRAWStatusStart;
            }
        },
        true);
}

SubGhzReadRAW* subghz_read_raw_alloc(bool raw_send_only) {
    SubGhzReadRAW* instance = malloc(sizeof(SubGhzReadRAW));

    // View allocation and configuration
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SubGhzReadRAWModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, (ViewDrawCallback)subghz_read_raw_draw);
    view_set_input_callback(instance->view, subghz_read_raw_input);
    view_set_enter_callback(instance->view, subghz_read_raw_enter);
    view_set_exit_callback(instance->view, subghz_read_raw_exit);

    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            model->frequency_str = furi_string_alloc();
            model->preset_str = furi_string_alloc();
            model->sample_write = furi_string_alloc();
            model->file_name = furi_string_alloc();
            model->raw_send_only = raw_send_only;
            model->rssi_history = malloc(SUBGHZ_READ_RAW_RSSI_HISTORY_SIZE * sizeof(uint8_t));
            model->raw_threshold_rssi = -127.0f;
        },
        true);

    return instance;
}

void subghz_read_raw_free(SubGhzReadRAW* instance) {
    furi_assert(instance);

    with_view_model(
        instance->view,
        SubGhzReadRAWModel * model,
        {
            furi_string_free(model->frequency_str);
            furi_string_free(model->preset_str);
            furi_string_free(model->sample_write);
            furi_string_free(model->file_name);
            free(model->rssi_history);
        },
        true);
    view_free(instance->view);
    free(instance);
}

View* subghz_read_raw_get_view(SubGhzReadRAW* instance) {
    furi_assert(instance);
    return instance->view;
}
