#include "locale_pack_i.h"

#ifndef FURI_RAM_EXEC

#include <furi.h>
#include <toolbox/crc32_calc.h>
#include <toolbox/utf8.h>

#define LOCALE_PACK_VERSION 1
#define LOCALE_MAX_SLOTS    65536u
#define LOCALE_MAX_PROBES   64u

typedef struct {
    uint32_t id;
    uint32_t offset;
    uint16_t length;
    uint16_t reserved;
    uint32_t checksum;
} LocalePackEntry;

static_assert(sizeof(LocalePackHeader) == 104, "Locale pack header layout");
static_assert(sizeof(LocalePackEntry) == 16, "Locale pack entry layout");

static bool locale_ascii_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static char locale_ascii_lower(char c) {
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static char locale_ascii_upper(char c) {
    return c >= 'a' && c <= 'z' ? c - ('a' - 'A') : c;
}

bool locale_tag_normalize(const char* input, char output[LOCALE_TAG_SIZE]) {
    if(!input || !output) return false;
    size_t length = strnlen(input, LOCALE_TAG_SIZE);
    if(length < 2 || length >= LOCALE_TAG_SIZE) return false;
    char normalized[LOCALE_TAG_SIZE] = {0};
    size_t start = 0;
    size_t segment = 0;
    bool extension = false;
    for(size_t i = 0; i <= length; i++) {
        if(input[i] != '-' && input[i] != '\0') continue;
        size_t count = i - start;
        if(count == 0 || count > 8 || (segment == 0 && count < 2)) return false;
        bool alpha = true;
        for(size_t j = start; j < i; j++) {
            if(!locale_ascii_alpha(input[j])) {
                if(segment == 0 || input[j] < '0' || input[j] > '9') return false;
                alpha = false;
            }
        }
        if(segment > 0 && count == 1) extension = true;
        for(size_t j = start; j < i; j++) {
            bool uppercase = !extension && segment > 0 && segment <= 2 && alpha &&
                             (count == 2 || (count == 4 && j == start));
            normalized[j] =
                uppercase ? locale_ascii_upper(input[j]) : locale_ascii_lower(input[j]);
        }
        normalized[i] = input[i];
        start = i + 1;
        segment++;
    }
    memcpy(output, normalized, LOCALE_TAG_SIZE);
    return true;
}

static bool locale_valid_utf8(const char* text) {
    const char* cursor = text;
    while(*cursor) {
        if(utf8_next(&cursor) == UTF8_INVALID_CODEPOINT) return false;
    }
    return true;
}

bool locale_pack_open(File* file, const char* path, const char* tag, LocalePackHeader* header) {
    if(!storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING)) return false;
    if(storage_file_read(file, header, sizeof(*header)) != sizeof(*header)) return false;
    if(memcmp(header->magic, "L10N", 4) != 0 || header->version != LOCALE_PACK_VERSION ||
       header->header_size != sizeof(*header) || header->slots < 2 ||
       header->slots > LOCALE_MAX_SLOTS || (header->slots & (header->slots - 1)) != 0 ||
       header->count > header->slots / 2 ||
       header->file_size < sizeof(*header) + header->slots * sizeof(LocalePackEntry) ||
       storage_file_size(file) != header->file_size)
        return false;
    if(!memchr(header->tag, 0, sizeof(header->tag)) ||
       !memchr(header->name, 0, sizeof(header->name)) || !header->name[0] ||
       !locale_valid_utf8(header->name))
        return false;
    char canonical[LOCALE_TAG_SIZE];
    return locale_tag_normalize(header->tag, canonical) && strcmp(canonical, header->tag) == 0 &&
           (!tag || strcmp(tag, canonical) == 0);
}

static bool locale_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

