#include "locale_resource_i.h"
#include <furi.h>
#include <furi_hal.h>

#ifndef FURI_RAM_EXEC

#include "locale_pack_i.h"
#include <FreeRTOS.h>
#include <core/thread_i.h>
#include <storage/storage.h>
#include <toolbox/path.h>
#include <toolbox/saved_struct.h>

#define LOCALE_PREFERENCE       INT_PATH(".locale")
#define LOCALE_PREFERENCE_ALT   INT_PATH(".locale.alt")
#define LOCALE_PREFERENCE_MAGIC 0x6C
#define LOCALE_PREFERENCE_VER   1
#define LOCALE_RTC_EXTERNAL_A   2
#define LOCALE_RTC_EXTERNAL_B   3
#define LOCALE_CACHE_SIZE       12

struct LocaleAppBinding {
    uint32_t domain;
    FuriString* root;
    LocaleAppBinding* next;
};

typedef struct {
    uint32_t domain;
    uint32_t id;
    uint32_t generation;
    uint32_t signature;
    const char* text;
    bool owned;
    bool default_only;
    uint8_t slot;
} LocaleCacheEntry;

typedef struct {
    LocaleCacheEntry entries[LOCALE_CACHE_SIZE];
    char (*fixed_storage)[LOCALE_TEXT_SIZE];
} LocaleCache;

typedef struct {
    LocaleCache cache;
    char storage[LOCALE_CACHE_SIZE][LOCALE_TEXT_SIZE];
} LocaleGuiCache;

static FuriMutex* locale_lock;
static FuriMutex* locale_setting_lock;
static FuriPubSub* locale_language_pubsub;
static char locale_preferred[LOCALE_TAG_SIZE];
static LocaleAppBinding* locale_apps;
static uint32_t locale_generation = 1;
static const char locale_cache_key = 0;
static FuriThreadId locale_gui_thread;
static LocaleGuiCache* locale_gui_cache;

static void locale_cache_detach_current_domain(uint32_t domain);

void locale_prepare_gui_cache(void) {
    // On-device FAPs need large contiguous heap allocations. Retain GUI text
    // in a single startup allocation from the spare SRAM pool when available.
    // This prevents small strings from splitting the execution heap on app exit.
    locale_gui_cache = memmgr_alloc_from_pool(sizeof(LocaleGuiCache));
    memset(locale_gui_cache, 0, sizeof(LocaleGuiCache));
    locale_gui_cache->cache.fixed_storage = locale_gui_cache->storage;
    for(uint8_t i = 0; i < LOCALE_CACHE_SIZE; i++) {
        locale_gui_cache->cache.entries[i].slot = i;
    }
    locale_gui_thread = furi_thread_get_current_id();
}

static void locale_invalidate(void) {
    __atomic_add_fetch(&locale_generation, 1, __ATOMIC_RELAXED);
}

uint32_t locale_get_generation(void) {
    return __atomic_load_n(&locale_generation, __ATOMIC_RELAXED);
}

bool locale_heap_has_block(size_t size) {
    if(!furi_kernel_is_running() || furi_kernel_is_irq_or_masked() || size > SIZE_MAX - 512u)
        return false;
    HeapStats_t stats;
    vPortGetHeapStats(&stats);
    return stats.xSizeOfLargestFreeBlockInBytes >= size &&
           stats.xAvailableHeapSpaceInBytes >= size + 512u;
}

static bool locale_storage_available(void) {
    if(!furi_kernel_is_running() || furi_kernel_is_irq_or_masked() || !furi_thread_get_current() ||
       !furi_record_exists(RECORD_STORAGE))
        return false;
    const char* thread = furi_thread_get_name(furi_thread_get_current_id());
    return !thread || strcmp(thread, "StorageSrv") != 0;
}

static uint32_t locale_get_snapshot(char tag[LOCALE_TAG_SIZE]) {
    if(!tag) return 0;
    FURI_CRITICAL_ENTER();
    if(locale_preferred[0]) {
        memcpy(tag, locale_preferred, LOCALE_TAG_SIZE);
    } else {
        const char* fallback = furi_hal_rtc_get_locale_language() == LocaleLanguageZhCn ?
                                   LOCALE_CHINESE_TAG :
                                   LOCALE_DEFAULT_TAG;
        memset(tag, 0, LOCALE_TAG_SIZE);
        strcpy(tag, fallback);
    }
    uint32_t generation = locale_get_generation();
    FURI_CRITICAL_EXIT();
    return generation;
}

