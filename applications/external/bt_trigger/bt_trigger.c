#include <locale/locale_strings.h>
#include <gui/elements.h>
#include "bt_trigger.h"

__int32_t bt_trigger_app(void* p) {
    //Fake using p to compile
    UNUSED(p);
    AppStruct* app = appStructAlloc();

    bt_disconnect(app->bt);

    // Wait 2nd core to update nvm storage
    furi_delay_ms(200);

    bt_keys_storage_set_storage_path(app->bt, HID_BT_KEYS_STORAGE_PATH);

    app->ble_hid_profile = bt_profile_start(app->bt, ble_profile_hid, NULL);
    furi_check(app->ble_hid_profile);

    furi_hal_bt_start_advertising();
    bt_set_status_changed_callback(app->bt, bt_hid_connection_status_changed_callback, app);

    dolphin_deed(DolphinDeedPluginStart);

    //An event
    IosTriggerEvent event;
    //List of 8 events
    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(IosTriggerEvent));
    //A timer
    FuriTimer* timer = furi_timer_alloc(timer_callback, FuriTimerTypePeriodic, event_queue);

    //Callback for the display
    view_port_draw_callback_set(app->view_port, draw_callback, app);
    //Callback for the inputs passing the list as param
    view_port_input_callback_set(app->view_port, input_callback, event_queue);

    //Linking the drawin on the display
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);

    //Main loop
    while(app->running) {
        //Geting new event from the envent list in the event variable
        //waiting forever if the list is empty
        //checking status as ok
        furi_check(furi_message_queue_get(event_queue, &event, FuriWaitForever) == FuriStatusOk);

        //Dealing with events one by one
        switch(event.type) {
        case(EventTypeInput):
            //On ne considère que les appuies courts
            if(event.input.type == InputTypeShort) {
                switch(event.input.key) {
                case(InputKeyBack):
                    //Breaking main loop if the back key is pressed
                    app->shooting = false;
                    app->running = false;
                    break;
                case(InputKeyOk): //Take a shot and start intervalometer
                    if(app->delay > 0) {
                        app->shooting = !app->shooting;
                        if(app->shooting) {
                            ble_profile_hid_consumer_key_press(
                                app->ble_hid_profile, HID_CONSUMER_VOLUME_INCREMENT);
                            ble_profile_hid_consumer_key_release(
                                app->ble_hid_profile, HID_CONSUMER_VOLUME_INCREMENT);
                            notification_message(app->notifications, &sequence_blink_blue_100);
                            app->shots++;
                            //Timer triggered every delay ms
                            furi_timer_start(timer, app->delay * 1000);
                        } else {
                            //Timer triggered every delay ms
                            furi_timer_stop(timer);
                        }
                    }
                    break;
                case(InputKeyUp): //Increase delay
                    if(!app->shooting) {
                        app->delay++;
                    }
                    break;
                case(InputKeyDown): //Decrease delay
                    if(!app->shooting && app->delay > 1) {
                        app->delay--;
                    }
                    break;
                case(InputKeyLeft): //Reset shots counter
                    if(!app->shooting) {
                        app->shots = 0;
                    }
                    break;
                case(InputKeyRight): //Take a shot
                    if(!app->shooting) {
                        ble_profile_hid_consumer_key_press(
                            app->ble_hid_profile, HID_CONSUMER_VOLUME_INCREMENT);
                        ble_profile_hid_consumer_key_release(
                            app->ble_hid_profile, HID_CONSUMER_VOLUME_INCREMENT);
                        notification_message(app->notifications, &sequence_blink_blue_100);
                        app->shots++;
                    }
                    break;
                default:
                    break;
                }
            }
            view_port_update(app->view_port);
            break;
        case(EventTypeTick):
            if(app->shooting) {
                //sending command to trigger via BT
                ble_profile_hid_consumer_key_press(
                    app->ble_hid_profile, HID_CONSUMER_VOLUME_INCREMENT);
                ble_profile_hid_consumer_key_release(
                    app->ble_hid_profile, HID_CONSUMER_VOLUME_INCREMENT);
                notification_message(app->notifications, &sequence_blink_blue_100);
                app->shots++;
            }
            view_port_update(app->view_port);
            break;
        default:
            break;
        }
    }

    //Going back to serial mode BT
    bt_set_status_changed_callback(app->bt, NULL, NULL);
    bt_disconnect(app->bt);
    // Wait 2nd core to update nvm storage
    furi_delay_ms(200);
    bt_keys_storage_set_default_path(app->bt);
    furi_check(bt_profile_restore_default(app->bt));

    //Freeing memory
    furi_message_queue_free(event_queue);
    //Freeing timer
    furi_timer_free(timer);
    cleanUpBeforeYouLeave(app);

    return 0;
}

