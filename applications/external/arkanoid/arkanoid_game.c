#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <gui/view.h>
#include <stdlib.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <dolphin/dolphin.h>

#define TAG "Arkanoid"

#define FLIPPER_LCD_WIDTH  128
#define FLIPPER_LCD_HEIGHT 64
#define MAX_SPEED          3
#define HUD_HEIGHT         13
#define PADDLE_WIDTH       11
#define BALL_SIZE          2

typedef struct {
    //Brick Bounds used in collision detection
    int leftBrick;
    int rightBrick;
    int topBrick;
    int bottomBrick;
    bool isHit[4][13]; //Array of if bricks are hit or not
} BrickState;

typedef struct {
    int dx; //Initial movement of ball
    int dy; //Initial movement of ball
    int xb; //Balls starting possition
    int yb; //Balls starting possition
    bool released; //If the ball has been released by the player
    //Ball Bounds used in collision detection
    int leftBall;
    int rightBall;
    int topBall;
    int bottomBall;
} BallState;

typedef struct {
    FuriMutex* mutex;
    BallState ball_state;
    BrickState brick_state;
    NotificationApp* notify;
    unsigned int COLUMNS; //Columns of bricks
    unsigned int ROWS; //Rows of bricks
    int xPaddle; //X position of paddle
    bool bounced; //Used to fix double bounce glitch
    int lives; //Amount of lives
    int level; //Current level
    unsigned int score; //Score for the game
    unsigned int brickCount; //Amount of bricks hit
    uint32_t tick; // Simulation frame
    int speed; // Ball speed
} ArkanoidState;

static const NotificationSequence sequence_short_sound = {
    &message_note_c5,
    &message_delay_50,
    &message_sound_off,
    NULL,
};

static bool move_ball(ArkanoidState* st) {
    st->tick++;

    const uint32_t current_speed = MAX_SPEED + 1 - st->speed;
    if(!st->ball_state.released) {
        st->ball_state.xb = st->xPaddle + PADDLE_WIDTH / 2;
        return false;
    }
    if(st->tick % current_speed != 0 && st->tick % (current_speed + 1) != 0) {
        return false;
    }

    bool hit_brick = false;
    //Move ball
    if(abs(st->ball_state.dx) == 2) {
        st->ball_state.xb += st->ball_state.dx / 2;
        // 2x speed is really 1.5 speed
        if((st->tick / current_speed) % 2 == 0) st->ball_state.xb += st->ball_state.dx / 2;
    } else {
        st->ball_state.xb += st->ball_state.dx;
    }
    st->ball_state.yb = st->ball_state.yb + st->ball_state.dy;

    // Bounce off the roof below the scoreboard.
    if(st->ball_state.yb <= HUD_HEIGHT) {
        st->ball_state.yb = HUD_HEIGHT;
        st->ball_state.dy = 1;
    }

    if(st->ball_state.yb >= FLIPPER_LCD_HEIGHT) {
        st->xPaddle = 54;
        st->ball_state.xb = st->xPaddle + PADDLE_WIDTH / 2;
        st->ball_state.yb = FLIPPER_LCD_HEIGHT - BALL_SIZE - 1;
        st->ball_state.released = false;
        st->lives--;
        return false;
    }

    //Bounce off left side
    if(st->ball_state.xb <= 0) {
        st->ball_state.xb = 2;
        st->ball_state.dx = -st->ball_state.dx;
    }

    //Bounce off right side
    if(st->ball_state.xb >= FLIPPER_LCD_WIDTH - BALL_SIZE) {
        st->ball_state.xb = FLIPPER_LCD_WIDTH - BALL_SIZE;
        st->ball_state.dx = -st->ball_state.dx;
        // arduboy.tunes.tone(523, 250);
    }

    //Bounce off paddle
    if(st->ball_state.xb + 1 >= st->xPaddle && st->ball_state.xb < st->xPaddle + PADDLE_WIDTH &&
       st->ball_state.yb + 2 >= FLIPPER_LCD_HEIGHT - 1 &&
       st->ball_state.yb <= FLIPPER_LCD_HEIGHT) {
        st->ball_state.dy = -st->ball_state.dy;
        const int spin = (st->ball_state.xb - (st->xPaddle + 6)) / 3;
        if(spin) {
            st->ball_state.dx = spin;
        }
    }

    st->ball_state.leftBall = st->ball_state.xb;
    st->ball_state.rightBall = st->ball_state.xb + BALL_SIZE;
    st->ball_state.topBall = st->ball_state.yb;
    st->ball_state.bottomBall = st->ball_state.yb + BALL_SIZE;

    //Bounce off Bricks
    for(unsigned int row = 0; row < st->ROWS; row++) {
        for(unsigned int column = 0; column < st->COLUMNS; column++) {
            if(!st->brick_state.isHit[row][column]) {
                //Sets Brick bounds
                st->brick_state.leftBrick = 10 * column;
                st->brick_state.rightBrick = 10 * column + 10;
                st->brick_state.topBrick = HUD_HEIGHT + 6 * row + 1;
                st->brick_state.bottomBrick = HUD_HEIGHT + 6 * row + 7;

                //If A collison has occured
                if(st->ball_state.topBall <= st->brick_state.bottomBrick &&
                   st->ball_state.bottomBall >= st->brick_state.topBrick &&
                   st->ball_state.leftBall <= st->brick_state.rightBrick &&
                   st->ball_state.rightBall >= st->brick_state.leftBrick) {
                    st->score += st->level;
                    hit_brick = true;
                    st->brickCount++;
                    st->brick_state.isHit[row][column] = true;

                    //Vertical collision
                    if(st->ball_state.bottomBall > st->brick_state.bottomBrick ||
                       st->ball_state.topBall < st->brick_state.topBrick) {
                        //Only bounce once each ball move
                        if(!st->bounced) {
                            st->ball_state.dy = -st->ball_state.dy;
                            st->ball_state.yb += st->ball_state.dy;
                            st->bounced = true;
                        }
                    }

                    //Hoizontal collision
                    if(st->ball_state.leftBall < st->brick_state.leftBrick ||
                       st->ball_state.rightBall > st->brick_state.rightBrick) {
                        //Only bounce once brick each ball move
                        if(!st->bounced) {
                            st->ball_state.dx = -st->ball_state.dx;
                            st->ball_state.xb += st->ball_state.dx;
                            st->bounced = true;
                        }
                    }
                }
            }
        }
    }

    st->bounced = false;
    return hit_brick;
}

