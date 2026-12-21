#pragma once

#include "locale_resource.h"

typedef struct LocaleAppBinding LocaleAppBinding;

/** Resolve the flash-resident English and Simplified Chinese defaults. */
LocaleText locale_builtin_message(uint32_t id);

/** Bind packaged resources to the actual FAP/FAL filename for its lifetime. */
LocaleAppBinding* locale_app_attach(const char* elf_path);
void locale_app_detach(LocaleAppBinding* binding);

/** Rank a canonical tag by the app resource fallback order. */
uint8_t locale_app_tag_priority(const char* requested, const char* candidate);

void locale_resources_init(void);

/** Check whether the active language tag is Simplified Chinese. */
bool locale_is_simplified_chinese(void);

/** Reserve a reusable text cache on the long-lived GUI thread at startup. */
void locale_prepare_gui_cache(void);
