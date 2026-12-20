#include "cli_shell_line.h"
#include <toolbox/utf8.h>

#define HISTORY_DEPTH 10

struct CliShellLine {
    size_t history_position;
    size_t line_position;
    FuriString* history[HISTORY_DEPTH];
    size_t history_entries;
    CliShell* shell;
    bool about_to_exit;
    uint8_t utf8_length;
    uint8_t utf8_expected;
    char utf8_bytes[5];
};

// ==========
// Public API
// ==========

CliShellLine* cli_shell_line_alloc(CliShell* shell) {
    CliShellLine* line = malloc(sizeof(CliShellLine));
    line->shell = shell;
    line->utf8_length = 0;
    line->utf8_expected = 0;

    line->history[0] = furi_string_alloc();
    line->history_entries = 1;

    return line;
}

void cli_shell_line_free(CliShellLine* line) {
    for(size_t i = 0; i < line->history_entries; i++)
        furi_string_free(line->history[i]);

    free(line);
}

FuriString* cli_shell_line_get_selected(CliShellLine* line) {
    return line->history[line->history_position];
}

FuriString* cli_shell_line_get_editing(CliShellLine* line) {
    return line->history[0];
}

void cli_shell_line_format_prompt(CliShellLine* line, char* buf, size_t length) {
    UNUSED(line);
    const char* prompt = cli_shell_get_prompt(line->shell);
    snprintf(buf, length - 1, "%s>: ", prompt ? prompt : "");
}

size_t cli_shell_line_prompt_length(CliShellLine* line) {
    char buffer[128];
    cli_shell_line_format_prompt(line, buffer, sizeof(buffer));
    return strlen(buffer);
}

void cli_shell_line_prompt(CliShellLine* line) {
    char buffer[32];
    cli_shell_line_format_prompt(line, buffer, sizeof(buffer));
    printf("\r\n%s", buffer);
    fflush(stdout);
}

void cli_shell_line_ensure_not_overwriting_history(CliShellLine* line) {
    if(line->history_position > 0) {
        FuriString* source = cli_shell_line_get_selected(line);
        FuriString* destination = cli_shell_line_get_editing(line);
        furi_string_set(destination, source);
        line->history_position = 0;
    }
}

void cli_shell_line_set_about_to_exit(CliShellLine* line) {
    line->about_to_exit = true;
}

size_t cli_shell_line_get_line_position(CliShellLine* line) {
    return line->line_position;
}

void cli_shell_line_set_line_position(CliShellLine* line, size_t position) {
    line->line_position = position;
}

// =======
// Helpers
// =======

typedef enum {
    CliCharClassWord,
    CliCharClassSpace,
    CliCharClassOther,
} CliCharClass;

typedef enum {
    CliSkipDirectionLeft,
    CliSkipDirectionRight,
} CliSkipDirection;