void locale_get_tag(char tag[LOCALE_TAG_SIZE]) {
    locale_get_snapshot(tag);
}

static const char* locale_preference_path(uint8_t rtc) {
    return rtc == LOCALE_RTC_EXTERNAL_B ? LOCALE_PREFERENCE_ALT : LOCALE_PREFERENCE;
}

static bool locale_save_preference(const char tag[LOCALE_TAG_SIZE], uint8_t rtc) {
    if(!locale_storage_available()) return false;

    // Write and verify the inactive slot before changing the RTC selector.
    // storage_common_rename() is implemented as copy/remove on this firmware.
    const char* path = locale_preference_path(rtc);
    char verified[LOCALE_TAG_SIZE];
    return saved_struct_save(
               path, tag, LOCALE_TAG_SIZE, LOCALE_PREFERENCE_MAGIC, LOCALE_PREFERENCE_VER) &&
           saved_struct_load(
               path, verified, sizeof(verified), LOCALE_PREFERENCE_MAGIC, LOCALE_PREFERENCE_VER) &&
           memcmp(tag, verified, sizeof(verified)) == 0;
}

FuriPubSub* locale_get_language_pubsub(void) {
    if(!locale_setting_lock || furi_kernel_is_irq_or_masked()) return NULL;
    furi_mutex_acquire(locale_setting_lock, FuriWaitForever);
    if(!locale_language_pubsub) locale_language_pubsub = furi_pubsub_alloc();
    FuriPubSub* pubsub = locale_language_pubsub;
    furi_mutex_release(locale_setting_lock);
    return pubsub;
}

bool locale_set_tag(const char* input) {
    if(furi_kernel_is_irq_or_masked()) return false;
    char tag[LOCALE_TAG_SIZE] = {0};
    if(!locale_tag_normalize(input, tag)) return false;
    uint8_t rtc = LOCALE_RTC_EXTERNAL_A;
    if(strcmp(tag, LOCALE_CHINESE_TAG) == 0) {
        rtc = LocaleLanguageZhCn;
    } else if(strcmp(tag, LOCALE_DEFAULT_TAG) == 0) {
        rtc = LocaleLanguageEnglish;
    }
    if(locale_setting_lock) furi_mutex_acquire(locale_setting_lock, FuriWaitForever);
    char previous[LOCALE_TAG_SIZE];
    locale_get_tag(previous);
    bool success = true;
    if(rtc == LOCALE_RTC_EXTERNAL_A) {
        uint8_t active = furi_hal_rtc_get_locale_language();
        if((active == LOCALE_RTC_EXTERNAL_A || active == LOCALE_RTC_EXTERNAL_B) &&
           strcmp(previous, tag) == 0) {
            rtc = active;
        } else {
            rtc = active == LOCALE_RTC_EXTERNAL_A ? LOCALE_RTC_EXTERNAL_B : LOCALE_RTC_EXTERNAL_A;
            success = locale_save_preference(tag, rtc);
        }
    }
    LocaleLanguageChange event = {0};
    FuriPubSub* pubsub = locale_language_pubsub;
    if(success) {
        FURI_CRITICAL_ENTER();
        memcpy(locale_preferred, tag, sizeof(locale_preferred));
        furi_hal_rtc_set_locale_language(rtc);
        locale_invalidate();
        event.generation = locale_get_generation();
        memcpy(event.tag, locale_preferred, sizeof(event.tag));
        FURI_CRITICAL_EXIT();
    }
    if(locale_setting_lock) furi_mutex_release(locale_setting_lock);
    if(success && pubsub) furi_pubsub_publish(pubsub, &event);
    return success;
}

static void locale_storage_event(const void* message, void* context) {
    UNUSED(context);
    const StorageEvent* event = message;
    if(event->type == StorageEventTypeCardMount || event->type == StorageEventTypeCardUnmount ||
       event->type == StorageEventTypeCardMountError)
        locale_invalidate();
}

