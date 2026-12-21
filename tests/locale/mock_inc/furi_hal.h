#pragma once
#include <stdint.h>
typedef struct {
    uint8_t hour, minute, second, day, month;
    uint16_t year;
} DateTime;
typedef int FuriHalRtcLocaleUnits;
typedef int FuriHalRtcLocaleTimeFormat;
typedef int FuriHalRtcLocaleDateFormat;
uint8_t furi_hal_rtc_get_locale_language(void);
void furi_hal_rtc_set_locale_language(uint8_t lang);
int furi_hal_rtc_get_locale_units(void);
void furi_hal_rtc_set_locale_units(int v);
int furi_hal_rtc_get_locale_timeformat(void);
void furi_hal_rtc_set_locale_timeformat(int v);
int furi_hal_rtc_get_locale_dateformat(void);
void furi_hal_rtc_set_locale_dateformat(int v);
