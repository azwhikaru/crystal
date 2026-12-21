#include "unicode_font.h"

#include <furi.h>
#include <toolbox/utf8.h>
#ifndef FURI_RAM_EXEC
#include <storage/storage.h>
#include <locale/locale_pack_i.h>
#endif

extern const UnicodeFontPage unicode_font_builtin_pages[];
extern const uint8_t unicode_font_builtin_codes[];
extern const uint16_t unicode_font_builtin_blocks[];
extern const uint8_t unicode_font_builtin_metrics[];
extern const uint8_t unicode_font_builtin_huff_counts[];
extern const uint8_t unicode_font_builtin_huff_syms[16];
extern const uint8_t unicode_font_builtin_huff_max_len;
extern const uint8_t unicode_font_builtin_data[];
extern const size_t unicode_font_builtin_page_count;

static void unicode_font_read_metrics(const uint8_t* data, UnicodeGlyph* glyph) {
    glyph->advance = data[0];
    glyph->width = data[1];
    glyph->height = data[2];
    glyph->x_offset = (int8_t)data[3];
    glyph->y_offset = (int8_t)data[4];
}

static uint32_t unicode_font_read_bit(const uint8_t* data, size_t* bit) {
    const size_t pos = (*bit)++;
    return (data[pos >> 3] >> (7u - (pos & 7u))) & 1u;
}

static uint8_t unicode_font_huff_decode(const uint8_t* data, size_t* bit) {
    uint32_t code = 0;
    uint32_t first = 0;
    size_t idx = 0;
    for(uint8_t len = 1; len <= unicode_font_builtin_huff_max_len; len++) {
        code = (code << 1) | unicode_font_read_bit(data, bit);
        const uint8_t count = unicode_font_builtin_huff_counts[len - 1];
        if(code < first + count) {
            return unicode_font_builtin_huff_syms[idx + (code - first)];
        }
        idx += count;
        first = (first + count) << 1;
    }
    return 0;
}

// Built-in flash glyphs are stored in byte-aligned blocks of 8 using 1-bit/7-bit
// metrics headers and 4-bit row-XOR canonical Huffman symbols.
static void unicode_font_decode_glyph(
    const uint8_t* data,
    size_t* bit,
    UnicodeGlyph* glyph,
    bool write_bitmap) {
    uint8_t metrics = 0;
    if(unicode_font_read_bit(data, bit)) {
        for(uint8_t i = 0; i < 6u; i++) {
            metrics = (uint8_t)((metrics << 1) | unicode_font_read_bit(data, bit));
        }
    }
    const uint8_t* m = unicode_font_builtin_metrics + 5u * metrics;
    const uint8_t w = m[1];
    const uint8_t h = m[2];
    if(!write_bitmap) {
        const size_t nibbles = ((size_t)w * h + 3u) / 4u;
        for(size_t i = 0; i < nibbles; i++) {
            (void)unicode_font_huff_decode(data, bit);
        }
        return;
    }
    unicode_font_read_metrics(m, glyph);
    const size_t row_bytes = ((size_t)w + 7u) / 8u;
    const uint32_t row_mask = w ? ((1u << w) - 1u) : 0u;
    uint32_t prev = 0;
    uint32_t acc = 0;
    uint8_t acc_bits = 0;
    uint8_t* output = glyph->bitmap;
    for(uint8_t row = 0; row < h; row++) {
        while(acc_bits < w) {
            acc = (acc << 4) | unicode_font_huff_decode(data, bit);
            acc_bits = (uint8_t)(acc_bits + 4u);
        }
        acc_bits = (uint8_t)(acc_bits - w);
        const uint32_t xor_val = (acc >> acc_bits) & row_mask;
        const uint32_t row_val = xor_val ^ prev;
        prev = row_val;
        const uint32_t aligned = row_val << (row_bytes * 8u - w);
        for(size_t b = 0; b < row_bytes; b++) {
            *output++ = (uint8_t)(aligned >> ((row_bytes - 1u - b) * 8u));
        }
    }
}

