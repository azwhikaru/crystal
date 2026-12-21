#include <furi.h>
#include <gui/gui.h>
#include <locale/locale_strings.h>
#include <input/input.h>
#include <stdlib.h>
#include <dolphin/dolphin.h>

//ORIGINAL REPO: https://github.com/Dooskington/flipperzero-zombiez
//AUTHORS: https://github.com/Dooskington | https://github.com/DevMilanIan

#include "zombiez.h"

#define ZOMBIES_MAX     3
#define ZOMBIES_WIDTH   5
#define ZOMBIES_HEIGHT  8
#define PROJECTILES_MAX 10

#define MIN_Y          6
#define MAX_Y          58
#define WALL_X         16
#define PLAYER_START_X 8
#define PLAYER_START_Y (MAX_Y - MIN_Y) / 2

typedef enum {
    EventTypeTick,
    EventTypeKey,
} EventType;

typedef struct {
    EventType type;
    InputEvent input;
} PluginEvent;

typedef enum {
    GameStatePlaying,
    GameStateGameOver
} GameState;

typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    Point position;
    int hp;
} Player;

typedef struct {
    Point position;
} Zombie;

typedef struct {
    Point position;
} Projectile;

typedef struct {
    FuriMutex* mutex;
    GameState game_state;
    Player player;

    Zombie* zombies[ZOMBIES_MAX];
    bool move_zombies;

    size_t shots_fired;
    Projectile* projectiles[PROJECTILES_MAX];

    uint16_t score;
    bool input_shoot;
} PluginState;

static void render_callback(Canvas* const canvas, void* ctx) {
    furi_assert(ctx);
    const PluginState* plugin_state = ctx;
    furi_mutex_acquire(plugin_state->mutex, FuriWaitForever);

    canvas_draw_frame(canvas, 0, 0, 128, 64);

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(
        canvas,
        plugin_state->player.position.x,
        plugin_state->player.position.y,
        AlignCenter,
        AlignCenter,
        L10N(Marker));

    canvas_draw_line(canvas, WALL_X, 0, WALL_X, 63);
    canvas_draw_line(canvas, WALL_X + 2, 4, WALL_X + 2, 59);

    for(int i = 0; i < PROJECTILES_MAX; ++i) {
        Projectile* p = plugin_state->projectiles[i];
        if(p != NULL) {
            canvas_draw_disc(canvas, p->position.x, p->position.y, 3);
        }
    }

    for(int i = 0; i < ZOMBIES_MAX; ++i) {
        Zombie* z = plugin_state->zombies[i];
        if(z != NULL) {
            for(int h = 0; h < ZOMBIES_HEIGHT; h++) {
                for(int w = 0; w < ZOMBIES_WIDTH; w++) {
                    // Switch animation
                    int zIdx = 0;
                    if(z->position.x % 2 == 0) {
                        zIdx = 1;
                    }

                    // Draw zombie pixels
                    if(zombie_array[zIdx][h][w] == 1) {
                        int x = z->position.x + w;
                        int y = z->position.y + h;

                        canvas_draw_dot(canvas, x, y);
                    }
                }
            }
        }
    }

    if(plugin_state->game_state == GameStatePlaying) {
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, 22, 1, 72, 13);
        canvas_draw_box(canvas, 94, 1, 33, 13);
        canvas_draw_box(canvas, 83, 52, 44, 11);
        canvas_set_color(canvas, ColorBlack);
        canvas_set_font(canvas, FontSecondary);

        if(plugin_state->shots_fired == PROJECTILES_MAX) {
            canvas_draw_str_aligned(canvas, 24, 2, AlignLeft, AlignTop, L10N(Reload));
        } else {
            for(size_t i = 0; i < PROJECTILES_MAX - plugin_state->shots_fired; i++) {
                canvas_draw_box(canvas, 24 + 4 * i, 6, 2, 4);
            }
        }

        const int health_step = MIN((plugin_state->player.hp + 4) / 5, 4);
        for(int y = 0; y < 5; y++) {
            for(int x = 0; x < 5; x++) {
                if(heart_array[4 - health_step][y][x]) canvas_draw_dot(canvas, 124 - x, 56 + y);
            }
        }

        char value[8];
        snprintf(value, sizeof(value), "%u", (unsigned)plugin_state->player.hp);
        canvas_draw_str_aligned(canvas, 118, 62, AlignRight, AlignBottom, value);
        snprintf(value, sizeof(value), "%u", (unsigned)plugin_state->score);
        canvas_draw_str_aligned(canvas, 126, 2, AlignRight, AlignTop, value);
    } else {
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_rbox(canvas, 10, 8, 108, 48, 3);
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_rframe(canvas, 10, 8, 108, 48, 3);

        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 13, AlignCenter, AlignTop, L10N(GameOver));

        canvas_set_font(canvas, FontSecondary);
        char result[36];
        snprintf(result, sizeof(result), L10N(Score), (unsigned)plugin_state->score);
        canvas_draw_str_aligned(canvas, 64, 27, AlignCenter, AlignTop, result);
        canvas_draw_str_aligned(canvas, 64, 41, AlignCenter, AlignTop, L10N(Restart));
    }

    furi_mutex_release(plugin_state->mutex);
}

