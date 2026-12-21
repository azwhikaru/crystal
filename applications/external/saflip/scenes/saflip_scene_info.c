#include <locale/locale_strings.h>
#include "../saflip.h"

static const char* card_levels[] = {
    "Guest Key",
    "Connectors",
    "Suite",
    "Limited Use",
    "Failsafe",
    "Inhibit",
    "Pool/Meeting Master",
    "Housekeeping",
    "Floor Key",
    "Section Key",
    "Rooms Master",
    "Grand Master",
    "Emergency",
    "Electronic Lockout",
    "Secondary Programming Key",
    "Primary Programming Key",
};

static const LocaleResource card_types[] = {
    L10N_REF(UiStandardKey),
    L10N_REF(UiResequencingKey),
    L10N_REF(UiBlockKey),
    L10N_REF(UiUnblockKey),
    L10N_REF(UiChangeCheckoutDate),
    L10N_REF(UiCheckOutAKey),
    L10N_REF(UiCancelPreregKey),
    L10N_REF(UiCheckInPreregKey),
    L10N_REF(UiCancelAKeyID),
    L10N_REF(UiChangeRoomKey),
};

static const LocaleResource ppk_card_types[] = {
    L10N_REF(UiStandardKey),
    L10N_REF(UiLEDDiagnostic),
    L10N_REF(UiDisEnableE2Changes),
    L10N_REF(UiEraseLockE2Memory),
    L10N_REF(UiBatteryDisconect),
    L10N_REF(UiDisplayKey),
    L10N_REF(UiCardType6),
    L10N_REF(UiCardType7),
    L10N_REF(UiCardType8),
    L10N_REF(UiCardType9),
};

void saflip_scene_info_widget_callback(GuiButtonType button, InputType type, void* context) {
    SaflipApp* app = context;

    if(button == GuiButtonTypeLeft) {
        scene_manager_set_scene_state(app->scene_manager, SaflipSceneVariableKeys, 0);
        scene_manager_next_scene(app->scene_manager, SaflipSceneVariableKeys);
    } else if(button == GuiButtonTypeCenter) {
        scene_manager_set_scene_state(app->scene_manager, SaflipSceneLog, 0);
        scene_manager_next_scene(app->scene_manager, SaflipSceneLog);
    } else if(button == GuiButtonTypeRight) {
        scene_manager_set_scene_state(app->scene_manager, SaflipSceneOptions, 0);
        scene_manager_next_scene(app->scene_manager, SaflipSceneOptions);
    }

    UNUSED(type);
}

