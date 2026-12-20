#pragma once

#include <furi.h>
#include <locale/locale_resource.h>
#include <m-array.h>

typedef struct {
    LocaleResource label;
    uint32_t event;
} ArchiveContextMenuItem_t;

ARRAY_DEF(menu_array, ArchiveContextMenuItem_t, M_POD_OPLIST)

static inline void archive_menu_add_item_ref(
    ArchiveContextMenuItem_t* item,
    LocaleResource label,
    uint32_t event) {
    item->label = label;
    item->event = event;
}
