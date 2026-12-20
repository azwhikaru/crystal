#include <locale/locale_strings.h>
#include "../infrared_app_i.h"
#include <dolphin/dolphin.h>

const InfraredEasyButton infrared_easy_buttons[] = {
    {"Power", L10N_REF(InfraredKeyPower)},
    {"Vol_up", L10N_REF(InfraredKeyVolUp)},
    {"Vol_dn", L10N_REF(InfraredKeyVolDown)},
    {"Mute", L10N_REF(InfraredKeyMute)},
    {"Ch_up", L10N_REF(InfraredKeyChannelUp)},
    {"Ch_dn", L10N_REF(InfraredKeyChannelDown)},
    {"Ok", L10N_REF(InfraredKeyOk)},
    {"Up", L10N_REF(InfraredKeyUp)},
    {"Down", L10N_REF(InfraredKeyDown)},
    {"Left", L10N_REF(InfraredKeyLeft)},
    {"Right", L10N_REF(InfraredKeyRight)},
    {"Menu", L10N_REF(InfraredKeyMenu)},
    {"Back", L10N_REF(InfraredKeyBack)},
    {"Play", L10N_REF(InfraredKeyPlay)},
    {"Pause", L10N_REF(InfraredKeyPause)},
    {"Stop", L10N_REF(InfraredKeyStop)},
    {"Next", L10N_REF(InfraredKeyNext)},
    {"Prev", L10N_REF(InfraredKeyPrevious)},
    {"FF", L10N_REF(InfraredKeyFastForward)},
    {"Rew", L10N_REF(InfraredKeyRewind)},
    {"Input", L10N_REF(InfraredKeyInput)},
    {"Exit", L10N_REF(InfraredKeyExit)},
    {"Eject", L10N_REF(InfraredKeyEject)},
    {"Subtitle", L10N_REF(InfraredKeySubtitle)},
};
const size_t infrared_easy_button_count = COUNT_OF(infrared_easy_buttons);

static const InfraredEasyButton infrared_library_buttons[] = {
    {"Brightness_dn", L10N_REF(InfraredKeyDimmer)},
    {"Brightness_up", L10N_REF(InfraredKeyBrighter)},
    {"Ch_next", L10N_REF(InfraredKeyChannelUp)},
    {"Ch_prev", L10N_REF(InfraredKeyChannelDown)},
    {"Cool_hi", L10N_REF(InfraredKeyCoolHigh)},
    {"Cool_lo", L10N_REF(InfraredKeyCoolLow)},
    {"Dh", L10N_REF(InfraredKeyDry)},
    {"Fast_ba", L10N_REF(InfraredKeyRewind)},
    {"Fast_fo", L10N_REF(InfraredKeyFastForward)},
    {"Heat_hi", L10N_REF(InfraredKeyHeatHigh)},
    {"Heat_lo", L10N_REF(InfraredKeyHeatLow)},
    {"Mode", L10N_REF(InfraredKeyMode)},
    {"Off", L10N_REF(InfraredKeyOff)},
    {"Power_off", L10N_REF(InfraredKeyOff)},
    {"Power_on", L10N_REF(InfraredKeyOn)},
    {"Rotate", L10N_REF(InfraredKeyRotate)},
    {"Source", L10N_REF(InfraredKeyInput)},
    {"Speed_dn", L10N_REF(InfraredKeySpeedDown)},
    {"Speed_up", L10N_REF(InfraredKeySpeedUp)},
    {"Timer", L10N_REF(InfraredKeyTimer)},
    {"Red", L10N_REF(InfraredKeyRed)},
    {"Green", L10N_REF(InfraredKeyGreen)},
    {"Blue", L10N_REF(InfraredKeyBlue)},
    {"White", L10N_REF(InfraredKeyWhite)},
};

LocaleResource infrared_button_label(const char* name) {
    for(size_t i = 0; i < infrared_easy_button_count; ++i) {
        if(strcasecmp(name, infrared_easy_buttons[i].name) == 0)
            return infrared_easy_buttons[i].label;
    }
    for(size_t i = 0; i < COUNT_OF(infrared_library_buttons); ++i) {
        if(strcasecmp(name, infrared_library_buttons[i].name) == 0)
            return infrared_library_buttons[i].label;
    }
    return locale_resource_literal(name);
}

