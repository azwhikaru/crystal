#include <locale/locale_strings.h>
#include <string.h>
#include "gpio_reader.h"
#include "../gpio_item.h"

#include <gui/elements.h>
#include <furi_hal_resources.h>

struct GpioReader {
    View* view;
    GpioReaderOkCallback callback;
    void* context;
};

typedef struct {
    uint8_t pin_idx;
    bool pullUp[GPIO_ITEM_COUNT];
} GpioReaderModel;

static bool gpio_reader_process_ok(GpioReader* gpio_reader, InputEvent* event);
static bool gpio_reader_process_left(GpioReader* gpio_reader);
static bool gpio_reader_process_right(GpioReader* gpio_reader);

static void gpio_reader_draw_callback(Canvas* canvas, void* _model) {
    GpioReaderModel* model = _model;
    canvas_set_font(canvas, FontPrimary);
    elements_draw_fitted_text(canvas, 64, 1, AlignCenter, AlignTop, 124, L10N(Reader));
    canvas_set_font(canvas, FontKeyboard);
    for(uint8_t i = 0; i < GPIO_ITEM_COUNT; i++) {
        const int32_t x = 8 + 16 * i;
        const char* name = gpio_item_get_pin_name(i);
        const char* port = strrchr(name, 'P');
        canvas_draw_str_aligned(canvas, x, 15, AlignCenter, AlignTop, port ? port + 1 : name);
        canvas_draw_codepoint(canvas, x - 3, 33, '0' + gpio_item_get_pin(i));
        canvas_draw_codepoint(canvas, x - 3, 58, '0' + model->pullUp[i]);
        if(i == model->pin_idx) canvas_draw_line(canvas, x - 3, 62, x + 3, 62);
    }
    canvas_set_font(canvas, FontSecondary);
    elements_draw_fitted_text(canvas, 64, 36, AlignCenter, AlignTop, 124, L10N(PullUp));
}

static bool gpio_reader_input_callback(InputEvent* event, void* context) {
    furi_assert(context);
    GpioReader* gpio_reader = context;
    bool consumed = false;

    if(event->type == InputTypeShort) {
        if(event->key == InputKeyRight) {
            consumed = gpio_reader_process_right(gpio_reader);
        } else if(event->key == InputKeyLeft) {
            consumed = gpio_reader_process_left(gpio_reader);
        }
    } else if(event->key == InputKeyOk) {
        consumed = gpio_reader_process_ok(gpio_reader, event);
    }

    return consumed;
}

static bool gpio_reader_process_left(GpioReader* gpio_reader) {
    with_view_model(
        gpio_reader->view,
        GpioReaderModel * model,
        {
            if(model->pin_idx) {
                model->pin_idx--;
            }
        },
        true);
    return true;
}

static bool gpio_reader_process_right(GpioReader* gpio_reader) {
    with_view_model(
        gpio_reader->view,
        GpioReaderModel * model,
        {
            if(model->pin_idx < GPIO_ITEM_COUNT - 1) {
                model->pin_idx++;
            }
        },
        true);
    return true;
}

static bool gpio_reader_process_ok(GpioReader* gpio_reader, InputEvent* event) {
    bool consumed = false;

    with_view_model(
        gpio_reader->view,
        GpioReaderModel * model,
        {
            if(event->type == InputTypePress) {
                if(model->pullUp[model->pin_idx]) {
                    gpio_item_configure_pin(model->pin_idx, GpioModeInput, GpioPullDown);
                    model->pullUp[model->pin_idx] = 0;
                    consumed = true;
                } else {
                    gpio_item_configure_pin(model->pin_idx, GpioModeInput, GpioPullUp);
                    model->pullUp[model->pin_idx] = 1;
                    consumed = true;
                }
            }
            gpio_reader->callback(event->type, gpio_reader->context);
        },
        true);

    return consumed;
}

GpioReader* gpio_reader_alloc() {
    GpioReader* gpio_reader = malloc(sizeof(GpioReader));

    gpio_reader->view = view_alloc();
    view_allocate_model(gpio_reader->view, ViewModelTypeLocking, sizeof(GpioReaderModel));
    view_set_context(gpio_reader->view, gpio_reader);
    view_set_draw_callback(gpio_reader->view, gpio_reader_draw_callback);
    view_set_input_callback(gpio_reader->view, gpio_reader_input_callback);

    return gpio_reader;
}

void gpio_reader_free(GpioReader* gpio_reader) {
    furi_assert(gpio_reader);
    view_free(gpio_reader->view);
    free(gpio_reader);
}

View* gpio_reader_get_view(GpioReader* gpio_reader) {
    furi_assert(gpio_reader);
    return gpio_reader->view;
}

void gpio_reader_set_ok_callback(
    GpioReader* gpio_reader,
    GpioReaderOkCallback callback,
    void* context) {
    furi_assert(gpio_reader);
    furi_assert(callback);
    with_view_model(
        gpio_reader->view,
        GpioReaderModel * model,
        {
            UNUSED(model);
            gpio_reader->callback = callback;
            gpio_reader->context = context;
        },
        false);
}
