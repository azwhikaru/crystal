#include "locale.h"
#include "locale_strings.h"
#include "locale_resource_i.h"
#ifndef FURI_RAM_EXEC
#include "locale_catalog_i.h"
#endif

#define TAG "LocaleSrv"

LocaleLanguage locale_get_language(void) {
    uint8_t language = furi_hal_rtc_get_locale_language();
    return language < LocaleLanguageCount ? (LocaleLanguage)language : LocaleLanguageEnglish;
}

void locale_set_language(LocaleLanguage language) {
    if(language >= LocaleLanguageCount) return;
    locale_set_tag(language == LocaleLanguageZhCn ? "zh-CN" : "en-US");
}

const char* locale_text(LocaleText message) {
#ifndef FURI_RAM_EXEC
    if(message.zh_cn && locale_is_simplified_chinese()) return message.zh_cn;
#else
    if(message.zh_cn && locale_get_language() == LocaleLanguageZhCn) return message.zh_cn;
#endif
    return message.en ? message.en : "";
}

#ifndef FURI_RAM_EXEC
LocaleText locale_builtin_message(uint32_t id) {
    size_t first = 0;
    size_t last = locale_catalog_count;
    while(first < last) {
        size_t mid = first + (last - first) / 2;
        if(locale_catalog[mid].id < id) {
            first = mid + 1;
        } else {
            last = mid;
        }
    }
    if(first == locale_catalog_count || locale_catalog[first].id != id) return (LocaleText){0};
    const LocaleCatalogEntry* entry = &locale_catalog[first];
    return (LocaleText){
        .en = locale_catalog_strings + entry->en_offset,
        .zh_cn = entry->zh_offset == UINT16_MAX ? NULL : locale_catalog_strings + entry->zh_offset,
    };
}

const char* locale_message(uint32_t id) {
    LocaleText message = locale_builtin_message(id);
    return message.en ? locale_text(message) : "?";
}
#endif

LocaleResource locale_app_ref(const char* name) {
    static const LocaleResource names[] = {
        L10N_REF(AppNames125KHzRFID),
        L10N_REF(CommonSubGHz),
        L10N_REF(CommonNFC),
        L10N_REF(CommonInfrared),
        L10N_REF(AppNamesGPIO),
        L10N_REF(CommonIButton),
        L10N_REF(CommonBadUSB),
        L10N_REF(CommonU2F),
        L10N_REF(CommonBluetooth),
        L10N_REF(AppNamesLCDAndNotifications),
        L10N_REF(AppNamesStorage),
        L10N_REF(AppNamesPower),
        L10N_REF(AppNamesDesktop),
        L10N_REF(AppNamesPassport),
        L10N_REF(AppNamesSystem),
        L10N_REF(AppNamesMomentum),
        L10N_REF(AppNamesFindMy),
        L10N_REF(AppNamesExpansionModules),
        L10N_REF(AppNamesClockAlarm),
        L10N_REF(AppNamesInput),
        L10N_REF(AppNamesAbout),
        L10N_REF(CommonApps),
        L10N_REF(CommonSettings),
        L10N_REF(AppNamesArchive),
        L10N_REF(DesktopKeybindAppsMenu),
        L10N_REF(DesktopKeybindClock),
        L10N_REF(DesktopKeybindDeviceInfo),
        L10N_REF(DesktopKeybindLockMenu),
        L10N_REF(DesktopKeybindLockKeypad),
        L10N_REF(DesktopKeybindLockWithPin),
        L10N_REF(DesktopKeybindWipeDevice),
        L10N_REF(AppNamesBluetooth),
        L10N_REF(AppNamesGames),
        L10N_REF(AppNamesMedia),
        L10N_REF(AppNamesScripts),
        L10N_REF(AppNamesTools),
        L10N_REF(PowerSettingsAppBatteryInfo),
        L10N_REF(CommonReboot),
        L10N_REF(PowerSettingsAppPowerOFF),
        L10N_REF(StorageSettingsMountSDCard_67dabf),
        L10N_REF(StorageSettingsUnmountSDCard_b26979),
        L10N_REF(StorageSettingsAboutInternalStorage),
        L10N_REF(StorageSettingsAboutSDCard),
        L10N_REF(StorageSettingsFormatSDCard_e158a1),
        L10N_REF(StorageSettingsBenchmarkSDCard_3404e6),
        L10N_REF(StorageSettingsFactoryReset),
        L10N_REF(AppNamesRFID),
        L10N_REF(BadUsbUSB),
    };
    if(name) {
        for(size_t i = 0; i < COUNT_OF(names); i++) {
            if(strcmp(name, locale_resource_default(names[i])) == 0) return names[i];
        }
    }
    return locale_resource_literal(name);
}

