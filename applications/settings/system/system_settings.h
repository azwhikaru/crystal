#pragma once

#include <furi.h>
#include <furi_hal.h>

#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/variable_item_list.h>
#include <gui/modules/submenu.h>

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    VariableItemList* var_item_list;
    Submenu* language_menu;
    LocaleLanguageInfo* languages;
    uint8_t language_count;
    uint8_t language_capacity;
} SystemSettings;

typedef enum {
    SystemSettingsViewVarItemList,
    SystemSettingsViewLanguage,
} SystemSettingsView;
