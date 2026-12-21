#pragma once

#define RUBIKS_MOVE_COUNT 20

typedef struct {
    char face;
    char turn;
} RubiksMove;

void rubiks_generate_scramble(RubiksMove moves[RUBIKS_MOVE_COUNT]);
