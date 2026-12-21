#include <locale/locale_strings.h>
#include "../metroflip_i.h"
#include <nfc/protocols/mf_classic/mf_classic.h>

void metroflip_scene_start_submenu_callback(void* context, uint32_t index) {
    Metroflip* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void metroflip_scene_start_on_enter(void* context) {
    Metroflip* app = context;
    Submenu* submenu = app->submenu;

    // Clean up any previously loaded MFC data when returning to start
    if(app->mfc_data) {
        mf_classic_free(app->mfc_data);
        app->mfc_data = NULL;
    }

    submenu_set_header_ref(submenu, L10N_REF(UiMetroflip));

    submenu_add_item_ref(submenu, L10N_REF(UiScanCard), MetroflipSceneAuto, metroflip_scene_start_submenu_callback, app);

    submenu_add_item_ref(submenu, L10N_REF(UiOVChipkaartUnstable), MetroflipSceneOVC, metroflip_scene_start_submenu_callback, app);

    submenu_add_item_ref(submenu, L10N_REF(UiSaved_3822fc21), MetroflipSceneLoad, metroflip_scene_start_submenu_callback, app);

    submenu_add_item_ref(submenu, L10N_REF(UiSupportedCards), MetroflipSceneSupported, metroflip_scene_start_submenu_callback, app);

    submenu_add_item_ref(submenu, L10N_REF(UiAbout), MetroflipSceneAbout, metroflip_scene_start_submenu_callback, app);

    submenu_add_item_ref(submenu, L10N_REF(UiCredits_8eaae8e2), MetroflipSceneCredits, metroflip_scene_start_submenu_callback, app);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, MetroflipSceneStart));

    notification_message(app->notifications, &sequence_display_backlight_on);
    view_dispatcher_switch_to_view(app->view_dispatcher, MetroflipViewSubmenu);
}

bool metroflip_scene_start_on_event(void* context, SceneManagerEvent event) {
    Metroflip* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, MetroflipSceneStart, event.event);
        consumed = true;
        scene_manager_next_scene(app->scene_manager, event.event);
    }

    return consumed;
}

void metroflip_scene_start_on_exit(void* context) {
    Metroflip* app = context;
    submenu_reset(app->submenu);
}