void locale_resources_init(void) {
    locale_lock = furi_mutex_alloc(FuriMutexTypeNormal);
    locale_setting_lock = furi_mutex_alloc(FuriMutexTypeNormal);
    uint8_t rtc = furi_hal_rtc_get_locale_language();
    if(rtc == LOCALE_RTC_EXTERNAL_A || rtc == LOCALE_RTC_EXTERNAL_B) {
        uint8_t alt = rtc == LOCALE_RTC_EXTERNAL_A ? LOCALE_RTC_EXTERNAL_B : LOCALE_RTC_EXTERNAL_A;
        char tag[LOCALE_TAG_SIZE];
        char canonical[LOCALE_TAG_SIZE] = {0};
        bool loaded = saved_struct_load(
                          locale_preference_path(rtc),
                          tag,
                          sizeof(tag),
                          LOCALE_PREFERENCE_MAGIC,
                          LOCALE_PREFERENCE_VER) &&
                      memchr(tag, 0, sizeof(tag)) && locale_tag_normalize(tag, canonical);
        if(!loaded &&
           saved_struct_load(
               locale_preference_path(alt),
               tag,
               sizeof(tag),
               LOCALE_PREFERENCE_MAGIC,
               LOCALE_PREFERENCE_VER) &&
           memchr(tag, 0, sizeof(tag)) && locale_tag_normalize(tag, canonical)) {
            furi_hal_rtc_set_locale_language(alt);
            loaded = true;
        }
        if(loaded) {
            FURI_CRITICAL_ENTER();
            memcpy(locale_preferred, canonical, sizeof(locale_preferred));
            FURI_CRITICAL_EXIT();
        } else {
            furi_hal_rtc_set_locale_language(LocaleLanguageEnglish);
        }
    }
    Storage* storage = furi_record_open(RECORD_STORAGE);
    furi_pubsub_subscribe(storage_get_pubsub(storage), locale_storage_event, NULL);
    furi_record_close(RECORD_STORAGE);
    locale_invalidate();
}

static bool locale_visit_builtin(LocaleLanguageVisitor visitor, void* context) {
    const LocaleLanguageInfo chinese = {.tag = LOCALE_CHINESE_TAG, .name = "中文"};
    const LocaleLanguageInfo english = {.tag = LOCALE_DEFAULT_TAG, .name = "English"};
    return visitor(&chinese, context) && visitor(&english, context);
}

void locale_visit_languages(LocaleLanguageVisitor visitor, void* context) {
    if(!visitor) return;
    if(!locale_visit_builtin(visitor, context)) return;
    char current[LOCALE_TAG_SIZE];
    locale_get_tag(current);
    bool current_seen = strcmp(current, LOCALE_DEFAULT_TAG) == 0 ||
                        strcmp(current, LOCALE_CHINESE_TAG) == 0;
    if(locale_storage_available()) {
        Storage* storage = furi_record_open(RECORD_STORAGE);
        File* directory = storage_file_alloc(storage);
        File* file = storage_file_alloc(storage);
        bool keep_going = true;
        if(storage_dir_open(directory, LOCALE_PACK_DIR)) {
            char filename[LOCALE_TAG_SIZE + sizeof(LOCALE_PACK_SUFFIX)];
            FileInfo info;
            FuriString* path = furi_string_alloc();
            while(keep_going && storage_dir_read(directory, &info, filename, sizeof(filename))) {
                size_t length = strlen(filename);
                size_t suffix = sizeof(LOCALE_PACK_SUFFIX) - 1;
                if(file_info_is_dir(&info) || length <= suffix ||
                   strcmp(filename + length - suffix, LOCALE_PACK_SUFFIX) != 0)
                    continue;
                filename[length - suffix] = '\0';
                char tag[LOCALE_TAG_SIZE];
                if(!locale_tag_normalize(filename, tag) || strcmp(tag, filename) != 0 ||
                   strcmp(tag, LOCALE_DEFAULT_TAG) == 0 || strcmp(tag, LOCALE_CHINESE_TAG) == 0)
                    continue;
                furi_string_printf(path, LOCALE_PACK_DIR "/%s" LOCALE_PACK_SUFFIX, tag);
                LocalePackHeader header;
                bool valid = locale_pack_open(file, furi_string_get_cstr(path), tag, &header) &&
                             header.domain == 0;
                storage_file_close(file);
                if(valid) {
                    LocaleLanguageInfo language;
                    memcpy(language.tag, header.tag, sizeof(language.tag));
                    memcpy(language.name, header.name, sizeof(language.name));
                    if(strcmp(tag, current) == 0) current_seen = true;
                    keep_going = visitor(&language, context);
                }
            }
            furi_string_free(path);
        }
        storage_dir_close(directory);
        storage_file_free(file);
        storage_file_free(directory);
        furi_record_close(RECORD_STORAGE);
        if(!keep_going) return;
    }
    if(!current_seen) {
        LocaleLanguageInfo unavailable = {0};
        strcpy(unavailable.tag, current);
        strcpy(unavailable.name, current);
        visitor(&unavailable, context);
    }
}

