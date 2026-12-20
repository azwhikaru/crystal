#include <locale/locale_strings.h>
#include "../infrared_app_i.h"

#include "common/infrared_scene_universal_common.h"

void infrared_scene_universal_audio_on_enter(void* context) {
    InfraredApp* infrared = context;
    ButtonPanel* button_panel = infrared->button_panel;
    InfraredBruteForce* brute_force = infrared->brute_force;

    infrared_brute_force_set_db_filename(brute_force, EXT_PATH("infrared/assets/audio.ir"));

    button_panel_reserve(button_panel, 2, 4);
    uint32_t i = 0;
    button_panel_add_item(
        button_panel,
        i,
        0,
        0,
        6,
        14,
        &I_power_19x20,
        &I_power_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Power");
    button_panel_add_item(
        button_panel,
        i,
        1,
        0,
        39,
        14,
        &I_mute_19x20,
        &I_mute_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Mute");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        1,
        1,
        50,
        30,
        21,
        L10N_REF(InfraredKeyPlay),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Play");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        2,
        1,
        77,
        31,
        21,
        L10N_REF(InfraredKeyPause),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Pause");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        3,
        1,
        110,
        30,
        17,
        L10N_REF(InfraredKeyPrevious),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Prev");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        1,
        3,
        33,
        110,
        30,
        17,
        L10N_REF(InfraredKeyNext),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Next");
    button_panel_add_item(
        button_panel,
        i,
        1,
        2,
        37,
        86,
        &I_voldown_24x21,
        &I_voldown_hover_24x21,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Vol_dn");
    button_panel_add_item(
        button_panel,
        i,
        1,
        1,
        37,
        50,
        &I_volup_24x21,
        &I_volup_hover_24x21,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Vol_up");

    button_panel_add_centered_label_ref(
        button_panel, 0, 11, 64, FontCompact, L10N_REF(InfraredAudio));
    button_panel_add_centered_label_ref(
        button_panel, 0, 46, 32, FontCompact, L10N_REF(InfraredKeyPower));
    button_panel_add_centered_label_ref(
        button_panel, 32, 46, 32, FontCompact, L10N_REF(InfraredKeyMute));
    button_panel_add_centered_label_ref(
        button_panel, 32, 83, 32, FontCompact, L10N_REF(InfraredKeyVolume));

    infrared_scene_universal_common_on_enter(context);
}

bool infrared_scene_universal_audio_on_event(void* context, SceneManagerEvent event) {
    return infrared_scene_universal_common_on_event(context, event);
}

void infrared_scene_universal_audio_on_exit(void* context) {
    infrared_scene_universal_common_on_exit(context);
}