static void input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;

    PluginEvent event = {.type = EventTypeKey, .input = *input_event};
    furi_message_queue_put(event_queue, &event, FuriWaitForever);
}

static void tick(PluginState* state) {
    if(state->game_state != GameStatePlaying) return;

    if(state->input_shoot && state->shots_fired < PROJECTILES_MAX) {
        for(size_t i = 0; i < PROJECTILES_MAX; i++) {
            if(!state->projectiles[i]) {
                Projectile* shot = malloc(sizeof(Projectile));
                shot->position = state->player.position;
                state->projectiles[i] = shot;
                state->shots_fired++;
                break;
            }
        }
    }
    state->input_shoot = false;

    for(size_t i = 0; i < PROJECTILES_MAX; i++) {
        Projectile* shot = state->projectiles[i];
        if(!shot) continue;

        shot->position.x += 2;
        for(size_t j = 0; j < ZOMBIES_MAX; j++) {
            Zombie* zombie = state->zombies[j];
            if(!zombie) continue;
            const int dx = zombie->position.x - shot->position.x;
            const int dy = zombie->position.y - shot->position.y;
            if(abs(dx) <= 2 && dy >= -6 && dy <= 4) {
                free(zombie);
                state->zombies[j] = NULL;
                state->score++;
            }
        }

        if(shot->position.x >= 128) {
            free(shot);
            state->projectiles[i] = NULL;
        }
    }

    state->move_zombies = !state->move_zombies;
    for(size_t i = 0; i < ZOMBIES_MAX; i++) {
        Zombie* zombie = state->zombies[i];
        if(!zombie) {
            zombie = malloc(sizeof(Zombie));
            zombie->position.x = 126;
            zombie->position.y = MIN_Y + rand() % (MAX_Y - MIN_Y);
            state->zombies[i] = zombie;
        } else if(zombie->position.x <= WALL_X) {
            free(zombie);
            state->zombies[i] = NULL;
            if(state->player.hp == 0) {
                state->game_state = GameStateGameOver;
                return;
            }
            state->player.hp--;
        } else if(state->move_zombies) {
            zombie->position.x--;
        }
    }
}

static void zombiez_clear_actors(PluginState* state) {
    for(size_t i = 0; i < ZOMBIES_MAX; i++) {
        free(state->zombies[i]);
        state->zombies[i] = NULL;
    }
    for(size_t i = 0; i < PROJECTILES_MAX; i++) {
        free(state->projectiles[i]);
        state->projectiles[i] = NULL;
    }
}

static void timer_callback(void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;
    PluginEvent event = {.type = EventTypeTick};
    furi_message_queue_put(event_queue, &event, 0);
}

