#pragma once

#include "locale_resource.h"
#include <storage/storage.h>

#define LOCALE_PACK_SUFFIX ".l10n"
#define LOCALE_PACK_DIR    EXT_PATH("locales")
#define LOCALE_DEFAULT_TAG "en-US"
#define LOCALE_CHINESE_TAG "zh-CN"

typedef struct {
    char magic[4];
    uint16_t version;
    uint16_t header_size;
    uint32_t domain;
    uint32_t slots;
    uint32_t count;
    uint32_t file_size;
    char tag[LOCALE_TAG_SIZE];
    char name[LOCALE_NAME_SIZE];
} LocalePackHeader;

bool locale_tag_normalize(const char* input, char output[LOCALE_TAG_SIZE]);
bool locale_heap_has_block(size_t size);

/** Open and validate a pack. The caller always closes the file. */
bool locale_pack_open(File* file, const char* path, const char* tag, LocalePackHeader* header);

/** Look up a message in an open pack. With a supplied buffer, returns that
 * buffer on success. Otherwise the caller owns the exact-sized allocation.
 */
char* locale_pack_lookup(
    File* file,
    const LocalePackHeader* header,
    LocaleResource resource,
    char* buffer,
    size_t capacity);
