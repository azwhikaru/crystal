#ifndef CALCULATOR_STATE_H
#define CALCULATOR_STATE_H

#include <furi.h>
#include <stdbool.h>

#define MAX_TEXT_LENGTH_INPUT 17
#define MAX_TEXT_LENGTH_RESULT 36

typedef enum {
    ModeNone,
    ModeDecToBin,
    ModeDecToHex,
    ModeDecToChar,
    ModeHexToBin,
    ModeHexToDec,
    ModeBinToDec,
    ModeBinToHex,
    ModeCount,
} CalculatorMode;

typedef struct {
    short x;
    short y;
} selectedPosition;

typedef struct {
    FuriMutex* mutex;
    selectedPosition position;
    char text[MAX_TEXT_LENGTH_INPUT];
    char originalInput[MAX_TEXT_LENGTH_INPUT];
    char decToBinResult[65];
    char decToHexResult[MAX_TEXT_LENGTH_RESULT];
    char decToCharResult[MAX_TEXT_LENGTH_RESULT];
    char hexToBinResult[65];
    char hexToDecResult[MAX_TEXT_LENGTH_RESULT];
    char binToDecResult[MAX_TEXT_LENGTH_RESULT];
    char binToHexResult[MAX_TEXT_LENGTH_RESULT];
    short textLength;
    bool invalid[ModeCount];
    bool show_credit;
    bool newInputStarted;
    CalculatorMode mode;
} Calculator;

void toggle_mode(Calculator* calculator_state);

#endif // CALCULATOR_STATE_H