/** Recognize the same printf grammar as the catalog compiler. */
static size_t locale_format_length(const char* percent) {
    const char* cursor = percent + 1;
    const char* positional = cursor;
    if(*positional >= '1' && *positional <= '9') {
        do {
            positional++;
        } while(locale_ascii_digit(*positional));
        if(*positional == '$') cursor = positional + 1;
    }
    while(*cursor && strchr("-+ #0", *cursor))
        cursor++;
    if(*cursor == '*') cursor++;
    while(locale_ascii_digit(*cursor))
        cursor++;
    if(*cursor == '.') {
        cursor++;
        if(*cursor == '*') cursor++;
        while(locale_ascii_digit(*cursor))
            cursor++;
    }
    if((*cursor == 'h' || *cursor == 'l') && cursor[1] == *cursor) {
        cursor += 2;
    } else if(*cursor && strchr("hljztL", *cursor)) {
        cursor++;
    }
    if(*cursor && strchr("diouxXbBfFeEgGaAcspn%", *cursor)) return cursor + 1 - percent;
    return 1;
}

static uint32_t locale_format_signature(const char* text) {
    uint32_t signature = 0;
    const char* cursor = text;
    while((cursor = strchr(cursor, '%'))) {
        size_t length = locale_format_length(cursor);
        signature = crc32_calc_buffer(signature, cursor, length);
        signature = crc32_calc_buffer(signature, "", 1);
        cursor += length;
    }
    cursor = text;
    while((cursor = strchr(cursor, '\x1b'))) {
        if(cursor[1] && strchr("#*!cr", cursor[1])) {
            signature = crc32_calc_buffer(signature, cursor, 2);
            signature = crc32_calc_buffer(signature, "", 1);
        }
        cursor++;
    }
    uint16_t slot_mask = 0;
    for(cursor = text; *cursor != '\0';) {
        if((cursor[0] == '{' && cursor[1] == '{') || (cursor[0] == '}' && cursor[1] == '}')) {
            cursor += 2;
        } else if(
            cursor[0] == '{' && cursor[1] >= '0' && cursor[1] <= '9' && cursor[2] == '}') {
            slot_mask |= (uint16_t)(1u << (cursor[1] - '0'));
            cursor += 3;
        } else {
            cursor++;
        }
    }
    if(slot_mask) {
        const uint8_t buf[3] = {
            '{',
            (uint8_t)(slot_mask & 0xFFu),
            (uint8_t)(slot_mask >> 8),
        };
        signature = crc32_calc_buffer(signature, buf, sizeof(buf));
    }
    return signature;
}

char* locale_pack_lookup(
    File* file,
    const LocalePackHeader* header,
    LocaleResource resource,
    char* buffer,
    size_t capacity) {
    uint32_t id = resource.id;
    if(!id) return NULL;
    uint32_t index = id & (header->slots - 1);
    const size_t limit = header->slots < LOCALE_MAX_PROBES ? header->slots : LOCALE_MAX_PROBES;
    for(size_t attempt = 0; attempt < limit; attempt++) {
        LocalePackEntry entry;
        const uint32_t position = sizeof(*header) + index * sizeof(entry);
        if(!storage_file_seek(file, position, true) ||
           storage_file_read(file, &entry, sizeof(entry)) != sizeof(entry) || !entry.id)
            return NULL;
        if(entry.id == id) {
            const uint32_t data_start = sizeof(*header) + header->slots * sizeof(entry);
            if(entry.reserved || !entry.length || entry.length > LOCALE_TEXT_SIZE ||
               entry.offset < data_start || entry.offset > header->file_size ||
               entry.length > header->file_size - entry.offset ||
               !storage_file_seek(file, entry.offset, true))
                return NULL;
            if(buffer && entry.length > capacity) return NULL;
            if(!buffer && !locale_heap_has_block(entry.length)) return NULL;
            char* result = buffer ? buffer : malloc(entry.length);
            if(storage_file_read(file, result, entry.length) == entry.length &&
               result[entry.length - 1] == '\0' && strlen(result) == (size_t)entry.length - 1u &&
               crc32_calc_buffer(0, result, entry.length) == entry.checksum &&
               locale_valid_utf8(result) &&
               locale_format_signature(result) == resource.format_signature) {
                return result;
            }
            if(!buffer) free(result);
            return NULL;
        }
        index = (index + 1) & (header->slots - 1);
    }
    return NULL;
}

#endif