static void draw_scoreboard(Canvas* canvas, const ArkanoidState* state) {
    for(int32_t life = 0; life < state->lives; life++) {
        canvas_draw_box(canvas, 3 + life * 4, 5, 2, 2);
    }

    char text[16];
    snprintf(text, sizeof(text), "%u", state->score);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, FLIPPER_LCD_WIDTH - 2, 1, AlignRight, AlignTop, text);
}

static void reset_level(ArkanoidState* state) {
    state->xPaddle = 54;
    state->ball_state.xb = state->xPaddle + PADDLE_WIDTH / 2;
    state->ball_state.yb = FLIPPER_LCD_HEIGHT - BALL_SIZE - 1;
    state->brickCount = 0;
    state->ball_state.released = false;
    memset(state->brick_state.isHit, 0, sizeof(state->brick_state.isHit));
}

static void arkanoid_state_init(ArkanoidState* arkanoid_state) {
    // Init notification
    arkanoid_state->notify = furi_record_open(RECORD_NOTIFICATION);

    // Set the initial game state
    arkanoid_state->COLUMNS = 13;
    arkanoid_state->ROWS = 4;
    arkanoid_state->ball_state.dx = -1;
    arkanoid_state->ball_state.dy = -1;
    arkanoid_state->speed = 2;
    arkanoid_state->bounced = false;
    arkanoid_state->lives = 3;
    arkanoid_state->level = 1;
    arkanoid_state->score = 0;
    arkanoid_state->tick = 0;
    reset_level(arkanoid_state);
}

