#include "start_screen.h"

#include <furi.h>
#include <gui/icon_animation.h>
#include <locale/locale_strings.h>

struct StartScreen {
    View* view;
    IconAnimation* animation;
    StartScreenInputCallback input_callback;
    void* context;
};

typedef struct {
    IconAnimation* animation;
} StartScreenModel;

static void start_screen_view_enter(void* context) {
    StartScreen* start_screen = context;
    icon_animation_start(start_screen->animation);
}

static void start_screen_view_exit(void* context) {
    StartScreen* start_screen = context;
    icon_animation_stop(start_screen->animation);
}

static void start_screen_view_draw_callback(Canvas* canvas, void* data) {
    const StartScreenModel* model = data;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_icon_animation(canvas, 0, 0, model->animation);

    // Cover the two title lines in the original frames. The dolphin,
    // mine and author's signature lie outside these rectangles.
    canvas_draw_box(canvas, 49, 13, 30, 7);
    canvas_draw_box(canvas, 51, 22, 43, 9);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 88, 15, AlignCenter, AlignTop, L10N(AppName));
    canvas_set_color(canvas, ColorBlack);
}

static bool start_screen_view_input_callback(InputEvent* event, void* context) {
    StartScreen* start_screen = context;
    return start_screen->input_callback && start_screen->input_callback(event, start_screen->context);
}

StartScreen* start_screen_alloc(const Icon* animation) {
    StartScreen* start_screen = malloc(sizeof(StartScreen));
    start_screen->view = view_alloc();
    start_screen->animation = icon_animation_alloc(animation);
    start_screen->input_callback = NULL;
    start_screen->context = NULL;

    View* view = start_screen->view;
    view_set_context(view, start_screen);
    view_allocate_model(view, ViewModelTypeLockFree, sizeof(StartScreenModel));
    with_view_model(
        view, StartScreenModel * model, { model->animation = start_screen->animation; }, false);

    view_set_draw_callback(view, start_screen_view_draw_callback);
    view_set_input_callback(view, start_screen_view_input_callback);
    view_set_enter_callback(view, start_screen_view_enter);
    view_set_exit_callback(view, start_screen_view_exit);
    view_tie_icon_animation(view, start_screen->animation);
    return start_screen;
}

void start_screen_free(StartScreen* instance) {
    icon_animation_free(instance->animation);
    view_free(instance->view);
    free(instance);
}

View* start_screen_get_view(StartScreen* instance) {
    return instance->view;
}

void start_screen_set_input_callback(
    StartScreen* instance,
    StartScreenInputCallback callback,
    void* context) {
    instance->input_callback = callback;
    instance->context = context;
}
