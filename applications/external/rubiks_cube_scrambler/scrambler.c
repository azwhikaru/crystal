/*
Authors: Tanish Bhongade and RaZe
*/

#include "scrambler.h"

#include <furi.h>
#include <furi_hal_random.h>

void rubiks_generate_scramble(RubiksMove moves[RUBIKS_MOVE_COUNT]) {
    static const char faces[] = {'R', 'U', 'F', 'B', 'L', 'D'};
    static const char turns[] = {'\0', '\'', '2'};

    for(size_t i = 0; i < RUBIKS_MOVE_COUNT; ++i) {
        char face;
        do {
            face = faces[furi_hal_random_get() % COUNT_OF(faces)];
        } while((i > 0 && face == moves[i - 1].face) || (i > 1 && face == moves[i - 2].face));

        moves[i] = (RubiksMove){
            .face = face,
            .turn = turns[furi_hal_random_get() % COUNT_OF(turns)],
        };
    }
}
