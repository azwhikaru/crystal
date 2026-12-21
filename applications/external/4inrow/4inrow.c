#include <stdio.h>
#include <furi.h>
#include <gui/gui.h>
#include <gui/elements.h>
#include <locale/locale_strings.h>
#include <input/input.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <dolphin/dolphin.h>

static int matrix[6][7] = {0};
static int cursorx = 3;
static int player = 1;
static unsigned score_x;
static unsigned score_o;

typedef struct {
    FuriMutex* mutex;
    FuriString* text;
} FourInRowState;

void init() {
    for(size_t i = 0; i < 6; i++) {
        for(size_t j = 0; j < 7; j++) {
            matrix[i][j] = 0;
        }
    }
    cursorx = 3;
    player = 1;
}

const NotificationSequence end = {
    &message_vibro_on,

    &message_note_ds4,
    &message_delay_10,
    &message_sound_off,
    &message_delay_10,

    &message_note_ds4,
    &message_delay_10,
    &message_sound_off,
    &message_delay_10,

    &message_note_ds4,
    &message_delay_10,
    &message_sound_off,
    &message_delay_10,

    &message_vibro_off,
    NULL,
};

int next_height(int x) {
    if(matrix[0][x] != 0) {
        return -1;
    }
    for(size_t y = 1; y < 6; y++) {
        if(matrix[y][x] != 0) {
            return y - 1;
        }
    }
    return 5;
}

int wincheck() {
    for(size_t y = 0; y <= 2; y++) {
        for(size_t x = 0; x <= 6; x++) {
            if(matrix[y][x] != 0 && matrix[y][x] == matrix[y + 1][x] &&
               matrix[y][x] == matrix[y + 2][x] && matrix[y][x] == matrix[y + 3][x]) {
                return matrix[y][x];
            }
        }
    }

    for(size_t y = 0; y <= 5; y++) {
        for(size_t x = 0; x <= 3; x++) {
            if(matrix[y][x] != 0 && matrix[y][x] == matrix[y][x + 1] &&
               matrix[y][x] == matrix[y][x + 2] && matrix[y][x] == matrix[y][x + 3]) {
                return matrix[y][x];
            }
        }
    }

    for(size_t y = 0; y <= 2; y++) {
        for(size_t x = 0; x <= 3; x++) {
            if(matrix[y][x] != 0 && matrix[y][x] == matrix[y + 1][x + 1] &&
               matrix[y][x] == matrix[y + 2][x + 2] && matrix[y][x] == matrix[y + 3][x + 3]) {
                return matrix[y][x];
            }
        }
    }

    for(size_t y = 3; y <= 5; y++) {
        for(size_t x = 0; x <= 3; x++) {
            if(matrix[y][x] != 0 && matrix[y][x] == matrix[y - 1][x + 1] &&
               matrix[y][x] == matrix[y - 2][x + 2] && matrix[y][x] == matrix[y - 3][x + 3]) {
                return matrix[y][x];
            }
        }
    }

    bool tf = true;
    for(size_t y = 0; y < 6; y++) {
        for(size_t x = 0; x < 7; x++) {
            if(matrix[y][x] == 0) {
                tf = false;
            }
        }
    }
    if(tf) {
        return 0;
    }

    return -1;
}

