#include <furi.h>
#include <gui/gui.h>
#include <locale/locale_strings.h>
#include <input/input.h>
#include <stdlib.h>
#include <gui/elements.h>
#include <furi_hal.h>
#include <math.h>
#include <yapinvaders_icons.h>

#define PROJECTILES_MAX        10
#define ENEMIES_MAX            12
#define BARRIERS_MAX           5
#define BARRIER_WIDTH          10
#define BARRIER_HEIGHT         3
#define PROJECTILE_WIDTH       4
#define PROJECTILE_HEIGHT      8
#define ENEMY_PROJECTILES_MAX  10
#define HUD_HEIGHT             14
#define DISPLAY_WIDTH          128
#define DISPLAY_HEIGHT         64
#define ENEMY_WIDTH            8
#define ENEMY_HEIGHT           6

static const uint8_t enemy_sprite[] = {0x42, 0x7e, 0xdb, 0xff, 0x7e, 0x24};

int enemy_movement_direction = 1;
int move_down_step = 0;
int enemy_move_counter = 0;
int enemy_move_threshold = 20;
bool leftKeyPressed = false;
bool rightKeyPressed = false;

typedef struct {
    int x, y;
} Point;

typedef struct {
    Point position;
} Player;

typedef struct {
    Point position;
    bool active;
} Projectile;

typedef struct {
    Point position;
    bool active;
} Enemy;

typedef struct {
    Point position;
    bool active;
} Barrier;

typedef struct {
    Player player;
    Projectile projectiles[PROJECTILES_MAX];
    int projectiles_count;
    bool game_over;
    Enemy enemies[ENEMIES_MAX];
    int current_wave;
    bool waiting_for_restart;
    bool running;
    int score;
    Barrier barriers[BARRIERS_MAX];
    Projectile enemy_projectiles[ENEMY_PROJECTILES_MAX];
    int enemy_projectiles_count;
} GameState;

GameState game_state;
void deactivate_all_enemies(GameState* state);

void game_state_init(GameState* state) {
    const int player_top = DISPLAY_HEIGHT - icon_get_height(&I_yapinvader) - 1;
    state->player.position = (Point){DISPLAY_WIDTH / 2, player_top};
    state->projectiles_count = 0;
    for(int i = 0; i < PROJECTILES_MAX; ++i) {
        state->projectiles[i].active = false;
    }
    for(int i = 0; i < BARRIERS_MAX; ++i) {
        state->barriers[i].position.x = 7 + i * (128 / BARRIERS_MAX);
        state->barriers[i].position.y = 50;
        state->barriers[i].active = true;
    }
    for(int i = 0; i < ENEMY_PROJECTILES_MAX; ++i) {
        state->enemy_projectiles[i].active = false;
    }
    state->enemy_projectiles_count = 0;
    enemy_movement_direction = 1;
    enemy_move_counter = 0;
    leftKeyPressed = false;
    rightKeyPressed = false;
    state->running = true;
    state->game_over = false;
    state->current_wave = 0;
    state->waiting_for_restart = false;
    state->score = 0;
}

void handle_input(GameState* state, InputEvent* input_event) {
    if(input_event->type == InputTypeShort) {
        switch(input_event->key) {
        case InputKeyLeft:
            state->player.position.x =
                (state->player.position.x - 1) < 0 ? 0 : state->player.position.x - 1;
            break;
        case InputKeyRight:
            state->player.position.x =
                MIN(state->player.position.x + 1, DISPLAY_WIDTH - (int)icon_get_width(&I_yapinvader));
            break;
        case InputKeyOk:
            if(state->projectiles_count < PROJECTILES_MAX) {
                for(int i = 0; i < PROJECTILES_MAX; ++i) {
                    if(!state->projectiles[i].active) {
                        state->projectiles[i].position =
                            (Point){state->player.position.x, state->player.position.y};
                        state->projectiles[i].active = true;
                        state->projectiles_count++;
                        break;
                    }
                }
            }
            break;
        case InputKeyBack:
            state->game_over = true;
            break;
        default:
            break;
        }
    }
}

