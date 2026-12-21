#include <locale/locale_strings.h>
#include "../archive_i.h"
#include "../helpers/archive_browser.h"
#include <mbedtls/md5.h>

#define TAG "Archive"

static const char* const units[] = {NULL, "KiB", "MiB", "GiB", "TiB"};

static void archive_format_size(char* output, size_t capacity, uint64_t total, bool pending) {
    double value = total;
    size_t unit = 0;
    while(value >= 1024 && unit + 1 < COUNT_OF(units)) {
        value /= 1024;
        unit++;
    }
    const char* name = unit ? units[unit] : L10N(ArchiveByteUnit);
    snprintf(
        output,
        capacity,
        unit ? L10N(ArchiveSizeFraction) : L10N(ArchiveSizeWhole),
        pending ? "... " : "",
        value,
        name);
}

void archive_scene_info_widget_callback(GuiButtonType result, InputType type, void* context) {
    furi_assert(context);
    ArchiveApp* app = (ArchiveApp*)context;
    if(type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, result);
    }
}

static uint32_t archive_scene_info_dirwalk(void* context) {
    furi_assert(context);
    ArchiveApp* instance = context;

    char buf[128];
    FileInfo fileinfo;
    uint64_t total = 0;
    uint32_t item_count = 0;
    DirWalk* dir_walk = dir_walk_alloc(furi_record_open(RECORD_STORAGE));
    ArchiveFile_t* current = archive_get_current_file(instance->browser);
    if(dir_walk_open(dir_walk, furi_string_get_cstr(current->path))) {
        while(scene_manager_get_scene_state(instance->scene_manager, ArchiveAppSceneInfo)) {
            DirWalkResult result = dir_walk_read(dir_walk, NULL, &fileinfo);
            if(result == DirWalkError) {
                widget_element_text_box_set_text(instance->size_element, L10N(ArchiveSizeError));
                if(instance->count_element) {
                    widget_element_text_box_set_text(
                        instance->count_element, L10N(ArchiveItemsError));
                }
                break;
            }
            bool is_last = result == DirWalkLast;
            if(!is_last) item_count++;
            if(!file_info_is_dir(&fileinfo) || is_last) {
                if(!is_last) total += fileinfo.size;
                archive_format_size(buf, sizeof(buf), total, !is_last);
                widget_element_text_box_set_text(instance->size_element, buf);

                if(instance->count_element) {
                    snprintf(
                        buf,
                        sizeof(buf),
                        L10N(ArchiveItemCount),
                        is_last ? "" : "... ",
                        item_count);
                    widget_element_text_box_set_text(instance->count_element, buf);
                }
            }
            if(is_last) break;
        }
    } else {
        widget_element_text_box_set_text(instance->size_element, L10N(ArchiveSizeError));
        if(instance->count_element) {
            widget_element_text_box_set_text(instance->count_element, L10N(ArchiveItemsError));
        }
    }
    dir_walk_free(dir_walk);
    furi_record_close(RECORD_STORAGE);

    view_dispatcher_switch_to_view(instance->view_dispatcher, ArchiveViewWidget);
    return 0;
}

static uint32_t archive_scene_info_md5sum(void* context) {
    furi_assert(context);
    ArchiveApp* instance = context;

    // Based on lib/toolbox/md5_calc.c
    File* file = storage_file_alloc(furi_record_open(RECORD_STORAGE));
    ArchiveFile_t* current = archive_get_current_file(instance->browser);
    bool result = false;
    if(storage_file_open(
           file, furi_string_get_cstr(current->path), FSAM_READ, FSOM_OPEN_EXISTING)) {
        uint8_t output[16];
        const size_t size_to_read = 512;
        uint8_t* data = malloc(size_to_read);
        mbedtls_md5_context* md5_ctx = malloc(sizeof(mbedtls_md5_context));
        mbedtls_md5_init(md5_ctx);
        mbedtls_md5_starts(md5_ctx);
        while(scene_manager_get_scene_state(instance->scene_manager, ArchiveAppSceneInfo)) {
            size_t read_size = storage_file_read(file, data, size_to_read);
            if(storage_file_get_error(file) != FSE_OK) {
                break;
            }
            if(read_size == 0) {
                result = true;
                break;
            }
            mbedtls_md5_update(md5_ctx, data, read_size);
        }
        mbedtls_md5_finish(md5_ctx, output);
        if(result) {
            FuriString* md5 = furi_string_alloc_set("\e*");
            for(size_t i = 0; i < sizeof(output); i++) {
                if(i == 9) furi_string_cat_str(md5, "\n");
                furi_string_cat_printf(md5, "%02x", output[i]);
            }
            furi_string_cat(md5, "\e*");
            widget_element_text_box_set_text(instance->size_element, furi_string_get_cstr(md5));
        }
        free(md5_ctx);
        free(data);
        storage_file_close(file);
    }
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);

    if(!result) {
        widget_element_text_box_set_text(instance->size_element, L10N(ArchiveHashError));
    }

    view_dispatcher_switch_to_view(instance->view_dispatcher, ArchiveViewWidget);
    return 0;
}

