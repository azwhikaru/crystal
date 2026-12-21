#include <locale/locale_strings.h>
#include "scene_about.h"
#include "app_state.h"
#include "scenes.h"
#include "flipper.h"

void lwc_about_scene_on_enter(void* context) {
    App* app = context;

    text_box_set_text_ref(app->about, L10N_REF(UiListenToLongwaveSendersTransmittingAtomicPrecisi));

    view_dispatcher_switch_to_view(app->view_dispatcher, LWCAboutView);
}

bool lwc_about_scene_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);

    return false;
}

void lwc_about_scene_on_exit(void* context) {
    App* app = context;

    text_box_reset(app->about);
}