static bool unicode_font_builtin_lookup(uint32_t codepoint, UnicodeGlyph* glyph) {
    const uint32_t page = codepoint >> 8;
    size_t left = 0;
    size_t right = unicode_font_builtin_page_count;
    while(left < right) {
        size_t mid = left + (right - left) / 2;
        if(unicode_font_builtin_pages[mid].page < page) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if(left == unicode_font_builtin_page_count || unicode_font_builtin_pages[left].page != page)
        return false;

    uint8_t code = codepoint & 0xFF;
    size_t end = unicode_font_builtin_pages[left].end;
    left = left ? unicode_font_builtin_pages[left - 1].end : 0;
    right = end;
    while(left < right) {
        size_t mid = left + (right - left) / 2;
        if(unicode_font_builtin_codes[mid] < code) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if(left == end || unicode_font_builtin_codes[left] != code) return false;
    size_t bit = (size_t)unicode_font_builtin_blocks[left >> 3] * 8u;
    const size_t skip = left & 7u;
    for(size_t i = 0; i < skip; i++) {
        unicode_font_decode_glyph(unicode_font_builtin_data, &bit, glyph, false);
    }
    unicode_font_decode_glyph(unicode_font_builtin_data, &bit, glyph, true);
    return true;
}

#ifndef FURI_RAM_EXEC
#define UNICODE_FONT_INDEX_SIZE        16u
#define UNICODE_FONT_INDEX_HEADER_SIZE 12u
#define UNICODE_FONT_PATH              EXT_PATH("fonts/FusionPixel12.bdf")
#define UNICODE_FONT_INDEX_PATH        EXT_PATH("fonts/FusionPixel12.idx")
#define UNICODE_FONT_FALLBACK_DIR      EXT_PATH("locales/fonts")

static uint32_t unicode_font_read_u32(const uint8_t* bytes) {
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 |
           (uint32_t)bytes[3] << 24;
}

static int unicode_font_hex_value(uint8_t value) {
    if(value >= '0' && value <= '9') return value - '0';
    if(value >= 'A' && value <= 'F') return value - 'A' + 10;
    if(value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

static bool unicode_font_read_index(
    File* file,
    const char* index_path,
    uint32_t codepoint,
    uint32_t* offset,
    uint32_t* font_size,
    UnicodeGlyph* glyph,
    bool* file_missing) {
    uint8_t record[UNICODE_FONT_INDEX_SIZE];
    if(file_missing) *file_missing = false;
    if(!storage_file_open(file, index_path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        if(file_missing) *file_missing = true;
        storage_file_close(file);
        return false;
    }
    bool success = false;
    do {
        if(storage_file_read(file, record, UNICODE_FONT_INDEX_HEADER_SIZE) !=
               UNICODE_FONT_INDEX_HEADER_SIZE ||
           memcmp(record, "UFN2", 4) != 0)
            break;
        *font_size = unicode_font_read_u32(record + 4);
        const uint32_t count = unicode_font_read_u32(record + 8);
        if(!count || count > 0x110000 ||
           storage_file_size(file) !=
               UNICODE_FONT_INDEX_HEADER_SIZE + count * UNICODE_FONT_INDEX_SIZE)
            break;
        uint32_t lo = 0;
        uint32_t hi = count;
        bool found = false;
        while(lo < hi) {
            const uint32_t mid = lo + (hi - lo) / 2u;
            if(!storage_file_seek(
                   file, UNICODE_FONT_INDEX_HEADER_SIZE + mid * UNICODE_FONT_INDEX_SIZE, true) ||
               storage_file_read(file, record, UNICODE_FONT_INDEX_SIZE) != UNICODE_FONT_INDEX_SIZE)
                break;
            const uint32_t entry_cp = unicode_font_read_u32(record);
            if(entry_cp == codepoint) {
                *offset = unicode_font_read_u32(record + 4);
                unicode_font_read_metrics(record + 8, glyph);
                found = true;
                break;
            } else if(entry_cp < codepoint) {
                lo = mid + 1u;
            } else {
                hi = mid;
            }
        }
        if(!found || !*offset || *offset >= *font_size || glyph->width > UNICODE_FONT_MAX_WIDTH ||
           glyph->height > UNICODE_FONT_MAX_HEIGHT || glyph->advance > UNICODE_FONT_MAX_WIDTH)
            break;
        success = true;
    } while(false);
    storage_file_close(file);
    return success;
}

static bool unicode_font_read_bitmap(
    File* file,
    const char* font_path,
    uint32_t offset,
    uint32_t font_size,
    UnicodeGlyph* glyph) {
    size_t row_bytes = (glyph->width + 7) / 8;
    size_t encoded_row = row_bytes * 2 + 1;
    size_t encoded_size = encoded_row * glyph->height;
    if(encoded_size > font_size - offset) return false;
    if(!storage_file_open(file, font_path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        storage_file_close(file);
        return false;
    }
    uint8_t buffer[UNICODE_FONT_MAX_HEIGHT * (((UNICODE_FONT_MAX_WIDTH + 7) / 8) * 2 + 1)];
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
                int high = unicode_font_hex_value(line[byte * 2]);
                int low = unicode_font_hex_value(line[byte * 2 + 1]);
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

static bool unicode_font_lookup_paths(
    File* file,
    const char* font_path,
    const char* index_path,
    uint32_t codepoint,
    UnicodeGlyph* glyph,
    bool* file_missing) {
    uint32_t offset;
    uint32_t font_size;
    return unicode_font_read_index(file, index_path, codepoint, &offset, &font_size, glyph, file_missing) &&
           unicode_font_read_bitmap(file, font_path, offset, font_size, glyph);
}

static bool unicode_font_fallback_tag(
    File* file,
    const char* tag,
    uint32_t codepoint,
    UnicodeGlyph* glyph,
    bool* file_missing) {
    char path[sizeof(UNICODE_FONT_FALLBACK_DIR) + LOCALE_TAG_SIZE + 5];
    char index[sizeof(UNICODE_FONT_FALLBACK_DIR) + LOCALE_TAG_SIZE + 5];
    snprintf(path, sizeof(path), UNICODE_FONT_FALLBACK_DIR "/%s.bdf", tag);
    snprintf(index, sizeof(index), UNICODE_FONT_FALLBACK_DIR "/%s.idx", tag);
    return unicode_font_lookup_paths(file, path, index, codepoint, glyph, file_missing);
}

static bool unicode_font_sd_lookup(UnicodeFont* font, uint32_t codepoint, UnicodeGlyph* glyph) {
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
        bool file_missing = false;
        if(!(font->missing_fonts & (1u << 0))) {
            success = unicode_font_lookup_paths(
                file, UNICODE_FONT_PATH, UNICODE_FONT_INDEX_PATH, codepoint, glyph, &file_missing);
            if(file_missing) font->missing_fonts |= (uint8_t)(1u << 0);
        }
        if(!success) {
            char tag[LOCALE_TAG_SIZE];
            locale_get_tag(tag);
            uint8_t step = 0;
            do {
                const bool track = step < 4u;
                const uint8_t bit = track ? (uint8_t)(1u << (1u + step)) : 0u;
                if(!track || !(font->missing_fonts & bit)) {
                    file_missing = false;
                    success = unicode_font_fallback_tag(file, tag, codepoint, glyph, &file_missing);
                    if(track && file_missing) font->missing_fonts |= bit;
                    if(success) break;
                }
                char* separator = strrchr(tag, '-');
                if(!separator) break;
                *separator = '\0';
                step++;
            } while(true);
            if(!success && strcmp(tag, "und") != 0 && !(font->missing_fonts & (1u << 5))) {
                file_missing = false;
                success = unicode_font_fallback_tag(file, "und", codepoint, glyph, &file_missing);
                if(file_missing) font->missing_fonts |= (uint8_t)(1u << 5);
            }
        }
        storage_file_free(file);
    }
    furi_record_close(RECORD_STORAGE);
    return success;
}

static uint32_t unicode_font_lru_next_stamp(UnicodeFont* font) {
    font->lru_clock++;
    if(font->lru_clock == 0) {
        for(size_t i = 0; i < UNICODE_FONT_CACHE_SIZE; i++) {
            font->entries[i].last_used = 0;
        }
        font->lru_clock = 1;
    }
    return font->lru_clock;
}

static bool unicode_font_cached_lookup(UnicodeFont* font, uint32_t codepoint, UnicodeGlyph* glyph) {
    if(!font || !codepoint) return false;
    uint32_t now = furi_get_tick();
    uint32_t generation = locale_get_generation();
    if(font->locale_generation != generation) {
        memset(font->entries, 0, sizeof(font->entries));
        font->lru_clock = 0;
        font->missing_fonts = 0;
        font->locale_generation = generation;
    }
    const uint32_t stamp = unicode_font_lru_next_stamp(font);
    UnicodeFontCacheEntry* victim = &font->entries[0];
    for(size_t i = 0; i < UNICODE_FONT_CACHE_SIZE; i++) {
        UnicodeFontCacheEntry* entry = &font->entries[i];
        if(entry->codepoint == codepoint) {
            entry->last_used = stamp;
            if(entry->found) {
                *glyph = entry->glyph;
                return true;
            }
            // Missing resources may become available after an SD mount.
            if(now - entry->checked_at < furi_ms_to_ticks(1000)) return false;
            entry->found = unicode_font_sd_lookup(font, codepoint, &entry->glyph);
            entry->checked_at = now;
            if(entry->found) *glyph = entry->glyph;
            return entry->found;
        }
        if(victim->codepoint != 0) {
            if(entry->codepoint == 0 || entry->last_used < victim->last_used) {
                victim = entry;
            }
        }
    }
    victim->codepoint = codepoint;
    victim->checked_at = now;
    victim->last_used = stamp;
    victim->found = unicode_font_sd_lookup(font, codepoint, &victim->glyph);
    if(victim->found) *glyph = victim->glyph;
    return victim->found;
}
#endif

void unicode_font_get_glyph(UnicodeFont* font, uint32_t codepoint, UnicodeGlyph* glyph) {
    if(!glyph) return;
    bool found = unicode_font_builtin_lookup(codepoint, glyph);
#ifndef FURI_RAM_EXEC
    if(!found) found = unicode_font_cached_lookup(font, codepoint, glyph);
#else
    UNUSED(font);
#endif
    if(!found && !unicode_font_builtin_lookup(UTF8_REPLACEMENT_CHARACTER, glyph) &&
       !unicode_font_builtin_lookup(0x25A1, glyph)) {
        furi_check(unicode_font_builtin_lookup('?', glyph));
    }

    // Keep glyphs inside their layout cell even for malformed SD fallback BDFs.
    if(glyph->width) {
        glyph->x_offset = MAX(0, glyph->x_offset);
        const uint8_t min_advance = (uint8_t)MIN(255, (int)glyph->x_offset + (int)glyph->width);
        glyph->advance = MAX(glyph->advance, min_advance);
    }
}
