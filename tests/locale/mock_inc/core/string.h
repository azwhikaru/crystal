#pragma once
#include <stddef.h>
typedef struct FuriString FuriString;
FuriString* furi_string_alloc(void);
FuriString* furi_string_alloc_printf(const char* fmt, ...);
void furi_string_free(FuriString* s);
void furi_string_reset(FuriString* s);
void furi_string_push_back(FuriString* s, char c);
void furi_string_cat_str(FuriString* s, const char* cstr);
const char* furi_string_get_cstr(const FuriString* s);
void furi_string_set_str(FuriString* s, const char* cstr);
void furi_string_set(FuriString* dst, const FuriString* src);
void furi_string_printf(FuriString* s, const char* fmt, ...);
void furi_string_cat_printf(FuriString* s, const char* fmt, ...);
