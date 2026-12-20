#include <locale/locale_strings.h>
#include "../infrared_app_i.h"

#include "common/infrared_scene_universal_common.h"

void infrared_scene_universal_digital_sign_on_enter(void* context) {
    InfraredApp* infrared = context;
    ButtonPanel* button_panel = infrared->button_panel;
    InfraredBruteForce* brute_force = infrared->brute_force;

    infrared_brute_force_set_db_filename(brute_force, EXT_PATH("infrared/assets/digital_sign.ir"));

    button_panel_reserve(button_panel, 2, 2);
    uint32_t i = 0;
    button_panel_add_item(
        button_panel,
        i,
        0,
        0,
        6,
        24,
        &I_power_19x20,
        &I_power_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "POWER");

    button_panel_add_item(
        button_panel,
        i,
        1,
        0,
        38,
        24,
        &I_input_19x20,
        &I_input_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "SOURCE");

    button_panel_add_item(
        button_panel,
        i,
        0,
        1,
        6,
        58,
        &I_play_19x20,
        &I_play_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "PLAY");

    button_panel_add_item(
        button_panel,
        i,
        1,
        1,
        38,
        58,
        &I_stop_19x20,
        &I_stop_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "STOP");

    button_panel_add_centered_label_ref(
        button_panel, 0, 11, 64, FontCompact, L10N_REF(InfraredPanelSignage));
    button_panel_add_centered_label_ref(
        button_panel, 0, 54, 32, FontCompact, L10N_REF(InfraredKeyPower));
    button_panel_add_centered_label_ref(
        button_panel, 32, 54, 32, FontCompact, L10N_REF(InfraredKeyInput));
    button_panel_add_centered_label_ref(
        button_panel, 0, 88, 32, FontCompact, L10N_REF(InfraredKeyPlay));
    button_panel_add_centered_label_ref(
        button_panel, 32, 88, 32, FontCompact, L10N_REF(InfraredKeyStop));

    infrared_scene_universal_common_on_enter(context);
}

bool infrared_scene_universal_digital_sign_on_event(void* context, SceneManagerEvent event) {
    return infrared_scene_universal_common_on_event(context, event);
}

void infrared_scene_universal_digital_sign_on_exit(void* context) {
    infrared_scene_universal_common_on_exit(context);
}