void initialize_enemies(GameState* state) {
    int rows = 2;
    int cols = ENEMIES_MAX / rows;
    int horizontalSpacing = 128 / cols;
    int verticalSpacing = 10;

    for(int i = 0; i < ENEMIES_MAX; ++i) {
        state->enemies[i].position.x = (i % cols) * horizontalSpacing + (horizontalSpacing / 2);
        state->enemies[i].position.y = HUD_HEIGHT + 1 + (i / cols) * verticalSpacing;
        state->enemies[i].active = true;
    }

    state->current_wave++;
}

void update_enemy_positions(GameState* state) {
    enemy_move_counter++;
    if(enemy_move_counter >= enemy_move_threshold) {
        bool changeDirection = false;
        int newDirection = enemy_movement_direction;

        for(int i = 0; i < ENEMIES_MAX; ++i) {
            if(state->enemies[i].active) {
                if((state->enemies[i].position.x <= 0 && enemy_movement_direction < 0) ||
                   (state->enemies[i].position.x >= DISPLAY_WIDTH - ENEMY_WIDTH &&
                    enemy_movement_direction > 0)) {
                    changeDirection = true;
                    newDirection *= -1;
                    break;
                }
            }
        }

        for(int i = 0; i < ENEMIES_MAX; ++i) {
            if(state->enemies[i].active) {
                if(!changeDirection) {
                    state->enemies[i].position.x += enemy_movement_direction;
                }
            }
        }

        if(changeDirection) {
            for(int i = 0; i < ENEMIES_MAX; ++i) {
                if(state->enemies[i].active) {
                    state->enemies[i].position.x += newDirection;
                    state->enemies[i].position.y += 5;
                }
            }
            enemy_movement_direction = newDirection;
        }

        enemy_move_counter = 0;
    }
}

void enemy_shoot(GameState* state) {
    int activeEnemies[ENEMIES_MAX];
    int activeCount = 0;
    for(int e = 0; e < ENEMIES_MAX; ++e) {
        if(state->enemies[e].active) {
            activeEnemies[activeCount++] = e;
        }
    }
    if(activeCount > 0) {
        int chosenOne = activeEnemies[rand() % activeCount];
        for(int p = 0; p < ENEMY_PROJECTILES_MAX; ++p) {
            if(!state->enemy_projectiles[p].active) {
                state->enemy_projectiles[p].position = (Point){
                    state->enemies[chosenOne].position.x + 5,
                    state->enemies[chosenOne].position.y +
                        10}; // Assuming enemy size for adjustment
                state->enemy_projectiles[p].active = true;
                state->enemy_projectiles_count++;
                break;
            }
        }
    }
}

