#pragma once

#include <furi.h>
#include <locale/locale_resource.h>

/** An owned dynamic label or an immutable locale reference. */
typedef struct {
    FuriString* owned;
    LocaleResource resource;
} GuiLocalizedText;

static inline void gui_localized_text_clear(GuiLocalizedText* text) {
    if(text->owned) {
        furi_string_free(text->owned);
        text->owned = NULL;
    }
    text->resource = (LocaleResource){0};
}

static inline void gui_localized_text_set(GuiLocalizedText* text, const char* value) {
    text->resource = (LocaleResource){0};
    if(value && *value) {
        if(!text->owned) text->owned = furi_string_alloc();
        furi_string_set_str(text->owned, value);
    } else {
        gui_localized_text_clear(text);
    }
}

static inline void gui_localized_text_set_ref(GuiLocalizedText* text, LocaleResource resource) {
    gui_localized_text_clear(text);
    text->resource = resource;
}

static inline const char* gui_localized_text_get(const GuiLocalizedText* text) {
    if(locale_resource_valid(text->resource)) return locale_resource_text(text->resource);
    return text->owned ? furi_string_get_cstr(text->owned) : "";
}
