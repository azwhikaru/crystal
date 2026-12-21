#include "flipper_application.h"
#include "elf/elf_file.h"
#include <notification/notification_messages.h>
#include "application_assets.h"
#include <loader/firmware_api/firmware_api.h>
#include <storage/storage_processing.h>
#ifndef FURI_RAM_EXEC
#include <locale/locale_resource_i.h>
#include <toolbox/utf8.h>
#endif

#include <m-list.h>

#define TAG "Fap"

struct FlipperApplication {
    ELFDebugInfo state;
    FlipperApplicationManifest manifest;
    ELFFile* elf;
    FuriThread* thread;
    void* ep_thread_args;

    bool preloaded_manifest;
#ifndef FURI_RAM_EXEC
    LocaleAppBinding* locale_binding;
#endif
};

/********************** Debugger access to loader state **********************/

LIST_DEF(FlipperApplicationList, const FlipperApplication*, M_POD_OPLIST); // NOLINT

FlipperApplicationList_t flipper_application_loaded_app_list = {0};
static bool flipper_application_loaded_app_list_initialized = false;

static void flipper_application_list_add_app(const FlipperApplication* app) {
    furi_check(app);

    if(!flipper_application_loaded_app_list_initialized) {
        FlipperApplicationList_init(flipper_application_loaded_app_list);
        flipper_application_loaded_app_list_initialized = true;
    }
    FlipperApplicationList_push_back(flipper_application_loaded_app_list, app);
}

static void flipper_application_list_remove_app(const FlipperApplication* app) {
    furi_check(flipper_application_loaded_app_list_initialized);
    furi_check(app);

    FlipperApplicationList_it_t it;
    for(FlipperApplicationList_it(it, flipper_application_loaded_app_list);
        !FlipperApplicationList_end_p(it);
        FlipperApplicationList_next(it)) {
        if(*FlipperApplicationList_ref(it) == app) {
            FlipperApplicationList_remove(flipper_application_loaded_app_list, it);
            break;
        }
    }
}

/*****************************************************************************/

FlipperApplication*
    flipper_application_alloc(Storage* storage, const ElfApiInterface* api_interface) {
    furi_check(storage);
    furi_check(api_interface);

    FlipperApplication* app = malloc(sizeof(FlipperApplication));
    app->elf = elf_file_alloc(storage, api_interface);
    app->thread = NULL;
    app->ep_thread_args = NULL;
    app->preloaded_manifest = false;
#ifndef FURI_RAM_EXEC
    app->locale_binding = NULL;
#endif

    return app;
}

bool flipper_application_is_plugin(FlipperApplication* app) {
    furi_check(app);
    return app->manifest.stack_size == 0;
}

void flipper_application_free(FlipperApplication* app) {
    furi_check(app);

    if(app->thread) {
        furi_thread_join(app->thread);
        furi_thread_free(app->thread);
    }

    if(app->state.entry) {
        flipper_application_list_remove_app(app);
    }

    elf_file_clear_debug_info(&app->state);

    if(elf_file_is_init_complete(app->elf)) {
        elf_file_call_fini(app->elf);
    }

#ifndef FURI_RAM_EXEC
    locale_app_detach(app->locale_binding);
#endif
    elf_file_free(app->elf);

    if(app->ep_thread_args) {
        free(app->ep_thread_args);
        app->ep_thread_args = NULL;
    }

    free(app);
}

static FlipperApplicationPreloadStatus
    flipper_application_validate_manifest(FlipperApplication* app) {
    if(!flipper_application_manifest_is_valid(&app->manifest)) {
        return FlipperApplicationPreloadStatusInvalidManifest;
    }

    if(!flipper_application_manifest_is_target_compatible(&app->manifest)) {
        return FlipperApplicationPreloadStatusTargetMismatch;
    }

    if(!flipper_application_manifest_is_too_old(
           &app->manifest, elf_file_get_api_interface(app->elf))) {
        return FlipperApplicationPreloadStatusApiTooOld;
    }

    if(!flipper_application_manifest_is_too_new(
           &app->manifest, elf_file_get_api_interface(app->elf))) {
        return FlipperApplicationPreloadStatusApiTooNew;
    }

    return FlipperApplicationPreloadStatusSuccess;
}