void handle_collisions(GameState* state) {
    int playerHitboxMargin = 2;
    for(int p = 0; p < PROJECTILES_MAX; ++p) {
        if(state->projectiles[p].active) {
            for(int e = 0; e < ENEMIES_MAX; ++e) {
                if(state->enemies[e].active) {
                    int shiftedEnemyX = state->enemies[e].position.x + 2;

                    if(abs(state->projectiles[p].position.x - shiftedEnemyX) < 5 &&
                       abs(state->projectiles[p].position.y - state->enemies[e].position.y) < 5) {
                        state->projectiles[p].active = false;
                        state->enemies[e].active = false;
                        state->projectiles_count--;
                        state->score += 10;
                        break;
                    }
                }
            }
        }
    }
    for(int p = 0; p < PROJECTILES_MAX; ++p) {
        if(state->projectiles[p].active) {
            for(int b = 0; b < BARRIERS_MAX; ++b) {
                if(state->barriers[b].active &&
                   abs(state->projectiles[p].position.x - state->barriers[b].position.x) < 3 &&
                   abs(state->projectiles[p].position.y - state->barriers[b].position.y) < 3) {
                    state->projectiles[p].active = false;
                    state->barriers[b].active = false;
                    break;
                }
            }
        }
    }
    for(int e = 0; e < ENEMIES_MAX; ++e) {
        if(state->enemies[e].active) {
            for(int b = 0; b < BARRIERS_MAX; ++b) {
                if(state->barriers[b].active &&
                   abs(state->enemies[e].position.x - state->barriers[b].position.x) < 10 &&
                   abs(state->enemies[e].position.y - state->barriers[b].position.y) < 10) {
                    state->enemies[e].active = false;
                    state->barriers[b].active = false;
                    break;
                }
            }
        }
    }
    for(int p = 0; p < ENEMY_PROJECTILES_MAX; ++p) {
        if(state->enemy_projectiles[p].active) {
            int projectileCenterX = state->enemy_projectiles[p].position.x + 2;
            int projectileCenterY = state->enemy_projectiles[p].position.y + 4;
            int playerCenterX = state->player.position.x + icon_get_width(&I_yapinvader) / 2;
            int playerCenterY = state->player.position.y + icon_get_height(&I_yapinvader) / 2;

            if(abs(projectileCenterX - playerCenterX) < (5 - playerHitboxMargin) &&
               abs(projectileCenterY - playerCenterY) < (5 - playerHitboxMargin)) {
                deactivate_all_enemies(&game_state);
                state->game_over = true;
                state->enemy_projectiles[p].active = false;
            }
        }
    }
    for(int p = 0; p < ENEMY_PROJECTILES_MAX; ++p) {
        if(state->enemy_projectiles[p].active) {
            for(int b = 0; b < BARRIERS_MAX; ++b) {
                if(state->barriers[b].active &&
                   abs(state->enemy_projectiles[p].position.x - state->barriers[b].position.x) <
                       (BARRIER_WIDTH / 2 + PROJECTILE_WIDTH / 2) &&
                   (state->enemy_projectiles[p].position.y + PROJECTILE_HEIGHT >=
                    state->barriers[b].position.y) &&
                   (state->enemy_projectiles[p].position.y <=
                    state->barriers[b].position.y + BARRIER_HEIGHT)) {
                    state->enemy_projectiles[p].active = false;
                    break;
                }
            }
        }
    }
}

bool all_enemies_destroyed(GameState* state) {
    for(int i = 0; i < ENEMIES_MAX; ++i) {
        if(state->enemies[i].active) {
            return false;
        }
    }
    return true;
}

void render_game_over_screen(Canvas* canvas, GameState* state) {
    const int32_t center = canvas_width(canvas) / 2;
    const int32_t top = canvas_height(canvas) / 2 - 20;
    char score_text[36];

    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, center, top, AlignCenter, AlignTop, L10N(GameOver));
    canvas_set_font(canvas, FontSecondary);
    snprintf(score_text, sizeof(score_text), L10N(Score), state->score);
    canvas_draw_str_aligned(canvas, center, top + 14, AlignCenter, AlignTop, score_text);
    elements_multiline_text_aligned(
        canvas, center, top + 28, AlignCenter, AlignTop, L10N(Restart));
}

void deactivate_all_enemies(GameState* state) {
    for(int i = 0; i < ENEMIES_MAX; ++i) {
        state->enemies[i].active = false;
    }
}

void update_game_state(GameState* state) {
    static int shoot_counter = 0;
    for(int i = 0; i < PROJECTILES_MAX; ++i) {
        if(state->projectiles[i].active) {
            state->projectiles[i].position.y -= 2;
            if(state->projectiles[i].position.y < 0) {
                state->projectiles[i].active = false;
                state->projectiles_count--;
            }
        }
    }

    if(++shoot_counter >= 30) {
        enemy_shoot(state);
        shoot_counter = 0;
    }

    for(int i = 0; i < ENEMIES_MAX; ++i) {
        if(state->enemies[i].active) {
            if(abs(state->enemies[i].position.x - state->player.position.x) < 10 &&
               abs(state->enemies[i].position.y - state->player.position.y) < 10) {
                deactivate_all_enemies(state);
                state->game_over = true;
                return;
            }
        }
    }

    for(int p = 0; p < ENEMY_PROJECTILES_MAX; ++p) {
        if(state->enemy_projectiles[p].active) {
            state->enemy_projectiles[p].position.y += 2;
            if(state->enemy_projectiles[p].position.y > 128) {
                state->enemy_projectiles[p].active = false;
                state->enemy_projectiles_count--;
            }
        }
    }

    if(all_enemies_destroyed(state)) {
        initialize_enemies(state);
    }

    update_enemy_positions(state);
    handle_collisions(state);
}

