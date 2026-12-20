#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Stable language identifiers stored in the RTC backup register.
 * Zero is Simplified Chinese for a newly installed localized firmware.
 */
typedef enum {
    LocaleLanguageZhCn = 0,
    LocaleLanguageEnglish = 1,
    LocaleLanguageCount,
} LocaleLanguage;

/** A pair of immutable UTF-8 resource strings. English is the fallback. */
typedef struct {
    const char* en;
    const char* zh_cn;
} LocaleText;

/** Read the current UI language, including after reboot. */
LocaleLanguage locale_get_language(void);

/** Select the UI language and persist the choice. */
void locale_set_language(LocaleLanguage language);

/** Get the requested message in the current language; no allocation. */
const char* locale_text(LocaleText message);

/** Resolve a stable framework resource ID from the flash-resident catalog.
 * Unknown IDs return a replacement string. Values require no allocation.
 */
const char* locale_message(uint32_t id);

/** Resolve the display name of a built-in app or pinned setting without changing its loader name.
 * Unknown upstream or third-party names fall back to the original name.
 */
LocaleText locale_app_text(const char* name);

#ifdef __cplusplus
}
#endif
