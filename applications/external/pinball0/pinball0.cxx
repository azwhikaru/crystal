#include <furi.h>
#include <gui/elements.h>
#include <locale/locale_strings.h>

#include <notification/notification.h>
#include <cstring>
#include "pinball0.h"
#include "table.h"
#include "notifications.h"
#include "settings.h"

// Gravity should be lower than 9.8 m/s^2 since the ball is on
// an angled table. We could calc this and derive the actual
// vertical vector based on the angle of the table yadda yadda yadda
#define GRAVITY           3.0f // 9.8f
#define PHYSICS_SUB_STEPS 5
#define GAME_FPS          30
#define MANUAL_ADJUSTMENT 20
#define IDLE_TIMEOUT      120 * 1000 // 120 seconds * 1000 ticks/sec
#define BUMP_COOLDOWN     1 * 1000 // 1 seconds
#define BUMP_MAX          3

void solve(PinballApp* pb, float dt) {
    Table* table = pb->table;

    float sub_dt = dt / PHYSICS_SUB_STEPS;
    for(int ss = 0; ss < PHYSICS_SUB_STEPS; ss++) {
        // apply gravity (and any other forces?)
        // FURI_LOG_I(TAG, "Applying gravity");
        if(table->balls_released) {
            float bump_amt = 1.0f;
            if(pb->keys[InputKeyUp]) {
                bump_amt = -1.04f;
            }
            for(auto& b : table->balls) {
                // We multiply GRAVITY by dt since gravity is based on seconds
                b.accelerate(Vec2(0, GRAVITY * bump_amt * sub_dt));
            }
        }

        // apply collisions (among moving objects)
        // only needed for multi-ball! - is this true? what about flippers...
        for(size_t b1 = 0; b1 < table->balls.size(); b1++) {
            for(size_t b2 = b1 + 1; b2 < table->balls.size(); b2++) {
                if(b1 != b2) {
                    auto& ball1 = table->balls[b1];
                    auto& ball2 = table->balls[b2];

                    Vec2 axis = ball1.p - ball2.p;
                    float dist2 = axis.mag2();
                    float dist = sqrtf(dist2);
                    float rr = ball1.r + ball2.r;
                    if(dist < rr) {
                        Vec2 v1 = ball1.p - ball1.prev_p;
                        Vec2 v2 = ball2.p - ball2.prev_p;

                        float factor = (dist - rr) / dist;
                        ball1.p -= axis * factor * 0.5f;
                        ball2.p -= axis * factor * 0.5f;

                        float damping = 1.01f;
                        float f1 = (damping * (axis.x * v1.x + axis.y * v1.y)) / dist2;
                        float f2 = (damping * (axis.x * v2.x + axis.y * v2.y)) / dist2;

                        v1.x += f2 * axis.x - f1 * axis.x;
                        v2.x += f1 * axis.x - f2 * axis.x;
                        v1.y += f2 * axis.y - f1 * axis.y;
                        v2.y += f1 * axis.y - f2 * axis.y;

                        ball1.prev_p = ball1.p - v1;
                        ball2.prev_p = ball2.p - v2;
                    }
                }
            }
        }

        // collisions with static objects and flippers
        for(auto& b : table->balls) {
            for(auto& o : table->objects) {
                if(o->physical && o->collide(b)) {
                    if(pb->game_mode == GM_Tilted || table->balls_released == false) {
                        o->reset_state(); // ensure we do nothing!
                        continue;
                    }
                    if(o->notification) {
                        (*o->notification)(pb);
                    }
                    // Send this object's signal (if defined)
                    table->sm.send(o);

                    table->score.value += o->score;
                    o->reset_animation();
                    continue;
                }
            }
            for(auto& f : table->flippers) {
                if(f.collide(b)) {
                    if(pb->game_mode == GM_Tilted) {
                        continue;
                    }
                    if(f.notification) {
                        (*f.notification)(pb);
                    }
                    table->score.value += f.score;
                    continue;
                }
            }
        }

        // update positions - of balls AND flippers
        if(table->balls_released) {
            for(auto& b : table->balls) {
                b.update(sub_dt);
            }
        }
        for(auto& f : table->flippers) {
            f.update(sub_dt);
        }
    }

    // Did any balls fall off the table?
    if(table->balls.size()) {
        auto num_in_play = table->balls.size();
        auto i = table->balls.begin();
        while(i != table->balls.end()) {
            if(i->p.y > 1280 + 100) {
                FURI_LOG_I(TAG, "ball off table!");
                i = table->balls.erase(i);
                num_in_play--;
                notify_lost_life(pb);
            } else {
                ++i;
            }
        }
        if(num_in_play == 0) {
            table->balls_released = false;
            table->lives.value--;
            if(table->lives.value > 0) {
                // Reset our ball to it's starting position
                table->balls = table->balls_initial;
                if(pb->game_mode == GM_Tilted) {
                    pb->game_mode = GM_Playing;
                }
            } else {
                table->game_over = true;
            }
        }
    }
}

