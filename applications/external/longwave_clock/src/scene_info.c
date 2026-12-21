#include <locale/locale_strings.h>
#include "scene_info.h"
#include "app_state.h"
#include "scenes.h"

void lwc_info_scene_on_enter(void* context) {
    App* app = context;

    text_box_set_text_ref(app->info_text, L10N_REF(UiLongWaveTimeStationsBroadcastTheExact));

    view_dispatcher_switch_to_view(app->view_dispatcher, LWCInfoView);
}

bool lwc_info_scene_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);

    return false;
}

void lwc_info_scene_on_exit(void* context) {
    App* app = context;

    text_box_reset(app->about);
}
