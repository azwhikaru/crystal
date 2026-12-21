#include "../minesweeper.h"

void minesweeper_scene_info_screen_on_enter(void* context) {
    furi_assert(context);

    MineSweeperApp* app = (MineSweeperApp*)context;

    widget_add_text_scroll_element_ref(app->info_screen, 1, 1, 126, 62, L10N_REF(Help));

    view_dispatcher_switch_to_view(app->view_dispatcher, MineSweeperInfoView);
}

bool minesweeper_scene_info_screen_on_event(void* context, SceneManagerEvent event) {
    furi_assert(context);

    MineSweeperApp* app = context;
    UNUSED(event);
    UNUSED(app);

    bool consumed = false;

    return consumed;
}

void minesweeper_scene_info_screen_on_exit(void* context) {
    furi_assert(context);
    MineSweeperApp* app = (MineSweeperApp*)context;

    widget_reset(app->info_screen);
}
