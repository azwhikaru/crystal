#include <locale/locale_strings.h>
#include "../infrared_app_i.h"

#include "common/infrared_scene_universal_common.h"

void infrared_scene_universal_leds_on_enter(void* context) {
    InfraredApp* infrared = context;
    ButtonPanel* button_panel = infrared->button_panel;
    InfraredBruteForce* brute_force = infrared->brute_force;

    // Button codes
    // Power_off, Power_on, Brightness_up, Brightness_dn, Red, Blue, Green, White

    infrared_brute_force_set_db_filename(brute_force, EXT_PATH("infrared/assets/leds.ir"));

    button_panel_reserve(button_panel, 2, 4);
    uint32_t i = 0;
    button_panel_add_item(
        button_panel,
        i,
        0,
        0,
        10,
        11,
        &I_power_19x20,
        &I_power_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Power_on");

    button_panel_add_item(
        button_panel,
        i,
        1,
        0,
        35,
        11,
        &I_off_19x20,
        &I_off_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Power_off");

    button_panel_add_item(
        button_panel,
        i,
        0,
        1,
        10,
        42,
        &I_plus_19x20,
        &I_plus_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Brightness_up");

    button_panel_add_item(
        button_panel,
        i,
        1,
        1,
        35,
        42,
        &I_minus_19x20,
        &I_minus_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Brightness_dn");

    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        2,
        2,
        74,
        29,
        20,
        L10N_REF(InfraredKeyRed),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Red");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        1,
        2,
        32,
        74,
        32,
        20,
        L10N_REF(InfraredKeyGreen),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Green");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        3,
        2,
        98,
        29,
        20,
        L10N_REF(InfraredKeyBlue),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Blue");
    button_panel_add_text_item_ref(
        button_panel,
        i,
        1,
        3,
        32,
        98,
        32,
        20,
        L10N_REF(InfraredKeyWhite),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "White");

    button_panel_add_centered_label_ref(
        button_panel, 0, 9, 64, FontCompact, L10N_REF(InfraredLEDs));
    button_panel_add_centered_label_ref(
        button_panel, 0, 40, 32, FontCompact, L10N_REF(InfraredKeyOn));
    button_panel_add_centered_label_ref(
        button_panel, 32, 40, 32, FontCompact, L10N_REF(InfraredKeyOff));
    button_panel_add_centered_label_ref(
        button_panel, 0, 71, 64, FontCompact, L10N_REF(InfraredKeyBrightness));
    button_panel_add_centered_label_ref(
        button_panel, 0, 126, 64, FontCompact, L10N_REF(InfraredKeyColor));

    infrared_scene_universal_common_on_enter(context);
}

bool infrared_scene_universal_leds_on_event(void* context, SceneManagerEvent event) {
    return infrared_scene_universal_common_on_event(context, event);
}

void infrared_scene_universal_leds_on_exit(void* context) {
    infrared_scene_universal_common_on_exit(context);
}
