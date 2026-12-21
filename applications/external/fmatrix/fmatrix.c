#include <furi.h>
#include <gui/gui.h>
#include <stdlib.h>
#include <input/input.h>
#include <gui/elements.h>
#include <locale/locale_strings.h>
#include <string.h>


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#undef CHAR_WIDTH
#define CHAR_WIDTH 6
#define CHAR_HEIGHT 8
#define MAX_COLUMNS (SCREEN_WIDTH / CHAR_WIDTH)
#define MENU_VISIBLE_ITEMS 4
#define MENU_ITEM_HEIGHT 16
#define OPTION_COUNT 10

typedef struct {
    int x;
    int y;
    int length;
    int speed;
} MatrixColumn;

typedef struct {
    int value;
    int min;
    int max;
} IntSetting;

typedef struct {
    bool use_uppercase;
    bool use_lowercase;
    bool use_numbers;
    bool use_symbols;
    bool inverted_mode;
    IntSetting max_speed;
    IntSetting min_speed;
    IntSetting spawn_rate;
    IntSetting max_length;
    IntSetting min_length;
} Settings;

typedef struct {
    MatrixColumn columns[MAX_COLUMNS];
    int num_columns;
    char* char_pool;
    int char_pool_size;
    Settings settings;
} MatrixContext;

typedef enum {
    AppStateMainMenu,
    AppStateOptionsMenu,
    AppStateMatrix
} AppState;

typedef struct {
    Gui* gui;
    ViewPort* viewport;
    FuriTimer* timer;
    bool exit;
    MatrixContext matrix_ctx;
    AppState state;
    int selected_menu_item;
    int menu_scroll_position;
    FuriString* label;
} MatrixApp;

// Settings initialization
static void init_settings(Settings* settings) {
    settings->use_uppercase = true;
    settings->use_lowercase = false;
    settings->use_numbers = false;
    settings->use_symbols = false;
    settings->inverted_mode = false;

    settings->max_speed = (IntSetting){.value = 3, .min = 1, .max = 20};
    settings->min_speed = (IntSetting){.value = 1, .min = 1, .max = 20};
    settings->spawn_rate = (IntSetting){.value = 5, .min = 1, .max = 10};
    settings->max_length = (IntSetting){.value = 10, .min = 1, .max = 10};
    settings->min_length = (IntSetting){.value = 3, .min = 1, .max = 10};
}

// Function to update character pool based on selected options
static void update_char_pool(MatrixContext* ctx) {
    if (ctx->char_pool != NULL) {
        free(ctx->char_pool);
    }
    
    Settings* settings = &ctx->settings;
    int size = 0;
    if (settings->use_uppercase) size += 26;
    if (settings->use_lowercase) size += 26;
    if (settings->use_numbers) size += 10;
    if (settings->use_symbols) size += 32;
    
    if (size == 0) {
        settings->use_uppercase = true;
        size = 26;
    }
    
    ctx->char_pool = malloc(size);
    ctx->char_pool_size = 0;
    
    if (settings->use_uppercase) {
        for (char c = 'A'; c <= 'Z'; c++) {
            ctx->char_pool[ctx->char_pool_size++] = c;
        }
    }
    if (settings->use_lowercase) {
        for (char c = 'a'; c <= 'z'; c++) {
            ctx->char_pool[ctx->char_pool_size++] = c;
        }
    }
    if (settings->use_numbers) {
        for (char c = '0'; c <= '9'; c++) {
            ctx->char_pool[ctx->char_pool_size++] = c;
        }
    }
    if (settings->use_symbols) {
        const char symbols[] = "!@#$%^&*()_+-=[]{}|;:,.<>?/~`";
        for (int i = 0; symbols[i] != '\0'; i++) {
            ctx->char_pool[ctx->char_pool_size++] = symbols[i];
        }
    }
}

