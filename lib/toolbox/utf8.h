#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UTF8_INVALID_CODEPOINT     UINT32_MAX
#define UTF8_REPLACEMENT_CHARACTER 0xFFFDu

/** Decode one Unicode scalar from a NUL-terminated UTF-8 string.
 * Returns 0 at the terminator, without advancing. Invalid or incomplete
 * sequences consume one byte and return UTF8_INVALID_CODEPOINT.
 */
uint32_t utf8_next(const char** cursor);

/** Find the preceding UTF-8 character boundary within [start, end). */
const char* utf8_previous(const char* start, const char* end);

/** Encode a Unicode scalar, returning the number of bytes (no NUL).
 * Invalid scalars are encoded as U+FFFD.
 */
size_t utf8_encode(uint32_t codepoint, char output[4]);

#ifdef __cplusplus
}
#endif