LocaleText locale_app_text(const char* name) {
    LocaleResource resource = locale_app_ref(name);
#ifndef FURI_RAM_EXEC
    if(resource.id) return locale_builtin_message(resource.id);
#endif
    return resource.literal;
}

LocaleMeasurementUnits locale_get_measurement_unit(void) {
    return (LocaleMeasurementUnits)furi_hal_rtc_get_locale_units();
}

void locale_set_measurement_unit(LocaleMeasurementUnits format) {
    furi_hal_rtc_set_locale_units((FuriHalRtcLocaleUnits)format);
}

LocaleTimeFormat locale_get_time_format(void) {
    return (LocaleTimeFormat)furi_hal_rtc_get_locale_timeformat();
}

void locale_set_time_format(LocaleTimeFormat format) {
    furi_hal_rtc_set_locale_timeformat((FuriHalRtcLocaleTimeFormat)format);
}

LocaleDateFormat locale_get_date_format(void) {
    return (LocaleDateFormat)furi_hal_rtc_get_locale_dateformat();
}

void locale_set_date_format(LocaleDateFormat format) {
    furi_hal_rtc_set_locale_dateformat((FuriHalRtcLocaleDateFormat)format);
}

float locale_fahrenheit_to_celsius(float temp_f) {
    return (temp_f - 32.f) / 1.8f;
}

float locale_celsius_to_fahrenheit(float temp_c) {
    return temp_c * 1.8f + 32.f;
}

void locale_format_time(
    FuriString* out_str,
    const DateTime* datetime,
    const LocaleTimeFormat format,
    const bool show_seconds) {
    furi_check(out_str);
    furi_check(datetime);

    uint8_t hours = datetime->hour;
    uint8_t am_pm = 0;
    if(format == LocaleTimeFormat12h) {
        am_pm = hours >= 12 ? 2 : 1;
        hours %= 12;
        if(hours == 0) hours = 12;
    }

    if(show_seconds) {
        furi_string_printf(out_str, "%02u:%02u:%02u", hours, datetime->minute, datetime->second);
    } else {
        furi_string_printf(out_str, "%02u:%02u", hours, datetime->minute);
    }

    if(am_pm > 0) {
        furi_string_cat_printf(out_str, " %s", (am_pm == 1) ? L10N(GuiAM) : L10N(GuiPM));
    }
}

void locale_format_date(
    FuriString* out_str,
    const DateTime* datetime,
    const LocaleDateFormat format,
    const char* separator) {
    furi_check(out_str);
    furi_check(datetime);
    furi_check(separator);

    if(format == LocaleDateFormatDMY) {
        furi_string_printf(
            out_str,
            "%02u%s%02u%s%04u",
            datetime->day,
            separator,
            datetime->month,
            separator,
            datetime->year);
    } else if(format == LocaleDateFormatMDY) {
        furi_string_printf(
            out_str,
            "%02u%s%02u%s%04u",
            datetime->month,
            separator,
            datetime->day,
            separator,
            datetime->year);
    } else {
        furi_string_printf(
            out_str,
            "%04u%s%02u%s%02u",
            datetime->year,
            separator,
            datetime->month,
            separator,
            datetime->day);
    }
}

void locale_on_system_start(void) {
    locale_resources_init();
}