LocaleAppBinding* locale_app_attach(const char* elf_path) {
    if(!elf_path || !*elf_path || !locale_lock || !locale_storage_available()) return NULL;
    FuriString* basename = furi_string_alloc();
    path_extract_filename_no_ext(elf_path, basename);
    FuriString* root = furi_string_alloc_printf(
        EXT_PATH("apps_assets") "/%s/locales", furi_string_get_cstr(basename));
    furi_string_free(basename);
    FuriString* path = furi_string_alloc_printf(
        "%s/" LOCALE_DEFAULT_TAG LOCALE_PACK_SUFFIX, furi_string_get_cstr(root));
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    LocalePackHeader header;
    bool valid = locale_pack_open(file, furi_string_get_cstr(path), LOCALE_DEFAULT_TAG, &header) &&
                 header.domain != 0;
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    furi_string_free(path);
    if(!valid) {
        furi_string_free(root);
        return NULL;
    }

    LocaleAppBinding* binding = malloc(sizeof(LocaleAppBinding));
    binding->domain = header.domain;
    binding->root = root;
    furi_mutex_acquire(locale_lock, FuriWaitForever);
    binding->next = locale_apps;
    locale_apps = binding;
    locale_invalidate();
    furi_mutex_release(locale_lock);
    return binding;
}

void locale_app_detach(LocaleAppBinding* binding) {
    if(!binding || !locale_lock) return;
    furi_mutex_acquire(locale_lock, FuriWaitForever);
    LocaleAppBinding** entry = &locale_apps;
    while(*entry && *entry != binding)
        entry = &(*entry)->next;
    if(*entry) *entry = binding->next;
    locale_invalidate();
    furi_mutex_release(locale_lock);
    locale_cache_detach_current_domain(binding->domain);
    furi_string_free(binding->root);
    free(binding);
}

static bool locale_pack_root(uint32_t domain, FuriString* root) {
    if(!domain) {
        furi_string_set_str(root, LOCALE_PACK_DIR);
        return true;
    }
    if(!locale_lock) return false;
    bool found = false;
    furi_mutex_acquire(locale_lock, FuriWaitForever);
    for(LocaleAppBinding* app = locale_apps; app; app = app->next) {
        if(app->domain == domain) {
            furi_string_set(root, app->root);
            found = true;
            break;
        }
    }
    furi_mutex_release(locale_lock);
    return found;
}

static char* locale_read_pack(
    File* file,
    FuriString* path,
    const FuriString* root,
    LocaleResource resource,
    const char* tag,
    char* buffer,
    size_t capacity) {
    if(!locale_heap_has_block(sizeof(LocalePackHeader))) return NULL;
    LocalePackHeader* header = malloc(sizeof(LocalePackHeader));
    if(!header) return NULL;
    furi_string_printf(path, "%s/%s" LOCALE_PACK_SUFFIX, furi_string_get_cstr(root), tag);
    char* message = NULL;
    if(locale_pack_open(file, furi_string_get_cstr(path), tag, header) &&
       header->domain == resource.domain)
        message = locale_pack_lookup(file, header, resource, buffer, capacity);
    storage_file_close(file);
    free(header);
    return message;
}