void render_callback(Canvas* const canvas, void* ctx) {
    GameState* state = (GameState*)ctx;
    if(!canvas || !state) return;
    if(state->game_over) {
        render_game_over_screen(canvas, state);
        return;
    }

    canvas_clear(canvas);
    canvas_draw_icon(canvas, state->player.position.x, state->player.position.y, &I_yapinvader);
    for(int i = 0; i < PROJECTILES_MAX; ++i) {
        if(state->projectiles[i].active) {
            canvas_draw_circle(
                canvas, state->projectiles[i].position.x, state->projectiles[i].position.y, 1);
        }
    }
    for(int i = 0; i < ENEMIES_MAX; ++i) {
        if(state->enemies[i].active) {
            canvas_draw_xbm(
                canvas,
                state->enemies[i].position.x,
                state->enemies[i].position.y,
                ENEMY_WIDTH,
                ENEMY_HEIGHT,
                enemy_sprite);
        }
    }
    for(int i = 0; i < BARRIERS_MAX; ++i) {
        if(state->barriers[i].active) {
            canvas_draw_rbox(
                canvas, state->barriers[i].position.x, state->barriers[i].position.y, 10, 3, 1);
        }
    }
    for(int i = 0; i < ENEMY_PROJECTILES_MAX; ++i) {
        if(state->enemy_projectiles[i].active) {
            canvas_draw_rbox(
                canvas,
                state->enemy_projectiles[i].position.x - 1,
                state->enemy_projectiles[i].position.y - 4,
                4,
                8,
                1);
        }
    }

    char score_text[36];
    snprintf(score_text, sizeof(score_text), L10N(Score), state->score);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, canvas_width(canvas), HUD_HEIGHT);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, canvas_width(canvas) / 2, 1, AlignCenter, AlignTop, score_text);
}

static void input_callback(InputEvent* input_event, void* ctx) {
    GameState* state = (GameState*)ctx;
    if(!state) return;

    if(input_event->key == InputKeyBack && input_event->type == InputTypeShort) {
        state->running = false;
        return;
    }

    if(state->game_over) {
        if(input_event->key == InputKeyOk && input_event->type == InputTypeShort) {
            game_state_init(state);
            initialize_enemies(state);
            state->game_over = false;
        }
    } else {
        handle_input(state, input_event);
    }
    if(input_event->type == InputTypePress) {
        switch(input_event->key) {
        case InputKeyLeft:
            leftKeyPressed = true;
            break;
        case InputKeyRight:
            rightKeyPressed = true;
            break;
        default:
            break;
        }
    }

    if(input_event->type == InputTypeRelease) {
        switch(input_event->key) {
        case InputKeyLeft:
            leftKeyPressed = false;
            break;
        case InputKeyRight:
            rightKeyPressed = false;
            break;
        default:
            break;
        }
    }
}

void update_player_position(GameState* state) {
    if(leftKeyPressed) {
        state->player.position.x =
            (state->player.position.x - 1) > 0 ? state->player.position.x - 1 : 0;
    }
    if(rightKeyPressed) {
        state->player.position.x =
            MIN(state->player.position.x + 1, DISPLAY_WIDTH - (int)icon_get_width(&I_yapinvader));
    }
}

int32_t yapinvaders_app(void) {
    Gui* gui = furi_record_open(RECORD_GUI);
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, render_callback, &game_state);
    view_port_input_callback_set(view_port, input_callback, &game_state);
    game_state_init(&game_state);
    initialize_enemies(&game_state);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    while(game_state.running) {
        furi_delay_ms(30);
        if(!game_state.running) break;
        if(game_state.game_over) {
            if(game_state.waiting_for_restart) {
                game_state_init(&game_state);
                initialize_enemies(&game_state);
                game_state.waiting_for_restart = false;
            }
        } else {
            update_player_position(&game_state);
            update_game_state(&game_state);
            view_port_update(view_port);
        }
    }

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);

    return 0;
}
