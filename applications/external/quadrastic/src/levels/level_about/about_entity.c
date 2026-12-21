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

#include "about_entity.h"

#include <stddef.h>

#include <furi.h>
#include <locale/locale_strings.h>

#include "src/game.h"

static void
about_update(Entity* self, GameManager* manager, void* _entity_context)
{
    UNUSED(self);
    UNUSED(_entity_context);

    GameContext* game_context = game_manager_game_context_get(manager);

    InputState input = game_manager_input_get(manager);
    if (input.pressed & (GameKeyOk | GameKeyBack | GameKeyLeft)) {
        game_manager_next_level_set(manager, game_context->levels.menu);
    }
}

static void
about_render(Entity* self,
             GameManager* manager,
             Canvas* canvas,
             void* _entity_context)
{
    UNUSED(self);
    UNUSED(manager);

    AboutContext* context = _entity_context;
    const char* title = L10N(Title);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    const int32_t logo_x = (SCREEN_WIDTH - 13 - (int32_t)canvas_string_width(canvas, title)) / 2;
    canvas_draw_sprite(canvas, context->logo_sprite, logo_x, 3);
    canvas_draw_str_aligned(canvas, logo_x + 13, 3, AlignLeft, AlignTop, title);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 18, AlignCenter, AlignTop, L10N(CreditDeveloper));
    canvas_draw_str_aligned(canvas, 64, 30, AlignCenter, AlignTop, L10N(CreditInspiration));
    canvas_draw_str_aligned(canvas, 64, 42, AlignCenter, AlignTop, L10N(CreditGraphics));
    canvas_draw_str_aligned(canvas, 64, 53, AlignCenter, AlignTop, L10N(CreditLink));
}

const EntityDescription about_description = {
    .start = NULL,
    .stop = NULL,
    .update = about_update,
    .render = about_render,
    .collision = NULL,
    .event = NULL,
    .context_size = sizeof(AboutContext),
};
