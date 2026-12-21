#include "calculation_logic.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "calculator.h"

// global constant lookup table
static const char* HEX_TO_BINARY_TABLE[16] = {
    "0000",
    "0001",
    "0010",
    "0011",
    "0100",
    "0101",
    "0110",
    "0111",
    "1000",
    "1001",
    "1010",
    "1011",
    "1100",
    "1101",
    "1110",
    "1111"};

bool decToBin(const char* decString, char* decToBinResult, size_t resultSize) {
    if(decString == NULL || decToBinResult == NULL || resultSize < 2) {
        return false; // INVALID pointers or insufficient result size
    }

    char* end;
    unsigned long long num = strtoull(decString, &end, 10);

    if(*end != '\0' || *decString == '\0') {
        return false; // INVALID decimal
    }

    // Calculate the number of bits
    size_t bitsNeeded = 0;
    unsigned long long tempNum = num;
    while(tempNum > 0) {
        bitsNeeded++;
        tempNum >>= 1;
    }

    // If the number is zero
    if(num == 0) {
        if(resultSize < 2) {
            return false; // buffer
        }
        strcpy(decToBinResult, "0");
        return true;
    }

    // check buffer
    if(bitsNeeded >= resultSize) {
        return false;
    }

    decToBinResult[bitsNeeded] = '\0'; // Null-terminate the result

    // fill the binary string from the end
    for(int i = bitsNeeded - 1; i >= 0; i--) {
        decToBinResult[i] = (num & 1) + '0'; // the least significant bit
        num >>= 1;
    }

    return true;
}

bool decToHex(const char* decString, char* decToHexResult, size_t resultSize) {
    if(decString == NULL || decToHexResult == NULL || resultSize == 0) {
        return false;
    }

    char* end;
    unsigned long long num = strtoull(decString, &end, 10);

    if(*end != '\0' || *decString == '\0') {
        return false;
    }

    // buffer size
    size_t requiredSize = 1;
    unsigned long long tempNum = num;

    while(tempNum >= 16) {
        requiredSize++;
        tempNum /= 16;
    }

    if(requiredSize + 1 > resultSize) {
        return false;
    }

    decToHexResult[requiredSize] = '\0';

    // convert to hexadecimal in reverse order
    do {
        int remainder = num % 16;
        decToHexResult[--requiredSize] = (remainder < 10) ? ('0' + remainder) :
                                                            ('A' + (remainder - 10));
        num /= 16;
    } while(num > 0);

    return true;
}

bool decToChar(const char* decString, char* decToCharResult) {
    if(decString == NULL || decToCharResult == NULL || *decString == '\0') {
        return false;
    }

    char* end;
    unsigned long long num = strtoull(decString, &end, 10);

    if(*end != '\0' || num > 255) {
        return false;
    }

    *decToCharResult = (char)num;
    return true;
}

bool hexDigitToBinary(char hexDigit, char* binary) {
    const char* hexToBinary = NULL;

    if(hexDigit >= '0' && hexDigit <= '9') {
        hexToBinary = HEX_TO_BINARY_TABLE[hexDigit - '0'];
    } else if(hexDigit >= 'A' && hexDigit <= 'F') {
        hexToBinary = HEX_TO_BINARY_TABLE[10 + hexDigit - 'A'];
    } else if(hexDigit >= 'a' && hexDigit <= 'f') {
        hexToBinary = HEX_TO_BINARY_TABLE[10 + hexDigit - 'a'];
    }

    if(hexToBinary) {
        memcpy(binary, hexToBinary, 5);
        return true;
    } else {
        return false;
    }
}

bool hexToBin(const char* hexString, char* hexToBinResult, size_t resultSize) {
    if(hexString == NULL || !*hexString || hexToBinResult == NULL || resultSize == 0) {
        return false;
    }

    size_t requiredSize = strlen(hexString) * 4 + 1;
    if(requiredSize > resultSize) {
        return false;
    }

    while(*hexString) {
        const char* hexToBinary;
        if(*hexString >= '0' && *hexString <= '9') {
            hexToBinary = HEX_TO_BINARY_TABLE[*hexString - '0'];
        } else if(*hexString >= 'A' && *hexString <= 'F') {
            hexToBinary = HEX_TO_BINARY_TABLE[10 + *hexString - 'A'];
        } else if(*hexString >= 'a' && *hexString <= 'f') {
            hexToBinary = HEX_TO_BINARY_TABLE[10 + *hexString - 'a'];
        } else {
            return false;
        }

        if(resultSize < 4) {
            return false;
        }
        memcpy(hexToBinResult, hexToBinary, 4);
        hexToBinResult += 4;
        hexString++;
        resultSize -= 4;
    }

    *hexToBinResult = '\0';
    return true;
}