void saflip_scene_info_on_enter(void* context) {
    SaflipApp* app = context;

    widget_reset(app->widget);
    FuriString* temp_str = furi_string_alloc();

    // Show card format in bold in top-left corner
    switch(app->data->format) {
    case SaflipFormatMifareClassic:
        furi_string_printf(temp_str, L10N_VERBATIM("MFC"));
        break;
    default:
        furi_string_printf(temp_str, "%s", L10N(UiUnknownFormat));
        break;
    }
    widget_add_string_element(
        app->widget, 0, 0, AlignLeft, AlignTop, FontPrimary, furi_string_get_cstr(temp_str));

    // Show UID on the same line, but not bold and on the right
    furi_string_reset(temp_str);
    for(size_t i = 0; i < app->uid_len; i++) {
        if(i) furi_string_cat_printf(temp_str, ":");
        furi_string_cat_printf(temp_str, "%02X", app->uid[i]);
    }
    widget_add_string_element(
        app->widget, 128, 1, AlignRight, AlignTop, FontSecondary, furi_string_get_cstr(temp_str));

    // Show fields below
    furi_string_reset(temp_str);

    if(app->data->card_level >= COUNT_OF(card_levels))
        furi_string_cat_printf(temp_str, L10N(UiCardLevel_a073b6cd), app->data->card_level);
    else
        furi_string_cat_printf(temp_str, "%s\n", card_levels[app->data->card_level]);

    if(app->data->card_type >= COUNT_OF(card_types)) {
        furi_string_cat_printf(temp_str, L10N(UiCardType_e4b6499b), app->data->card_type);
    } else {
        if(app->data->card_level == 15)
            furi_string_cat_printf(temp_str, "%s\n", locale_resource_text(ppk_card_types[app->data->card_type]));
        else
            furi_string_cat_printf(temp_str, "%s\n", locale_resource_text(card_types[app->data->card_type]));
    }

    furi_string_cat_printf(temp_str, L10N(UiPropertyNumber), app->data->property_id);

    furi_string_cat_printf(temp_str, L10N(UiCardID_760cb9b3), app->data->card_id);
    furi_string_cat_printf(temp_str, L10N(UiOpeningKey_a03de857), app->data->opening_key ? L10N(UiYes) : L10N(UiNo));
    furi_string_cat_printf(temp_str, L10N(UiLockID), app->data->lock_id);
    furi_string_cat_printf(temp_str, L10N(UiPassAreas_5f7bd306), app->data->pass_number);

    furi_string_cat_printf(
        temp_str, L10N(UiSeqCombination), app->data->sequence_and_combination);
    furi_string_cat_printf(
        temp_str, L10N(UiOverrideDeadbolt), app->data->deadbolt_override ? L10N(UiYes) : L10N(UiNo));

    furi_string_cat_printf(
        temp_str,
        L10N(UiCanBeUsed),
        (app->data->restricted_days & 0b0000001) ? '-' : 'S',
        (app->data->restricted_days & 0b0000010) ? '-' : 'M',
        (app->data->restricted_days & 0b0000100) ? '-' : 'T',
        (app->data->restricted_days & 0b0001000) ? '-' : 'W',
        (app->data->restricted_days & 0b0010000) ? '-' : 'T',
        (app->data->restricted_days & 0b0100000) ? '-' : 'F',
        (app->data->restricted_days & 0b1000000) ? '-' : 'S');

    furi_string_cat_printf(
        temp_str,
        L10N(UiValid),
        app->data->creation.year,
        app->data->creation.month,
        app->data->creation.day,
        app->data->creation.hour,
        app->data->creation.minute);
    furi_string_cat_printf(
        temp_str,
        L10N(UiExpires),
        app->data->expire.year,
        app->data->expire.month,
        app->data->expire.day,
        app->data->expire.hour,
        app->data->expire.minute);

    furi_string_cat_printf(
        temp_str,
        L10N(UiContainsVariable),
        app->variable_keys,
        app->variable_keys == 1 ? L10N(UiKey) : L10N(UiKeys));
    furi_string_cat_printf(
        temp_str,
        L10N(UiContainsLog),
        app->log_entries,
        app->log_entries == 1 ? L10N(UiEntry) : L10N(UiEntries));

    widget_add_text_scroll_element(app->widget, 0, 10, 128, 40, furi_string_get_cstr(temp_str));

    widget_add_button_element_ref(app->widget, GuiButtonTypeLeft, L10N_REF(UiVKeys), saflip_scene_info_widget_callback, app);
    if(app->log_entries)
        widget_add_button_element_ref(app->widget, GuiButtonTypeCenter, L10N_REF(UiLog), saflip_scene_info_widget_callback, app);
    widget_add_button_element_ref(app->widget, GuiButtonTypeRight, L10N_REF(UiOptions), saflip_scene_info_widget_callback, app);

    furi_string_free(temp_str);
    view_dispatcher_switch_to_view(app->view_dispatcher, SaflipViewWidget);
}

bool saflip_scene_info_on_event(void* context, SceneManagerEvent event) {
    SaflipApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeBack) {
        // We don't want to go back to the Read Card scene
        uint32_t scenes[] = {
            SaflipSceneEdit,
            SaflipSceneFileSelect,
            SaflipSceneStart,
        };

        consumed = scene_manager_search_and_switch_to_previous_scene_one_of(
            app->scene_manager, scenes, COUNT_OF(scenes));
    }

    return consumed;
}

void saflip_scene_info_on_exit(void* context) {
    SaflipApp* app = context;
    widget_reset(app->widget);
}
