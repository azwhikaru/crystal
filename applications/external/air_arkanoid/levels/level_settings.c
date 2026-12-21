#include "level_settings.h"
#include <gui/elements.h>
#include <locale/locale_strings.h>

/**** Menu ****/

typedef enum {
    Sound = 0,
    ShowFPS,
    Back,
} MenuOption;

typedef struct {
    int selected;
    FuriString* line;
} MenuContext;

static void menu_update(Entity* entity, GameManager* manager, void* context) {
    UNUSED(entity);
    MenuContext* menu_context = context;
    GameContext* game_context = game_manager_game_context_get(manager);

    InputState input = game_manager_input_get(manager);

    if(input.pressed & GameKeyUp || input.pressed & GameKeyDown || input.pressed & GameKeyOk) {
        game_sound_play(game_context, &sequence_sound_menu);
    }

    if(input.pressed & GameKeyBack) {
        game_manager_next_level_set(manager, game_context->levels.menu);
    }

    if(input.pressed & GameKeyUp) {
        menu_context->selected--;
        if(menu_context->selected < Sound) {
            menu_context->selected = Back;
        }
    }

    if(input.pressed & GameKeyDown) {
        menu_context->selected++;
        if(menu_context->selected > Back) {
            menu_context->selected = Sound;
        }
    }

    if(input.pressed & GameKeyOk) {
        switch(menu_context->selected) {
        case Sound:
            game_switch_sound(game_context);
            break;
        case ShowFPS:
            game_switch_show_fps(game_context);
            break;
        case Back:
            game_manager_next_level_set(manager, game_context->levels.menu);
            break;

        default:
            break;
        }
    }

    if(input.pressed & GameKeyRight || input.pressed & GameKeyLeft) {
        switch(menu_context->selected) {
        case Sound:
            game_switch_sound(game_context);
            break;
        case ShowFPS:
            game_switch_show_fps(game_context);
            break;

        default:
            break;
        }
    }
}

static void menu_render(Entity* entity, GameManager* manager, Canvas* canvas, void* context) {
    UNUSED(entity);
    MenuContext* menu_context = context;
    GameContext* game_context = game_manager_game_context_get(manager);
    static const LocaleResource rows[] = {L10N_REF(Sound), L10N_REF(Framerate), L10N_REF(Back)};
    const bool toggles[] = {game_context->settings.sound, game_context->settings.show_fps};
    canvas_set_font(canvas, FontSecondary);
    for(int row = 0; row < (int)COUNT_OF(rows); ++row) {
        const int y = 8 + 16 * row;
        const bool selected = menu_context->selected == row;
        if(selected) {
            canvas_draw_rbox(canvas, 64, y, 63, 14, 2);
            canvas_set_color(canvas, ColorWhite);
        }
        furi_string_set_str(menu_context->line, locale_resource_text(rows[row]));
        elements_scrollable_text_line(
            canvas, 67, y + 12, row == Back ? 56 : 34, menu_context->line,
            selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false);
        if(row != Back) {
            const char* value = toggles[row] ? L10N(On) : L10N(Off);
            canvas_draw_str_aligned(canvas, 125, y + 2, AlignRight, AlignTop, value);
        }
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

/**** IMU Debug ****/

typedef struct {
    float pitch;
    float roll;
    float yaw;
    bool imu_present;
} IMUDebugContext;

static void imu_debug_start(Entity* self, GameManager* manager, void* ctx) {
    UNUSED(self);
    IMUDebugContext* context = ctx;
    context->pitch = 0;
    context->roll = 0;
    context->yaw = 0;
    GameContext* game_context = game_manager_game_context_get(manager);
    context->imu_present = game_context->imu_present;
}

static void imu_debug_update(Entity* self, GameManager* manager, void* ctx) {
    UNUSED(self);
    IMUDebugContext* context = (IMUDebugContext*)ctx;
    GameContext* game_context = game_manager_game_context_get(manager);

    if(game_context->imu_present) {
        context->pitch = imu_pitch_get(game_context->imu);
        context->roll = imu_roll_get(game_context->imu);
        context->yaw = imu_yaw_get(game_context->imu);
    }
}

static void imu_debug_render(Entity* self, GameManager* manager, Canvas* canvas, void* context) {
    UNUSED(self);
    UNUSED(manager);

    Vector pos = {32, 32};
    const float radius = 30;
    const float max_angle = 45;
    const float bubble_radius = 3;

    canvas_draw_circle(canvas, pos.x, pos.y, radius);

    IMUDebugContext* imu_debug_context = context;
    if(imu_debug_context->imu_present) {
        const float pitch = -CLAMP(imu_debug_context->pitch, max_angle, -max_angle);
        const float roll = -CLAMP(imu_debug_context->roll, max_angle, -max_angle);
        const float max_bubble_len = radius - bubble_radius - 2;

        Vector ball = {
            max_bubble_len * (pitch / max_angle),
            max_bubble_len * (roll / max_angle),
        };

        float bubble_len = sqrtf(ball.x * ball.x + ball.y * ball.y);
        if(bubble_len > max_bubble_len) {
            ball.x = ball.x * max_bubble_len / bubble_len;
            ball.y = ball.y * max_bubble_len / bubble_len;
        }

        ball = vector_add(pos, ball);

        canvas_draw_disc(canvas, ball.x, ball.y, bubble_radius);
    } else {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 32, 25, AlignCenter, AlignTop, L10N(NoImu));
    }
}

static const EntityDescription imu_debug_desc = {
    .start = imu_debug_start,
    .stop = NULL,
    .update = imu_debug_update,
    .render = imu_debug_render,
    .collision = NULL,
    .event = NULL,
    .context_size = sizeof(IMUDebugContext),
};

/**** Level  ****/

static void level_settings_alloc(Level* level, GameManager* manager, void* ctx) {
    UNUSED(ctx);
    UNUSED(manager);
    level_add_entity(level, &imu_debug_desc);
    level_add_entity(level, &menu_desc);
}

const LevelBehaviour level_settings = {
    .alloc = level_settings_alloc,
    .free = NULL,
    .start = NULL,
    .stop = NULL,
    .context_size = 0,
};
