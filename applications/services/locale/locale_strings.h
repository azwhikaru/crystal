#pragma once

#include <locale/locale_resource.h>

#ifdef FURI_RAM_EXEC
// The RAM-resident updater links only the literals it actually uses.
#include <locale_legacy.h>
#define L10N_RESOURCE(key) ((LocaleText)L10N_MSG_##key)
#define L10N_REF(key)      ((LocaleResource){.id = 0, .literal = L10N_MSG_##key})
#else
#ifdef LOCALE_APP_CATALOG
#include <locale_app_ids.h>
#else
#include <locale_ids.h>
#include <locale_legacy.h>
#define L10N_RESOURCE(key)     ((LocaleText)L10N_MSG_##key)
#define LOCALE_RESOURCE_DOMAIN 0
#endif
#ifdef LOCALE_APP_CATALOG
#define LOCALE_RESOURCE_DOMAIN LOCALE_APP_DOMAIN
#endif
#define L10N_REF(key)                     \
    ((LocaleResource){                    \
        .id = L10N_ID_##key,              \
        .domain = LOCALE_RESOURCE_DOMAIN, \
        .format_signature = L10N_SIG_##key})
#endif

/** Borrow a UTF-8 string for immediate use. Store L10N_REF in persistent models. */
#ifdef FURI_RAM_EXEC
#define L10N(key) locale_text(L10N_RESOURCE(key))
#else
#define L10N(key) locale_resource_lookup(LOCALE_RESOURCE_DOMAIN, L10N_ID_##key, L10N_SIG_##key)
#endif

/** A language-independent identifier or structural label. The literal stays
 * available at compile time for protocol data, filenames and fixed symbols.
 * Use a catalog resource for user-facing prose.
 */
#define L10N_VERBATIM(text) text
