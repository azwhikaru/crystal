#include "utilities.h"
#include "calculator.h"

char getKeyAtPosition(short x, short y) {
    const char keys[6][5] = {
        {'M', ' ', ' ', ' ', ' '}, // Row 1 (MODE key)
        {'7', '8', '9', 'A', 'B'}, // Row 2
        {'4', '5', '6', 'C', 'D'}, // Row 3
        {'1', '2', '3', 'E', 'F'}, // Row 4
        {'<', '0', '=', 'R', ' '} // Row 5
    };

    return (y < 6 && x < 5) ? keys[y][x] : ' ';
}