//Callback display
static void draw_callback(Canvas* canvas, void* ctx) {
    AppStruct* app = ctx;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    elements_draw_fitted_text(canvas, 2, 2, AlignLeft, AlignTop, 105, L10N(Title));
    canvas_draw_icon(
        canvas, 112, 1, app->connected ? &I_Ble_connected_15x15 : &I_Ble_disconnected_15x15);

    canvas_set_font(canvas, FontSecondary);
    if(app->connected) {
        char value[36];
        canvas_draw_icon(canvas, 3, 17, &I_ButtonUp_7x4);
        canvas_draw_icon(canvas, 3, 23, &I_ButtonDown_7x4);
        elements_draw_fitted_text(canvas, 14, 16, AlignLeft, AlignTop, 50, L10N(Delay));
        snprintf(value, sizeof(value), L10N(Seconds), app->delay);
        elements_draw_fitted_text(canvas, 126, 16, AlignRight, AlignTop, 58, value);

        canvas_draw_icon(canvas, 2, 31, &I_Ok_btn_9x9);
        elements_draw_fitted_text(
            canvas, 14, 29, AlignLeft, AlignTop, 48, app->shooting ? L10N(Stop) : L10N(Start));
        canvas_draw_icon(canvas, 65, 32, &I_ButtonRight_4x7);
        elements_draw_fitted_text(canvas, 72, 29, AlignLeft, AlignTop, 54, L10N(SingleShot));

        canvas_draw_icon(canvas, 3, 46, &I_ButtonLeft_4x7);
        elements_draw_fitted_text(canvas, 14, 43, AlignLeft, AlignTop, 61, L10N(ResetCount));
        snprintf(value, sizeof(value), L10N(Shots), app->shots);
        elements_draw_fitted_text(canvas, 126, 43, AlignRight, AlignTop, 49, value);
    } else {
        canvas_draw_icon(canvas, 1, 21, &I_WarningDolphin_45x42);
        elements_text_box(canvas, 50, 21, 76, 28, AlignCenter, AlignTop, L10N(AwaitBluetooth), false);
        elements_draw_fitted_text(canvas, 126, 51, AlignRight, AlignTop, 76, L10N(Author));
    }
}

//Input callbacks
static void input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    //Getting our event queue
    FuriMessageQueue* event_queue = ctx;

    //Adding the event to our custom Struct
    IosTriggerEvent event = {.type = EventTypeInput, .input = *input_event};

    //Adding our event to the event queue
    furi_message_queue_put(event_queue, &event, FuriWaitForever);
}

//Timer callback
static void timer_callback(void* ctx) {
    //check eventqueue is not null
    furi_assert(ctx);
    //Getting our event queue
    FuriMessageQueue* event_queue = ctx;
    //creating event and adding it to the event list
    IosTriggerEvent event = {.type = EventTypeTick};
    furi_message_queue_put(event_queue, &event, 0);
}

static void bt_hid_connection_status_changed_callback(BtStatus status, void* context) {
    furi_assert(context);
    AppStruct* app = context;
    app->connected = (status == BtStatusConnected);
    view_port_update(app->view_port);
}

AppStruct* appStructAlloc() {
    AppStruct* app = malloc(sizeof(AppStruct));
    //Init bluetooth
    app->bt = furi_record_open(RECORD_BT);
    //Drawing to be displayed
    app->gui = furi_record_open(RECORD_GUI);
    //Display
    app->view_port = view_port_alloc();
    //Init notifications (used for led blink)
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->connected = false;
    app->running = true;
    app->delay = 1;
    return app;
}

void cleanUpBeforeYouLeave(AppStruct* app) {
    furi_assert(app);
    //Freeing notifications
    furi_record_close(RECORD_NOTIFICATION);
    app->notifications = NULL;
    //Remove gui from display
    gui_remove_view_port(app->gui, app->view_port);
    //Freeing display
    view_port_free(app->view_port);
    furi_record_close(RECORD_GUI);
    app->gui = NULL;
    furi_record_close(RECORD_BT);
    app->bt = NULL;
    free(app);
}
