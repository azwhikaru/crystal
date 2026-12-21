#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#define UNICODE_FONT_ASCENT          10
#define UNICODE_FONT_DESCENT         2
#define UNICODE_FONT_LINE_HEIGHT     (UNICODE_FONT_ASCENT + UNICODE_FONT_DESCENT)
#define UNICODE_FONT_MAX_WIDTH       24
#define UNICODE_FONT_MAX_HEIGHT      16
#define UNICODE_FONT_BITMAP_CAPACITY ((UNICODE_FONT_MAX_WIDTH + 7) / 8 * UNICODE_FONT_MAX_HEIGHT)

typedef struct {
    uint16_t page;
    uint16_t end;
} UnicodeFontPage;

typedef struct {
    uint8_t advance;
    uint8_t width;
    uint8_t height;
    int8_t x_offset;
    int8_t y_offset;
    uint8_t bitmap[UNICODE_FONT_BITMAP_CAPACITY];
} UnicodeGlyph;

#ifndef FURI_RAM_EXEC
#define UNICODE_FONT_CACHE_SIZE 16
typedef struct {
    uint32_t codepoint;
    uint32_t checked_at;
    uint32_t last_used;
    bool found;
    UnicodeGlyph glyph;
} UnicodeFontCacheEntry;
#endif

typedef struct {
#ifndef FURI_RAM_EXEC
    UnicodeFontCacheEntry entries[UNICODE_FONT_CACHE_SIZE];
    uint32_t lru_clock;
    uint32_t locale_generation;
    /* Negative file-existence cache per locale generation:
     * bit 0: primary FusionPixel12.idx, bits 1..4: BCP 47 fallback chain, bit 5: und.idx. */
    uint8_t missing_fonts;
#else
    uint8_t unused;
#endif
} UnicodeFont;

/** Return a built-in glyph or look it up in the original BDF on the SD card.
 * A replacement glyph is returned if the font has no matching character.
 */
void unicode_font_get_glyph(UnicodeFont* font, uint32_t codepoint, UnicodeGlyph* glyph);
