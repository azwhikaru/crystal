#include "application_assets.h"
#include <toolbox/path.h>
#include <storage/storage_i.h>
#include <locale/locale_pack_i.h>

// #define ELF_ASSETS_DEBUG_LOG 1

#ifndef ELF_ASSETS_DEBUG_LOG
#undef FURI_LOG_D
#define FURI_LOG_D(...)
#undef FURI_LOG_E
#define FURI_LOG_E(...)
#endif

#define FLIPPER_APPLICATION_ASSETS_MAGIC              0x4F4C5A44
#define FLIPPER_APPLICATION_ASSETS_VERSION            1
#define FLIPPER_APPLICATION_ASSETS_SIGNATURE_FILENAME ".assets.signature"

#define BUFFER_SIZE               512
#define ASSETS_SIGNATURE_MAX_SIZE 64u

#define TAG "FapAssets"

typedef struct FURI_PACKED {
    uint32_t magic;
    uint32_t version;
    uint32_t dirs_count;
    uint32_t files_count;
} FlipperApplicationAssetsHeader;

typedef enum {
    AssetsSignatureResultEqual,
    AssetsSignatureResultNotEqual,
    AssetsSignatureResultError,
} AssetsSignatureResult;

static FuriString* flipper_application_assets_alloc_app_full_path(FuriString* app_name) {
    furi_assert(app_name);
    FuriString* full_path = furi_string_alloc_set(APPS_ASSETS_PATH "/");
    furi_string_cat(full_path, app_name);
    return full_path;
}

static FuriString* flipper_application_assets_alloc_signature_file_path(FuriString* app_name) {
    furi_assert(app_name);
    FuriString* signature_file_path = flipper_application_assets_alloc_app_full_path(app_name);
    furi_string_cat(signature_file_path, "/" FLIPPER_APPLICATION_ASSETS_SIGNATURE_FILENAME);

    return signature_file_path;
}

static uint8_t* flipper_application_assets_alloc_and_load_data(File* file, size_t* size) {
    furi_assert(file);

    uint8_t* data = NULL;
    uint32_t length = 0;

    // read data length
    if(storage_file_read(file, &length, sizeof(length)) != sizeof(length)) {
        return NULL;
    }

    uint64_t position = storage_file_tell(file);
    uint64_t file_size = storage_file_size(file);
    if(!length || position > file_size || length > file_size - position) return NULL;
    data = malloc(length);

    // read data
    if(storage_file_read(file, (void*)data, length) != length) {
        free((void*)data);
        return NULL;
    }

    if(size != NULL) {
        *size = length;
    }

    return data;
}