static bool flipper_application_process_manifest_section(
    File* file,
    size_t offset,
    size_t size,
    void* context) {
    FlipperApplicationManifest* manifest = context;

    // Support both OFW manifest and extended manifest with flags
    if(size < sizeof(FlipperApplicationManifestOfw) ||
       size > sizeof(FlipperApplicationManifestEx)) {
        return false;
    }

    if(manifest == NULL) {
        return true;
    }

    bool result = storage_file_seek(file, offset, true) &&
                  storage_file_read(file, manifest, size) == size;

    // Default flags when loading OFW manifests that don't include flags
    if(result && size < sizeof(FlipperApplicationManifestEx)) {
        manifest->flags = FlipperApplicationFlagDefault;
    }

    return result;
}

// we can't use const char* as context because we will lose the const qualifier
typedef struct {
    const char* path;
} FlipperApplicationPreloadAssetsContext;

static bool flipper_application_process_assets_section(
    File* file,
    size_t offset,
    size_t size,
    void* context) {
    FlipperApplicationPreloadAssetsContext* preload_context = context;
    return flipper_application_assets_load(file, preload_context->path, offset, size);
}

static FlipperApplicationPreloadStatus
    flipper_application_load(FlipperApplication* app, const char* path, bool load_full) {
    if(!app->preloaded_manifest && !elf_file_open(app->elf, path)) {
        return FlipperApplicationPreloadStatusInvalidFile;
    }

    // if we are loading full file
    if(load_full) {
        // load section table
        ElfLoadSectionTableResult load_result = elf_file_load_section_table(app->elf);
        if(load_result == ElfLoadSectionTableResultError) {
            return FlipperApplicationPreloadStatusInvalidFile;
        } else if(load_result == ElfLoadSectionTableResultNoMemory) {
            return FlipperApplicationPreloadStatusNotEnoughMemory;
        }

        // load assets section
        FlipperApplicationPreloadAssetsContext preload_context = {.path = path};
        ElfProcessSectionResult assets = elf_process_section(
            app->elf, ".fapassets", flipper_application_process_assets_section, &preload_context);
        if(assets == ElfProcessSectionResultCannotProcess) {
            return FlipperApplicationPreloadStatusInvalidFile;
        }
#ifndef FURI_RAM_EXEC
        if(assets == ElfProcessSectionResultSuccess) {
            locale_app_detach(app->locale_binding);
            app->locale_binding = locale_app_attach(path);
        }
#endif
    }

    // load manifest section
    if(!app->preloaded_manifest &&
       elf_process_section(
           app->elf, ".fapmeta", flipper_application_process_manifest_section, &app->manifest) !=
           ElfProcessSectionResultSuccess) {
        return FlipperApplicationPreloadStatusInvalidFile;
    }

    // Avoid preloading manifest twice, when user calls both preload_manifest() and preload()
    if(!load_full) {
        app->preloaded_manifest = true;
    }

    return flipper_application_validate_manifest(app);
}

/* Parse headers, load manifest */
FlipperApplicationPreloadStatus
    flipper_application_preload_manifest(FlipperApplication* app, const char* path) {
    furi_check(app);
    furi_check(path);

    return flipper_application_load(app, path, false);
}

/* Parse headers, load full file */
FlipperApplicationPreloadStatus
    flipper_application_preload(FlipperApplication* app, const char* path) {
    furi_check(app);
    furi_check(path);

    return flipper_application_load(app, path, true);
}

const FlipperApplicationManifest* flipper_application_get_manifest(FlipperApplication* app) {
    furi_check(app);
    return &app->manifest;
}

FlipperApplicationLoadStatus flipper_application_map_to_memory(FlipperApplication* app) {
    furi_check(app);

    ELFFileLoadStatus status = elf_file_load_sections(app->elf);

    switch(status) {
    case ELFFileLoadStatusSuccess:
        elf_file_init_debug_info(app->elf, &app->state);
        flipper_application_list_add_app(app);
        return FlipperApplicationLoadStatusSuccess;
    case ELFFileLoadStatusMissingImports:
        return FlipperApplicationLoadStatusMissingImports;
    default:
        return FlipperApplicationLoadStatusUnspecifiedError;
    }
}

