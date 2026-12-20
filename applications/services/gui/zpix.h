#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#define ZPIX_ASCENT          10
#define ZPIX_DESCENT         2
#define ZPIX_COMPACT_ASCENT  8
#define ZPIX_COMPACT_HEIGHT  (ZPIX_COMPACT_ASCENT + ZPIX_DESCENT)
#define ZPIX_LINE_HEIGHT     (ZPIX_ASCENT + ZPIX_DESCENT)
#define ZPIX_MAX_WIDTH       24
#define ZPIX_MAX_HEIGHT      16
#define ZPIX_BITMAP_CAPACITY ((ZPIX_MAX_WIDTH + 7) / 8 * ZPIX_MAX_HEIGHT)

typedef struct {
    uint16_t page;
    uint16_t end;
} ZpixPage;

typedef struct {
    uint8_t advance;
    uint8_t width;
    uint8_t height;
    int8_t x_offset;
    int8_t y_offset;
    uint8_t bitmap[ZPIX_BITMAP_CAPACITY];
} ZpixGlyph;

#ifndef FURI_RAM_EXEC
#define ZPIX_CACHE_SIZE 8
typedef struct {
    uint32_t codepoint;
    uint32_t checked_at;
    bool found;
    ZpixGlyph glyph;
} ZpixCacheEntry;
#endif

typedef struct {
#ifndef FURI_RAM_EXEC
    ZpixCacheEntry entries[ZPIX_CACHE_SIZE];
    uint8_t next_entry;
    uint32_t locale_generation;
#else
    uint8_t unused;
#endif
} ZpixFont;

/** Return a built-in glyph or look it up in the original BDF on the SD card.
 * A replacement glyph is returned if the font has no matching character.
 */
void zpix_get_glyph(ZpixFont* font, uint32_t codepoint, ZpixGlyph* glyph);
