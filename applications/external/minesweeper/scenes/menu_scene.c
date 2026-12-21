#include "../minesweeper.h"

static void minesweeper_menu_scene_dialog_callback(DialogExResult result, void* context) {
    furi_assert(context);

    MineSweeperApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, result);
}

void minesweeper_scene_menu_screen_on_enter(void* context) {
    furi_assert(context);
    MineSweeperApp* app = (MineSweeperApp*)context;

    view_dispatcher_switch_to_view(app->view_dispatcher, MineSweeperLoadingView);

    dialog_ex_set_context(app->menu_screen, app);

    static const LocaleResource prompts[] = {
        L10N_REF(Farewell01),
        L10N_REF(Farewell02),
        L10N_REF(Farewell03),
        L10N_REF(Farewell04),
        L10N_REF(Farewell05),
        L10N_REF(Farewell06),
        L10N_REF(Farewell07),
        L10N_REF(Farewell08),
        L10N_REF(Farewell09),
        L10N_REF(Farewell10),
        L10N_REF(Farewell11),
        L10N_REF(Farewell12),
        L10N_REF(Farewell13),
        L10N_REF(Farewell14),
        L10N_REF(Farewell15),
        L10N_REF(Farewell16),
        L10N_REF(Farewell17),
        L10N_REF(Farewell18),
        L10N_REF(Farewell19),
        L10N_REF(Farewell20),
    };

    dialog_ex_set_header_ref(app->menu_screen, L10N_REF(ExitTitle), 96, 4, AlignCenter, AlignTop);
    const uint32_t prompt_index = furi_hal_random_get() % COUNT_OF(prompts);
    dialog_ex_set_text_ref(
        app->menu_screen, prompts[prompt_index], 96, 22, AlignCenter, AlignTop);
    dialog_ex_set_icon(app->menu_screen, 8, 4, &I_WarningDolphin_45x42);

    dialog_ex_set_left_button_text_ref(app->menu_screen, L10N_REF(Resume));
    dialog_ex_set_center_button_text_ref(app->menu_screen, L10N_REF(Setup));
    dialog_ex_set_right_button_text_ref(app->menu_screen, L10N_REF(Exit));

    dialog_ex_set_result_callback(app->menu_screen, minesweeper_menu_scene_dialog_callback);

    view_dispatcher_switch_to_view(app->view_dispatcher, MineSweeperMenuView);
}

bool minesweeper_scene_menu_screen_on_event(void* context, SceneManagerEvent event) {
    furi_assert(context);

    MineSweeperApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        switch(event.event) {
        case DialogExResultLeft:
            if(!scene_manager_search_and_switch_to_previous_scene(
                   app->scene_manager, MineSweeperSceneGameScreen)) {
                scene_manager_stop(app->scene_manager);
                view_dispatcher_stop(app->view_dispatcher);
            }

            consumed = true;
            break;

        case DialogExResultRight:
            scene_manager_stop(app->scene_manager);
            view_dispatcher_stop(app->view_dispatcher);
            consumed = true;
            break;

        case DialogExResultCenter:
            scene_manager_next_scene(app->scene_manager, MineSweeperSceneSettingsScreen);
            consumed = true;
            break;

        default:
            break;
        }
    }

    return consumed;
}

void minesweeper_scene_menu_screen_on_exit(void* context) {
    furi_assert(context);
    MineSweeperApp* app = (MineSweeperApp*)context;

    dialog_ex_reset(app->menu_screen);
}
