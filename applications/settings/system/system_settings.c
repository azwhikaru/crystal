#include "system_settings.h"
#include <loader/loader.h>
#include <lib/toolbox/value_index.h>
#include <locale/locale.h>
#include <dialogs/dialogs.h>
#include <locale/locale_strings.h>
#include <momentum/settings.h>

enum VarItemListIndex {
    VarItemListIndexLanguage,
    VarItemListIndexHandOrient,
    VarItemListIndexTextScroll,
    VarItemListIndexUnits,
    VarItemListIndexTimeFormat,
    VarItemListIndexDateFormat,
    VarItemListIndexLogLevel,
    VarItemListIndexLogDevice,
    VarItemListIndexLogBaudRate,
    VarItemListIndexDebug,
    VarItemListIndexHeapTrace,
    VarItemListIndexSleepMethod,
    VarItemListIndexFileNaming,
    VarItemListIndexCount,
};

const LocaleResource log_level_text[] = {
    L10N_REF(SystemDefault),
    L10N_REF(CommonNone),
    L10N_REF(CommonError),
    L10N_REF(SystemWarning),
    L10N_REF(CommonInfo),
    L10N_REF(CommonDebug),
    L10N_REF(SystemTrace),
};

const uint32_t log_level_value[] = {
    FuriLogLevelDefault,
    FuriLogLevelNone,
    FuriLogLevelError,
    FuriLogLevelWarn,
    FuriLogLevelInfo,
    FuriLogLevelDebug,
    FuriLogLevelTrace,
};

static void log_level_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, log_level_text[index]);
    furi_hal_rtc_set_log_level(log_level_value[index]);
}

const LocaleResource log_device_text[] = {
    L10N_REF(CommonUSART),
    L10N_REF(CommonLPUART),
    L10N_REF(CommonNone),
};

const uint32_t log_device_value[] = {
    FuriHalRtcLogDeviceUsart,
    FuriHalRtcLogDeviceLpuart,
    FuriHalRtcLogDeviceNone};

static void log_device_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, log_device_text[index]);
    furi_hal_rtc_set_log_device(log_device_value[index]);
}

const LocaleResource log_baud_rate_text[] = {
    L10N_REF(System9600),
    L10N_REF(System38400),
    L10N_REF(System57600),
    L10N_REF(System115200),
    L10N_REF(System230400),
    L10N_REF(System460800),
    L10N_REF(System921600),
    L10N_REF(System1843200),
};

const uint32_t log_baud_rate_value[] = {
    FuriHalRtcLogBaudRate9600,
    FuriHalRtcLogBaudRate38400,
    FuriHalRtcLogBaudRate57600,
    FuriHalRtcLogBaudRate115200,
    FuriHalRtcLogBaudRate230400,
    FuriHalRtcLogBaudRate460800,
    FuriHalRtcLogBaudRate921600,
    FuriHalRtcLogBaudRate1843200,
};

static void log_baud_rate_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, log_baud_rate_text[index]);
    furi_hal_rtc_set_log_baud_rate(log_baud_rate_value[index]);
}

const LocaleResource debug_text[] = {
    L10N_REF(CommonOFF),
    L10N_REF(CommonON),
};

static void debug_changed(VariableItem* item) {
    SystemSettings* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, debug_text[index]);
    if(index) {
        view_dispatcher_send_custom_event(app->view_dispatcher, VarItemListIndexDebug);
    } else {
        furi_hal_rtc_reset_flag(FuriHalRtcFlagDebug);
    }
}

const LocaleResource heap_trace_mode_text[] = {
    L10N_REF(CommonNone),
    L10N_REF(SystemMain),
#ifdef FURI_DEBUG
    L10N_REF(SystemTree),
    L10N_REF(SystemAll),
#endif
};

const uint32_t heap_trace_mode_value[] = {
    FuriHalRtcHeapTrackModeNone,
    FuriHalRtcHeapTrackModeMain,
#ifdef FURI_DEBUG
    FuriHalRtcHeapTrackModeTree,
    FuriHalRtcHeapTrackModeAll,
#endif
};

