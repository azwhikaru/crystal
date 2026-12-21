#include "zpix.h"

#include <furi.h>
#include <toolbox/utf8.h>
#ifndef FURI_RAM_EXEC
#include <storage/storage.h>
#include <locale/locale_pack_i.h>
#endif

extern const ZpixPage zpix_builtin_pages[];
extern const uint8_t zpix_builtin_codes[];
extern const uint16_t zpix_builtin_offsets[];
extern const uint8_t zpix_builtin_metrics[];
extern const uint8_t zpix_builtin_data[];
extern const size_t zpix_builtin_page_count;

static void zpix_read_metrics(const uint8_t* data, ZpixGlyph* glyph) {
    glyph->advance = data[0];
    glyph->width = data[1];
    glyph->height = data[2];
    glyph->x_offset = (int8_t)data[3];
    glyph->y_offset = (int8_t)data[4];
}

// Flash glyphs omit the unused low bits of each row. Expand straight into
// the existing row-aligned buffer, which the SD font reader also uses.
static void zpix_unpack_bitmap(const uint8_t* data, ZpixGlyph* glyph) {
    size_t bit = 0;
    uint8_t* output = glyph->bitmap;
    for(size_t row = 0; row < glyph->height; row++) {
        for(uint8_t remaining = glyph->width; remaining;) {
            uint8_t count = MIN(remaining, 8);
            size_t byte = bit / 8;
            size_t shift = bit % 8;
            uint8_t pixels = data[byte] << shift;
            if(shift + count > 8) {
                pixels |= data[byte + 1] >> (8 - shift);
            }
            *output++ = pixels & (0xFFu << (8 - count));
            bit += count;
            remaining -= count;
        }
    }
}

