#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t id;
    uint16_t en_offset;
    uint16_t zh_offset;
} LocaleCatalogEntry;

extern const LocaleCatalogEntry locale_catalog[];
extern const size_t locale_catalog_count;
extern const char locale_catalog_strings[];