static void init_matrix_column(MatrixColumn* column, int x_pos, Settings* settings) {
    column->x = x_pos * CHAR_WIDTH;
    const int spawn_gap = SCREEN_HEIGHT * 5 / settings->spawn_rate.value;
    column->y = -(rand() % spawn_gap);
    column->length = settings->min_length.value + 
                    (rand() % (settings->max_length.value - settings->min_length.value + 1));
    column->speed = settings->min_speed.value + 
                   (rand() % (settings->max_speed.value - settings->min_speed.value + 1));
}

static void init_matrix_context(MatrixContext* ctx) {
    init_settings(&ctx->settings);
    ctx->num_columns = MAX_COLUMNS;
    ctx->char_pool = NULL;
    
    update_char_pool(ctx);
    
    for(int i = 0; i < ctx->num_columns; i++) {
        init_matrix_column(&ctx->columns[i], i, &ctx->settings);
        ctx->columns[i].y -= (rand() % SCREEN_HEIGHT);
    }
}

static void render_menu_row(
    Canvas* canvas,
    MatrixApp* app,
    int top,
    bool selected,
    const char* label,
    const char* value) {
    if(selected) {
        canvas_draw_rbox(canvas, 0, top + 1, 123, 14, 2);
        canvas_invert_color(canvas);
    }

    furi_string_set_str(app->label, label);
    elements_scrollable_text_line(
        canvas, 4, top + 12, value ? 84 : 115, app->label,
        selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false);

    if(value) {
        canvas_draw_str_aligned(canvas, 119, top + 12, AlignRight, AlignBottom, value);
    }
    if(selected) canvas_invert_color(canvas);
}

static void render_main_menu(Canvas* canvas, MatrixApp* app) {
    static const LocaleResource entries[] = {
        L10N_REF(Start),
        L10N_REF(Settings),
        L10N_REF(Exit),
    };

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 2, AlignCenter, AlignTop, L10N(Version));
    canvas_set_font(canvas, FontSecondary);
    for(int i = 0; i < (int)COUNT_OF(entries); i++) {
        render_menu_row(
            canvas,
            app,
            16 + i * MENU_ITEM_HEIGHT,
            i == app->selected_menu_item,
            locale_resource_text(entries[i]),
            NULL);
    }
}

static void render_options_menu(Canvas* canvas, MatrixApp* app) {
    const Settings* settings = &app->matrix_ctx.settings;
    const struct {
        LocaleResource label;
        const bool* toggle;
        const IntSetting* value;
    } entries[OPTION_COUNT] = {
        {L10N_REF(Uppercase), &settings->use_uppercase, NULL},
        {L10N_REF(Lowercase), &settings->use_lowercase, NULL},
        {L10N_REF(Numbers), &settings->use_numbers, NULL},
        {L10N_REF(Symbols), &settings->use_symbols, NULL},
        {L10N_REF(Inverted), &settings->inverted_mode, NULL},
        {L10N_REF(MaxSpeed), NULL, &settings->max_speed},
        {L10N_REF(MinSpeed), NULL, &settings->min_speed},
        {L10N_REF(SpawnRate), NULL, &settings->spawn_rate},
        {L10N_REF(MaxLength), NULL, &settings->max_length},
        {L10N_REF(MinLength), NULL, &settings->min_length},
    };

    canvas_set_font(canvas, FontSecondary);
    for(int row = 0; row < MENU_VISIBLE_ITEMS; row++) {
        const int i = app->menu_scroll_position + row;
        const char* value;
        char quantity[16];
        if(entries[i].toggle) {
            value = *entries[i].toggle ? L10N(On) : L10N(Off);
        } else {
            snprintf(quantity, sizeof(quantity), L10N(StepValue), entries[i].value->value);
            value = quantity;
        }

        render_menu_row(
            canvas,
            app,
            row * MENU_ITEM_HEIGHT,
            i == app->selected_menu_item,
            locale_resource_text(entries[i].label),
            value);
    }
    elements_scrollbar_pos(canvas, 126, 0, SCREEN_HEIGHT, app->selected_menu_item, OPTION_COUNT);
}