static int32_t flipper_application_thread(void* context) {
    furi_check(context);
    FlipperApplication* app = (FlipperApplication*)context;

    elf_file_call_init(app->elf);

    FlipperApplicationEntryPoint entry_point = elf_file_get_entry_point(app->elf);
    int32_t ret_code = entry_point(app->ep_thread_args);

    elf_file_call_fini(app->elf);

    // wait until all notifications from RAM are completed
    NotificationApp* notifications = furi_record_open(RECORD_NOTIFICATION);
    notification_message_block(notifications, &sequence_empty);
    furi_record_close(RECORD_NOTIFICATION);

    return ret_code;
}

FuriThread* flipper_application_alloc_thread(FlipperApplication* app, const char* args) {
    furi_check(app);
    furi_check(app->thread == NULL);
    furi_check(!flipper_application_is_plugin(app));

    if(app->ep_thread_args) {
        free(app->ep_thread_args);
    }

    if(args) {
        app->ep_thread_args = strdup(args);
    } else {
        app->ep_thread_args = NULL;
    }

    const FlipperApplicationManifest* manifest = flipper_application_get_manifest(app);
    size_t stack_size = manifest->stack_size;
#ifndef FURI_RAM_EXEC
    if(app->locale_binding && stack_size < 2048u) {
        stack_size = 2048u;
    }
#endif
    app->thread =
        furi_thread_alloc_ex(manifest->name, stack_size, flipper_application_thread, app);

    return app->thread;
}

const char* flipper_application_preload_status_to_string(FlipperApplicationPreloadStatus status) {
    switch(status) {
    case FlipperApplicationPreloadStatusSuccess:
        return "Success";
    case FlipperApplicationPreloadStatusInvalidFile:
        return "Invalid file";
    case FlipperApplicationPreloadStatusNotEnoughMemory:
        return "Not enough memory";
    case FlipperApplicationPreloadStatusInvalidManifest:
        return "Invalid file manifest";
    case FlipperApplicationPreloadStatusApiTooOld:
        return "Update Application to use with this Firmware (ApiTooOld)";
    case FlipperApplicationPreloadStatusApiTooNew:
        return "Update Firmware to use with this Application (ApiTooNew)";
    case FlipperApplicationPreloadStatusTargetMismatch:
        return "Hardware target mismatch";
    }

    return "Unknown error";
}

const char* flipper_application_load_status_to_string(FlipperApplicationLoadStatus status) {
    switch(status) {
    case FlipperApplicationLoadStatusSuccess:
        return "Success";
    case FlipperApplicationLoadStatusUnspecifiedError:
        return "Unknown error";
    case FlipperApplicationLoadStatusMissingImports:
        return "Update Application or Firmware to compatible versions (MissingImports)";
    }

    return "Unknown error";
}

const FlipperAppPluginDescriptor*
    flipper_application_plugin_get_descriptor(FlipperApplication* app) {
    furi_check(app);

    if(!flipper_application_is_plugin(app)) {
        return NULL;
    }

    if(!elf_file_is_init_complete(app->elf)) {
        elf_file_call_init(app->elf);
    }

    typedef const FlipperAppPluginDescriptor* (*get_lib_descriptor_t)(void);
    get_lib_descriptor_t lib_ep = elf_file_get_entry_point(app->elf);
    furi_check(lib_ep);

    const FlipperAppPluginDescriptor* lib_descriptor = lib_ep();

    FURI_LOG_D(
        TAG,
        "Library for %s, API v. %lu loaded",
        lib_descriptor->appid,
        lib_descriptor->ep_api_version);

    return lib_descriptor;
}

#ifndef FURI_RAM_EXEC
#define FAP_NAMES_TEXT_SIZE 96

