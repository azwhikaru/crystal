#include <furi.h>
#include <gui/gui.h>

#include <input/input.h>
#include <stdlib.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define TOTAL_PIXELS  SCREEN_WIDTH* SCREEN_HEIGHT

typedef enum {
    EventTypeTick,
    EventTypeKey,
} EventType;

typedef struct {
    EventType type;
    InputEvent input;
} AppEvent;

typedef struct {
    FuriMutex* mutex;
} State;

unsigned char new[TOTAL_PIXELS] = {};
unsigned char old[TOTAL_PIXELS] = {};
unsigned char* fields[] = {new, old};

int current = 0;
int next = 1;

unsigned char get_cell(int x, int y) {
    if(x < 0 || x >= SCREEN_WIDTH) return 0;
    if(y < 0 || y >= SCREEN_HEIGHT) return 0;

    int pix = (y * SCREEN_WIDTH) + x;
    return fields[current][pix];
}

int count_neighbors(int x, int y) {
    return get_cell(x + 1, y - 1) + get_cell(x - 1, y - 1) + get_cell(x - 1, y + 1) +
           get_cell(x + 1, y + 1) + get_cell(x + 1, y) + get_cell(x - 1, y) + get_cell(x, y - 1) +
           get_cell(x, y + 1);
}

static void seed_field(void) {
    for(int i = 0; i < TOTAL_PIXELS; ++i) {
        fields[current][i] = (rand() % 4) == 0;
    }
}

static void update_field(void) {
    bool alive = false;
    for(int i = 0; i < TOTAL_PIXELS; ++i) {
        const int x = i % SCREEN_WIDTH;
        const int y = i / SCREEN_WIDTH;
        const int neighbors = count_neighbors(x, y);
        const bool cell = neighbors == 3 || (neighbors == 2 && get_cell(x, y));
        fields[next][i] = cell;
        alive |= cell;
    }

    const int previous = current;
    current = next;
    next = previous;
    if(!alive) seed_field();
}

static void input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;

    AppEvent event = {.type = EventTypeKey, .input = *input_event};
    furi_message_queue_put(event_queue, &event, 0);
}

static void render_callback(Canvas* canvas, void* ctx) {
    //furi_assert(ctx);
    State* state = ctx;
    furi_mutex_acquire(state->mutex, FuriWaitForever);

    canvas_clear(canvas);

    for(int i = 0; i < TOTAL_PIXELS; ++i) {
        int x = i % SCREEN_WIDTH;
        int y = (int)(i / SCREEN_WIDTH);
        if(fields[current][i] == 1) canvas_draw_dot(canvas, x, y);
    }
    furi_mutex_release(state->mutex);
}

int32_t game_of_life_app(void* p) {
    UNUSED(p);
    srand(DWT->CYCCNT);

    FuriMessageQueue* event_queue = furi_message_queue_alloc(1, sizeof(AppEvent));
    furi_check(event_queue);

    State* _state = malloc(sizeof(State));

    _state->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!_state->mutex) {
        printf("cannot create mutex\r\n");
        furi_message_queue_free(event_queue);
        free(_state);
        return 255;
    }

    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, render_callback, _state);
    view_port_input_callback_set(view_port, input_callback, event_queue);

    Gui* gui = furi_record_open(RECORD_GUI);
    seed_field();
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    AppEvent event;
    for(bool processing = true; processing;) {
        FuriStatus event_status = furi_message_queue_get(event_queue, &event, 25);
        furi_mutex_acquire(_state->mutex, FuriWaitForever);

        if(event_status == FuriStatusOk && event.type == EventTypeKey &&
           event.input.type == InputTypePress) {
            if(event.input.key == InputKeyBack) {
                // furiac_exit(NULL);
                processing = false;
                furi_mutex_release(_state->mutex);
                break;
            }
        }

        update_field();

        furi_mutex_release(_state->mutex);
        view_port_update(view_port);
    }

    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(view_port);
    furi_message_queue_free(event_queue);
    furi_mutex_free(_state->mutex);
    free(_state);

    return 0;
}
