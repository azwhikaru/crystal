#pragma once

#include <stddef.h>
#include <stdint.h>

#define LOCALE_CATALOG_BLOCK_SIZE 16u
#define LOCALE_BUILTIN_TEXT_CAP   128u

extern const uint32_t locale_catalog_ids[];
extern const size_t locale_catalog_count;
extern const uint16_t locale_catalog_blocks[];
extern const uint16_t locale_catalog_huff_counts[];
extern const uint16_t locale_catalog_huff_syms[];
extern const uint8_t locale_catalog_huff_max_len;
extern const uint8_t locale_catalog_data[];