static bool flipper_application_read_display_name(
    File* file,
    size_t offset,
    size_t size,
    void* context) {
    char magic[4];
    if(size < sizeof(magic) || size > 8192 || size > UINT32_MAX - offset ||
       (uint64_t)offset + size > storage_file_size(file) ||
       !storage_file_seek(file, offset, true) ||
       storage_file_read(file, magic, sizeof(magic)) != sizeof(magic) ||
       memcmp(magic, "FNM1", sizeof(magic)) != 0) {
        return false;
    }

    char requested[LOCALE_TAG_SIZE];
    locale_get_tag(requested);
    const size_t end = offset + size;
    size_t position = offset + sizeof(magic);
    uint8_t best_priority = 0;
    uint8_t best_length = 0;
    size_t best_offset = 0;
    while(position < end) {
        uint8_t lengths[2];
        char tag[LOCALE_TAG_SIZE];
        if(end - position < sizeof(lengths) || !storage_file_seek(file, position, true) ||
           storage_file_read(file, lengths, sizeof(lengths)) != sizeof(lengths)) {
            return false;
        }
        position += sizeof(lengths);
        const uint8_t tag_length = lengths[0];
        const uint8_t name_length = lengths[1];
        if(tag_length < 3 || tag_length > sizeof(tag) || name_length < 2 ||
           name_length > FAP_NAMES_TEXT_SIZE || (size_t)tag_length + name_length > end - position ||
           storage_file_read(file, tag, tag_length) != tag_length ||
           strnlen(tag, tag_length) != (size_t)tag_length - 1) {
            return false;
        }

        const uint8_t priority = locale_app_tag_priority(requested, tag);
        if(priority > best_priority) {
            best_priority = priority;
            best_offset = position + tag_length;
            best_length = name_length;
        }
        position += tag_length + name_length;
    }

    char name[FAP_NAMES_TEXT_SIZE];
    if(!best_length || !storage_file_seek(file, best_offset, true) ||
       storage_file_read(file, name, best_length) != best_length ||
       strnlen(name, best_length) != (size_t)best_length - 1) {
        return false;
    }
    for(const char* cursor = name; *cursor;) {
        const uint32_t codepoint = utf8_next(&cursor);
        if(codepoint == UTF8_INVALID_CODEPOINT || codepoint < ' ' || codepoint == 127) {
            return false;
        }
    }
    furi_string_set_str(context, name);
    return true;
}
#endif

static bool flipper_application_load_browser_info(
    FuriString* path,
    Storage* storage,
    uint8_t** icon_ptr,
    FuriString* item_name,
    bool localize) {
    furi_check(path);
    furi_check(storage);
    furi_check(icon_ptr);
    furi_check(item_name);

    bool load_success = true;

    StorageData* storage_data;
    if(storage_get_data(storage, path, &storage_data) == FSE_OK &&
       storage_path_already_open(path, storage_data)) {
        load_success = false;
    }

    if(load_success) {
        load_success = false;

        FlipperApplication* app = flipper_application_alloc(storage, firmware_api_interface);

        FlipperApplicationPreloadStatus preload_res =
            flipper_application_preload_manifest(app, furi_string_get_cstr(path));

        if(preload_res == FlipperApplicationPreloadStatusSuccess ||
           preload_res == FlipperApplicationPreloadStatusApiTooOld ||
           preload_res == FlipperApplicationPreloadStatusApiTooNew) {
            const FlipperApplicationManifest* manifest = flipper_application_get_manifest(app);
            if(manifest->has_icon) {
                memcpy(*icon_ptr, manifest->icon, FAP_MANIFEST_MAX_ICON_SIZE);
            }
            char fallback[sizeof(manifest->name) + 1];
            memcpy(fallback, manifest->name, sizeof(manifest->name));
            fallback[sizeof(manifest->name)] = 0;
            furi_string_set(item_name, fallback);
#ifndef FURI_RAM_EXEC
            if(localize &&
               elf_process_section(
                   app->elf, ".fapnames", flipper_application_read_display_name, item_name) !=
                   ElfProcessSectionResultSuccess) {
                LocaleResource label = locale_app_ref(fallback);
                if(label.id) furi_string_set_str(item_name, locale_resource_text(label));
            }
#else
            UNUSED(localize);
#endif
            load_success = true;
        } else {
            FURI_LOG_E(TAG, "Failed to preload %s", furi_string_get_cstr(path));
            load_success = false;
        }

        flipper_application_free(app);
    }

    if(!load_success) {
        size_t offset = furi_string_search_rchar(path, '/');
        if(offset != FURI_STRING_FAILURE) {
            furi_string_set_n(item_name, path, offset + 1, furi_string_size(path) - offset - 1);
        } else {
            furi_string_set(item_name, path);
        }
    }

    return load_success;
}

bool flipper_application_load_name_and_icon(
    FuriString* path,
    Storage* storage,
    uint8_t** icon_ptr,
    FuriString* item_name) {
    return flipper_application_load_browser_info(path, storage, icon_ptr, item_name, false);
}

bool flipper_application_load_display_name_and_icon(
    FuriString* path,
    Storage* storage,
    uint8_t** icon_ptr,
    FuriString* item_name) {
    return flipper_application_load_browser_info(path, storage, icon_ptr, item_name, true);
}