bool hexToDec(const char* hexString, unsigned long long* hexToDecResult) {
    if(hexString == NULL || !*hexString || hexToDecResult == NULL) {
        return false;
    }

    *hexToDecResult = 0;
    while(*hexString) {
        char digit = *hexString;
        unsigned int value;

        if(digit >= '0' && digit <= '9') {
            value = digit - '0';
        } else if(digit >= 'A' && digit <= 'F') {
            value = digit - 'A' + 10;
        } else if(digit >= 'a' && digit <= 'f') {
            value = digit - 'a' + 10;
        } else {
            return false;
        }

        if(*hexToDecResult > ULLONG_MAX / 16) {
            return false; // check overflow
        }

        *hexToDecResult = *hexToDecResult * 16 + value;
        hexString++;
    }

    return true;
}

bool binToDec(const char* binaryString, unsigned long long* binToDecResult) {
    if(binaryString == NULL || !*binaryString || binToDecResult == NULL) {
        return false;
    }

    *binToDecResult = 0;
    for(const char* p = binaryString; *p; ++p) {
        if(*p != '0' && *p != '1') {
            return false;
        }
        if(*binToDecResult > ULLONG_MAX / 2) {
            return false; // check overflow
        }
        *binToDecResult = (*binToDecResult << 1) | (*p - '0');
    }

    return true;
}

char binaryToHexDigit(const char* bin) {
    int value = 0;
    for(int i = 0; i < 4; ++i) {
        value = (value << 1) | (bin[i] - '0');
    }

    return (value < 10) ? ('0' + value) : ('A' + (value - 10));
}

bool binToHex(const char* binaryString, char* binToHexResult, size_t resultSize) {
    if(binaryString == NULL || !*binaryString || binToHexResult == NULL || resultSize == 0) {
        return false;
    }

    size_t binLength = strlen(binaryString);

    for(size_t i = 0; i < binLength; ++i) {
        if(binaryString[i] != '0' && binaryString[i] != '1') {
            return false;
        }
    }

    // padding zeros - len multiple of 4
    size_t paddingZeros = (4 - (binLength % 4)) % 4;
    size_t totalChunks = (binLength + paddingZeros) / 4;

    if(totalChunks > resultSize - 1) {
        return false;
    }

    size_t hexIndex = 0;
    char tempBin[5] = "0000";
    size_t tempIndex = 0;

    for(size_t i = 0; i < binLength + paddingZeros; ++i) {
        if(i < paddingZeros) {
            tempBin[tempIndex++] = '0';
        } else {
            tempBin[tempIndex++] = binaryString[i - paddingZeros];
        }

        if(tempIndex == 4) {
            binToHexResult[hexIndex++] = binaryToHexDigit(tempBin);
            tempIndex = 0;
        }
    }

    binToHexResult[hexIndex] = '\0';
    return true;
}

void calculate(Calculator* app) {
    unsigned long long number;
    char byte;
    bool valid;

    switch(app->mode) {
    case ModeDecToBin:
        valid = decToBin(app->text, app->decToBinResult, sizeof(app->decToBinResult));
        break;
    case ModeDecToHex:
        valid = decToHex(app->text, app->decToHexResult, sizeof(app->decToHexResult));
        break;
    case ModeDecToChar:
        valid = decToChar(app->text, &byte);
        if(valid) {
            if(byte >= ' ' && byte <= '~') {
                app->decToCharResult[0] = byte;
                app->decToCharResult[1] = '\0';
            } else {
                snprintf(
                    app->decToCharResult, sizeof(app->decToCharResult),
                    "0x%02X", (unsigned)(uint8_t)byte);
            }
        }
        break;
    case ModeHexToBin:
        valid = hexToBin(app->text, app->hexToBinResult, sizeof(app->hexToBinResult));
        break;
    case ModeHexToDec:
        valid = hexToDec(app->text, &number);
        if(valid) snprintf(app->hexToDecResult, sizeof(app->hexToDecResult), "%llu", number);
        break;
    case ModeBinToDec:
        valid = binToDec(app->text, &number);
        if(valid) snprintf(app->binToDecResult, sizeof(app->binToDecResult), "%llu", number);
        break;
    case ModeBinToHex:
        valid = binToHex(app->text, app->binToHexResult, sizeof(app->binToHexResult));
        break;
    default:
        return;
    }

    app->invalid[app->mode] = !valid;
}
