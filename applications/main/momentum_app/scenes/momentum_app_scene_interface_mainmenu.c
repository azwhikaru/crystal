#include <locale/locale_strings.h>
#include "../momentum_app.h"

enum VarItemListIndex {
    VarItemListIndexMenuStyle,
    VarItemListIndexResetMenu,
    VarItemListIndexItem,
    VarItemListIndexAddItem,
    VarItemListIndexMoveItem,
    VarItemListIndexRemoveItem,
};

void momentum_app_scene_interface_mainmenu_var_item_list_callback(void* context, uint32_t index) {
    MomentumApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

const LocaleResource menu_style_names[MenuStyleCount] = {
    L10N_REF(NfcList),
    L10N_REF(MomentumAppWii),
    L10N_REF(MomentumAppDSi),
    L10N_REF(MomentumAppPS4),
    L10N_REF(MomentumAppVertical),
    L10N_REF(MomentumAppC64),
    L10N_REF(MomentumAppCompact),
    L10N_REF(MomentumAppMNTM),
    L10N_REF(MomentumAppCoverFlow),
};
static void momentum_app_scene_interface_mainmenu_menu_style_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, menu_style_names[index]);
    momentum_settings.menu_style = index;
    app->save_settings = true;
}

static void momentum_app_scene_interface_mainmenu_app_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    app->mainmenu_app_index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(
        item, *CharList_get(app->mainmenu_app_labels, app->mainmenu_app_index));
    size_t count = CharList_size(app->mainmenu_app_labels);
    char label[20];
    snprintf(label, sizeof(label), L10N(MomentumAppItemUU), 1 + app->mainmenu_app_index, count);
    variable_item_set_item_label(item, label);
}

static void momentum_app_scene_interface_mainmenu_move_app_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    uint8_t idx = app->mainmenu_app_index;
    size_t size = CharList_size(app->mainmenu_app_labels);
    uint8_t dir = variable_item_get_current_value_index(item);
    if(size >= 2) {
        if(dir == 2 && idx != size - 1) {
            // Right
            CharList_swap_at(app->mainmenu_app_labels, idx, idx + 1);
            CharList_swap_at(app->mainmenu_app_exes, idx, idx + 1);
            app->mainmenu_app_index++;
        } else if(dir == 0 && idx != 0) {
            // Left
            CharList_swap_at(app->mainmenu_app_labels, idx, idx - 1);
            CharList_swap_at(app->mainmenu_app_exes, idx, idx - 1);
            app->mainmenu_app_index--;
        }
        view_dispatcher_send_custom_event(app->view_dispatcher, VarItemListIndexMoveItem);
    }
    variable_item_set_current_value_index(item, 1);
}

