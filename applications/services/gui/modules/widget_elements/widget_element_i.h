/**
 * @file widget_element_i.h
 * GUI: internal Widget Element API
 */

#pragma once

#include "../widget.h"
#include "widget_element.h"
#include <furi.h>
#include <gui/view.h>
#include <input/input.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WidgetElement WidgetElement;
typedef struct Widget Widget;

struct WidgetElement {
    // generic draw and input callbacks
    void (*draw)(Canvas* canvas, WidgetElement* element);
    bool (*input)(InputEvent* event, WidgetElement* element);

    // free callback
    void (*free)(WidgetElement* element);

    // generic model holder
    void* model;
    FuriMutex* model_mutex;

    // pointer to widget that hold our element
    Widget* parent;
};

/** Create multi string element */
WidgetElement* widget_element_string_multiline_create(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    const char* text);

/** Draw a multiline string element clamped above bottom. */
bool widget_element_string_multiline_draw_bounded(
    Canvas* canvas,
    WidgetElement* element,
    int32_t bottom);

/** Store a localized resource reference. */
WidgetElement* widget_element_string_multiline_create_ref(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    LocaleResource text);

/** Create string element */
WidgetElement* widget_element_string_create(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    const char* text);

/** Store a localized resource reference. */
WidgetElement* widget_element_string_create_ref(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    LocaleResource text);

/** Create text box element */
WidgetElement* widget_element_text_box_create(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    Align horizontal,
    Align vertical,
    const char* text,
    bool paginate);

/** Draw a text box element clamped above bottom. */
bool widget_element_text_box_draw_bounded(Canvas* canvas, WidgetElement* element, int32_t bottom);

/** Update text box element */
void widget_element_text_box_set_text(WidgetElement* gui_string, const char* text);
/** Store a localized resource reference. */
WidgetElement* widget_element_text_box_create_ref(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    Align horizontal,
    Align vertical,
    LocaleResource text,
    bool paginate);

/** Create button element */
/** Determine the soft-key positions occupied by a widget. */
uint8_t widget_element_button_mask(const WidgetElement* element);

/** Draw one soft key within the space reserved for its position. */
void widget_element_button_draw_bounded(Canvas* canvas, WidgetElement* element, size_t width);

WidgetElement* widget_element_button_create(
    GuiButtonType button_type,
    const char* text,
    ButtonCallback callback,
    void* context);

/** Store a localized resource reference. */
WidgetElement* widget_element_button_create_ref(
    GuiButtonType button_type,
    LocaleResource text,
    ButtonCallback callback,
    void* context);

/** Create icon element */
WidgetElement* widget_element_icon_create(uint8_t x, uint8_t y, const Icon* icon);

/** Create rect element */
WidgetElement* widget_element_rect_create(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    uint8_t radius,
    bool fill);

/** Create text scroll element */
WidgetElement* widget_element_text_scroll_create(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    const char* text);

/** Draw a text scroll element clamped above bottom. */
bool widget_element_text_scroll_draw_bounded(
    Canvas* canvas,
    WidgetElement* element,
    int32_t bottom);

/** Store a localized resource reference. */
WidgetElement* widget_element_text_scroll_create_ref(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    LocaleResource text);

/** Create circle element */
WidgetElement* widget_element_circle_create(uint8_t x, uint8_t y, uint8_t radius, bool fill);

/** Create line element */
WidgetElement* widget_element_line_create(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);

#ifdef __cplusplus
}
#endif