static bool zpix_builtin_lookup(uint32_t codepoint, ZpixGlyph* glyph) {
    const uint32_t page = codepoint >> 8;
    size_t left = 0;
    size_t right = zpix_builtin_page_count;
    while(left < right) {
        size_t mid = left + (right - left) / 2;
        if(zpix_builtin_pages[mid].page < page) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if(left == zpix_builtin_page_count || zpix_builtin_pages[left].page != page) return false;

    uint8_t code = codepoint & 0xFF;
    size_t end = zpix_builtin_pages[left].end;
    left = left ? zpix_builtin_pages[left - 1].end : 0;
    right = end;
    while(left < right) {
        size_t mid = left + (right - left) / 2;
        if(zpix_builtin_codes[mid] < code) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if(left == end || zpix_builtin_codes[left] != code) return false;
    const uint16_t offset = zpix_builtin_offsets[left];
    const uint8_t* data = zpix_builtin_data + (offset & 0x7FFFu);
    const uint8_t metrics = (offset & 0x8000u) ? 0 : *data++;
    zpix_read_metrics(zpix_builtin_metrics + 5 * metrics, glyph);
    zpix_unpack_bitmap(data, glyph);
    return true;
}

#ifndef FURI_RAM_EXEC
#define ZPIX_INDEX_SIZE        12u
#define ZPIX_INDEX_HEADER_SIZE 12u
#define ZPIX_PATH              EXT_PATH("fonts/FusionPixel12.bdf")
#define ZPIX_INDEX_PATH        EXT_PATH("fonts/FusionPixel12.idx")
#define ZPIX_FALLBACK_DIR      EXT_PATH("locales/fonts")

static uint32_t zpix_read_u32(const uint8_t* bytes) {
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 |
           (uint32_t)bytes[3] << 24;
}

static int zpix_hex_value(uint8_t value) {
    if(value >= '0' && value <= '9') return value - '0';
    if(value >= 'A' && value <= 'F') return value - 'A' + 10;
    if(value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

static bool zpix_read_index(
    File* file,
    const char* index_path,
    uint32_t codepoint,
    uint32_t* offset,
    uint32_t* font_size,
    ZpixGlyph* glyph) {
    uint8_t record[ZPIX_INDEX_SIZE];
    if(!storage_file_open(file, index_path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        storage_file_close(file);
        return false;
    }
    bool success = false;
    do {
        if(storage_file_read(file, record, ZPIX_INDEX_HEADER_SIZE) != ZPIX_INDEX_HEADER_SIZE ||
           memcmp(record, "ZPX1", 4) != 0)
            break;
        *font_size = zpix_read_u32(record + 4);
        uint32_t count = zpix_read_u32(record + 8);
        if(count > 0x110000 || codepoint >= count ||
           storage_file_size(file) != ZPIX_INDEX_HEADER_SIZE + count * ZPIX_INDEX_SIZE)
            break;
        if(!storage_file_seek(file, ZPIX_INDEX_HEADER_SIZE + codepoint * ZPIX_INDEX_SIZE, true) ||
           storage_file_read(file, record, sizeof(record)) != sizeof(record))
            break;
        *offset = zpix_read_u32(record);
        zpix_read_metrics(record + 4, glyph);
        if(!*offset || *offset >= *font_size || glyph->width > ZPIX_MAX_WIDTH ||
           glyph->height > ZPIX_MAX_HEIGHT || glyph->advance > ZPIX_MAX_WIDTH)
            break;
        success = true;
    } while(false);
    storage_file_close(file);
    return success;
}

static bool zpix_read_bitmap(
    File* file,
    const char* font_path,
    uint32_t offset,
    uint32_t font_size,
    ZpixGlyph* glyph) {
    size_t row_bytes = (glyph->width + 7) / 8;
    size_t encoded_row = row_bytes * 2 + 1;
    size_t encoded_size = encoded_row * glyph->height;
    if(encoded_size > font_size - offset) return false;
    if(!storage_file_open(file, font_path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        storage_file_close(file);
        return false;
    }
    uint8_t buffer[ZPIX_MAX_HEIGHT * (((ZPIX_MAX_WIDTH + 7) / 8) * 2 + 1)];
    bool success = false;
    do {
        if(storage_file_size(file) != font_size || !storage_file_seek(file, offset, true) ||
           storage_file_read(file, buffer, encoded_size) != encoded_size)
            break;
        success = true;
        for(size_t row = 0; row < glyph->height && success; row++) {
            const uint8_t* line = buffer + row * encoded_row;
            if(line[encoded_row - 1] != '\n') {
                success = false;
                break;
            }
            for(size_t byte = 0; byte < row_bytes; byte++) {
                int high = zpix_hex_value(line[byte * 2]);
                int low = zpix_hex_value(line[byte * 2 + 1]);
                if(high < 0 || low < 0) {
                    success = false;
                    break;
                }
                glyph->bitmap[row * row_bytes + byte] = (uint8_t)((high << 4) | low);
            }
        }
    } while(false);
    storage_file_close(file);
    return success;
}

static bool zpix_lookup_paths(
    File* file,
    const char* font_path,
    const char* index_path,
    uint32_t codepoint,
    ZpixGlyph* glyph) {
    uint32_t offset;
    uint32_t font_size;
    return zpix_read_index(file, index_path, codepoint, &offset, &font_size, glyph) &&
           zpix_read_bitmap(file, font_path, offset, font_size, glyph);
}

static bool zpix_fallback_tag(File* file, const char* tag, uint32_t codepoint, ZpixGlyph* glyph) {
    char path[sizeof(ZPIX_FALLBACK_DIR) + LOCALE_TAG_SIZE + 5];
    char index[sizeof(ZPIX_FALLBACK_DIR) + LOCALE_TAG_SIZE + 5];
    snprintf(path, sizeof(path), ZPIX_FALLBACK_DIR "/%s.bdf", tag);
    snprintf(index, sizeof(index), ZPIX_FALLBACK_DIR "/%s.idx", tag);
    return zpix_lookup_paths(file, path, index, codepoint, glyph);
}

static bool zpix_sd_lookup(uint32_t codepoint, ZpixGlyph* glyph) {
    if(codepoint > 0x10FFFF || !furi_kernel_is_running() || furi_kernel_is_irq_or_masked() ||
       !furi_thread_get_current() || !furi_record_exists(RECORD_STORAGE) ||
       !locale_heap_has_block(512u))
        return false;
    const char* thread = furi_thread_get_name(furi_thread_get_current_id());
    if(thread && strcmp(thread, "StorageSrv") == 0) return false;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    bool success = false;
    if(storage_sd_status(storage) == FSE_OK) {
        File* file = storage_file_alloc(storage);
        success = zpix_lookup_paths(file, ZPIX_PATH, ZPIX_INDEX_PATH, codepoint, glyph);
        if(!success) {
            char tag[LOCALE_TAG_SIZE];
            locale_get_tag(tag);
            do {
                success = zpix_fallback_tag(file, tag, codepoint, glyph);
                if(success) break;
                char* separator = strrchr(tag, '-');
                if(!separator) break;
                *separator = '\0';
            } while(true);
            if(!success && strcmp(tag, "und") != 0)
                success = zpix_fallback_tag(file, "und", codepoint, glyph);
        }
        storage_file_free(file);
    }
    furi_record_close(RECORD_STORAGE);
    return success;
}

static bool zpix_cached_lookup(ZpixFont* font, uint32_t codepoint, ZpixGlyph* glyph) {
    if(!font || !codepoint) return false;
    uint32_t now = furi_get_tick();
    uint32_t generation = locale_get_generation();
    if(font->locale_generation != generation) {
        memset(font->entries, 0, sizeof(font->entries));
        font->next_entry = 0;
        font->locale_generation = generation;
    }
    for(size_t i = 0; i < ZPIX_CACHE_SIZE; i++) {
        ZpixCacheEntry* entry = &font->entries[i];
        if(entry->codepoint == codepoint) {
            if(entry->found) {
                *glyph = entry->glyph;
                return true;
            }
            // Missing resources may become available after an SD mount.
            if(now - entry->checked_at < furi_ms_to_ticks(1000)) return false;
            entry->found = zpix_sd_lookup(codepoint, &entry->glyph);
            entry->checked_at = now;
            if(entry->found) *glyph = entry->glyph;
            return entry->found;
        }
    }
    ZpixCacheEntry* entry = &font->entries[font->next_entry];
    font->next_entry = (font->next_entry + 1) % ZPIX_CACHE_SIZE;
    entry->codepoint = codepoint;
    entry->checked_at = now;
    entry->found = zpix_sd_lookup(codepoint, &entry->glyph);
    if(entry->found) *glyph = entry->glyph;
    return entry->found;
}
#endif

void zpix_get_glyph(ZpixFont* font, uint32_t codepoint, ZpixGlyph* glyph) {
    if(!glyph) return;
    bool found = zpix_builtin_lookup(codepoint, glyph);
#ifndef FURI_RAM_EXEC
    if(!found) found = zpix_cached_lookup(font, codepoint, glyph);
#else
    UNUSED(font);
#endif
    if(!found && !zpix_builtin_lookup(UTF8_REPLACEMENT_CHARACTER, glyph) &&
       !zpix_builtin_lookup(0x25A1, glyph)) {
        furi_check(zpix_builtin_lookup('?', glyph));
    }

    // Keep glyphs inside their layout cell even for malformed SD fallback BDFs.
    if(glyph->width) {
        glyph->x_offset = MAX(0, glyph->x_offset);
        const uint8_t min_advance = (uint8_t)MIN(255, (int)glyph->x_offset + (int)glyph->width);
        glyph->advance = MAX(glyph->advance, min_advance);
    }
}
