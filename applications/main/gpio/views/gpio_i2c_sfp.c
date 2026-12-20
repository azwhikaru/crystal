#include <locale/locale_strings.h>
#include <gui/elements.h>
#include "gpio_i2c_sfp.h"
#include "../gpio_items.h"

#include <string.h>

struct GpioI2CSfp {
    View* view;
    GpioI2CSfpOkCallback callback;
    void* context;
};

typedef struct {
    char vendor[32];
    char oui[32];
    char rev[32];
    char pn[32];
    char sn[32];
    char dc[32];
    uint8_t type;
    char connector[32];
    int wavelength;
    int sm_reach;
    int mm_reach_om3;
    int bitrate;
} GpioI2CSfpModel;

static bool gpio_i2c_sfp_process_ok(GpioI2CSfp* gpio_i2c_sfp, InputEvent* event);

static void gpio_i2c_sfp_draw_line(
    Canvas* canvas,
    FuriString* line,
    int32_t x,
    int32_t baseline,
    size_t width) {
    elements_string_fit_width(canvas, line, width);
    canvas_draw_str(canvas, x, baseline, furi_string_get_cstr(line));
}

static void gpio_i2c_sfp_draw_callback(Canvas* canvas, void* _model) {
    GpioI2CSfpModel* model = _model;

    canvas_set_font(canvas, FontCompact);
    elements_button_center(canvas, L10N(CommonRead));
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 62, L10N(GpioP15SCL));
    canvas_draw_str(canvas, 92, 62, L10N(GpioP16SDA));

    canvas_set_font(canvas, FontCompact);
    FuriString* line = furi_string_alloc();

    furi_string_printf(line, L10N(GpioSfpVendor), model->vendor);
    gpio_i2c_sfp_draw_line(canvas, line, 2, 11, 124);
    furi_string_printf(line, L10N(GpioSfpPartNumber), model->pn);
    gpio_i2c_sfp_draw_line(canvas, line, 2, 23, 79);
    furi_string_printf(line, L10N(GpioSfpRevision), model->rev);
    gpio_i2c_sfp_draw_line(canvas, line, 83, 23, 43);
    furi_string_printf(line, L10N(GpioSfpSerial), model->sn);
    gpio_i2c_sfp_draw_line(canvas, line, 2, 35, 73);
    furi_string_printf(line, L10N(GpioSfpConnector), model->connector);
    gpio_i2c_sfp_draw_line(canvas, line, 77, 35, 49);
    furi_string_printf(line, L10N(GpioSfpWavelength), (unsigned)model->wavelength);
    gpio_i2c_sfp_draw_line(canvas, line, 2, 47, 53);
    if(model->mm_reach_om3 != 0) {
        furi_string_printf(line, L10N(GpioSfpMultimodeReach), (unsigned)model->mm_reach_om3);
        gpio_i2c_sfp_draw_line(canvas, line, 57, 47, 69);
    } else if(model->sm_reach != 0) {
        furi_string_printf(line, L10N(GpioSfpSingleModeReach), (unsigned)model->sm_reach);
        gpio_i2c_sfp_draw_line(canvas, line, 57, 47, 69);
    }
    furi_string_free(line);
}

static bool gpio_i2c_sfp_input_callback(InputEvent* event, void* context) {
    furi_assert(context);
    GpioI2CSfp* gpio_i2c_sfp = context;
    bool consumed = false;

    if(event->key == InputKeyOk) {
        consumed = gpio_i2c_sfp_process_ok(gpio_i2c_sfp, event);
    }

    return consumed;
}

static bool gpio_i2c_sfp_process_ok(GpioI2CSfp* gpio_i2c_sfp, InputEvent* event) {
    bool consumed = false;
    gpio_i2c_sfp->callback(event->type, gpio_i2c_sfp->context);

    return consumed;
}

GpioI2CSfp* gpio_i2c_sfp_alloc() {
    GpioI2CSfp* gpio_i2c_sfp = malloc(sizeof(GpioI2CSfp));

    gpio_i2c_sfp->view = view_alloc();
    view_allocate_model(gpio_i2c_sfp->view, ViewModelTypeLocking, sizeof(GpioI2CSfpModel));
    view_set_context(gpio_i2c_sfp->view, gpio_i2c_sfp);
    view_set_draw_callback(gpio_i2c_sfp->view, gpio_i2c_sfp_draw_callback);
    view_set_input_callback(gpio_i2c_sfp->view, gpio_i2c_sfp_input_callback);

    return gpio_i2c_sfp;
}

void gpio_i2c_sfp_free(GpioI2CSfp* gpio_i2c_sfp) {
    furi_assert(gpio_i2c_sfp);
    view_free(gpio_i2c_sfp->view);
    free(gpio_i2c_sfp);
}

View* gpio_i2c_sfp_get_view(GpioI2CSfp* gpio_i2c_sfp) {
    furi_assert(gpio_i2c_sfp);
    return gpio_i2c_sfp->view;
}

void gpio_i2c_sfp_set_ok_callback(
    GpioI2CSfp* gpio_i2c_sfp,
    GpioI2CSfpOkCallback callback,
    void* context) {
    furi_assert(gpio_i2c_sfp);
    furi_assert(callback);
    with_view_model(
        gpio_i2c_sfp->view,
        GpioI2CSfpModel * model,
        {
            UNUSED(model);
            gpio_i2c_sfp->callback = callback;
            gpio_i2c_sfp->context = context;
        },
        false);
}

void gpio_i2c_sfp_update_state(GpioI2CSfp* instance, I2CSfpState* st) {
    furi_assert(instance);
    furi_assert(st);

    with_view_model(
        instance->view,
        GpioI2CSfpModel * model,
        {
            // Insert values into model...
            strcpy(model->vendor, st->vendor);
            strcpy(model->pn, st->pn);
            strcpy(model->sn, st->sn);
            strcpy(model->rev, st->rev);
            strcpy(model->connector, st->connector);
            model->wavelength = st->wavelength;
            model->sm_reach = st->sm_reach;
            model->mm_reach_om3 = st->mm_reach_om3;
        },
        true);
}
