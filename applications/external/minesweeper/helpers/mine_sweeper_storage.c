#include "mine_sweeper_storage.h"

static Storage* mine_sweeper_open_storage() {
    return furi_record_open(RECORD_STORAGE);
}

static void mine_sweeper_close_storage() {
    furi_record_close(RECORD_STORAGE);
}

static void mine_sweeper_close_config_file(FlipperFormat* file) {
    if(file == NULL) return;
    flipper_format_file_close(file);
    flipper_format_free(file);
}

void mine_sweeper_save_settings(void* context) {
    MineSweeperApp* app = context;

    Storage* storage = mine_sweeper_open_storage();
    FlipperFormat* fff_file = flipper_format_file_alloc(storage);

    if(storage_simply_mkdir(storage, CONFIG_FILE_DIRECTORY_PATH) &&
       flipper_format_file_open_always(fff_file, MINESWEEPER_SETTINGS_SAVE_PATH_TMP)) {
        uint32_t width = app->settings_info.board_width;
        uint32_t height = app->settings_info.board_height;
        uint32_t difficulty = app->settings_info.difficulty;
        uint32_t feedback = app->feedback_enabled;
        uint32_t solvable = app->settings_info.ensure_solvable_board;
        const bool written =
            flipper_format_write_header_cstr(
                fff_file, MINESWEEPER_SETTINGS_HEADER, MINESWEEPER_SETTINGS_FILE_VERSION) &&
            flipper_format_write_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_WIDTH, &width, 1) &&
            flipper_format_write_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_HEIGHT, &height, 1) &&
            flipper_format_write_uint32(
                fff_file, MINESWEEPER_SETTINGS_KEY_DIFFICULTY, &difficulty, 1) &&
            flipper_format_write_uint32(
                fff_file, MINESWEEPER_SETTINGS_KEY_FEEDBACK, &feedback, 1) &&
            flipper_format_write_uint32(
                fff_file, MINESWEEPER_SETTINGS_KEY_SOLVABLE, &solvable, 1);
        const bool closed = flipper_format_file_close(fff_file);
        if(!written || !closed ||
           storage_common_rename(
               storage, MINESWEEPER_SETTINGS_SAVE_PATH_TMP, MINESWEEPER_SETTINGS_SAVE_PATH) != FSE_OK) {
            FURI_LOG_E(TAG, "Could not save settings");
            storage_simply_remove(storage, MINESWEEPER_SETTINGS_SAVE_PATH_TMP);
        }
    } else {
        FURI_LOG_E(TAG, "Could not open settings for writing");
    }
    flipper_format_free(fff_file);
    mine_sweeper_close_storage();
}

bool mine_sweeper_read_settings(void* context) {
    MineSweeperApp* app = context;

    Storage* storage = mine_sweeper_open_storage();
    FlipperFormat* fff_file = flipper_format_file_alloc(storage);

    if(storage_common_stat(storage, MINESWEEPER_SETTINGS_SAVE_PATH, NULL) != FSE_OK) {
        mine_sweeper_close_config_file(fff_file);
        mine_sweeper_close_storage();
        return false;
    }

    uint32_t file_version;
    if(!flipper_format_file_open_existing(fff_file, MINESWEEPER_SETTINGS_SAVE_PATH)) {
        FURI_LOG_E(TAG, "Cannot open file %s", MINESWEEPER_SETTINGS_SAVE_PATH);
        mine_sweeper_close_config_file(fff_file);
        mine_sweeper_close_storage();
        return false;
    }

    FuriString* header = furi_string_alloc();
    const bool valid_header = flipper_format_read_header(fff_file, header, &file_version) &&
                              furi_string_equal_str(header, MINESWEEPER_SETTINGS_HEADER);
    furi_string_free(header);
    if(!valid_header) {
        FURI_LOG_E(TAG, "Missing Header Data");
        mine_sweeper_close_config_file(fff_file);
        mine_sweeper_close_storage();
        return false;
    }

    if(file_version < MINESWEEPER_SETTINGS_FILE_VERSION) {
        FURI_LOG_I(TAG, "old config version, will be removed.");
        mine_sweeper_close_config_file(fff_file);
        mine_sweeper_close_storage();
        return false;
    }

    uint32_t w = 16, h = 7, d = 0, f = 1, solvable = 0;
    flipper_format_read_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_WIDTH, &w, 1);
    flipper_format_read_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_HEIGHT, &h, 1);
    flipper_format_read_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_DIFFICULTY, &d, 1);
    flipper_format_read_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_FEEDBACK, &f, 1);
    flipper_format_read_uint32(fff_file, MINESWEEPER_SETTINGS_KEY_SOLVABLE, &solvable, 1);

    if(w > 32) {
        w = 32;
    }
    if(w < 16) {
        w = 16;
    }
    if(h > 32) {
        h = 32;
    }
    if(h < 7) {
        h = 7;
    }
    if(d > 2) {
        d = 2;
    }
    if(f > 1) {
        f = 1;
    }

    app->settings_info.board_width = (uint8_t)w;
    app->settings_info.board_height = (uint8_t)h;
    app->settings_info.difficulty = (uint8_t)d;
    app->feedback_enabled = (uint8_t)f;
    app->settings_info.ensure_solvable_board = solvable == 1;

    flipper_format_rewind(fff_file);

    mine_sweeper_close_config_file(fff_file);
    mine_sweeper_close_storage();

    return true;
}