static void draw_centered_label(
    Canvas* canvas,
    PinballApp* app,
    int32_t baseline,
    size_t width,
    const char* label,
    bool scroll = true) {
    furi_string_set_str(app->label, label);
    elements_scrollable_text_line_centered(
        canvas,
        LCD_WIDTH / 2,
        baseline,
        width,
        app->label,
        scroll ? ELEMENTS_TEXT_SCROLL_AUTO : 0,
        false,
        true);
}

static void draw_table_menu(Canvas* canvas, PinballApp* app) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, LCD_WIDTH, 96);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    draw_centered_label(canvas, app, 14, 60, L10N(Title));
    canvas_set_font(canvas, FontSecondary);

    const TableList& list = app->table_list;
    const size_t count = list.menu_items.size();
    const int rows = MIN(list.display_size, (int)count);
    const int middle = rows / 2;
    for(int i = 0; i < rows; i++) {
        const size_t index = (list.selected + i + count - middle % count) % count;
        const auto& item = list.menu_items[index];
        const bool selected = i == middle;
        const int32_t baseline = 61 + (i - middle) * 14;
        const char* name =
            item.label.id ? locale_resource_text(item.label) : furi_string_get_cstr(item.name);
        draw_centered_label(canvas, app, baseline, 48, name, selected);
        if(selected) {
            canvas_draw_disc(canvas, 4, baseline - 4, 2);
            canvas_draw_disc(canvas, 60, baseline - 4, 2);
        }
    }
}

static void draw_error(Canvas* canvas, PinballApp* app) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, LCD_WIDTH, 83);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    draw_centered_label(canvas, app, 14, 60, L10N(Error));
    canvas_set_font(canvas, FontSecondary);

    const char* line = app->text;
    for(int32_t baseline = 32; *line && baseline < 82; baseline += 12) {
        const char* next = strchr(line, '\n');
        furi_string_set_strn(app->label, line, next ? size_t(next - line) : strlen(line));
        elements_scrollable_text_line_centered(
            canvas, LCD_WIDTH / 2, baseline, 60, app->label, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
        if(!next) break;
        line = next + 1;
    }
}

static void draw_settings(Canvas* canvas, PinballApp* app) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, LCD_WIDTH, LCD_HEIGHT);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    draw_centered_label(canvas, app, 14, 60, L10N(Settings));
    canvas_set_font(canvas, FontSecondary);

    const struct {
        LocaleResource label;
        bool enabled;
    } items[] = {
        {L10N_REF(Sound), app->settings.sound_enabled},
        {L10N_REF(Led), app->settings.led_enabled},
        {L10N_REF(Vibrate), app->settings.vibrate_enabled},
        {L10N_REF(Debug), app->settings.debug_mode},
    };
    for(size_t i = 0; i < COUNT_OF(items); i++) {
        const int32_t baseline = 31 + (int32_t)i * 15;
        const bool selected = app->settings.selected_setting == (int)i;
        furi_string_set_str(app->label, locale_resource_text(items[i].label));
        elements_scrollable_text_line(
            canvas, 10, baseline, 42, app->label, selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false);
        const int32_t indicator_y = baseline - 4;
        canvas_draw_circle(canvas, 58, indicator_y, 4);
        if(items[i].enabled) canvas_draw_disc(canvas, 58, indicator_y, 2);
        if(selected) canvas_draw_triangle(canvas, 3, indicator_y, 6, 5, CanvasDirectionLeftToRight);
    }

    canvas_draw_line(canvas, 3, 80, 60, 80);
    draw_centered_label(canvas, app, 95, 60, L10N(Title));
    draw_centered_label(canvas, app, 109, 60, VERSION);
    draw_centered_label(canvas, app, 123, 60, L10N(Credits));
}