CliCharClass cli_shell_line_char_class(char c) {
    if((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' ||
       (uint8_t)c >= 0x80) {
        return CliCharClassWord;
    } else if(c == ' ') {
        return CliCharClassSpace;
    } else {
        return CliCharClassOther;
    }
}

static size_t cli_terminal_columns(const char* start, const char* end) {
    size_t width = 0;
    while(start < end && *start) {
        uint32_t codepoint = utf8_next(&start);
        if((codepoint >= 0x0300 && codepoint <= 0x036F) ||
           (codepoint >= 0xFE00 && codepoint <= 0xFE0F) || codepoint == 0x200D) {
            continue;
        }
        // Common double-width East Asian and emoji blocks used by UTF-8 terminals.
        bool wide = (codepoint >= 0x1100 && codepoint <= 0x115F) ||
                    (codepoint >= 0x2E80 && codepoint <= 0xA4CF) ||
                    (codepoint >= 0xAC00 && codepoint <= 0xD7A3) ||
                    (codepoint >= 0xF900 && codepoint <= 0xFAFF) ||
                    (codepoint >= 0xFE10 && codepoint <= 0xFE6F) ||
                    (codepoint >= 0xFF01 && codepoint <= 0xFF60) ||
                    (codepoint >= 0xFFE0 && codepoint <= 0xFFE6) ||
                    (codepoint >= 0x1F300 && codepoint <= 0x1FAFF) ||
                    (codepoint >= 0x20000 && codepoint <= 0x3FFFD);
        width += wide ? 2 : 1;
    }
    return width;
}

size_t cli_shell_line_cursor_column(CliShellLine* line) {
    const char* text = furi_string_get_cstr(cli_shell_line_get_selected(line));
    return cli_shell_line_prompt_length(line) +
           cli_terminal_columns(text, text + line->line_position) + 1;
}

size_t
    cli_shell_line_skip_run(FuriString* string, size_t original_pos, CliSkipDirection direction) {
    const char* start = furi_string_get_cstr(string);
    const char* end = start + furi_string_size(string);
    const char* current = start + original_pos;
    const char* pos = direction == CliSkipDirectionLeft ? utf8_previous(start, current) : current;
    if(pos == end || (direction == CliSkipDirectionLeft && current == start)) {
        return original_pos;
    }
    CliCharClass start_class = cli_shell_line_char_class(*pos);
    while(pos < end) {
        if(cli_shell_line_char_class(*pos) != start_class) break;
        if(direction == CliSkipDirectionRight) {
            utf8_next(&pos);
            current = pos;
        } else {
            current = pos;
            if(pos == start) break;
            pos = utf8_previous(start, pos);
        }
    }
    return current - start;
}

// ==============
// Input handlers
// ==============

static bool cli_shell_line_input_ctrl_c(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;
    // reset input
    furi_string_reset(cli_shell_line_get_editing(line));
    line->line_position = 0;
    line->history_position = 0;
    printf("^C");
    cli_shell_line_prompt(line);
    return true;
}

static bool cli_shell_line_input_cr(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;

    FuriString* command = cli_shell_line_get_selected(line);
    furi_string_trim(command);
    if(furi_string_empty(command)) {
        cli_shell_line_prompt(line);
        return true;
    }

    FuriString* command_copy = furi_string_alloc_set(command);

    if(line->history_position == 0) {
        for(size_t i = 1; i < line->history_entries; i++) {
            if(furi_string_cmp(line->history[i], command) == 0) {
                line->history_position = i;
                command = cli_shell_line_get_selected(line);
                furi_string_trim(command);
                break;
            }
        }
    }

    // move selected command to the front
    if(line->history_position > 0) {
        size_t pos = line->history_position;
        size_t len = line->history_entries;
        memmove(
            &line->history[pos], &line->history[pos + 1], (len - pos - 1) * sizeof(FuriString*));
        furi_string_move(line->history[0], command);
        line->history_entries--;
    }

    // insert empty command
    if(line->history_entries == HISTORY_DEPTH) {
        furi_string_free(line->history[HISTORY_DEPTH - 1]);
        line->history_entries--;
    }
    memmove(&line->history[1], &line->history[0], line->history_entries * sizeof(FuriString*));
    line->history[0] = furi_string_alloc();
    line->history_entries++;
    line->line_position = 0;
    line->history_position = 0;

    // execute command
    printf("\r\n");
    cli_shell_execute_command(line->shell, command_copy);
    furi_string_free(command_copy);
    if(!line->about_to_exit) cli_shell_line_prompt(line);
    return true;
}

static bool cli_shell_line_input_up_down(CliKeyCombo combo, void* context) {
    CliShellLine* line = context;
    // go up and down in history
    int increment = (combo.key == CliKeyUp) ? 1 : -1;
    size_t new_pos =
        CLAMP((int)line->history_position + increment, (int)line->history_entries - 1, 0);

    // print prompt with selected command
    if(new_pos != line->history_position) {
        char prompt[64];
        cli_shell_line_format_prompt(line, prompt, sizeof(prompt));
        line->history_position = new_pos;
        FuriString* command = cli_shell_line_get_selected(line);
        printf(
            ANSI_CURSOR_HOR_POS("1") "%s%s" ANSI_ERASE_LINE(ANSI_ERASE_FROM_CURSOR_TO_END),
            prompt,
            furi_string_get_cstr(command));
        fflush(stdout);
        line->line_position = furi_string_size(command);
    }
    return true;
}

static bool cli_shell_line_input_left_right(CliKeyCombo combo, void* context) {
    CliShellLine* line = context;
    // go left and right in the current line
    FuriString* command = cli_shell_line_get_selected(line);
    const char* text = furi_string_get_cstr(command);
    const char* cursor = text + line->line_position;
    if(combo.key == CliKeyRight) {
        utf8_next(&cursor);
    } else {
        cursor = utf8_previous(text, cursor);
    }
    if((size_t)(cursor - text) != line->line_position) {
        line->line_position = cursor - text;
        printf(ANSI_CURSOR_HOR_POS("%zu"), cli_shell_line_cursor_column(line));
        fflush(stdout);
    }
    return true;
}

static bool cli_shell_line_input_home(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;
    // go to the start
    line->line_position = 0;
    printf(ANSI_CURSOR_HOR_POS("%zu"), cli_shell_line_prompt_length(line) + 1);
    fflush(stdout);
    return true;
}

static bool cli_shell_line_input_end(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;
    // go to the end
    line->line_position = furi_string_size(cli_shell_line_get_selected(line));
    printf(ANSI_CURSOR_HOR_POS("%zu"), cli_shell_line_cursor_column(line));
    fflush(stdout);
    return true;
}

static bool cli_shell_line_input_bksp(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;
    // erase one character
    cli_shell_line_ensure_not_overwriting_history(line);
    FuriString* editing_line = cli_shell_line_get_editing(line);
    if(line->line_position == 0) {
        putc(CliKeyBell, stdout);
        fflush(stdout);
        return true;
    }
    const char* text = furi_string_get_cstr(editing_line);
    size_t previous = utf8_previous(text, text + line->line_position) - text;
    furi_string_replace_at(editing_line, previous, line->line_position - previous, "");
    line->line_position = previous;

    // Reposition by terminal columns, while the editing cursor remains a byte offset.
    size_t column = cli_shell_line_cursor_column(line);
    printf(
        ANSI_CURSOR_HOR_POS("%zu") "%s" ANSI_ERASE_LINE(ANSI_ERASE_FROM_CURSOR_TO_END)
            ANSI_CURSOR_HOR_POS("%zu"),
        column,
        furi_string_get_cstr(editing_line) + line->line_position,
        column);
    fflush(stdout);
    return true;
}

static bool cli_shell_line_input_ctrl_l(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;
    // clear screen
    FuriString* command = cli_shell_line_get_selected(line);
    char prompt[64];
    cli_shell_line_format_prompt(line, prompt, sizeof(prompt));
    printf(
        ANSI_ERASE_DISPLAY(ANSI_ERASE_ENTIRE) ANSI_ERASE_SCROLLBACK_BUFFER ANSI_CURSOR_POS(
            "1", "1") "%s%s" ANSI_CURSOR_HOR_POS("%zu"),
        prompt,
        furi_string_get_cstr(command),
        cli_shell_line_cursor_column(line));
    fflush(stdout);
    return true;
}

static bool cli_shell_line_input_ctrl_left_right(CliKeyCombo combo, void* context) {
    CliShellLine* line = context;
    // skip run of similar chars to the left or right
    FuriString* selected_line = cli_shell_line_get_selected(line);
    CliSkipDirection direction = (combo.key == CliKeyLeft) ? CliSkipDirectionLeft :
                                                             CliSkipDirectionRight;
    line->line_position = cli_shell_line_skip_run(selected_line, line->line_position, direction);
    printf(ANSI_CURSOR_HOR_POS("%zu"), cli_shell_line_cursor_column(line));
    fflush(stdout);
    return true;
}

static bool cli_shell_line_input_ctrl_bksp(CliKeyCombo combo, void* context) {
    UNUSED(combo);
    CliShellLine* line = context;
    // delete run of similar chars to the left
    cli_shell_line_ensure_not_overwriting_history(line);
    FuriString* selected_line = cli_shell_line_get_selected(line);
    size_t run_start =
        cli_shell_line_skip_run(selected_line, line->line_position, CliSkipDirectionLeft);
    furi_string_replace_at(selected_line, run_start, line->line_position - run_start, "");
    line->line_position = run_start;
    printf(
        ANSI_CURSOR_HOR_POS("%zu") "%s" ANSI_ERASE_LINE(ANSI_ERASE_FROM_CURSOR_TO_END)
            ANSI_CURSOR_HOR_POS("%zu"),
        cli_shell_line_cursor_column(line),
        furi_string_get_cstr(selected_line) + run_start,
        cli_shell_line_cursor_column(line));
    fflush(stdout);
    return true;
}

static void cli_shell_line_insert(CliShellLine* line, const char* text) {
    cli_shell_line_ensure_not_overwriting_history(line);
    FuriString* editing_line = cli_shell_line_get_editing(line);
    bool at_end = line->line_position == furi_string_size(editing_line);
    furi_string_replace_at(editing_line, line->line_position, 0, text);
    line->line_position += strlen(text);
    if(at_end) {
        printf("%s", text);
    } else {
        printf(ANSI_INSERT_MODE_ENABLE "%s" ANSI_INSERT_MODE_DISABLE, text);
    }
    fflush(stdout);
}

void cli_shell_line_feed_utf8(CliShellLine* line, uint8_t byte) {
    if(byte < 0x80) {
        line->utf8_length = 0;
        line->utf8_expected = 0;
        return;
    }
    if((byte & 0xC0) != 0x80) {
        line->utf8_length = 0;
        if(byte >= 0xC2 && byte <= 0xDF) {
            line->utf8_expected = 2;
        } else if(byte >= 0xE0 && byte <= 0xEF) {
            line->utf8_expected = 3;
        } else if(byte >= 0xF0 && byte <= 0xF4) {
            line->utf8_expected = 4;
        } else {
            line->utf8_expected = 0;
        }
    }
    if(!line->utf8_expected) return;
    line->utf8_bytes[line->utf8_length++] = (char)byte;
    if(line->utf8_length == line->utf8_expected) {
        line->utf8_bytes[line->utf8_length] = 0;
        const char* cursor = line->utf8_bytes;
        if(utf8_next(&cursor) != UTF8_INVALID_CODEPOINT) {
            cli_shell_line_insert(line, line->utf8_bytes);
        }
        line->utf8_length = 0;
        line->utf8_expected = 0;
    }
}

static bool cli_shell_line_input_normal(CliKeyCombo combo, void* context) {
    CliShellLine* line = context;
    if(combo.modifiers != CliModKeyNo) return false;
    if(combo.key < CliKeySpace || combo.key >= CliKeyDEL) return false;
    const char text[2] = {combo.key, 0};
    cli_shell_line_insert(line, text);
    return true;
}

CliShellKeyComboSet cli_shell_line_key_combo_set = {
    .fallback = cli_shell_line_input_normal,
    .count = 14,
    .records =
        {
            {{CliModKeyNo, CliKeyETX}, cli_shell_line_input_ctrl_c},
            {{CliModKeyNo, CliKeyCR}, cli_shell_line_input_cr},
            {{CliModKeyNo, CliKeyUp}, cli_shell_line_input_up_down},
            {{CliModKeyNo, CliKeyDown}, cli_shell_line_input_up_down},
            {{CliModKeyNo, CliKeyLeft}, cli_shell_line_input_left_right},
            {{CliModKeyNo, CliKeyRight}, cli_shell_line_input_left_right},
            {{CliModKeyNo, CliKeyHome}, cli_shell_line_input_home},
            {{CliModKeyNo, CliKeyEnd}, cli_shell_line_input_end},
            {{CliModKeyNo, CliKeyBackspace}, cli_shell_line_input_bksp},
            {{CliModKeyNo, CliKeyDEL}, cli_shell_line_input_bksp},
            {{CliModKeyNo, CliKeyFF}, cli_shell_line_input_ctrl_l},
            {{CliModKeyCtrl, CliKeyLeft}, cli_shell_line_input_ctrl_left_right},
            {{CliModKeyCtrl, CliKeyRight}, cli_shell_line_input_ctrl_left_right},
            {{CliModKeyNo, CliKeyETB}, cli_shell_line_input_ctrl_bksp},
        },
};
