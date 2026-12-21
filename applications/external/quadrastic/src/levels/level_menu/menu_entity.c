/*
 * Copyright 2025 Ivan Barsukov
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "menu_entity.h"

#include <gui/elements.h>
#include <locale/locale_strings.h>

#include "src/engine/entity.h"
#include "src/engine/game_manager.h"
#include "src/engine/level.h"

#include "src/game.h"

static void
menu_update(Entity* self, GameManager* manager, void* _entity_context)
{
    UNUSED(self);
    UNUSED(_entity_context);

    GameContext* game_context = game_manager_game_context_get(manager);

    InputState input = game_manager_input_get(manager);
    if (input.pressed & GameKeyBack) {
        game_manager_game_stop(manager);
    } else if (input.pressed & GameKeyOk) {
        game_manager_next_level_set(manager, game_context->levels.game);
    } else if (input.pressed & GameKeyLeft) {
        game_manager_next_level_set(manager, game_context->levels.settings);
    } else if (input.pressed & GameKeyRight) {
        game_manager_next_level_set(manager, game_context->levels.about);
    }
}

static void
menu_render(Entity* self, GameManager* manager, Canvas* canvas, void* context)
{
    UNUSED(self);
    UNUSED(manager);
    UNUSED(context);

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 7, AlignCenter, AlignTop, L10N(Title));
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 29, AlignCenter, AlignTop, L10N(PlayHint));
    elements_button_left(canvas, L10N(Settings));
    elements_button_right(canvas, L10N(About));
}

const EntityDescription menu_description = {
    .start = NULL,
    .stop = NULL,
    .update = menu_update,
    .render = menu_render,
    .collision = NULL,
    .event = NULL,
    .context_size = 0,
};
