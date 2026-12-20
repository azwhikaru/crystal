#pragma once

#include <fatfs.h>
#include <toolbox/utf8.h>

#include <furi.h>

/** Translate a public UTF-8 path to FatFs' UTF-16 representation.
 * The returned allocation belongs to the caller. Malformed UTF-8 is rejected.
 */
static inline WCHAR* fatfs_utf8_wide_path(const char* path) {
    WCHAR* result = malloc((strlen(path) + 1) * sizeof(WCHAR));
    size_t length = 0;
    while(*path) {
        uint32_t codepoint = utf8_next(&path);
        if(codepoint == UTF8_INVALID_CODEPOINT) {
            free(result);
            return NULL;
        }
        if(codepoint > 0xFFFF) {
            codepoint -= 0x10000;
            result[length++] = 0xD800 | (codepoint >> 10);
            result[length++] = 0xDC00 | (codepoint & 0x3FF);
        } else {
            result[length++] = codepoint;
        }
    }
    result[length] = 0;
    return result;
}

/** Encode a FatFs UTF-16 name. Always terminates the result when capacity
 * is nonzero; never writes a partial UTF-8 character to a short buffer.
 */
static inline void fatfs_utf8_name(const WCHAR* input, char* output, size_t capacity) {
    if(!capacity) return;
    size_t used = 0;
    while(*input) {
        uint32_t codepoint = *input++;
        if(codepoint >= 0xD800 && codepoint <= 0xDBFF && *input >= 0xDC00 && *input <= 0xDFFF) {
            codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (*input++ - 0xDC00);
        }
        char encoded[4];
        size_t count = utf8_encode(codepoint, encoded);
        if(count >= capacity - used) break;
        memcpy(output + used, encoded, count);
        used += count;
    }
    output[used] = 0;
}

static inline FRESULT fatfs_utf8_open(FIL* file, const char* path, BYTE mode) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_open(file, wide, mode);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_opendir(DIR* directory, const char* path) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_opendir(directory, wide);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_stat(const char* path, FILINFO* info) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_stat(wide, info);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_unlink(const char* path) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_unlink(wide);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_mkdir(const char* path) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_mkdir(wide);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_rename(const char* old_path, const char* new_path) {
    WCHAR* old_wide = fatfs_utf8_wide_path(old_path);
    WCHAR* new_wide = fatfs_utf8_wide_path(new_path);
    FRESULT result = old_wide && new_wide ? f_rename(old_wide, new_wide) : FR_INVALID_NAME;
    free(old_wide);
    free(new_wide);
    return result;
}

static inline FRESULT fatfs_utf8_mount(FATFS* fs, const char* path, BYTE opt) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_mount(fs, wide, opt);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_getfree(const char* path, DWORD* clusters, FATFS** fs) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_getfree(wide, clusters, fs);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_mkfs(const char* path, BYTE opt, DWORD au, void* work, UINT size) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_mkfs(wide, opt, au, work, size);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_setlabel(const char* label) {
    WCHAR* wide = fatfs_utf8_wide_path(label);
    if(!wide) return FR_INVALID_NAME;
    FRESULT result = f_setlabel(wide);
    free(wide);
    return result;
}

static inline FRESULT fatfs_utf8_getlabel(
    const char* path, char* label, size_t capacity, DWORD* serial) {
    WCHAR* wide = fatfs_utf8_wide_path(path);
    if(!wide) return FR_INVALID_NAME;
    WCHAR name[12] = {0};
    FRESULT result = f_getlabel(wide, label ? name : NULL, serial);
    if(result == FR_OK && label) fatfs_utf8_name(name, label, capacity);
    free(wide);
    return result;
}