static void pinball_draw_callback(Canvas* canvas, void* ctx) {
    furi_assert(ctx);
    PinballApp* app = (PinballApp*)ctx;
    furi_mutex_acquire(app->mutex, FuriWaitForever);

    canvas_clear(canvas);
    if(app->game_mode != GM_Settings) app->table->draw(canvas);
    switch(app->game_mode) {
    case GM_TableSelect:
        draw_table_menu(canvas, app);
        break;
    case GM_Playing:
        break;
    case GM_GameOver: {
        const float phase = (float)(app->tick % 40) * (float)(M_PI / 20.0f);
        const int32_t top = 55 + (int32_t)(sinf(phase) * 3);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_rbox(canvas, 1, top, 62, 18, 3);
        canvas_set_color(canvas, ColorBlack);
        canvas_set_font(canvas, FontPrimary);
        draw_centered_label(canvas, app, top + 13, 58, L10N(GameOver));
        break;
    }
    case GM_Error:
        draw_error(canvas, app);
        break;
    case GM_Settings:
        draw_settings(canvas, app);
        break;
    case GM_Tilted:
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_rbox(canvas, 1, 52, 62, 20, 3);
        canvas_set_color(canvas, ColorBlack);
        canvas_set_font(canvas, FontPrimary);
        draw_centered_label(canvas, app, 65, 58, L10N(Tilt));
        break;
    }

    furi_mutex_release(app->mutex);
}

static void pinball_input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = (FuriMessageQueue*)ctx;
    // PinballEvent event = {.type = EventTypeKey, .input = *input_event};
    furi_message_queue_put(event_queue, input_event, FuriWaitForever);
}

PinballApp::PinballApp() {
    initialized = false;

    mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!mutex) {
        FURI_LOG_E(TAG, "Cannot create mutex!");
        return;
    }

    storage = (Storage*)furi_record_open(RECORD_STORAGE);
    notify = (NotificationApp*)furi_record_open(RECORD_NOTIFICATION);
    // notify_init();
    notification_message(notify, &sequence_display_backlight_enforce_on);

    table = NULL;
    label = furi_string_alloc();
    text[0] = '\0';
    tick = 0;

    game_mode = GM_TableSelect;
    keys[InputKeyUp] = false;
    keys[InputKeyDown] = false;
    keys[InputKeyRight] = false;
    keys[InputKeyLeft] = false;

    initialized = true;
}

PinballApp::~PinballApp() {
    if(!initialized) return;
    furi_string_free(label);
    furi_mutex_free(mutex);
    delete table;
    // notify_free();

    notification_message(notify, &sequence_display_backlight_enforce_auto);
    notification_message(notify, &sequence_reset_rgb);

    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_NOTIFICATION);
}

