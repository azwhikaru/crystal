#include <locale/locale_strings.h>
#include "../momentum_app.h"

enum VarItemListIndex {
    VarItemListIndexAssetPack,
    VarItemListIndexAnimSpeed,
    VarItemListIndexCycleAnims,
    VarItemListIndexUnlockAnims,
};

void momentum_app_scene_interface_graphics_var_item_list_callback(void* context, uint32_t index) {
    MomentumApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void momentum_app_scene_interface_graphics_asset_pack_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(
        item, index == 0 ? L10N(SystemDefault) : *CharList_get(app->asset_pack_names, index - 1));
    strlcpy(
        momentum_settings.asset_pack,
        index == 0 ? "" : *CharList_get(app->asset_pack_names, index - 1),
        ASSET_PACKS_NAME_LEN);
    app->asset_pack_index = index;
    app->save_settings = true;
    app->apply_pack = true;
}

const char* const anim_speed_names[] = {
    "25%",
    "50%",
    "75%",
    "100%",
    "125%",
    "150%",
    "175%",
    "200%",
    "225%",
    "250%",
    "275%",
    "300%",
};
const uint32_t anim_speed_values[COUNT_OF(anim_speed_names)] = {
    25,
    50,
    75,
    100,
    125,
    150,
    175,
    200,
    225,
    250,
    275,
    300,
};
static void momentum_app_scene_interface_graphics_anim_speed_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, anim_speed_names[index]);
    momentum_settings.anim_speed = anim_speed_values[index];
    app->save_settings = true;
}

const LocaleResource cycle_anims_names[] = {
    L10N_REF(CommonOFF),
    L10N_REF(MomentumAppMetaTxt),
    L10N_REF(MomentumApp15S),
    L10N_REF(MomentumApp30S),
    L10N_REF(MomentumApp1M),
    L10N_REF(MomentumApp2M),
    L10N_REF(MomentumApp5M),
    L10N_REF(MomentumApp10M),
    L10N_REF(MomentumApp15M),
    L10N_REF(MomentumApp30M),
    L10N_REF(MomentumApp1H),
    L10N_REF(MomentumApp2H),
    L10N_REF(MomentumApp6H),
    L10N_REF(MomentumApp12H),
    L10N_REF(MomentumApp24H),
};
const int32_t cycle_anims_values[COUNT_OF(cycle_anims_names)] = {
    -1,
    0,
    15,
    30,
    60,
    120,
    300,
    600,
    900,
    1800,
    3600,
    7200,
    21600,
    43200,
    86400,
};
static void momentum_app_scene_interface_graphics_cycle_anims_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, cycle_anims_names[index]);
    momentum_settings.cycle_anims = cycle_anims_values[index];
    app->save_settings = true;
}

static void momentum_app_scene_interface_graphics_unlock_anims_changed(VariableItem* item) {
    MomentumApp* app = variable_item_get_context(item);
    bool value = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, value ? L10N_REF(CommonON) : L10N_REF(CommonOFF));
    momentum_settings.unlock_anims = value;
    app->save_settings = true;
}

void momentum_app_scene_interface_graphics_on_enter(void* context) {
    MomentumApp* app = context;
    VariableItemList* var_item_list = app->var_item_list;
    VariableItem* item;
    uint8_t value_index;

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppAssetPack),
        CharList_size(app->asset_pack_names) + 1,
        momentum_app_scene_interface_graphics_asset_pack_changed,
        app);
    variable_item_set_current_value_index(item, app->asset_pack_index);
    variable_item_set_current_value_text(
        item,
        app->asset_pack_index == 0 ?
            L10N(SystemDefault) :
            *CharList_get(app->asset_pack_names, app->asset_pack_index - 1));

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppAnimSpeed),
        COUNT_OF(anim_speed_names),
        momentum_app_scene_interface_graphics_anim_speed_changed,
        app);
    value_index = value_index_uint32(
        momentum_settings.anim_speed, anim_speed_values, COUNT_OF(anim_speed_values));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_text(item, anim_speed_names[value_index]);

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppCycleAnims),
        COUNT_OF(cycle_anims_names),
        momentum_app_scene_interface_graphics_cycle_anims_changed,
        app);
    value_index = value_index_int32(
        momentum_settings.cycle_anims, cycle_anims_values, COUNT_OF(cycle_anims_values));
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_ref(item, cycle_anims_names[value_index]);

    item = variable_item_list_add_ref(
        var_item_list,
        L10N_REF(MomentumAppUnlockAnims),
        2,
        momentum_app_scene_interface_graphics_unlock_anims_changed,
        app);
    variable_item_set_current_value_index(item, momentum_settings.unlock_anims);
    variable_item_set_current_value_ref(item, momentum_settings.unlock_anims ? L10N_REF(CommonON) : L10N_REF(CommonOFF));

    variable_item_list_set_enter_callback(
        var_item_list, momentum_app_scene_interface_graphics_var_item_list_callback, app);

    variable_item_list_set_selected_item(
        var_item_list,
        scene_manager_get_scene_state(app->scene_manager, MomentumAppSceneInterfaceGraphics));

    view_dispatcher_switch_to_view(app->view_dispatcher, MomentumAppViewVarItemList);
}

bool momentum_app_scene_interface_graphics_on_event(void* context, SceneManagerEvent event) {
    MomentumApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(
            app->scene_manager, MomentumAppSceneInterfaceGraphics, event.event);
        consumed = true;
        switch(event.event) {
        case VarItemListIndexAssetPack:
            scene_manager_next_scene(app->scene_manager, MomentumAppSceneInterfaceGraphicsPack);
        default:
            break;
        }
    }

    return consumed;
}

void momentum_app_scene_interface_graphics_on_exit(void* context) {
    MomentumApp* app = context;
    variable_item_list_reset(app->var_item_list);
}