static void zombiez_state_init(PluginState* const plugin_state) {
    plugin_state->player.position.x = PLAYER_START_X;
    plugin_state->player.position.y = PLAYER_START_Y;
    plugin_state->player.hp = 20;

    plugin_state->shots_fired = 0;
    plugin_state->move_zombies = false;
    plugin_state->score = 0;

    for(int i = 0; i < PROJECTILES_MAX; i++) {
        plugin_state->projectiles[i] = NULL;
    }

    for(int i = 0; i < ZOMBIES_MAX; i++) {
        plugin_state->zombies[i] = NULL;
    }

    plugin_state->game_state = GameStatePlaying;
    plugin_state->input_shoot = false;
}

int32_t zombiez_game_app(void* p) {
    UNUSED(p);
    uint32_t return_code = 0;
    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(PluginEvent));

    PluginState* plugin_state = malloc(sizeof(PluginState));
    zombiez_state_init(plugin_state);

    plugin_state->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!plugin_state->mutex) {
        FURI_LOG_E("Zombiez", "cannot create mutex\r\n");
        return_code = 255;
        goto free_and_exit;
    }

    // Set system callbacks
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, render_callback, plugin_state);
    view_port_input_callback_set(view_port, input_callback, event_queue);

    FuriTimer* timer = furi_timer_alloc(timer_callback, FuriTimerTypePeriodic, event_queue);
    furi_timer_start(timer, furi_kernel_get_tick_frequency() / 22);

    // Open GUI and register view_port
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    // Call dolphin deed on game start
    dolphin_deed(DolphinDeedPluginGameStart);

    PluginEvent event;
    bool isRunning = true;
    while(isRunning) {
        FuriStatus event_status = furi_message_queue_get(event_queue, &event, 100);
        furi_mutex_acquire(plugin_state->mutex, FuriWaitForever);
        if(event_status == FuriStatusOk) {
            if(event.type == EventTypeKey) {
                if(event.input.type == InputTypePress) {
                    switch(event.input.key) {
                    case InputKeyUp:
                        if(plugin_state->player.position.y > MIN_Y &&
                           plugin_state->game_state == GameStatePlaying) {
                            plugin_state->player.position.y--;
                        }
                        break;
                    case InputKeyDown:
                        if(plugin_state->player.position.y < MAX_Y &&
                           plugin_state->game_state == GameStatePlaying) {
                            plugin_state->player.position.y++;
                        }
                        break;
                    case InputKeyOk:
                        if(plugin_state->shots_fired < PROJECTILES_MAX &&
                           plugin_state->game_state == GameStatePlaying) {
                            plugin_state->input_shoot = true;
                        }
                        break;
                    case InputKeyBack:
                        break;
                    default:
                        break;
                    }
                } else if(
                    event.input.type == InputTypeRepeat &&
                    plugin_state->game_state == GameStatePlaying) {
                    switch(event.input.key) {
                    case InputKeyUp:
                        plugin_state->player.position.y =
                            MAX(MIN_Y, plugin_state->player.position.y - 4);
                        break;
                    case InputKeyDown:
                        plugin_state->player.position.y =
                            MIN(MAX_Y, plugin_state->player.position.y + 4);
                        break;
                    default:
                        break;
                    }
                } else if(event.input.type == InputTypeLong) {
                    if(event.input.key == InputKeyOk) {
                        if(plugin_state->game_state == GameStateGameOver) {
                            zombiez_clear_actors(plugin_state);
                            zombiez_state_init(plugin_state);
                        } else if(plugin_state->shots_fired >= PROJECTILES_MAX) {
                            plugin_state->shots_fired = 0;
                            plugin_state->player.hp++;
                        }
                    } else if(event.input.key == InputKeyBack) {
                        isRunning = false;
                    }
                }
            } else if(event.type == EventTypeTick) {
                tick(plugin_state);
            }
        }

        furi_mutex_release(plugin_state->mutex);
        view_port_update(view_port);
    }

    furi_timer_free(timer);
    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(view_port);
    furi_mutex_free(plugin_state->mutex);

free_and_exit:
    zombiez_clear_actors(plugin_state);
    free(plugin_state);
    furi_message_queue_free(event_queue);

    return return_code;
}