static void matrix_render(Canvas* canvas, void* context) {
    MatrixApp* app = (MatrixApp*)context;

    MatrixContext* ctx = &app->matrix_ctx;

    canvas_clear(canvas);
    if(ctx->settings.inverted_mode) {
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_box(canvas, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        canvas_set_color(canvas, ColorWhite);
    } else {
        canvas_set_color(canvas, ColorBlack);
    }

    switch(app->state) {
        case AppStateMainMenu:
            render_main_menu(canvas, app);
            break;
        case AppStateOptionsMenu:
            render_options_menu(canvas, app);
            break;
        case AppStateMatrix:
            {
                canvas_set_font(canvas, FontKeyboard);
                for(int i = 0; i < ctx->num_columns; i++) {
                    for(int j = 0; j < ctx->columns[i].length; j++) {
                        int char_y = ctx->columns[i].y - (j * CHAR_HEIGHT);
                        
                        if(char_y >= CHAR_HEIGHT && char_y <= SCREEN_HEIGHT - 2) {
                            char random_char = ctx->char_pool[rand() % ctx->char_pool_size];
                            canvas_draw_glyph(canvas, ctx->columns[i].x, char_y, random_char);
                        }
                    }
                    
                    ctx->columns[i].y += ctx->columns[i].speed;
                    
                    if(ctx->columns[i].y - (ctx->columns[i].length * CHAR_HEIGHT) > SCREEN_HEIGHT) {
                        init_matrix_column(&ctx->columns[i], ctx->columns[i].x / CHAR_WIDTH, &ctx->settings);
                    }
                }
            }
            break;
    }
}


static void adjust_int_setting(IntSetting* setting, int delta, int min, int max) {
    setting->value = CLAMP(setting->value + delta, max, min);
}

static void handle_options_menu_input(MatrixApp* app, InputKey key) {
    Settings* settings = &app->matrix_ctx.settings;
    
    switch(key) {
        case InputKeyUp:
            if (app->selected_menu_item > 0) {
                app->selected_menu_item--;
                if (app->selected_menu_item < app->menu_scroll_position) {
                    app->menu_scroll_position = app->selected_menu_item;
                }
            }
            break;
            
        case InputKeyDown:
            if (app->selected_menu_item < OPTION_COUNT - 1) {
                app->selected_menu_item++;
                if (app->selected_menu_item >= app->menu_scroll_position + MENU_VISIBLE_ITEMS) {
                    app->menu_scroll_position = app->selected_menu_item - MENU_VISIBLE_ITEMS + 1;
                }
            }
            break;
            
        case InputKeyLeft:
        case InputKeyRight:
            {
                const int delta = key == InputKeyRight ? 1 : -1;
                switch(app->selected_menu_item) {
                    case 5:
                        adjust_int_setting(&settings->max_speed, delta, settings->min_speed.value, settings->max_speed.max);
                        break;
                    case 6:
                        adjust_int_setting(&settings->min_speed, delta, settings->min_speed.min, settings->max_speed.value);
                        break;
                    case 7:
                        adjust_int_setting(&settings->spawn_rate, delta, settings->spawn_rate.min, settings->spawn_rate.max);
                        break;
                    case 8:
                        adjust_int_setting(&settings->max_length, delta, settings->min_length.value, settings->max_length.max);
                        break;
                    case 9:
                        adjust_int_setting(&settings->min_length, delta, settings->min_length.min, settings->max_length.value);
                        break;
                }
            }
            break;
            
        case InputKeyOk:
            switch(app->selected_menu_item) {
                case 0: settings->use_uppercase = !settings->use_uppercase; break;
                case 1: settings->use_lowercase = !settings->use_lowercase; break;
                case 2: settings->use_numbers = !settings->use_numbers; break;
                case 3: settings->use_symbols = !settings->use_symbols; break;
                case 4: settings->inverted_mode = !settings->inverted_mode; break;

            }
            update_char_pool(&app->matrix_ctx);
            break;
            
        case InputKeyBack:
            app->state = AppStateMainMenu;
            app->selected_menu_item = 0;
            app->menu_scroll_position = 0;
            break;
        case InputKeyMAX:
            // i don't even know what or where this key is lmfao
            break;
    }
}

static void handle_main_menu_input(MatrixApp* app, InputKey key) {
    switch(key) {
        case InputKeyUp:
            if (app->selected_menu_item > 0) app->selected_menu_item--;
            break;
            
        case InputKeyDown:
            if (app->selected_menu_item < 2) app->selected_menu_item++;
            break;
            
        case InputKeyOk:
            switch(app->selected_menu_item) {
                case 0:  // Start Effect
                    app->state = AppStateMatrix;
                    break;
                case 1:  // Options
                    app->state = AppStateOptionsMenu;
                    app->selected_menu_item = 0;
                    app->menu_scroll_position = 0;
                    break;
                case 2:  // Exit
                    app->exit = true;
                    break;
            }
            break;
            
        case InputKeyBack:
            app->exit = true;
            break;
        default: break; // don't go over every single key, just put this here for your unused buttons
    }
}

static void matrix_input_callback(InputEvent* input_event, void* context) {
    MatrixApp* app = context;
    furi_assert(app != NULL);
    
    if (input_event->type != InputTypePress && 
        input_event->type != InputTypeRepeat) return;
    
    switch(app->state) {
        case AppStateMainMenu:
            handle_main_menu_input(app, input_event->key);
            break;
        case AppStateOptionsMenu:
            handle_options_menu_input(app, input_event->key);
            break;
        case AppStateMatrix:
            if (input_event->key == InputKeyBack) {
                app->state = AppStateMainMenu;
                app->selected_menu_item = 0;
                app->menu_scroll_position = 0;
            }
            break;
    }
}

static void matrix_timer_callback(void* context) {
    MatrixApp* app = context;
    furi_assert(app != NULL);
    view_port_update(app->viewport);
}

static void matrix_app_free(MatrixApp* app) {
    furi_assert(app != NULL);
    
    if(app->timer != NULL) {
        furi_timer_stop(app->timer);
        furi_timer_free(app->timer);
    }
    
    if(app->viewport != NULL) {
        view_port_enabled_set(app->viewport, false);
        gui_remove_view_port(app->gui, app->viewport);
        view_port_free(app->viewport);
    }
    
    if(app->gui != NULL) {
        furi_record_close("gui");
    }
    
    if(app->matrix_ctx.char_pool != NULL) {
        free(app->matrix_ctx.char_pool);
    }
    
    furi_string_free(app->label);
    free(app);
}

int32_t matrix_app(void* p) {
    UNUSED(p);
    
    MatrixApp* app = malloc(sizeof(MatrixApp));
    app->exit = false;
    app->label = furi_string_alloc();
    app->state = AppStateMainMenu;
    app->selected_menu_item = 0;
    app->menu_scroll_position = 0;
    
    init_matrix_context(&app->matrix_ctx);
    
    app->gui = furi_record_open("gui");
    app->viewport = view_port_alloc();
    view_port_input_callback_set(app->viewport, matrix_input_callback, app);
    view_port_draw_callback_set(app->viewport, matrix_render, app);
    gui_add_view_port(app->gui, app->viewport, GuiLayerFullscreen);
    
    app->timer = furi_timer_alloc(matrix_timer_callback, FuriTimerTypePeriodic, app);
    furi_timer_start(app->timer, 50);
    
    while(!app->exit) {
        furi_delay_ms(10);
    }
    
    matrix_app_free(app);
    return 0;
}