extern "C" int32_t pinball0_app(void* p) {
    UNUSED(p);

    PinballApp app;
    if(!app.initialized) {
        FURI_LOG_E(TAG, "Failed to initialize Pinball0! Exiting.");
        return 0;
    }

    pinball_load_settings(app);

    // read the list of tables from storage
    table_table_list_init(&app);

    table_load_table(&app, TABLE_SELECT);

    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));
    furi_timer_set_thread_priority(FuriTimerThreadPriorityElevated);

    ViewPort* view_port = view_port_alloc();
    view_port_set_orientation(view_port, ViewPortOrientationVertical);
    view_port_draw_callback_set(view_port, pinball_draw_callback, &app);
    view_port_input_callback_set(view_port, pinball_input_callback, event_queue);

    // Open the GUI and register view_port
    Gui* gui = (Gui*)furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    // TODO: Dolphin deed actions
    // dolphin_deed(DolphinDeedPluginGameStart);

    app.processing = true;

    float dt = 0.0f;
    uint32_t last_frame_time = furi_get_tick();
    app.idle_start = last_frame_time;

    // I'm not thrilled with this event loop - kinda messy but it'll do for now
    InputEvent event;
    while(app.processing) {
        FuriStatus event_status = furi_message_queue_get(event_queue, &event, 10);
        furi_mutex_acquire(app.mutex, FuriWaitForever);

        if(event_status == FuriStatusOk) {
            if(event.type == InputTypePress || event.type == InputTypeLong ||
               event.type == InputTypeRepeat) {
                switch(event.key) {
                case InputKeyBack: // navigate to previous screen or exit
                    switch(app.game_mode) {
                    case GM_TableSelect:
                        app.processing = false;
                        break;
                    case GM_Settings:
                        pinball_save_settings(app);
                        table_table_list_init(&app);
                        app.table_list.selected = app.table_list.menu_items.size() - 1;
                        // fall through
                    default:
                        app.game_mode = GM_TableSelect;
                        table_load_table(&app, TABLE_SELECT);
                        break;
                    }
                    break;
                case InputKeyRight: {
                    if(app.game_mode == GM_Tilted) {
                        break;
                    }

                    app.keys[InputKeyRight] = true;

                    if(app.settings.debug_mode && app.table->balls_released == false) {
                        app.table->balls[0].p.x += MANUAL_ADJUSTMENT;
                        app.table->balls[0].prev_p.x += MANUAL_ADJUSTMENT;
                        break;
                    }
                    bool flipper_pressed = false;
                    for(auto& f : app.table->flippers) {
                        if(f.side == Flipper::RIGHT) {
                            f.powered = true;
                            if(f.rotation != f.max_rotation) {
                                flipper_pressed = true;
                            }
                        }
                    }
                    if(flipper_pressed) {
                        notify_flipper(&app);
                    }
                } break;
                case InputKeyLeft: {
                    if(app.game_mode == GM_Tilted) {
                        break;
                    }

                    app.keys[InputKeyLeft] = true;

                    if(app.settings.debug_mode && app.table->balls_released == false) {
                        app.table->balls[0].p.x -= MANUAL_ADJUSTMENT;
                        app.table->balls[0].prev_p.x -= MANUAL_ADJUSTMENT;
                        break;
                    }
                    bool flipper_pressed = false;
                    for(auto& f : app.table->flippers) {
                        if(f.side == Flipper::LEFT) {
                            f.powered = true;
                            if(f.rotation != f.max_rotation) {
                                flipper_pressed = true;
                            }
                        }
                    }
                    if(flipper_pressed) {
                        notify_flipper(&app);
                    }
                } break;
                case InputKeyUp:
                    switch(app.game_mode) {
                    case GM_Playing:
                        if(app.settings.debug_mode && app.table->balls_released == false) {
                            app.table->balls[0].p.y -= MANUAL_ADJUSTMENT;
                            app.table->balls[0].prev_p.y -= MANUAL_ADJUSTMENT;
                            break;
                        }
                        if(event.type == InputTypePress && app.table->balls_released) {
                            // Table bump and Tilt tracking
                            uint32_t current_tick = furi_get_tick();
                            if(current_tick - app.table->last_bump >= BUMP_COOLDOWN) {
                                app.table->bump_count++;
                                app.table->last_bump = current_tick;
                                if(!app.table->tilt_detect_enabled ||
                                   app.table->bump_count < BUMP_MAX) {
                                    app.keys[InputKeyUp] = true;
                                    notify_table_bump(&app);
                                } else {
                                    FURI_LOG_W(TAG, "TABLE TILTED!");
                                    app.game_mode = GM_Tilted;
                                    app.table->bump_count = 0;
                                    for(auto& o : app.table->objects) {
                                        o->reset_state();
                                    }
                                    notify_table_tilted(&app);
                                }
                            }
                        }
                        break;
                    case GM_TableSelect:
                        app.table_list.selected =
                            (app.table_list.selected - 1 + app.table_list.menu_items.size()) %
                            app.table_list.menu_items.size();
                        break;
                    case GM_Settings:
                        if(app.settings.selected_setting > 0) {
                            app.settings.selected_setting--;
                        }
                        break;
                    default:
                        FURI_LOG_W(TAG, "Table tilted, UP does nothing!");
                        break;
                    }
                    break;
                case InputKeyDown:
                    switch(app.game_mode) {
                    case GM_Playing:
                        if(app.settings.debug_mode && app.table->balls_released == false) {
                            app.table->balls[0].p.y += MANUAL_ADJUSTMENT;
                            app.table->balls[0].prev_p.y += MANUAL_ADJUSTMENT;
                            break;
                        }
                        app.keys[InputKeyDown] = true;
                        break;
                    case GM_TableSelect:
                        app.table_list.selected =
                            (app.table_list.selected + 1 + app.table_list.menu_items.size()) %
                            app.table_list.menu_items.size();
                        break;
                    case GM_Settings:
                        if(app.settings.selected_setting < app.settings.max_settings - 1) {
                            app.settings.selected_setting++;
                        }
                        break;
                    default:
                        break;
                    }
                    break;
                case InputKeyOk:
                    switch(app.game_mode) {
                    case GM_Playing:
                        if(!app.table->balls_released) {
                            app.table->balls_released = true;
                            notify_ball_released(&app);
                        }
                        break;
                    case GM_TableSelect: {
                        size_t sel = app.table_list.selected;
                        if(sel == app.table_list.menu_items.size() - 1) {
                            app.game_mode = GM_Settings;
                            table_load_table(&app, TABLE_SETTINGS);
                        } else if(!table_load_table(&app, sel + TABLE_INDEX_OFFSET)) {
                            app.game_mode = GM_Error;
                            table_load_table(&app, TABLE_ERROR);
                            notify_error_message(&app);
                        } else {
                            app.game_mode = GM_Playing;
                        }
                    } break;
                    case GM_Settings:
                        switch(app.settings.selected_setting) {
                        case 0:
                            app.settings.sound_enabled = !app.settings.sound_enabled;
                            break;
                        case 1:
                            app.settings.led_enabled = !app.settings.led_enabled;
                            break;
                        case 2:
                            app.settings.vibrate_enabled = !app.settings.vibrate_enabled;
                            break;
                        case 3:
                            app.settings.debug_mode = !app.settings.debug_mode;
                            break;
                        default:
                            break;
                        }
                        break;
                    default:
                        break;
                    }
                    break;
                default:
                    break;
                }
            } else if(event.type == InputTypeRelease) {
                if(event.key != InputKeyOk && event.key != InputKeyBack) {
                    app.keys[event.key] = false;
                    for(auto& f : app.table->flippers) {
                        if(event.key == InputKeyLeft && f.side == Flipper::LEFT) {
                            f.powered = false;
                        } else if(event.key == InputKeyRight && f.side == Flipper::RIGHT) {
                            f.powered = false;
                        }
                    }
                }
            }
            // a key was pressed, reset idle counter
            app.idle_start = furi_get_tick();
        }

        // update physics / motion
        solve(&app, dt);
        for(auto& o : app.table->objects) {
            o->step_animation();
        }

        // check game state
        if(app.game_mode != GM_GameOver && app.table->game_over) {
            FURI_LOG_I(TAG, "GAME OVER!");
            app.game_mode = GM_GameOver;
            notify_game_over(&app);
        }

        // render
        furi_mutex_release(app.mutex);
        view_port_update(view_port);

        // idle timeout check
        uint32_t current_tick = furi_get_tick();
        if(app.game_mode == GM_TableSelect && current_tick - app.idle_start >= IDLE_TIMEOUT) {
            FURI_LOG_W(TAG, "Idle timeout! Exiting Pinball0...");
            app.processing = false;
            break;
        }

        // game loop timing
        uint32_t time_lapsed = current_tick - last_frame_time;
        dt = time_lapsed / 1000.0f;
        while(dt < 1.0f / GAME_FPS) {
            time_lapsed = furi_get_tick() - last_frame_time;
            dt = time_lapsed / 1000.0f;
        }
        app.tick++;
        last_frame_time = furi_get_tick();
    }

    // general cleanup
    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(view_port);
    furi_message_queue_free(event_queue);

    furi_timer_set_thread_priority(FuriTimerThreadPriorityNormal);
    return 0;
}