void momentum_app_scene_interface_mainmenu_on_enter(void* context) {
    MomentumApp* app = context;
    VariableItemList* var_item_list = app->var_item_list;
    VariableItem* item;

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppMenuStyle),
        MenuStyleCount,
        momentum_app_scene_interface_mainmenu_menu_style_changed,
        app);
    variable_item_set_current_value_ref(item, menu_style_names[momentum_settings.menu_style]);
    variable_item_set_current_value_index(item, momentum_settings.menu_style);

    variable_item_list_add_ref(var_item_list, L10N_REF(MomentumAppResetMenu), 0, NULL, app);

    size_t count = CharList_size(app->mainmenu_app_labels);
    item = variable_item_list_add_ref(
        var_item_list, L10N_REF(MomentumAppItem), count, momentum_app_scene_interface_mainmenu_app_changed, app);
    if(count) {
        app->mainmenu_app_index = CLAMP(app->mainmenu_app_index, count - 1, 0U);
        char label[21];
        snprintf(label, sizeof(label), L10N(MomentumAppItemUU), 1 + app->mainmenu_app_index, count);
        variable_item_set_item_label(item, label);
        variable_item_set_current_value_text(
            item, *CharList_get(app->mainmenu_app_labels, app->mainmenu_app_index));
    } else {
        app->mainmenu_app_index = 0;
        variable_item_set_current_value_ref(item, L10N_REF(CommonNone));
    }
    variable_item_set_current_value_index(item, app->mainmenu_app_index);

    variable_item_list_add_ref(var_item_list, L10N_REF(MomentumAppAddItem), 0, NULL, app);

    item = variable_item_list_add_ref(
        var_item_list, L10N_REF(MomentumAppMoveItem), 3, momentum_app_scene_interface_mainmenu_move_app_changed, app);
    variable_item_set_current_value_text(item, "");
    variable_item_set_current_value_index(item, 1);
    variable_item_set_locked_ref(item, count < 2, L10N_REF(MomentumAppCanTMoveWithLessThan));

    variable_item_list_add_ref(var_item_list, L10N_REF(MomentumAppRemoveItem), 0, NULL, app);

    variable_item_list_set_enter_callback(
        var_item_list, momentum_app_scene_interface_mainmenu_var_item_list_callback, app);

    variable_item_list_set_selected_item(
        var_item_list,
        scene_manager_get_scene_state(app->scene_manager, MomentumAppSceneInterfaceMainmenu));

    view_dispatcher_switch_to_view(app->view_dispatcher, MomentumAppViewVarItemList);
}

bool momentum_app_scene_interface_mainmenu_on_event(void* context, SceneManagerEvent event) {
    MomentumApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(
            app->scene_manager, MomentumAppSceneInterfaceMainmenu, event.event);
        consumed = true;
        switch(event.event) {
        case VarItemListIndexMenuStyle:
            scene_manager_next_scene(app->scene_manager, MomentumAppSceneInterfaceMainmenuStyle);
            break;
        case VarItemListIndexResetMenu:
            scene_manager_next_scene(app->scene_manager, MomentumAppSceneInterfaceMainmenuReset);
            break;
        case VarItemListIndexRemoveItem:
            if(!CharList_size(app->mainmenu_app_labels)) break;
            if(!CharList_size(app->mainmenu_app_exes)) break;
            free(*CharList_get(app->mainmenu_app_labels, app->mainmenu_app_index));
            free(*CharList_get(app->mainmenu_app_exes, app->mainmenu_app_index));
            CharList_remove_v(
                app->mainmenu_app_labels, app->mainmenu_app_index, app->mainmenu_app_index + 1);
            CharList_remove_v(
                app->mainmenu_app_exes, app->mainmenu_app_index, app->mainmenu_app_index + 1);
            /* fall through */
        case VarItemListIndexMoveItem: {
            app->save_mainmenu_apps = true;
            size_t count = CharList_size(app->mainmenu_app_labels);
            VariableItem* item = variable_item_list_get(app->var_item_list, VarItemListIndexItem);
            if(count) {
                app->mainmenu_app_index = CLAMP(app->mainmenu_app_index, count - 1, 0U);
                char label[21];
                snprintf(label, sizeof(label), L10N(MomentumAppItemUU), 1 + app->mainmenu_app_index, count);
                variable_item_set_item_label(item, label);
                variable_item_set_current_value_text(
                    item, *CharList_get(app->mainmenu_app_labels, app->mainmenu_app_index));
            } else {
                app->mainmenu_app_index = 0;
                variable_item_set_item_label_ref(item, L10N_REF(MomentumAppItem));
                variable_item_set_current_value_ref(item, L10N_REF(CommonNone));
            }
            variable_item_set_current_value_index(item, app->mainmenu_app_index);
            variable_item_set_values_count(item, count);
            break;
        }
        case VarItemListIndexAddItem:
            scene_manager_next_scene(app->scene_manager, MomentumAppSceneInterfaceMainmenuAdd);
            break;
        default:
            break;
        }
    }

    return consumed;
}

void momentum_app_scene_interface_mainmenu_on_exit(void* context) {
    MomentumApp* app = context;
    variable_item_list_reset(app->var_item_list);
}