static void heap_trace_mode_changed(VariableItem* item) {
    SystemSettings* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, heap_trace_mode_text[index]);
    furi_hal_rtc_set_heap_track_mode(heap_trace_mode_value[index]);
    if(index) {
        view_dispatcher_send_custom_event(app->view_dispatcher, VarItemListIndexHeapTrace);
    }
}

const LocaleResource measurement_units_text[] = {
    L10N_REF(SystemMetric),
    L10N_REF(SystemImperial),
};

const uint32_t measurement_units_value[] = {
    LocaleMeasurementUnitsMetric,
    LocaleMeasurementUnitsImperial,
};

static void measurement_units_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, measurement_units_text[index]);
    locale_set_measurement_unit(measurement_units_value[index]);
}

const LocaleResource time_format_text[] = {
    L10N_REF(System24h),
    L10N_REF(System12h),
};

const uint32_t time_format_value[] = {
    LocaleTimeFormat24h,
    LocaleTimeFormat12h,
};

static void time_format_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, time_format_text[index]);
    locale_set_time_format(time_format_value[index]);
}

const LocaleResource date_format_text[] = {
    L10N_REF(SystemDMY),
    L10N_REF(SystemMDY),
    L10N_REF(SystemYMD),
};

const uint32_t date_format_value[] = {
    LocaleDateFormatDMY,
    LocaleDateFormatMDY,
    LocaleDateFormatYMD,
};

static void date_format_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, date_format_text[index]);
    locale_set_date_format(date_format_value[index]);
}

const LocaleResource hand_mode[] = {
    L10N_REF(SystemRighty),
    L10N_REF(SystemLefty),
};

static void hand_orient_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, hand_mode[index]);
    if(index) {
        furi_hal_rtc_set_flag(FuriHalRtcFlagHandOrient);
    } else {
        furi_hal_rtc_reset_flag(FuriHalRtcFlagHandOrient);
    }
}

const LocaleResource text_scroll_mode[] = {
    L10N_REF(SystemScrollStandard),
    L10N_REF(SystemScrollLed),
    L10N_REF(SystemScrollPaged),
};

static void text_scroll_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, text_scroll_mode[index]);
    momentum_settings.text_scroll_mode = (TextScrollMode)index;
    momentum_settings.scroll_marquee = (index == TextScrollLoop);
    momentum_settings_save();
}

const LocaleResource anti_ghost_mode[] = {
    L10N_REF(CommonOFF),
    L10N_REF(CommonON),
};

static void anti_ghost_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, anti_ghost_mode[index]);
    momentum_settings.lcd_anti_ghost = (index != 0);
    momentum_settings_save();
}

const LocaleResource sleep_method[] = {
    L10N_REF(SystemDefault),
    L10N_REF(SystemLegacy),
};

static void sleep_method_changed(VariableItem* item) {
    SystemSettings* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, sleep_method[index]);
    if(index) {
        view_dispatcher_send_custom_event(app->view_dispatcher, VarItemListIndexSleepMethod);
    } else {
        furi_hal_rtc_reset_flag(FuriHalRtcFlagLegacySleep);
    }
}

const LocaleResource filename_scheme[] = {
    L10N_REF(SystemFilenameTime),
    L10N_REF(SystemFilenameRandom),
};

static void filename_scheme_changed(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, filename_scheme[index]);
    if(index) {
        furi_hal_rtc_set_flag(FuriHalRtcFlagRandomFilename);
    } else {
        furi_hal_rtc_reset_flag(FuriHalRtcFlagRandomFilename);
    }
}

