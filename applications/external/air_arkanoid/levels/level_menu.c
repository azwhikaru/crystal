#include "level_menu.h"
#include "../game.h"

/***** Menu *****/

typedef struct {
    int selected;
    FuriString* line;
} MenuContext;

static void menu_update(Entity* entity, GameManager* manager, void* context) {
    UNUSED(entity);
    MenuContext* menu_context = context;
    GameContext* game_context = game_manager_game_context_get(manager);

    InputState input = game_manager_input_get(manager);
    if(input.pressed & GameKeyBack) {
        game_manager_game_stop(manager);
    }

    if(input.pressed & GameKeyUp) {
        menu_context->selected--;
        if(menu_context->selected < 0) {
            menu_context->selected = 2;
        }
    }

    if(input.pressed & GameKeyDown) {
        menu_context->selected++;
        if(menu_context->selected > 2) {
            menu_context->selected = 0;
        }
    }

    if(input.pressed & GameKeyUp || input.pressed & GameKeyDown || input.pressed & GameKeyOk) {
        game_sound_play(game_context, &sequence_sound_menu);
    }

    if(input.pressed & GameKeyOk) {
        switch(menu_context->selected) {
        case 0:
            game_manager_next_level_set(manager, game_context->levels.game);
            break;
        case 1:
            game_manager_next_level_set(manager, game_context->levels.settings);
            break;
        case 2:
            game_manager_game_stop(manager);
            break;

        default:
            break;
        }
    }
}

#include <gui/elements.h>
#include <locale/locale_strings.h>

static void menu_render(Entity* entity, GameManager* manager, Canvas* canvas, void* context) {
    UNUSED(entity);
    UNUSED(manager);
    MenuContext* menu_context = context;
    static const LocaleResource rows[] = {L10N_REF(Play), L10N_REF(Settings), L10N_REF(Exit)};
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 1, AlignCenter, AlignTop, L10N(AppName));
    canvas_set_font(canvas, FontSecondary);
    for(int row = 0; row < (int)COUNT_OF(rows); ++row) {
        const int y = 16 + row * 16;
        const bool selected = menu_context->selected == row;
        if(selected) {
            canvas_draw_rbox(canvas, 14, y, 100, 14, 2);
            canvas_set_color(canvas, ColorWhite);
        }
        furi_string_set_str(menu_context->line, locale_resource_text(rows[row]));
        elements_scrollable_text_line_centered(
            canvas, 64, y + 12, 93, menu_context->line,
            selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false, true);
        canvas_set_color(canvas, ColorBlack);
    }
}

static void menu_start(Entity* entity, GameManager* manager, void* context) {
    UNUSED(entity);
    UNUSED(manager);
    MenuContext* menu_context = context;
    menu_context->line = furi_string_alloc();
}

static void menu_stop(Entity* entity, GameManager* manager, void* context) {
    UNUSED(entity);
    UNUSED(manager);
    MenuContext* menu_context = context;
    furi_string_free(menu_context->line);
}

static const EntityDescription menu_desc = {
    .start = menu_start,
    .stop = menu_stop,
    .update = menu_update,
    .render = menu_render,
    .collision = NULL,
    .event = NULL,
    .context_size = sizeof(MenuContext),
};

/***** Level *****/

static void level_menu_alloc(Level* level, GameManager* manager, void* context) {
    UNUSED(manager);
    UNUSED(context);
    level_add_entity(level, &menu_desc);
}

const LevelBehaviour level_menu = {
    .alloc = level_menu_alloc,
    .free = NULL,
    .start = NULL,
    .stop = NULL,
    .context_size = 0,
};