static bool locale_simplified_chinese(const char* tag) {
    return strcmp(tag, "zh") == 0 || strcmp(tag, "zh-SG") == 0 || strcmp(tag, "zh-MY") == 0 ||
           strcmp(tag, "zh-Hans") == 0 || strncmp(tag, "zh-Hans-", 8) == 0;
}

bool locale_is_simplified_chinese(void) {
    char tag[LOCALE_TAG_SIZE];
    locale_get_snapshot(tag);
    return strcmp(tag, LOCALE_CHINESE_TAG) == 0 || locale_simplified_chinese(tag);
}

uint8_t locale_app_tag_priority(const char* requested, const char* candidate) {
    if(!requested || !candidate || !*candidate) return 0;
    if(strcmp(requested, candidate) == 0) return LOCALE_TAG_SIZE + 2;

    const size_t length = strlen(candidate);
    if(strncmp(requested, candidate, length) == 0 && requested[length] == '-') {
        return length + 2;
    }
    if(strcmp(candidate, LOCALE_CHINESE_TAG) == 0 && locale_simplified_chinese(requested)) {
        return 2;
    }
    return strcmp(candidate, LOCALE_DEFAULT_TAG) == 0;
}

static char* locale_read_external(
    LocaleResource resource,
    const char* requested,
    char* buffer,
    size_t capacity) {
    if(!locale_storage_available() || !locale_heap_has_block(512u)) return NULL;
    FuriString* root = furi_string_alloc();
    char* result = NULL;
    if(locale_pack_root(resource.domain, root)) {
        Storage* storage = furi_record_open(RECORD_STORAGE);
        File* file = storage_file_alloc(storage);
        FuriString* path = furi_string_alloc();
        char tag[LOCALE_TAG_SIZE];
        strcpy(tag, requested);
        do {
            result = locale_read_pack(file, path, root, resource, tag, buffer, capacity);
            if(result) break;
            char* separator = strrchr(tag, '-');
            if(!separator) break;
            *separator = '\0';
        } while(true);
        if(!result && resource.domain && locale_simplified_chinese(requested)) {
            result =
                locale_read_pack(file, path, root, resource, LOCALE_CHINESE_TAG, buffer, capacity);
        }
        if(!result && resource.domain && strcmp(requested, LOCALE_DEFAULT_TAG) != 0) {
            result =
                locale_read_pack(file, path, root, resource, LOCALE_DEFAULT_TAG, buffer, capacity);
        }
        furi_string_free(path);
        storage_file_free(file);
        furi_record_close(RECORD_STORAGE);
    }
    furi_string_free(root);
    return result;
}

static void locale_cache_free(void* context) {
    LocaleCache* cache = context;
    for(size_t i = 0; i < LOCALE_CACHE_SIZE; i++) {
        if(cache->entries[i].owned) free((void*)cache->entries[i].text);
    }
    free(cache);
}

static void locale_cache_detach_current_domain(uint32_t domain) {
    if(!furi_thread_get_current()) return;
    LocaleCache* cache = furi_thread_local_get(&locale_cache_key);
    if(!cache) return;

    // The detaching thread may be a long-lived host for a native plugin.
    // Release its entries on that thread, without invalidating another
    // thread's borrowed strings during an active draw or lookup.
    size_t retained = 0;
    for(size_t i = 0; i < LOCALE_CACHE_SIZE; i++) {
        LocaleCacheEntry entry = cache->entries[i];
        if(!entry.text) continue;
        if(entry.domain == domain) {
            if(entry.owned) free((void*)entry.text);
        } else {
            cache->entries[retained++] = entry;
        }
    }
    memset(
        cache->entries + retained, 0, (LOCALE_CACHE_SIZE - retained) * sizeof(LocaleCacheEntry));
    if(retained == 0) furi_thread_local_remove(&locale_cache_key);
}

static LocaleCache* locale_cache_get(void) {
    if(!locale_storage_available()) return NULL;
    if(locale_gui_cache && furi_thread_get_current_id() == locale_gui_thread) {
        return &locale_gui_cache->cache;
    }
    LocaleCache* cache = furi_thread_local_get(&locale_cache_key);
    if(!cache && locale_heap_has_block(sizeof(LocaleCache) + 64u)) {
        cache = calloc(1, sizeof(LocaleCache));
        furi_thread_local_set(&locale_cache_key, cache, locale_cache_free);
    }
    return cache;
}