void archive_scene_info_on_enter(void* context) {
    furi_assert(context);
    ArchiveApp* instance = context;

    widget_add_button_element_ref(
        instance->widget, GuiButtonTypeLeft, L10N_REF(CommonBack), archive_scene_info_widget_callback, instance);

    FuriString* filename = furi_string_alloc();
    FuriString* dirname = furi_string_alloc();

    ArchiveFile_t* current = archive_get_current_file(instance->browser);
    char buf[128];

    // Filename
    path_extract_filename(current->path, filename, false);
    snprintf(buf, sizeof(buf), "\e#%s\e#", furi_string_get_cstr(filename));
    widget_add_text_box_element(instance->widget, 1, 0, 126, 12, AlignLeft, AlignTop, buf, true);

    // Directory path
    path_extract_dirname(furi_string_get_cstr(current->path), dirname);
    widget_add_text_box_element(
        instance->widget, 1, 12, 126, 12, AlignLeft, AlignTop, furi_string_get_cstr(dirname), true);

    // This one to return and cursor select this file
    path_extract_filename_no_ext(furi_string_get_cstr(current->path), filename);
    strlcpy(instance->text_store, furi_string_get_cstr(filename), MAX_NAME_LEN);

    furi_string_free(filename);
    furi_string_free(dirname);

    // File size
    FileInfo fileinfo;
    bool is_dir = false;
    if(storage_common_stat(
           furi_record_open(RECORD_STORAGE), furi_string_get_cstr(current->path), &fileinfo) !=
       FSE_OK) {
        snprintf(buf, sizeof(buf), "%s", L10N(ArchiveSizeError));
    } else {
        is_dir = file_info_is_dir(&fileinfo);
        archive_format_size(buf, sizeof(buf), is_dir ? 0 : fileinfo.size, is_dir);
    }

    WidgetElement* size_element = widget_add_text_box_element(
        instance->widget, 1, 24, is_dir ? 126 : 98, 12, AlignLeft, AlignTop, buf, true);
    WidgetElement* count_element = NULL;
    if(is_dir) {
        snprintf(buf, sizeof(buf), L10N(ArchiveItemCount), "... ", 0UL);
        count_element = widget_add_text_box_element(
            instance->widget, 1, 36, 126, 12, AlignLeft, AlignTop, buf, true);
    } else {
        widget_add_string_element_ref(
            instance->widget, 127, 34, AlignRight, AlignBottom, FontKeyboard, L10N_REF(ArchiveMd5Title));
        size_element = widget_add_text_box_element(
            instance->widget, 1, 36, 126, 25, AlignRight, AlignTop, L10N(ArchiveHashLoading), true);
    }

    instance->size_element = size_element;
    instance->count_element = count_element;
    furi_record_close(RECORD_STORAGE);

    view_dispatcher_switch_to_view(instance->view_dispatcher, ArchiveViewWidget);

    scene_manager_set_scene_state(instance->scene_manager, ArchiveAppSceneInfo, true);
    // The worker formats text and resolves language packs from SD while the view is active.
    instance->info_thread = furi_thread_alloc_ex(
        "ArchiveInfoWorker",
        2048,
        (FuriThreadCallback)(is_dir ? archive_scene_info_dirwalk : archive_scene_info_md5sum),
        instance);
    furi_thread_start(instance->info_thread);
}

bool archive_scene_info_on_event(void* context, SceneManagerEvent event) {
    furi_assert(context);
    ArchiveApp* app = (ArchiveApp*)context;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    return false;
}

void archive_scene_info_on_exit(void* context) {
    furi_assert(context);
    ArchiveApp* app = (ArchiveApp*)context;

    scene_manager_set_scene_state(app->scene_manager, ArchiveAppSceneInfo, false);
    if(app->info_thread) {
        furi_thread_join(app->info_thread);
        furi_thread_free(app->info_thread);
        app->info_thread = NULL;
    }
    widget_reset(app->widget);
}