static void infrared_scene_learn_dialog_result_callback(DialogExResult result, void* context) {
    InfraredApp* infrared = context;
    view_dispatcher_send_custom_event(infrared->view_dispatcher, result);
}

static bool infrared_scene_learn_get_next_name(
    InfraredApp* infrared,
    int32_t start_index,
    int32_t* next_index) {
    if(!infrared->remote) return false;

    // Search through remaining button names to find one that doesn't exist
    for(int32_t i = start_index; i < (int32_t)infrared_easy_button_count; i++) {
        const char* name = infrared_easy_buttons[i].name;
        bool name_exists = false;

        // Check if this name already exists in remote
        for(size_t j = 0; j < infrared_remote_get_signal_count(infrared->remote); j++) {
            if(strcasecmp(name, infrared_remote_get_signal_name(infrared->remote, j)) == 0) {
                name_exists = true;
                break;
            }
        }

        // If we found a name that doesn't exist, return it
        if(!name_exists) {
            *next_index = i;
            return true;
        }
    }
    return false;
}

static void infrared_scene_learn_update_button_name(InfraredApp* infrared, bool increment) {
    DialogEx* dialog_ex = infrared->dialog_ex;
    int32_t button_index;

    if(infrared->app_state.is_learning_new_remote) {
        // For new remotes, use current_button_index directly
        button_index = infrared->app_state.current_button_index;
        if(increment) {
            // Only increment if we haven't reached the last button
            if(button_index + 1 < (int32_t)infrared_easy_button_count) {
                button_index++;
                infrared->app_state.current_button_index = button_index;
            }
        }
    } else if(infrared->remote) {
        // For existing remotes, find next available button name
        button_index = infrared->app_state.existing_remote_button_index;
        if(increment) {
            int32_t next_index;
            if(infrared_scene_learn_get_next_name(infrared, button_index + 1, &next_index)) {
                button_index = next_index;
                infrared->app_state.existing_remote_button_index = button_index;
            }
        }
    } else {
        button_index = 0;
    }

    // Ensure button_index is valid
    if(button_index < 0) button_index = 0;
    if(button_index >= (int32_t)infrared_easy_button_count) {
        button_index = (int32_t)infrared_easy_button_count - 1;
    }

    infrared_text_store_set(
        infrared,
        0,
        L10N(InfraredLearnPress),
        locale_resource_text(infrared_easy_buttons[button_index].label));
    dialog_ex_set_text_ref(dialog_ex, L10N_REF(InfraredLearnAim), 64, 0, AlignCenter, AlignTop);
    dialog_ex_set_header(dialog_ex, infrared->text_store[0], 64, 11, AlignCenter, AlignTop);

    // For existing remotes, check if there are any more buttons to add
    bool has_more_buttons = false;
    if(!infrared->app_state.is_learning_new_remote && infrared->remote) {
        int32_t next_index;
        has_more_buttons =
            infrared_scene_learn_get_next_name(infrared, button_index + 1, &next_index);
    } else {
        has_more_buttons = (button_index + 1 < (int32_t)infrared_easy_button_count);
    }

    // Show/hide skip button based on whether there are more buttons
    if(!has_more_buttons) {
        dialog_ex_set_center_button_text(dialog_ex, NULL);
    } else {
        dialog_ex_set_center_button_text_ref(dialog_ex, L10N_REF(NfcSkip));
    }
}