static uint32_t system_settings_exit(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

static bool system_settings_custom_event_callback(void* context, uint32_t event) {
    furi_assert(context);
    SystemSettings* app = context;

    if(event >= VarItemListIndexCount) return false;
    VariableItem* item = variable_item_list_get(app->var_item_list, event);
    if(!item) return false;
    DialogsApp* dialogs = furi_record_open(RECORD_DIALOGS);
    DialogMessage* msg = dialog_message_alloc();
    dialog_message_set_buttons_ref(
        msg, L10N_REF(SystemNo), locale_resource_literal(NULL), L10N_REF(SystemYes));

    switch(event) {
    case VarItemListIndexDebug:
        dialog_message_set_header_ref(msg, L10N_REF(SystemEnableDebugTitle), 64, 4, AlignCenter, AlignTop);
        dialog_message_set_text_ref(msg, L10N_REF(SystemEnableDebugBody),
            64,
            36,
            AlignCenter,
            AlignCenter);
        if(dialog_message_show(dialogs, msg) == DialogMessageButtonRight) {
            furi_hal_rtc_set_flag(FuriHalRtcFlagDebug);
        } else {
            variable_item_set_current_value_ref(item, debug_text[0]);
            variable_item_set_current_value_index(item, 0);
        }
        break;
    case VarItemListIndexSleepMethod:
        dialog_message_set_header_ref(msg, L10N_REF(SystemDisableDeepSleepTitle), 64, 4, AlignCenter, AlignTop);
        dialog_message_set_text_ref(msg, L10N_REF(SystemDisableDeepSleepBody),
            64,
            36,
            AlignCenter,
            AlignCenter);
        if(dialog_message_show(dialogs, msg) == DialogMessageButtonRight) {
            furi_hal_rtc_set_flag(FuriHalRtcFlagLegacySleep);
        } else {
            variable_item_set_current_value_ref(item, sleep_method[0]);
            variable_item_set_current_value_index(item, 0);
        }
        break;
    case VarItemListIndexHeapTrace:
        dialog_message_set_header_ref(msg, L10N_REF(SystemEnableHeapTraceTitle), 64, 4, AlignCenter, AlignTop);
        dialog_message_set_text_ref(msg, L10N_REF(SystemEnableHeapTraceBody),
            64,
            36,
            AlignCenter,
            AlignCenter);
        if(dialog_message_show(dialogs, msg) != DialogMessageButtonRight) {
            furi_hal_rtc_set_heap_track_mode(heap_trace_mode_value[0]);
            variable_item_set_current_value_ref(item, heap_trace_mode_text[0]);
            variable_item_set_current_value_index(item, 0);
        }
        break;
    default:
        break;
    }

    dialog_message_free(msg);
    furi_record_close(RECORD_DIALOGS);
    return true;
}

static bool system_settings_add_language(const LocaleLanguageInfo* language, void* context) {
    SystemSettings* app = context;
    if(app->language_count == UINT8_MAX) return false;
    if(app->language_count == app->language_capacity) {
        size_t capacity = MIN((size_t)UINT8_MAX, MAX(4u, (size_t)app->language_capacity * 2));
        size_t allocation = capacity * sizeof(LocaleLanguageInfo);
        if(memmgr_get_free_heap() < allocation + 2048) return false;
        LocaleLanguageInfo* languages = malloc(allocation);
        if(app->languages) {
            memcpy(languages, app->languages, app->language_count * sizeof(LocaleLanguageInfo));
            free(app->languages);
        }
        app->languages = languages;
        app->language_capacity = capacity;
    }
    // Keep the two built-in languages first. Insert SD languages by tag.
    size_t index = app->language_count++;
    while(index > 2 && strcmp(app->languages[index - 1].tag, language->tag) > 0) {
        app->languages[index] = app->languages[index - 1];
        index--;
    }
    app->languages[index] = *language;
    return true;
}

static uint8_t system_settings_current_language(const SystemSettings* app) {
    char current[LOCALE_TAG_SIZE];
    locale_get_tag(current);
    for(uint8_t i = 0; i < app->language_count; i++) {
        if(strcmp(app->languages[i].tag, current) == 0) return i;
    }
    return 0;
}

static void language_changed(VariableItem* item) {
    SystemSettings* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    if(!locale_set_tag(app->languages[index].tag)) {
        index = system_settings_current_language(app);
        variable_item_set_current_value_index(item, index);
    }
    variable_item_set_current_value_text(item, app->languages[index].name);
}

typedef enum {
    SystemSettingsEventOpenLanguages = 0x1000,
    SystemSettingsEventLanguageBase = 0x1100,
} SystemSettingsEvent;

static void system_settings_enter(void* context, uint32_t index) {
    SystemSettings* app = context;
    if(index == 0 && app->language_count)
        view_dispatcher_send_custom_event(app->view_dispatcher, SystemSettingsEventOpenLanguages);
}

static void system_settings_language_selected(void* context, uint32_t index) {
    SystemSettings* app = context;
    view_dispatcher_send_custom_event(
        app->view_dispatcher, SystemSettingsEventLanguageBase + index);
}

static uint32_t system_settings_language_back(void* context) {
    UNUSED(context);
    return SystemSettingsViewVarItemList;
}

static bool system_settings_language_event(void* context, uint32_t event) {
    SystemSettings* app = context;
    if(event == SystemSettingsEventOpenLanguages) {
        submenu_reset(app->language_menu);
        submenu_set_header_ref(app->language_menu, L10N_REF(LanguageTitle));
        FuriString* label = furi_string_alloc();
        for(uint8_t i = 0; i < app->language_count; i++) {
            furi_string_printf(label, "%s [%s]", app->languages[i].name, app->languages[i].tag);
            submenu_add_item(
                app->language_menu,
                furi_string_get_cstr(label),
                i,
                system_settings_language_selected,
                app);
        }
        furi_string_free(label);
        submenu_set_selected_item(app->language_menu, system_settings_current_language(app));
        view_dispatcher_switch_to_view(app->view_dispatcher, SystemSettingsViewLanguage);
        return true;
    }
    if(event >= SystemSettingsEventLanguageBase &&
       event - SystemSettingsEventLanguageBase < app->language_count) {
        uint8_t index = event - SystemSettingsEventLanguageBase;
        if(!locale_set_tag(app->languages[index].tag))
            index = system_settings_current_language(app);
        variable_item_list_set_value_at(app->var_item_list, 0, index, app->languages[index].name);
        view_dispatcher_switch_to_view(app->view_dispatcher, SystemSettingsViewVarItemList);
        return true;
    }
    return false;
}

static bool system_settings_event(void* context, uint32_t event) {
    return system_settings_language_event(context, event) ||
           system_settings_custom_event_callback(context, event);
}

SystemSettings* system_settings_alloc(void) {
    SystemSettings* app = malloc(sizeof(SystemSettings));

    // Load settings
    app->gui = furi_record_open(RECORD_GUI);

    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(
        app->view_dispatcher, system_settings_event);

    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    VariableItem* item;
    uint8_t value_index;
    app->var_item_list = variable_item_list_alloc();

    app->languages = NULL;
    app->language_count = 0;
    app->language_capacity = 0;
    locale_visit_languages(system_settings_add_language, app);
    item = variable_item_list_add_ref(
        app->var_item_list, L10N_REF(LanguageTitle),
        MAX(app->language_count, 1U), language_changed, app);
    if(app->language_count) {
        value_index = system_settings_current_language(app);
        variable_item_set_current_value_index(item, value_index);
        variable_item_set_current_value_text(item, app->languages[value_index].name);
    }

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemHandOrient), COUNT_OF(hand_mode), hand_orient_changed, app);
    value_index = furi_hal_rtc_is_flag_set(FuriHalRtcFlagHandOrient) ? 1 : 0;
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, hand_mode[value_index]);

    item = variable_item_list_add_ref(
        app->var_item_list,
        L10N_REF(SystemTextScroll),
        COUNT_OF(text_scroll_mode),
        text_scroll_changed,
        app);
    value_index = (momentum_settings.text_scroll_mode < COUNT_OF(text_scroll_mode)) ?
                      momentum_settings.text_scroll_mode :
                      TextScrollPaged;
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, text_scroll_mode[value_index]);

    item = variable_item_list_add_ref(
        app->var_item_list,
        L10N_REF(SystemAntiGhost),
        COUNT_OF(anti_ghost_mode),
        anti_ghost_changed,
        app);
    value_index = momentum_settings.lcd_anti_ghost ? 1 : 0;
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, anti_ghost_mode[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemUnits),
        COUNT_OF(measurement_units_text),
        measurement_units_changed,
        app);
    value_index = value_index_uint32(
        locale_get_measurement_unit(), measurement_units_value, COUNT_OF(measurement_units_value));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, measurement_units_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemTimeFormat), COUNT_OF(time_format_text), time_format_changed, app);
    value_index = value_index_uint32(
        locale_get_time_format(), time_format_value, COUNT_OF(time_format_value));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, time_format_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemDateFormat), COUNT_OF(date_format_text), date_format_changed, app);
    value_index = value_index_uint32(
        locale_get_date_format(), date_format_value, COUNT_OF(date_format_value));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, date_format_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemLogLevel), COUNT_OF(log_level_text), log_level_changed, app);
    value_index = value_index_uint32(
        furi_hal_rtc_get_log_level(), log_level_value, COUNT_OF(log_level_text));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, log_level_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemLogDevice), COUNT_OF(log_device_text), log_device_changed, app);
    value_index = value_index_uint32(
        furi_hal_rtc_get_log_device(), log_device_value, COUNT_OF(log_device_text));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, log_device_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemLogBaudRate),
        COUNT_OF(log_baud_rate_text),
        log_baud_rate_changed,
        app);
    value_index = value_index_uint32(
        furi_hal_rtc_get_log_baud_rate(), log_baud_rate_value, COUNT_OF(log_baud_rate_text));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, log_baud_rate_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(CommonDebug), COUNT_OF(debug_text), debug_changed, app);
    value_index = furi_hal_rtc_is_flag_set(FuriHalRtcFlagDebug) ? 1 : 0;
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, debug_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemHeapTrace),
        COUNT_OF(heap_trace_mode_text),
        heap_trace_mode_changed,
        app);
    value_index = value_index_uint32(
        furi_hal_rtc_get_heap_track_mode(), heap_trace_mode_value, COUNT_OF(heap_trace_mode_text));
    furi_hal_rtc_set_heap_track_mode(heap_trace_mode_value[value_index]);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, heap_trace_mode_text[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemSleepMethod), COUNT_OF(sleep_method), sleep_method_changed, app);
    value_index = furi_hal_rtc_is_flag_set(FuriHalRtcFlagLegacySleep) ? 1 : 0;
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, sleep_method[value_index]);

    item = variable_item_list_add_ref(app->var_item_list, L10N_REF(SystemFileNaming), COUNT_OF(filename_scheme), filename_scheme_changed, app);
    value_index = furi_hal_rtc_is_flag_set(FuriHalRtcFlagRandomFilename) ? 1 : 0;
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, filename_scheme[value_index]);

    view_set_previous_callback(
        variable_item_list_get_view(app->var_item_list), system_settings_exit);
    view_dispatcher_add_view(
        app->view_dispatcher,
        SystemSettingsViewVarItemList,
        variable_item_list_get_view(app->var_item_list));

    variable_item_list_set_enter_callback(app->var_item_list, system_settings_enter, app);
    app->language_menu = submenu_alloc();
    view_set_previous_callback(submenu_get_view(app->language_menu), system_settings_language_back);
    view_dispatcher_add_view(
        app->view_dispatcher, SystemSettingsViewLanguage, submenu_get_view(app->language_menu));
    view_dispatcher_switch_to_view(app->view_dispatcher, SystemSettingsViewVarItemList);

    return app;
}

void system_settings_free(SystemSettings* app) {
    furi_assert(app);
    // Variable item list
    view_dispatcher_remove_view(app->view_dispatcher, SystemSettingsViewVarItemList);
    variable_item_list_free(app->var_item_list);
    view_dispatcher_remove_view(app->view_dispatcher, SystemSettingsViewLanguage);
    submenu_free(app->language_menu);
    free(app->languages);
    // View dispatcher
    view_dispatcher_free(app->view_dispatcher);
    // Records
    furi_record_close(RECORD_GUI);
    free(app);
}

int32_t system_settings_app(void* p) {
    UNUSED(p);
    SystemSettings* app = system_settings_alloc();
    view_dispatcher_run(app->view_dispatcher);
    system_settings_free(app);
    return 0;
}
