#include <locale/locale_strings.h>
#include "../infrared_app_i.h"

#include "common/infrared_scene_universal_common.h"

void infrared_scene_universal_fan_on_enter(void* context) {
    InfraredApp* infrared = context;
    ButtonPanel* button_panel = infrared->button_panel;
    InfraredBruteForce* brute_force = infrared->brute_force;

    infrared_brute_force_set_db_filename(brute_force, EXT_PATH("infrared/assets/fans.ir"));

    //TODO Improve Fan universal remote
    button_panel_reserve(button_panel, 2, 3);
    uint32_t i = 0;
    button_panel_add_item(
        button_panel,
        i,
        0,
        0,
        6,
        23,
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
        23,
        &I_mode_19x20,
        &I_mode_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Mode");

    button_panel_add_item(
        button_panel,
        i,
        1,
        1,
        37,
        58,
        &I_volup_24x21,
        &I_volup_hover_24x21,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Speed_up");
    button_panel_add_item(
        button_panel,
        i,
        1,
        2,
        37,
        94,
        &I_voldown_24x21,
        &I_voldown_hover_24x21,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Speed_dn");
    button_panel_add_item(
        button_panel,
        i,
        0,
        1,
        6,
        58,
        &I_rotate_19x20,
        &I_rotate_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Rotate");

    button_panel_add_item(
        button_panel,
        i,
        0,
        2,
        6,
        94,
        &I_timer_19x20,
        &I_timer_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Timer");

    button_panel_add_centered_label_ref(
        button_panel, 0, 11, 64, FontCompact, L10N_REF(InfraredFans));
    button_panel_add_centered_label_ref(
        button_panel, 0, 55, 32, FontCompact, L10N_REF(InfraredKeyPower));
    button_panel_add_centered_label_ref(
        button_panel, 32, 55, 32, FontCompact, L10N_REF(InfraredKeyMode));
    button_panel_add_centered_label_ref(
        button_panel, 0, 90, 32, FontCompact, L10N_REF(InfraredKeyRotate));
    button_panel_add_centered_label_ref(
        button_panel, 0, 126, 32, FontCompact, L10N_REF(InfraredKeyTimer));
    button_panel_add_centered_label_ref(
        button_panel, 32, 91, 32, FontCompact, L10N_REF(InfraredKeySpeed));

    infrared_scene_universal_common_on_enter(context);
}

bool infrared_scene_universal_fan_on_event(void* context, SceneManagerEvent event) {
    return infrared_scene_universal_common_on_event(context, event);
}

void infrared_scene_universal_fan_on_exit(void* context) {
    infrared_scene_universal_common_on_exit(context);
}
