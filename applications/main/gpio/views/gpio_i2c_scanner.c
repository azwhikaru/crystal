#include <locale/locale_strings.h>
#include <gui/elements.h>
#include "gpio_i2c_scanner.h"
#include "../gpio_items.h"

#include <string.h>

struct GpioI2CScanner {
    View* view;
    GpioI2CScannerOkCallback callback;
    void* context;
};

typedef struct {
    uint8_t items;
    uint8_t responding_address[AVAILABLE_NONRESVERED_I2C_ADDRESSES];
} GpioI2CScannerModel;

static bool gpio_i2c_scanner_process_ok(GpioI2CScanner* gpio_i2c_scanner, InputEvent* event);

static void gpio_i2c_scanner_draw_callback(Canvas* canvas, void* _model) {
    GpioI2CScannerModel* model = _model;

    FuriString* line = furi_string_alloc();
    canvas_set_font(canvas, FontCompact);
    elements_button_center(canvas, L10N(GpioStartScan));
    canvas_draw_line(canvas, 2, 13, 125, 13);

    furi_string_set_str(line, L10N(GpioScanTitle));
    elements_string_fit_width(canvas, line, 66);
    canvas_draw_str(canvas, 2, 11, furi_string_get_cstr(line));
    furi_string_printf(line, L10N(GpioScanDeviceCount), model->items);
    elements_string_fit_width(canvas, line, 56);
    canvas_draw_str_aligned(
        canvas, 126, 11, AlignRight, AlignBottom, furi_string_get_cstr(line));

    furi_string_printf(line, "%s %u", L10N(GpioSDA), 15u);
    elements_string_fit_width(canvas, line, 43);
    canvas_draw_str(canvas, 3, 25, furi_string_get_cstr(line));
    furi_string_printf(line, "%s %u", L10N(GpioSCL), 16u);
    elements_string_fit_width(canvas, line, 43);
    canvas_draw_str(canvas, 3, 39, furi_string_get_cstr(line));

    furi_string_set_str(line, L10N(GpioScanAddresses));
    elements_string_fit_width(canvas, line, 76);
    canvas_draw_str(canvas, 49, 25, furi_string_get_cstr(line));

    canvas_set_font(canvas, FontBatteryPercent);
    const size_t shown = MIN(model->items, 9u);
    for(size_t index = 0; index < shown; index += 3) {
        furi_string_reset(line);
        for(size_t item = index; item < MIN(index + 3, shown); item++) {
            furi_string_cat_printf(
                line, item == index ? "0x%02X" : " 0x%02X", model->responding_address[item]);
        }
        canvas_draw_str(canvas, 49, 32 + 8 * (index / 3), furi_string_get_cstr(line));
    }
    furi_string_free(line);
}

static bool gpio_i2c_scanner_input_callback(InputEvent* event, void* context) {
    furi_assert(context);
    GpioI2CScanner* gpio_i2c_scanner = context;
    bool consumed = false;

    if(event->key == InputKeyOk) {
        consumed = gpio_i2c_scanner_process_ok(gpio_i2c_scanner, event);
    }

    return consumed;
}

static bool gpio_i2c_scanner_process_ok(GpioI2CScanner* gpio_i2c_scanner, InputEvent* event) {
    bool consumed = false;
    gpio_i2c_scanner->callback(event->type, gpio_i2c_scanner->context);

    return consumed;
}

GpioI2CScanner* gpio_i2c_scanner_alloc() {
    GpioI2CScanner* gpio_i2c_scanner = malloc(sizeof(GpioI2CScanner));

    gpio_i2c_scanner->view = view_alloc();
    view_allocate_model(gpio_i2c_scanner->view, ViewModelTypeLocking, sizeof(GpioI2CScannerModel));
    view_set_context(gpio_i2c_scanner->view, gpio_i2c_scanner);
    view_set_draw_callback(gpio_i2c_scanner->view, gpio_i2c_scanner_draw_callback);
    view_set_input_callback(gpio_i2c_scanner->view, gpio_i2c_scanner_input_callback);

    return gpio_i2c_scanner;
}

void gpio_i2c_scanner_free(GpioI2CScanner* gpio_i2c_scanner) {
    furi_assert(gpio_i2c_scanner);
    view_free(gpio_i2c_scanner->view);
    free(gpio_i2c_scanner);
}

View* gpio_i2c_scanner_get_view(GpioI2CScanner* gpio_i2c_scanner) {
    furi_assert(gpio_i2c_scanner);
    return gpio_i2c_scanner->view;
}

void gpio_i2c_scanner_set_ok_callback(
    GpioI2CScanner* gpio_i2c_scanner,
    GpioI2CScannerOkCallback callback,
    void* context) {
    furi_assert(gpio_i2c_scanner);
    furi_assert(callback);
    with_view_model(
        gpio_i2c_scanner->view,
        GpioI2CScannerModel * model,
        {
            UNUSED(model);
            gpio_i2c_scanner->callback = callback;
            gpio_i2c_scanner->context = context;
        },
        false);
}

void gpio_i2c_scanner_update_state(GpioI2CScanner* instance, I2CScannerState* st) {
    furi_assert(instance);
    furi_assert(st);

    with_view_model(
        instance->view,
        GpioI2CScannerModel * model,
        {
            model->items = st->items;

            for(int i = 0; i < model->items; i++) {
                model->responding_address[i] = st->responding_address[i];
            }
        },
        true);
}