static void arkanoid_draw_callback(Canvas* const canvas, void* ctx) {
    furi_assert(ctx);
    ArkanoidState* state = ctx;
    furi_mutex_acquire(state->mutex, FuriWaitForever);

    draw_scoreboard(canvas, state);
    for(unsigned int row = 0; row < state->ROWS; row++) {
        for(unsigned int column = 0; column < state->COLUMNS; column++) {
            if(!state->brick_state.isHit[row][column]) {
                canvas_draw_frame(canvas, 10 * column, HUD_HEIGHT + 2 + 6 * row, 8, 4);
            }
        }
    }
    canvas_draw_box(canvas, state->xPaddle, FLIPPER_LCD_HEIGHT - 1, PADDLE_WIDTH, 1);
    canvas_draw_box(canvas, state->ball_state.xb, state->ball_state.yb, BALL_SIZE, BALL_SIZE);

    furi_mutex_release(state->mutex);
}

static void arkanoid_input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;

    if(input_event->type != InputTypePress && input_event->type != InputTypeLong &&
       input_event->type != InputTypeRepeat) {
        return;
    }

    furi_message_queue_put(event_queue, input_event, 0);
}

int32_t arkanoid_game_app(void* p) {
    UNUSED(p);
    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));

    ArkanoidState* arkanoid_state = malloc(sizeof(ArkanoidState));
    arkanoid_state->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!arkanoid_state->mutex) {
        FURI_LOG_E(TAG, "Cannot create mutex\r\n");
        free(arkanoid_state);
        furi_message_queue_free(event_queue);
        return 255;
    }
    arkanoid_state_init(arkanoid_state);

    // Set system callbacks
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, arkanoid_draw_callback, arkanoid_state);
    view_port_input_callback_set(view_port, arkanoid_input_callback, event_queue);

    // Open GUI and register view_port
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    // Call dolphin deed on game start
    dolphin_deed(DolphinDeedPluginGameStart);

    const uint32_t frame_period = furi_kernel_get_tick_frequency() / 22;
    uint32_t last_frame = furi_get_tick();
    InputEvent input;
    for(bool processing = true; processing;) {
        const uint32_t elapsed = furi_get_tick() - last_frame;
        const uint32_t wait = elapsed < frame_period ? frame_period - elapsed : 0;
        const bool has_input = furi_message_queue_get(event_queue, &input, wait) == FuriStatusOk;
        const uint32_t now = furi_get_tick();
        const bool advance_frame = now - last_frame >= frame_period;

        bool hit_brick = false;
        furi_mutex_acquire(arkanoid_state->mutex, FuriWaitForever);
        if(has_input) {
            switch(input.key) {
            case InputKeyBack:
                processing = false;
                break;
            case InputKeyRight:
                arkanoid_state->xPaddle =
                    MIN(arkanoid_state->xPaddle + 8, FLIPPER_LCD_WIDTH - PADDLE_WIDTH);
                break;
            case InputKeyLeft:
                arkanoid_state->xPaddle = MAX(0, arkanoid_state->xPaddle - 8);
                break;
            case InputKeyUp:
                if(arkanoid_state->speed < MAX_SPEED) {
                    arkanoid_state->speed++;
                }
                break;
            case InputKeyDown:
                if(arkanoid_state->speed > 1) {
                    arkanoid_state->speed--;
                }
                break;
            case InputKeyOk:
                if(!arkanoid_state->ball_state.released) {
                    arkanoid_state->ball_state.released = true;
                    arkanoid_state->ball_state.dx = (rand() % 2) ? 1 : -1;
                    arkanoid_state->ball_state.dy = -1;
                }
                break;
            default:
                break;
            }
        }
        if(advance_frame) {
            last_frame = now;
            hit_brick = move_ball(arkanoid_state);
            if(arkanoid_state->brickCount == arkanoid_state->ROWS * arkanoid_state->COLUMNS) {
                arkanoid_state->level++;
                reset_level(arkanoid_state);
            } else if(arkanoid_state->lives == 0) {
                arkanoid_state->lives = 3;
                arkanoid_state->score = 0;
                reset_level(arkanoid_state);
            }
        }
        furi_mutex_release(arkanoid_state->mutex);

        if(hit_brick) {
            notification_message(arkanoid_state->notify, &sequence_short_sound);
        }
        if(advance_frame || has_input) {
            view_port_update(view_port);
        }
    }
    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    view_port_free(view_port);
    furi_mutex_free(arkanoid_state->mutex);

    free(arkanoid_state);
    furi_message_queue_free(event_queue);

    return 0;
}
