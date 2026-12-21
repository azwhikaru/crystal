#include <stdbool.h>
#include <stdint.h>
#include <locale/locale_strings.h>

const LocaleResource audio_modes_text[2] = {
    L10N_REF(Internal),
    L10N_REF(External),
};
bool audio_modes_values[2] = {false, true};