static bool flipper_application_assets_process_files(
    Storage* storage,
    File* file,
    FuriString* app_name,
    uint32_t files_count) {
    furi_assert(storage);
    furi_assert(file);
    furi_assert(app_name);

    UNUSED(storage);

    bool success = false;
    uint32_t length = 0;
    char* path = NULL;
    FuriString* file_path = furi_string_alloc();
    File* destination = storage_file_alloc(storage);

    FuriString* full_path = flipper_application_assets_alloc_app_full_path(app_name);

    for(uint32_t i = 0; i < files_count; i++) {
        path = (char*)flipper_application_assets_alloc_and_load_data(file, NULL);

        if(path == NULL) {
            break;
        }

        // read file size
        if(storage_file_read(file, &length, sizeof(length)) != sizeof(length)) {
            break;
        }

        furi_string_set(file_path, full_path);
        furi_string_cat(file_path, "/");
        furi_string_cat(file_path, path);

        if(!storage_file_open(
               destination, furi_string_get_cstr(file_path), FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
            FURI_LOG_E(TAG, "Can't create file: %s", furi_string_get_cstr(file_path));
            break;
        }

        // copy data to file
        if(!storage_file_copy_to_file(file, destination, length)) {
            FURI_LOG_E(TAG, "Can't copy data to file: %s", furi_string_get_cstr(file_path));
            break;
        }

        storage_file_close(destination);

        free(path);
        path = NULL;

        if(i == files_count - 1) {
            success = true;
        }
    }

    if(path != NULL) {
        free(path);
    }

    storage_file_free(destination);
    furi_string_free(file_path);

    return success;
}

static bool flipper_application_assets_process_dirs(
    Storage* storage,
    File* file,
    FuriString* app_name,
    uint32_t dirs_count) {
    furi_assert(storage);
    furi_assert(file);
    furi_assert(app_name);

    bool success = false;
    FuriString* full_path = flipper_application_assets_alloc_app_full_path(app_name);

    do {
        FuriString* dir_path = furi_string_alloc();
        char* path = NULL;

        for(uint32_t i = 0; i < dirs_count; i++) {
            path = (char*)flipper_application_assets_alloc_and_load_data(file, NULL);

            if(path == NULL) {
                break;
            }

            furi_string_set(dir_path, full_path);
            furi_string_cat(dir_path, "/");
            furi_string_cat(dir_path, path);

            if(!storage_simply_mkdir(storage, furi_string_get_cstr(dir_path))) {
                FURI_LOG_E(TAG, "Can't create directory: %s", furi_string_get_cstr(dir_path));
                break;
            }

            free(path);
            path = NULL;

            if(i == dirs_count - 1) {
                success = true;
            }
        }

        if(path != NULL) {
            free(path);
        }

        furi_string_free(dir_path);
    } while(false);

    furi_string_free(full_path);

    return success;
}

static AssetsSignatureResult flipper_application_assets_process_signature(
    Storage* storage,
    File* file,
    FuriString* app_name,
    uint8_t** signature_data,
    size_t* signature_data_size) {
    furi_assert(storage);
    furi_assert(file);
    furi_assert(app_name);
    furi_assert(signature_data);
    furi_assert(signature_data_size);

    AssetsSignatureResult result = AssetsSignatureResultError;
    File* signature_file = storage_file_alloc(storage);
    FuriString* signature_file_path =
        flipper_application_assets_alloc_signature_file_path(app_name);

    do {
        uint32_t length;
        if(storage_file_read(file, &length, sizeof(length)) != sizeof(length) || !length ||
           length > ASSETS_SIGNATURE_MAX_SIZE)
            break;
        *signature_data_size = length;
        *signature_data = malloc(length);
        if(storage_file_read(file, *signature_data, length) != length) {
            free(*signature_data);
            *signature_data = NULL;
            break;
        }

        result = AssetsSignatureResultNotEqual;
        if(!storage_file_open(
               signature_file,
               furi_string_get_cstr(signature_file_path),
               FSAM_READ,
               FSOM_OPEN_EXISTING))
            break;

        // A truncated or oversized installed signature must never be
        // compared beyond the packaged signature's allocation.
        if(storage_file_size(signature_file) != length) break;
        uint8_t signature_file_data[ASSETS_SIGNATURE_MAX_SIZE];
        if(storage_file_read(signature_file, signature_file_data, length) != length) break;
        if(memcmp(*signature_data, signature_file_data, length) == 0)
            result = AssetsSignatureResultEqual;
    } while(0);

    storage_file_free(signature_file);
    furi_string_free(signature_file_path);

    return result;
}

typedef enum {
    AssetsLocaleFilesValid,
    AssetsLocaleFilesNeedRefresh,
    AssetsLocaleFilesInvalid,
} AssetsLocaleFilesResult;

static bool assets_read_bounded(File* file, uint32_t end, void* data, uint32_t length) {
    const uint64_t position = storage_file_tell(file);
    return position <= end && length <= end - position &&
           storage_file_read(file, data, length) == length;
}

static bool assets_skip_bounded(File* file, uint32_t end, uint32_t length) {
    const uint64_t position = storage_file_tell(file);
    return position <= end && length <= end - position &&
           storage_file_seek(file, (uint32_t)(position + length), true);
}

static bool assets_read_name(File* file, uint32_t end, char* name, size_t capacity) {
    uint32_t length;
    if(!assets_read_bounded(file, end, &length, sizeof(length)) || !length) return false;
    if(length > capacity) {
        name[0] = '\0';
        return assets_skip_bounded(file, end, length);
    }
    return assets_read_bounded(file, end, name, length) && name[length - 1] == '\0' &&
           strlen(name) == length - 1;
}

/** Packaged locale files are a recoverable cache, just like other FAP assets.
 * An equal asset signature alone does not prove that those files are present.
 * Inspect the pack headers and sizes without loading their indexes or text.
 */
static AssetsLocaleFilesResult flipper_application_assets_check_locales(
    Storage* storage,
    File* file,
    const FuriString* full_path,
    const FlipperApplicationAssetsHeader* header,
    uint32_t end) {
    uint32_t start = storage_file_tell(file);
    AssetsLocaleFilesResult result = AssetsLocaleFilesValid;
    bool has_locales = false;
    char name[LOCALE_TAG_SIZE + 16];
    for(uint32_t i = 0; i < header->dirs_count; i++) {
        if(!assets_read_name(file, end, name, sizeof(name))) {
            result = AssetsLocaleFilesInvalid;
            break;
        }
        if(strcmp(name, "locales") == 0) has_locales = true;
    }

    if(has_locales && result == AssetsLocaleFilesValid) {
        File* installed = storage_file_alloc(storage);
        FuriString* path = furi_string_alloc();
        for(uint32_t i = 0; i < header->files_count; i++) {
            uint32_t length;
            if(!assets_read_name(file, end, name, sizeof(name)) ||
               !assets_read_bounded(file, end, &length, sizeof(length))) {
                result = AssetsLocaleFilesInvalid;
                break;
            }
            uint32_t remaining = length;
            size_t name_length = strlen(name);
            const size_t prefix_length = sizeof("locales/") - 1;
            const size_t suffix_length = sizeof(LOCALE_PACK_SUFFIX) - 1;
            if(name_length > prefix_length + suffix_length &&
               strncmp(name, "locales/", prefix_length) == 0 &&
               strcmp(name + name_length - suffix_length, LOCALE_PACK_SUFFIX) == 0 &&
               !strchr(name + prefix_length, '/')) {
                LocalePackHeader expected;
                LocalePackHeader actual;
                if(length < sizeof(expected) ||
                   !assets_read_bounded(file, end, &expected, sizeof(expected))) {
                    result = AssetsLocaleFilesInvalid;
                    break;
                }
                remaining -= sizeof(expected);
                furi_string_printf(path, "%s/%s", furi_string_get_cstr(full_path), name);
                bool valid =
                    storage_file_open(
                        installed, furi_string_get_cstr(path), FSAM_READ, FSOM_OPEN_EXISTING) &&
                    storage_file_size(installed) == length &&
                    storage_file_read(installed, &actual, sizeof(actual)) == sizeof(actual) &&
                    memcmp(&expected, &actual, sizeof(expected)) == 0;
                // Check the English fallback completely. Other translations
                // have per-entry checksums and may fall back to this pack.
                if(valid && strcmp(name, "locales/" LOCALE_DEFAULT_TAG LOCALE_PACK_SUFFIX) == 0) {
                    uint8_t* buffers = malloc(2 * BUFFER_SIZE);
                    while(remaining) {
                        uint32_t count = MIN(remaining, (uint32_t)BUFFER_SIZE);
                        if(!assets_read_bounded(file, end, buffers, count)) {
                            result = AssetsLocaleFilesInvalid;
                            valid = false;
                            break;
                        }
                        remaining -= count;
                        if(storage_file_read(installed, buffers + BUFFER_SIZE, count) != count ||
                           memcmp(buffers, buffers + BUFFER_SIZE, count) != 0) {
                            valid = false;
                            break;
                        }
                    }
                    free(buffers);
                }
                storage_file_close(installed);
                if(result == AssetsLocaleFilesInvalid) break;
                if(!valid) result = AssetsLocaleFilesNeedRefresh;
            }
            if(!assets_skip_bounded(file, end, remaining)) {
                result = AssetsLocaleFilesInvalid;
                break;
            }
        }
        furi_string_free(path);
        storage_file_free(installed);
    }
    if(!storage_file_seek(file, start, true)) result = AssetsLocaleFilesInvalid;
    return result;
}

bool flipper_application_assets_load(File* file, const char* elf_path, size_t offset, size_t size) {
    furi_assert(file);
    if(size > UINT32_MAX - offset || offset + size > storage_file_size(file) ||
       size < sizeof(FlipperApplicationAssetsHeader))
        return false;
    furi_assert(elf_path);
    FlipperApplicationAssetsHeader header;
    bool result = false;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    uint8_t* signature_data = NULL;
    size_t signature_data_size = 0;
    FuriString* app_name = furi_string_alloc();
    path_extract_filename_no_ext(elf_path, app_name);

    FURI_LOG_D(TAG, "Loading assets for %s", furi_string_get_cstr(app_name));

    FuriString* full_path = flipper_application_assets_alloc_app_full_path(app_name);

    do {
        if(!storage_file_seek(file, offset, true)) {
            break;
        }

        // read header
        if(storage_file_read(file, &header, sizeof(header)) != sizeof(header)) {
            break;
        }

        if(header.magic != FLIPPER_APPLICATION_ASSETS_MAGIC) {
            break;
        }

        if(header.version != FLIPPER_APPLICATION_ASSETS_VERSION) {
            break;
        }

        // process signature
        AssetsSignatureResult signature_result = flipper_application_assets_process_signature(
            storage, file, app_name, &signature_data, &signature_data_size);

        if(signature_result == AssetsSignatureResultError) {
            FURI_LOG_E(TAG, "Assets signature error");
            break;
        }
        if(signature_result == AssetsSignatureResultEqual) {
            AssetsLocaleFilesResult locale_result = flipper_application_assets_check_locales(
                storage, file, full_path, &header, offset + size);
            if(locale_result == AssetsLocaleFilesInvalid) break;
            if(locale_result == AssetsLocaleFilesValid) {
                FURI_LOG_D(TAG, "Assets signature equal, skip loading");
                result = true;
                break;
            }
            FURI_LOG_W(TAG, "Restoring missing or damaged locale assets");
        }

        // Asset paths belong to the installed package. A changed signature
        // or missing packaged locale file requires a fresh extraction.
        storage_simply_remove_recursive(storage, furi_string_get_cstr(full_path));

        if(!storage_simply_mkdir(storage, APPS_ASSETS_PATH)) {
            break;
        }

        if(!storage_simply_mkdir(storage, furi_string_get_cstr(full_path))) {
            break;
        }

        // process directories
        if(header.dirs_count &&
           !flipper_application_assets_process_dirs(storage, file, app_name, header.dirs_count)) {
            break;
        }

        // process files
        if(header.files_count && !flipper_application_assets_process_files(
                                     storage, file, app_name, header.files_count)) {
            break;
        }

        // write signature
        FuriString* signature_file_path =
            flipper_application_assets_alloc_signature_file_path(app_name);
        File* signature_file = storage_file_alloc(storage);

        if(storage_file_open(
               signature_file,
               furi_string_get_cstr(signature_file_path),
               FSAM_WRITE,
               FSOM_CREATE_ALWAYS)) {
            storage_file_write(signature_file, signature_data, signature_data_size);
        }

        storage_file_free(signature_file);
        furi_string_free(signature_file_path);

        result = true;
    } while(false);

    if(signature_data != NULL) {
        free(signature_data);
    }

    furi_record_close(RECORD_STORAGE);
    furi_string_free(full_path);
    furi_string_free(app_name);

    FURI_LOG_D(TAG, "Assets loading %s", result ? "success" : "failed");

    return result;
}
