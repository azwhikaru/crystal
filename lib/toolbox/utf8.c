#include "utf8.h"

#include <stdbool.h>

static bool utf8_is_continuation(uint8_t byte) {
    return (byte & 0xC0) == 0x80;
}

uint32_t utf8_next(const char** cursor) {
    if(!cursor || !*cursor) return 0;
    const uint8_t* start = (const uint8_t*)*cursor;
    uint8_t first = *start;
    if(first == 0) return 0;

    // Always make progress on malformed input.
    (*cursor)++;
    if(first < 0x80) return first;

    uint32_t codepoint;
    uint32_t minimum;
    size_t remaining;
    if(first >= 0xC2 && first <= 0xDF) {
        codepoint = first & 0x1F;
        minimum = 0x80;
        remaining = 1;
    } else if(first >= 0xE0 && first <= 0xEF) {
        codepoint = first & 0x0F;
        minimum = 0x800;
        remaining = 2;
    } else if(first >= 0xF0 && first <= 0xF4) {
        codepoint = first & 0x07;
        minimum = 0x10000;
        remaining = 3;
    } else {
        return UTF8_INVALID_CODEPOINT;
    }

    for(size_t i = 1; i <= remaining; i++) {
        if(!utf8_is_continuation(start[i])) return UTF8_INVALID_CODEPOINT;
        codepoint = (codepoint << 6) | (start[i] & 0x3F);
    }
    if(codepoint < minimum || codepoint > 0x10FFFF ||
       (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        return UTF8_INVALID_CODEPOINT;
    }

    *cursor += remaining;
    return codepoint;
}

const char* utf8_previous(const char* start, const char* end) {
    if(!start || !end || end <= start) return start;

    const char* candidate = end - 1;
    while(candidate > start && end - candidate < 4 && utf8_is_continuation((uint8_t)*candidate)) {
        candidate--;
    }

    // Do not examine bytes past end if it is not the string terminator.
    size_t available = end - candidate;
    uint8_t first = (uint8_t)*candidate;
    if((first >= 0xF0 && available < 4) || (first >= 0xE0 && first < 0xF0 && available < 3) ||
       (first >= 0xC0 && first < 0xE0 && available < 2))
        return end - 1;

    const char* next = candidate;
    uint32_t codepoint = utf8_next(&next);
    return codepoint != UTF8_INVALID_CODEPOINT && next == end ? candidate : end - 1;
}

size_t utf8_encode(uint32_t codepoint, char output[4]) {
    if(codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        codepoint = UTF8_REPLACEMENT_CHARACTER;
    }
    if(codepoint < 0x80) {
        output[0] = codepoint;
        return 1;
    }
    if(codepoint < 0x800) {
        output[0] = 0xC0 | (codepoint >> 6);
        output[1] = 0x80 | (codepoint & 0x3F);
        return 2;
    }
    if(codepoint < 0x10000) {
        output[0] = 0xE0 | (codepoint >> 12);
        output[1] = 0x80 | ((codepoint >> 6) & 0x3F);
        output[2] = 0x80 | (codepoint & 0x3F);
        return 3;
    }
    output[0] = 0xF0 | (codepoint >> 18);
    output[1] = 0x80 | ((codepoint >> 12) & 0x3F);
    output[2] = 0x80 | ((codepoint >> 6) & 0x3F);
    output[3] = 0x80 | (codepoint & 0x3F);
    return 4;
}
