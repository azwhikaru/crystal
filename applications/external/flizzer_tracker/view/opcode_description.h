#pragma once

#include "../tracker_engine/tracker_engine_defs.h"
#include <stdio.h>
#include <locale/locale_resource.h>

typedef struct {
    uint16_t opcode;
    uint16_t mask;
    LocaleResource name;
    const char* shortname;
} OpcodeDescription;

const char* get_opcode_description(uint16_t opcode, bool short_description);