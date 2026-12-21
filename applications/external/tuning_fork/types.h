#include <stdint.h>
#include <locale/locale_strings.h>
#include "constants.h"

typedef struct {
    const char* pitch;
    float frequency;
    uint8_t string_number;
} NOTE;

typedef struct {
    LocaleResource label;
    NOTE notes[MAX_NOTES_PER_TUNING];
    uint8_t notes_count;
} TUNING;

typedef struct {
    LocaleResource label;
    const TUNING* tunings;
    uint8_t tunings_count;
} VARIATION;

typedef struct {
    LocaleResource label;
    const VARIATION* variations;
    uint8_t variations_count;
} INSTRUMENT;
