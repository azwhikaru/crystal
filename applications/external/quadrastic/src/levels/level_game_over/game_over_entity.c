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

#include "game_over_entity.h"

#include <gui/elements.h>
#include <locale/locale_strings.h>

#include "../../game.h"

static void
game_over_update(Entity* self, GameManager* manager, void* _entity_context)
{
    UNUSED(self);
    UNUSED(_entity_context);

    GameContext* game_context = game_manager_game_context_get(manager);

    InputState input = game_manager_input_get(manager);
    if (input.pressed & GameKeyOk || input.pressed & GameKeyBack) {
        game_manager_next_level_set(manager, game_context->levels.menu);
    }
}

static void
game_over_render(Entity* self,
                 GameManager* manager,
                 Canvas* canvas,
                 void* _entity_context)
{
    UNUSED(self);
    UNUSED(manager);

    GameOverEntityContext* entity_context = _entity_context;

    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 4, AlignCenter, AlignTop, L10N(GameOver));

    char value[40];
    canvas_set_font(canvas, FontSecondary);
    snprintf(value, sizeof(value), L10N(Score), (unsigned long)entity_context->score);
    canvas_draw_str_aligned(canvas, 64, 19, AlignCenter, AlignTop, value);
    snprintf(value, sizeof(value), L10N(Best), (unsigned long)entity_context->max_score);
    canvas_draw_str_aligned(canvas, 64, 33, AlignCenter, AlignTop, value);
    elements_button_center(canvas, L10N(Menu));
}

const EntityDescription game_over_description = {
    .start = NULL,
    .stop = NULL,
    .update = game_over_update,
    .render = game_over_render,
    .collision = NULL,
    .event = NULL,
    .context_size = sizeof(GameOverEntityContext),
};