void infrared_scene_learn_on_enter(void* context) {
    InfraredApp* infrared = context;
    DialogEx* dialog_ex = infrared->dialog_ex;
    InfraredWorker* worker = infrared->worker;

    // Initialize or validate current_button_index
    if(infrared->app_state.is_learning_new_remote) {
        // If index is beyond our predefined names, reset it
        if(infrared->app_state.current_button_index >= (int32_t)infrared_easy_button_count) {
            infrared->app_state.current_button_index = 0;
        }
    } else {
        // For existing remotes, find first missing button name
        int32_t next_index;
        if(infrared_scene_learn_get_next_name(infrared, 0, &next_index)) {
            infrared->app_state.existing_remote_button_index = next_index;
        } else {
            // If no missing buttons found, start at beginning
            infrared->app_state.existing_remote_button_index = 0;
        }
    }

    infrared_worker_rx_set_received_signal_callback(
        worker, infrared_signal_received_callback, context);
    infrared_worker_rx_start(worker);
    infrared_play_notification_message(infrared, InfraredNotificationMessageBlinkStartRead);

    dialog_ex_set_text_fonts(dialog_ex, FontCompact, FontCompact);
    dialog_ex_set_icon(dialog_ex, 0, 21, &I_InfraredLearnShort_128x31);
    dialog_ex_set_header(dialog_ex, NULL, 0, 0, AlignCenter, AlignCenter);

    if(infrared->app_state.is_easy_mode) {
        infrared_scene_learn_update_button_name(infrared, false);
    } else {
        dialog_ex_set_text_ref(
            dialog_ex,
            L10N_REF(InfraredLearnManualHint),
            64,
            0,
            AlignCenter,
            AlignTop);
    }

    dialog_ex_set_left_button_text_ref(
        dialog_ex, infrared->app_state.is_easy_mode ? L10N_REF(InfraredEasy) : L10N_REF(InfraredManual));
    dialog_ex_set_right_button_text(
        dialog_ex,
        infrared->app_state.is_decode_forced  ? L10N(InfraredDecode) :
        infrared->app_state.is_decode_enabled ? L10N(InfraredAuto) :
                                                L10N(SubghzRAW));

    dialog_ex_set_context(dialog_ex, context);
    dialog_ex_set_result_callback(dialog_ex, infrared_scene_learn_dialog_result_callback);

    view_dispatcher_switch_to_view(infrared->view_dispatcher, InfraredViewDialogEx);
}

bool infrared_scene_learn_on_event(void* context, SceneManagerEvent event) {
    InfraredApp* infrared = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == InfraredCustomEventTypeSignalReceived) {
            infrared_play_notification_message(infrared, InfraredNotificationMessageSuccess);
            scene_manager_next_scene(infrared->scene_manager, InfraredSceneLearnSuccess);
            dolphin_deed(DolphinDeedIrLearnSuccess);
            consumed = true;
        } else if(event.event == DialogExResultCenter && infrared->app_state.is_easy_mode) {
            // Update with increment when skipping
            infrared_scene_learn_update_button_name(infrared, true);
            consumed = true;
        } else if(event.event == DialogExResultLeft) {
            // Toggle Easy Learn
            infrared->app_state.is_easy_mode = !infrared->app_state.is_easy_mode;
            infrared_save_settings(infrared);
            scene_manager_previous_scene(infrared->scene_manager);
            scene_manager_next_scene(infrared->scene_manager, InfraredSceneLearn);
            consumed = true;
        } else if(event.event == DialogExResultRight) {
            // Toggle signal decoding
            if(infrared->app_state.is_decode_forced) {
                // Decode -> RAW
                infrared->app_state.is_decode_enabled = false;
                infrared->app_state.is_decode_forced = false;
            } else if(infrared->app_state.is_decode_enabled) {
                // Auto -> Decode
                infrared->app_state.is_decode_forced = true;
            } else {
                // RAW -> Auto
                infrared->app_state.is_decode_enabled = true;
            }
            infrared_worker_rx_enable_signal_decoding(
                infrared->worker, infrared->app_state.is_decode_enabled);
            infrared_worker_rx_force_signal_decoding(
                infrared->worker, infrared->app_state.is_decode_forced);
            dialog_ex_set_right_button_text(
                infrared->dialog_ex,
                infrared->app_state.is_decode_forced  ? L10N(InfraredDecode) :
                infrared->app_state.is_decode_enabled ? L10N(InfraredAuto) :
                                                        L10N(SubghzRAW));
            consumed = true;
        }
    } else if(event.type == SceneManagerEventTypeBack) {
        // Reset button indices when exiting learn mode completely
        if(infrared->app_state.is_learning_new_remote) {
            infrared->app_state.current_button_index = 0;
        } else {
            infrared->app_state.existing_remote_button_index = 0;
        }
        consumed = false;
    }

    return consumed;
}

void infrared_scene_learn_on_exit(void* context) {
    InfraredApp* infrared = context;
    DialogEx* dialog_ex = infrared->dialog_ex;
    infrared_worker_rx_set_received_signal_callback(infrared->worker, NULL, NULL);
    infrared_worker_rx_stop(infrared->worker);
    infrared_play_notification_message(infrared, InfraredNotificationMessageBlinkStop);
    dialog_ex_reset(dialog_ex);
}