static const char* locale_cached_text(
    LocaleResource resource,
    const char* tag,
    bool default_only,
    const char* fallback,
    uint32_t generation) {
    LocaleCache* cache = locale_cache_get();
    if(!cache) return fallback;
    for(size_t i = 0; i < LOCALE_CACHE_SIZE; i++) {
        LocaleCacheEntry entry = cache->entries[i];
        if(entry.text && entry.id == resource.id && entry.domain == resource.domain &&
           entry.generation == generation && entry.signature == resource.format_signature &&
           entry.default_only == default_only) {
            memmove(cache->entries + 1, cache->entries, i * sizeof(entry));
            cache->entries[0] = entry;
            return entry.text;
        }
    }
    LocaleCacheEntry* last = &cache->entries[LOCALE_CACHE_SIZE - 1];
    uint8_t slot = last->slot;
    char* buffer = cache->fixed_storage ? cache->fixed_storage[slot] : NULL;
    char* text = locale_read_external(resource, tag, buffer, buffer ? LOCALE_TEXT_SIZE : 0);
    if(last->owned) free((void*)last->text);
    memmove(cache->entries + 1, cache->entries, (LOCALE_CACHE_SIZE - 1) * sizeof(*last));
    cache->entries[0] = (LocaleCacheEntry){
        .id = resource.id,
        .domain = resource.domain,
        .generation = generation,
        .signature = resource.format_signature,
        .text = text ? text : fallback,
        .owned = text != NULL && buffer == NULL,
        .default_only = default_only,
        .slot = slot,
    };
    return cache->entries[0].text;
}

const char* locale_resource_default(LocaleResource resource) {
    if(!resource.id) return resource.literal.en ? resource.literal.en : "";
    if(!resource.domain) {
        LocaleText text = locale_builtin_message(resource.id);
        return text.en ? text.en : "?";
    }
    return locale_cached_text(resource, LOCALE_DEFAULT_TAG, true, "?", locale_get_generation());
}

const char* locale_resource_lookup(uint32_t domain, uint32_t id, uint32_t format_signature) {
    LocaleResource resource = {.id = id, .domain = domain, .format_signature = format_signature};
    if(!id) return "?";
    char tag[LOCALE_TAG_SIZE];
    uint32_t generation = locale_get_snapshot(tag);
    if(!resource.domain) {
        LocaleText text = locale_builtin_message(resource.id);
        if(!text.en) return "?";
        if(strcmp(tag, LOCALE_CHINESE_TAG) == 0) return text.zh_cn ? text.zh_cn : text.en;
        if(strcmp(tag, LOCALE_DEFAULT_TAG) == 0) return text.en;
        const char* fallback = locale_simplified_chinese(tag) && text.zh_cn ? text.zh_cn : text.en;
        return locale_cached_text(resource, tag, false, fallback, generation);
    }
    return locale_cached_text(resource, tag, false, "?", generation);
}

const char* locale_resource_text(LocaleResource resource) {
    if(!resource.id) return locale_text(resource.literal);
    return locale_resource_lookup(resource.domain, resource.id, resource.format_signature);
}

#else

uint32_t locale_get_generation(void) {
    return furi_hal_rtc_get_locale_language();
}

void locale_resources_init(void) {
}

void locale_get_tag(char tag[LOCALE_TAG_SIZE]) {
    if(!tag) return;
    memset(tag, 0, LOCALE_TAG_SIZE);
    strcpy(tag, locale_get_language() == LocaleLanguageZhCn ? "zh-CN" : "en-US");
}

bool locale_set_tag(const char* tag) {
    if(!tag) return false;
    if(strcmp(tag, "zh-CN") == 0) {
        furi_hal_rtc_set_locale_language(LocaleLanguageZhCn);
    } else if(strcmp(tag, "en-US") == 0) {
        furi_hal_rtc_set_locale_language(LocaleLanguageEnglish);
    } else {
        return false;
    }
    return true;
}

FuriPubSub* locale_get_language_pubsub(void) {
    return NULL;
}

