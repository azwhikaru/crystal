#include <locale/locale_strings.h>
#include "flipper.h"
#include "resistors_app.h"
#include "resistor_logic.h"
#include "app_state.h"
#include "scenes.h"
#include "scene_edit.h"
#include <applications/services/gui/modules/widget.h>
#include <applications/services/gui/modules/widget_elements/widget_element.h>
#include <applications/services/gui/view.h>

static const LocaleResource colour_labels[] = {
    [BandBlack] = L10N_REF(ColourBlack),
    [BandBrown] = L10N_REF(ColourBrown),
    [BandRed] = L10N_REF(ColourRed),
    [BandOrange] = L10N_REF(ColourOrange),
    [BandYellow] = L10N_REF(ColourYellow),
    [BandGreen] = L10N_REF(ColourGreen),
    [BandBlue] = L10N_REF(ColourBlue),
    [BandPurple] = L10N_REF(ColourPurple),
    [BandGray] = L10N_REF(ColourGray),
    [BandWhite] = L10N_REF(ColourWhite),
    [BandGold] = L10N_REF(ColourGold),
    [BandSilver] = L10N_REF(ColourSilver),
};

static const uint8_t band_centers[] = {21, 38, 55, 72, 89, 106};
static const uint8_t band_indices[6][6] = {
    {}, {}, {0, 1, 2}, {0, 1, 2, 5}, {0, 1, 2, 3, 5}, {0, 1, 2, 3, 4, 5}};

static void add_reading(Widget* widget, uint8_t top, LocaleResource label, const char* value) {
    widget_add_string_element_ref(widget, 3, top, AlignLeft, AlignTop, FontSecondary, label);
    widget_add_string_element(widget, 66, top, AlignLeft, AlignTop, FontSecondary, value);
}

void resistors_edit_view_redraw_widget(App* app) {
    widget_reset(app->widget);
    const ResistorType type = app->state->resistor_type;
    BandColour* bands = app->state->resistor_bands;

    char resistance[CHARS_CALCULATION + 1];
    update_resistance_calculation(type, bands, resistance);
    add_reading(app->widget, 0, L10N_REF(Resistance), resistance);

    if(has_tolerance(type)) {
        char tolerance[CHARS_TOLERANCE + 1];
        update_resistance_tolerance(type, bands, tolerance);
        add_reading(app->widget, 12, L10N_REF(Tolerance), tolerance);
    }
    if(has_temp_coeff(type)) {
        char temp_coeff[CHARS_TEMP_COEFF + 1];
        update_resistance_temp_coeff(type, bands, temp_coeff);
        add_reading(app->widget, 24, L10N_REF(TempCoeff), temp_coeff);
    }

    // Keep the illustration independent of its translated labels.
    widget_add_line_element(app->widget, 2, 42, 13, 42);
    widget_add_rect_element(app->widget, 13, 37, 102, 12, 3, false);
    widget_add_line_element(app->widget, 114, 42, 125, 42);
    for(int i = 0; i < type; i++) {
        const uint8_t center = band_centers[band_indices[type - 1][i]];
        widget_add_rect_element(app->widget, center - 2, 38, 5, 10, 0, true);
        if(i == app->state->edit_selection) {
            widget_add_rect_element(app->widget, center - 6, 36, 13, 14, 0, false);
        }
        widget_add_string_element_ref(
            app->widget, center, 62, AlignCenter, AlignBottom, FontSecondary, colour_labels[bands[i]]);
    }
}

/** main menu events */

static bool widget_input_callback(InputEvent* input_event, void* context) {
    App* app = context;
    bool consumed = false;
    if(input_event->type == InputTypeShort) {
        switch(input_event->key) {
        case InputKeyRight:
            if(app->state->edit_selection < app->state->resistor_type - 1) {
                app->state->edit_selection += 1;
            }
            consumed = true;
            break;
        case InputKeyLeft:
            if(app->state->edit_selection > 0) {
                app->state->edit_selection -= 1;
            }
            consumed = true;
            break;
        case InputKeyUp:
            app->state->resistor_bands[app->state->edit_selection] = alter_resistor_band(
                app->state->resistor_type,
                app->state->edit_selection,
                app->state->resistor_bands[app->state->edit_selection],
                1);
            consumed = true;
            break;
        case InputKeyDown:
            app->state->resistor_bands[app->state->edit_selection] = alter_resistor_band(
                app->state->resistor_type,
                app->state->edit_selection,
                app->state->resistor_bands[app->state->edit_selection],
                -1);
            consumed = true;
            break;
        default:
            consumed = false;
            break;
        }
    }
    if(consumed) resistors_edit_view_redraw_widget(app);
    return consumed;
}

/** edit view scene - resets the widget, and gives it content, callbacks and selection enums */
void resistors_edit_scene_on_enter(void* context) {
    App* app = context;
    resistors_edit_view_redraw_widget(app);
    view_set_context(widget_get_view(app->widget), app);
    view_set_input_callback(widget_get_view(app->widget), widget_input_callback);
    view_dispatcher_switch_to_view(app->view_dispatcher, ResistorsEditView);
}

/** edit view event handler - switches scene based on the event */
bool resistors_edit_scene_on_event(void* context, SceneManagerEvent event) {
    App* app = context;
    bool consumed = false;
    UNUSED(app);
    UNUSED(event);
    // if(event.type == SceneManagerEventTypeCustom && event.event == ResistorsEditViewUpdateEvent) {
    //     ...
    //     consumed = true;
    // }
    return consumed;
}

void resistors_edit_scene_on_exit(void* context) {
    App* app = context;
    widget_reset(app->widget);
}
