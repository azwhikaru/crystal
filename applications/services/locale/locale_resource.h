#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "locale_text.h"
#include <core/pubsub.h>
#include <core/string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LOCALE_TAG_SIZE  32
#define LOCALE_NAME_SIZE 48
#define LOCALE_TEXT_SIZE 512

/** An immutable resource reference. Domain zero identifies firmware resources.
 * ID zero represents literal text, including legacy bilingual resources.
 * The format signature protects formatted messages against incompatible packs.
 * Store the reference itself in any widget or model which outlives a lookup.
 */
typedef struct {
    uint32_t id;
    union {
        struct {
            uint32_t domain;
            uint32_t format_signature;
        };
        LocaleText literal;
    };
} LocaleResource;

static inline LocaleResource locale_resource_literal(const char* text) {
    return (LocaleResource){.id = 0, .literal = {.en = text, .zh_cn = NULL}};
}

static inline LocaleResource locale_resource_legacy(LocaleText text) {
    return (LocaleResource){.id = 0, .literal = text};
}

static inline bool locale_resource_valid(LocaleResource resource) {
    return resource.id != 0 || resource.literal.en != NULL;
}

/** Resolve a resource for immediate use. Flash strings have static lifetime.
 * Pack strings are borrowed from a bounded, per-thread cache. A borrowed
 * pointer is valid until six subsequent distinct pack lookups on that thread
 * or until that thread exits or the application owning the message unloads.
 * Never retain it in a model, across callbacks,
 * or pass it to another thread. Use locale_resource_read() or retain the ID.
 * Call from task context.
 */
const char* locale_resource_text(LocaleResource resource);

/** Scalar lookup used by L10N() to avoid materializing a resource descriptor
 * in a RAM-loaded application's read-only data for each immediate use.
 * The result has the same lifetime as locale_resource_text().
 */
const char* locale_resource_lookup(uint32_t domain, uint32_t id, uint32_t format_signature);

/** Resolve the default English value, for stable identities or fallback. */
const char* locale_resource_default(LocaleResource resource);

/** Copy a resource into caller-owned storage. Returns false if it does not
 * fit, leaving an empty NUL-terminated buffer. The returned text is UTF-8.
 */
bool locale_resource_read(LocaleResource resource, char* output, size_t capacity);

/** Copy the preferred BCP 47 language tag, even if its pack is unavailable. */
void locale_get_tag(char tag[LOCALE_TAG_SIZE]);

/** Select and persist a language tag. A missing translation falls back.
 * Returns false on an invalid tag or a failed persistent write.
 */
bool locale_set_tag(const char* tag);

/** Changes when the selected language or available resource packs change.
 * Callers may use it to invalidate an owned rendered-string cache.
 */
uint32_t locale_get_generation(void);

typedef struct {
    uint32_t generation;
    char tag[LOCALE_TAG_SIZE];
} LocaleLanguageChange;

/** Subscribe to successful language selections. Events are delivered in
 * the setter's task context. Schedule view updates on the app's own event
 * loop and remove subscriptions before unloading. Available after startup.
 */
FuriPubSub* locale_get_language_pubsub(void);

typedef struct {
    char tag[LOCALE_TAG_SIZE];
    char name[LOCALE_NAME_SIZE];
} LocaleLanguageInfo;

typedef bool (*LocaleLanguageVisitor)(const LocaleLanguageInfo* language, void* context);

/** Visit the built-in languages and installed system packs. The visitor
 * receives a temporary value and may return false to stop enumeration.
 */
void locale_visit_languages(LocaleLanguageVisitor visitor, void* context);

/** Obtain a resource for a known built-in app name, or a borrowed literal
 * for unknown names. The underlying loader identity is unchanged.
 */
LocaleResource locale_app_ref(const char* name);

/** CLDR plural categories supported by locale_plural_category(). */
typedef enum {
    LocalePluralZero = 0,
    LocalePluralOne,
    LocalePluralTwo,
    LocalePluralFew,
    LocalePluralMany,
    LocalePluralOther,
    LocalePluralCount,
} LocalePluralCategory;

/** Return the CLDR plural category for count in the active language. */
LocalePluralCategory locale_plural_category(uint32_t count);

/** Select between singular (one) and fallback (other) plural resources. */
static inline LocaleResource
    locale_resource_plural(uint32_t count, LocaleResource one, LocaleResource other) {
    return locale_plural_category(count) == LocalePluralOne ? one : other;
}

/** Select a plural resource from a full CLDR category table, falling back to Other. */
static inline LocaleResource locale_resource_plural_ex(
    uint32_t count,
    const LocaleResource forms[LocalePluralCount]) {
    LocalePluralCategory cat = locale_plural_category(count);
    if(cat < LocalePluralCount && locale_resource_valid(forms[cat])) return forms[cat];
    return forms[LocalePluralOther];
}

/** Format a localized template using order-independent {0}..{9} placeholders
 * and escaped {{ / }} braces. Unknown or out-of-range placeholders are kept
 * verbatim. Safe to reorder placeholders freely across translations.
 */
void locale_format(
    FuriString* output,
    LocaleResource tmpl,
    size_t arg_count,
    const char* const* args);

#ifdef __cplusplus
}
#endif
