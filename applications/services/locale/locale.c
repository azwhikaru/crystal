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
#define LOCALE_BUILTIN_RING_SIZE 2048u
#define LOCALE_SYM_END           0x0000u
#define LOCALE_SYM_MISSING       0x0001u

static char locale_builtin_ring[LOCALE_BUILTIN_RING_SIZE];
static size_t locale_builtin_ring_pos;

static uint16_t locale_huff_next(size_t* bit_pos, size_t bit_end) {
    uint32_t code = 0;
    size_t first = 0;
    for(uint8_t len = 1; len <= locale_catalog_huff_max_len; len++) {
        if(*bit_pos >= bit_end) return LOCALE_SYM_END;
        uint32_t bit = (locale_catalog_data[*bit_pos >> 3] >> (7u - (*bit_pos & 7u))) & 1u;
        (*bit_pos)++;
        code = (code << 1) | bit;
        uint16_t count = locale_catalog_huff_counts[len - 1];
        if(code < count) return locale_catalog_huff_syms[first + code];
        code -= count;
        first += count;
    }
    return LOCALE_SYM_END;
}

static size_t locale_append_utf8(char* out, size_t cap, size_t pos, uint16_t cp) {
    if(cp < 0x80u) {
        if(pos + 1u < cap) out[pos++] = (char)cp;
    } else if(cp < 0x800u) {
        if(pos + 2u < cap) {
            out[pos++] = (char)(0xC0u | (cp >> 6));
            out[pos++] = (char)(0x80u | (cp & 0x3Fu));
        }
    } else {
        if(pos + 3u < cap) {
            out[pos++] = (char)(0xE0u | (cp >> 12));
            out[pos++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
            out[pos++] = (char)(0x80u | (cp & 0x3Fu));
        }
    }
    return pos;
}

static bool locale_catalog_find(uint32_t id, size_t* out_index) {
    size_t first = 0;
    size_t last = locale_catalog_count;
    while(first < last) {
        size_t mid = first + (last - first) / 2;
        if(locale_catalog_ids[mid] < id) {
            first = mid + 1;
        } else {
            last = mid;
        }
    }
    if(first == locale_catalog_count || locale_catalog_ids[first] != id) return false;
    *out_index = first;
    return true;
}

static void locale_catalog_decode_entry(
    size_t index,
    char* en_out,
    size_t en_cap,
    size_t* en_len,
    char* zh_out,
    size_t zh_cap,
    size_t* zh_len,
    bool* zh_same,
    bool* zh_missing) {
    size_t block = index / LOCALE_CATALOG_BLOCK_SIZE;
    size_t skip = index % LOCALE_CATALOG_BLOCK_SIZE;
    size_t bit_pos = (size_t)locale_catalog_blocks[block] * 8u;
    size_t bit_end = (size_t)locale_catalog_blocks[block + 1u] * 8u;

    for(size_t i = 0; i < skip; i++) {
        while(locale_huff_next(&bit_pos, bit_end) != LOCALE_SYM_END) {
        }
        while(locale_huff_next(&bit_pos, bit_end) != LOCALE_SYM_END) {
        }
    }

    size_t ep = 0;
    uint16_t sym;
    while((sym = locale_huff_next(&bit_pos, bit_end)) != LOCALE_SYM_END) {
        if(en_out) ep = locale_append_utf8(en_out, en_cap, ep, sym);
    }
    if(en_out && en_cap) en_out[ep] = '\0';
    if(en_len) *en_len = ep + 1u;

    sym = locale_huff_next(&bit_pos, bit_end);
    if(sym == LOCALE_SYM_END) {
        if(zh_same) *zh_same = true;
        if(zh_missing) *zh_missing = false;
        if(zh_len) *zh_len = 0;
        return;
    }
    if(sym == LOCALE_SYM_MISSING) {
        while(locale_huff_next(&bit_pos, bit_end) != LOCALE_SYM_END) {
        }
        if(zh_same) *zh_same = false;
        if(zh_missing) *zh_missing = true;
        if(zh_len) *zh_len = 0;
        return;
    }

    size_t zp = 0;
    if(zh_out) zp = locale_append_utf8(zh_out, zh_cap, zp, sym);
    while((sym = locale_huff_next(&bit_pos, bit_end)) != LOCALE_SYM_END) {
        if(zh_out) zp = locale_append_utf8(zh_out, zh_cap, zp, sym);
    }
    if(zh_out && zh_cap) zh_out[zp] = '\0';
    if(zh_same) *zh_same = false;
    if(zh_missing) *zh_missing = false;
    if(zh_len) *zh_len = zp + 1u;
}

static bool locale_builtin_copy_default(uint32_t id, char* out, size_t cap) {
    size_t index = 0;
    if(!out || !cap || !locale_catalog_find(id, &index)) return false;
    locale_catalog_decode_entry(index, out, cap, NULL, NULL, 0, NULL, NULL, NULL);
    return true;
}

LocaleText locale_builtin_message(uint32_t id) {
    size_t index = 0;
    if(!locale_catalog_find(id, &index)) return (LocaleText){0};
    char en_buf[LOCALE_BUILTIN_TEXT_CAP];
    char zh_buf[LOCALE_BUILTIN_TEXT_CAP];
    size_t en_len = 0;
    size_t zh_len = 0;
    bool zh_same = false;
    bool zh_missing = false;
    locale_catalog_decode_entry(
        index,
        en_buf,
        sizeof(en_buf),
        &en_len,
        zh_buf,
        sizeof(zh_buf),
        &zh_len,
        &zh_same,
        &zh_missing);
    const bool copy_zh = !zh_same && !zh_missing;
    const size_t total = en_len + (copy_zh ? zh_len : 0u);
    if(total > LOCALE_BUILTIN_RING_SIZE) return (LocaleText){0};
    FURI_CRITICAL_ENTER();
    if(locale_builtin_ring_pos + total > LOCALE_BUILTIN_RING_SIZE) {
        locale_builtin_ring_pos = 0;
    }
    char* en_ptr = locale_builtin_ring + locale_builtin_ring_pos;
    memcpy(en_ptr, en_buf, en_len);
    locale_builtin_ring_pos += en_len;
    char* zh_ptr = NULL;
    if(copy_zh) {
        zh_ptr = locale_builtin_ring + locale_builtin_ring_pos;
        memcpy(zh_ptr, zh_buf, zh_len);
        locale_builtin_ring_pos += zh_len;
    } else if(zh_same) {
        zh_ptr = en_ptr;
    }
    FURI_CRITICAL_EXIT();
    return (LocaleText){.en = en_ptr, .zh_cn = zh_ptr};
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
#ifndef FURI_RAM_EXEC
        char default_buf[LOCALE_BUILTIN_TEXT_CAP];
        for(size_t i = 0; i < COUNT_OF(names); i++) {
            if(locale_builtin_copy_default(names[i].id, default_buf, sizeof(default_buf)) &&
               strcmp(name, default_buf) == 0) {
                return names[i];
            }
        }
#else
        for(size_t i = 0; i < COUNT_OF(names); i++) {
            if(strcmp(name, locale_resource_default(names[i])) == 0) return names[i];
        }
#endif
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