void locale_visit_languages(LocaleLanguageVisitor visitor, void* context) {
    if(!visitor) return;
    const LocaleLanguageInfo chinese = {.tag = "zh-CN", .name = "中文"};
    const LocaleLanguageInfo english = {.tag = "en-US", .name = "English"};
    if(visitor(&chinese, context)) visitor(&english, context);
}

const char* locale_resource_lookup(uint32_t domain, uint32_t id, uint32_t format_signature) {
    UNUSED(domain);
    UNUSED(id);
    UNUSED(format_signature);
    return "?";
}

const char* locale_resource_text(LocaleResource resource) {
    return resource.id ? "?" : locale_text(resource.literal);
}

const char* locale_resource_default(LocaleResource resource) {
    return resource.id ? "?" : (resource.literal.en ? resource.literal.en : "");
}

#endif

bool locale_resource_read(LocaleResource resource, char* output, size_t capacity) {
    if(!output || !capacity) return false;
    const char* text = locale_resource_text(resource);
    size_t length = strlen(text) + 1;
    if(length > capacity) {
        output[0] = '\0';
        return false;
    }
    memcpy(output, text, length);
    return true;
}

LocalePluralCategory locale_plural_category(uint32_t count) {
    char tag[LOCALE_TAG_SIZE];
    locale_get_tag(tag);
    uint8_t rule = 0;
    if(tag[0] && tag[1] && (!tag[2] || tag[2] == '-')) {
        const char c0 = (char)(tag[0] | 0x20);
        const char c1 = (char)(tag[1] | 0x20);
        static const char rules[] =
            "zh\1ja\1ko\1vi\1th\1id\1ms\1tr\1"
            "fr\2pt\2hi\2"
            "ru\3uk\3sr\3hr\3bs\3"
            "pl\4cs\5sk\5ar\6";
        for(size_t i = 0; i + 2u < sizeof(rules) - 1u; i += 3u) {
            if(rules[i] == c0 && rules[i + 1u] == c1) {
                rule = (uint8_t)rules[i + 2u];
                break;
            }
        }
    }
    const uint32_t m10 = count % 10u;
    const uint32_t m100 = count % 100u;
    const bool few_slavic = (m10 >= 2u && m10 <= 4u && (m100 < 12u || m100 > 14u));
    switch(rule) {
    case 1:
        return LocalePluralOther;
    case 2:
        return count <= 1u ? LocalePluralOne : LocalePluralOther;
    case 3:
        if(m10 == 1u && m100 != 11u) return LocalePluralOne;
        return few_slavic ? LocalePluralFew : LocalePluralMany;
    case 4:
        if(count == 1u) return LocalePluralOne;
        return few_slavic ? LocalePluralFew : LocalePluralMany;
    case 5:
        if(count == 1u) return LocalePluralOne;
        return (count >= 2u && count <= 4u) ? LocalePluralFew : LocalePluralOther;
    case 6:
        if(count <= 2u) return (LocalePluralCategory)count;
        if(m100 >= 3u && m100 <= 10u) return LocalePluralFew;
        return (m100 >= 11u) ? LocalePluralMany : LocalePluralOther;
    default:
        return count == 1u ? LocalePluralOne : LocalePluralOther;
    }
}

void locale_format(
    FuriString* output,
    LocaleResource tmpl,
    size_t arg_count,
    const char* const* args) {
    if(!output) return;
    furi_string_reset(output);
    const char* text = locale_resource_text(tmpl);
    if(!text) return;
    for(size_t i = 0; text[i] != '\0';) {
        const char c = text[i];
        if((c == '{' || c == '}') && text[i + 1] == c) {
            furi_string_push_back(output, c);
            i += 2;
        } else if(c == '{' && text[i + 1] >= '0' && text[i + 1] <= '9' && text[i + 2] == '}') {
            const size_t idx = (size_t)(text[i + 1] - '0');
            const char lit[4] = {'{', text[i + 1], '}', '\0'};
            furi_string_cat_str(
                output, (args && idx < arg_count && args[idx]) ? args[idx] : lit);
            i += 3;
        } else {
            furi_string_push_back(output, c);
            i++;
        }
    }
}
