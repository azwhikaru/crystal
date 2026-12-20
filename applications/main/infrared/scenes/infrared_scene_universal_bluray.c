#include <locale/locale_strings.h>
#include "../infrared_app_i.h"
#include "common/infrared_scene_universal_common.h"

#define TAG "InfraredUniversalBlurayDVD"

void infrared_scene_universal_bluray_on_enter(void* context) {
    InfraredApp* infrared = context;
    ButtonPanel* button_panel = infrared->button_panel;
    InfraredBruteForce* brute_force = infrared->brute_force;

    FURI_LOG_I(TAG, "Entering Universal Blu-ray/DVD scene");

    infrared_brute_force_set_db_filename(brute_force, EXT_PATH("infrared/assets/bluray_dvd.ir"));
    FURI_LOG_I(TAG, "Set database filename: %s", EXT_PATH("infrared/assets/bluray_dvd.ir"));

    button_panel_reserve(button_panel, 2, 4);
    uint32_t i = 0;

    // Power button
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

    // Eject button (using mute icon as a placeholder)
    button_panel_add_item(
        button_panel,
        i,
        1,
        0,
        39,
        14,
        &I_eject_19x20,
        &I_eject_hover_19x20,
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Eject");

    // Play button
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        1,
        1,
        52,
        30,
        21,
        L10N_REF(InfraredKeyPlay),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Play");

    // Pause button
    button_panel_add_text_item_ref(
        button_panel,
        i,
        1,
        1,
        33,
        52,
        31,
        21,
        L10N_REF(InfraredKeyPause),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Pause");

    // Fast Backward
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        2,
        1,
        77,
        30,
        21,
        L10N_REF(InfraredKeyRewind),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Fast_ba");

    // Fast Forward button
    button_panel_add_text_item_ref(
        button_panel,
        i,
        1,
        2,
        33,
        77,
        30,
        21,
        L10N_REF(InfraredKeyFastForward),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Fast_fo");

    // OK/Select Button
    button_panel_add_text_item_ref(
        button_panel,
        i,
        0,
        3,
        1,
        102,
        30,
        21,
        L10N_REF(InfraredKeyOk),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Ok");

    // Subtitle/CC Button
    button_panel_add_text_item_ref(
        button_panel,
        i,
        1,
        3,
        33,
        102,
        30,
        21,
        L10N_REF(InfraredKeySubtitle),
        infrared_scene_universal_common_item_callback,
        context);
    infrared_brute_force_add_record(brute_force, i++, "Subtitle");

    button_panel_add_centered_label_ref(
        button_panel, 0, 11, 64, FontCompact, L10N_REF(InfraredBluRayDVD));
    button_panel_add_centered_label_ref(
        button_panel, 0, 46, 32, FontCompact, L10N_REF(InfraredKeyPower));
    button_panel_add_centered_label_ref(
        button_panel, 32, 46, 32, FontCompact, L10N_REF(InfraredKeyEject));

    FURI_LOG_I(TAG, "Calling infrared_scene_universal_common_on_enter");
    infrared_scene_universal_common_on_enter(context);
    FURI_LOG_I(TAG, "Finished infrared_scene_universal_common_on_enter");
}

bool infrared_scene_universal_bluray_on_event(void* context, SceneManagerEvent event) {
    FURI_LOG_D(
        TAG, "Universal Blu-ray/DVD scene event: type=%d, event=%ld", event.type, event.event);

    bool result = infrared_scene_universal_common_on_event(context, event);

    FURI_LOG_D(TAG, "infrared_scene_universal_common_on_event result: %d", result);

    return result;
}

void infrared_scene_universal_bluray_on_exit(void* context) {
    FURI_LOG_D(TAG, "Exiting Universal Blu-ray/DVD scene");

    InfraredApp* infrared = context;
    FURI_LOG_D(
        TAG,
        "Brute force state before exit: started=%d",
        infrared_brute_force_is_started(infrared->brute_force));

    infrared_scene_universal_common_on_exit(context);

    FURI_LOG_D(TAG, "Finished exiting Universal Blu-ray/DVD scene");
}