static void draw_callback(Canvas* canvas, void* ctx) {
    furi_assert(ctx);
    const FourInRowState* fourinrow_state = ctx;

    furi_mutex_acquire(fourinrow_state->mutex, FuriWaitForever);
    canvas_clear(canvas);

    const int winner = wincheck();
    FuriString* text = fourinrow_state->text;
    canvas_set_font(canvas, FontPrimary);
    if(winner >= 0) {
        if(winner == 0) {
            furi_string_set(text, L10N(Draw));
        } else {
            furi_string_printf(text, L10N(Win), winner == 1 ? 'X' : 'O');
        }
        elements_scrollable_text_line_centered(
            canvas, 64, 31, 122, text, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
        elements_button_center(canvas, L10N(Next));
        furi_mutex_release(fourinrow_state->mutex);
        return;
    }

    const int landing_row = MAX(0, next_height(cursorx));
    for(int row = 0; row < 6; row++) {
        for(int column = 0; column < 7; column++) {
            const int x = 3 + column * 10;
            const int y = 2 + row * 10;
            if(column == cursorx && row == landing_row) canvas_draw_rframe(canvas, x, y, 9, 9, 2);
            if(matrix[row][column] == 1) {
                canvas_draw_line(canvas, x + 2, y + 2, x + 6, y + 6);
                canvas_draw_line(canvas, x + 6, y + 2, x + 2, y + 6);
            } else if(matrix[row][column] == 2) {
                canvas_draw_circle(canvas, x + 4, y + 4, 2);
            } else {
                canvas_draw_line(canvas, x + 2, y + 4, x + 6, y + 4);
            }
        }
    }
    canvas_draw_line(canvas, 77, 2, 77, 61);

    canvas_set_font(canvas, FontSecondary);
    furi_string_printf(text, L10N(Turn), player == 1 ? 'X' : 'O');
    elements_scrollable_text_line(canvas, 81, 12, 46, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_printf(text, L10N(Score), 'X', score_x);
    elements_scrollable_text_line(canvas, 81, 29, 46, text, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_printf(text, L10N(Score), 'O', score_o);
    elements_scrollable_text_line(canvas, 81, 46, 46, text, ELEMENTS_TEXT_SCROLL_AUTO, false);

    furi_mutex_release(fourinrow_state->mutex);
}

static void input_callback(InputEvent* input_event, void* ctx) {
    // Проверяем, что контекст не нулевой
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;

    furi_message_queue_put(event_queue, input_event, FuriWaitForever);
}

int32_t four_in_row_app(void* p) {
    UNUSED(p);

    // Текущее событие типа InputEvent
    InputEvent event;
    // Очередь событий на 8 элементов размера InputEvent
    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));

    FourInRowState* fourinrow_state = malloc(sizeof(FourInRowState));

    fourinrow_state->mutex = furi_mutex_alloc(FuriMutexTypeNormal); // Alloc Mutex
    if(!fourinrow_state->mutex) {
        FURI_LOG_E("4inRow", "cannot create mutex\r\n");
        furi_message_queue_free(event_queue);
        free(fourinrow_state);
        return 255;
    }

    fourinrow_state->text = furi_string_alloc();
    dolphin_deed(DolphinDeedPluginGameStart);

    // Создаем новый view port
    ViewPort* view_port = view_port_alloc();
    // Создаем callback отрисовки, без контекста
    view_port_draw_callback_set(view_port, draw_callback, fourinrow_state);
    // Создаем callback нажатий на клавиши, в качестве контекста передаем
    // нашу очередь сообщений, чтоб запихивать в неё эти события
    view_port_input_callback_set(view_port, input_callback, event_queue);

    // Создаем GUI приложения
    Gui* gui = furi_record_open(RECORD_GUI);
    // Подключаем view port к GUI в полноэкранном режиме
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);
    NotificationApp* notification = furi_record_open(RECORD_NOTIFICATION);
    notification_message_block(notification, &sequence_display_backlight_enforce_on);

    // Бесконечный цикл обработки очереди событий
    while(1) {
        // Выбираем событие из очереди в переменную event (ждем бесконечно долго, если очередь пуста)
        // и проверяем, что у нас получилось это сделать
        if(furi_message_queue_get(event_queue, &event, FuriWaitForever) == FuriStatusOk) {
            if((event.type == InputTypePress) && (event.key == InputKeyBack)) {
                break;
            }

            furi_mutex_acquire(fourinrow_state->mutex, FuriWaitForever);
            if(wincheck() != -1) {
                if(event.type == InputTypePress && event.key == InputKeyOk) init();
                furi_mutex_release(fourinrow_state->mutex);
                view_port_update(view_port);
                continue;
            }

            if(event.type == InputTypePress) {
                if(event.key == InputKeyOk) {
                    int nh = next_height(cursorx);
                    if(nh != -1) {
                        matrix[nh][cursorx] = player;
                        player = 3 - player;
                        const int result = wincheck();
                        if(result >= 0) {
                            if(result == 1) score_x++;
                            if(result == 2) score_o++;
                            notification_message(notification, &end);
                        }
                    }
                }
                if(event.key == InputKeyLeft) {
                    if(cursorx > 0) {
                        cursorx--;
                    }
                }
                if(event.key == InputKeyRight) {
                    if(cursorx < 6) {
                        cursorx++;
                    }
                }
            }

            furi_mutex_release(fourinrow_state->mutex);
        }
        view_port_update(view_port);
    }

    // Чистим созданные объекты, связанные с интерфейсом
    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_message_queue_free(event_queue);
    furi_record_close(RECORD_GUI);
    // Clear notification
    notification_message_block(notification, &sequence_display_backlight_enforce_auto);
    furi_record_close(RECORD_NOTIFICATION);

    furi_mutex_free(fourinrow_state->mutex);
    furi_string_free(fourinrow_state->text);

    free(fourinrow_state);

    return 0;
}
