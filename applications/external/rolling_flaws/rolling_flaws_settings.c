#include <locale/locale_strings.h>
#include "rolling_flaws_settings.h"

void rolling_flaws_setting_change(VariableItem* item, const LocaleResource* names, uint8_t* new_index) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_ref(item, names[index]);
    *new_index = index;
}

uint32_t setting_frequency_values[] =
    {310000000, 315000000, 390000000, 433420000, 433920000, 868350000, 868800000};
const LocaleResource setting_frequency_names[] =
    {L10N_REF(Ui31000), L10N_REF(Ui31500), L10N_REF(Ui39000), L10N_REF(Ui43342), L10N_REF(Ui43392), L10N_REF(Ui86835), L10N_REF(Ui86880)};
void rolling_flaws_setting_frequency_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_frequency_names, &app->model->frequency_index);
}
const char* rolling_flaws_setting_frequency_name_get(RollingFlawsModel* model) {
    return locale_resource_text(setting_frequency_names[model->frequency_index]);
}
uint32_t rolling_flaws_setting_frequency_get(RollingFlawsModel* model) {
    return setting_frequency_values[model->frequency_index];
}

uint32_t setting_fix_values[] = {0x20000000, 0x201EA8D8, 0x284EE9D5, 0xCAFECAFE};
const LocaleResource setting_fix_names[] = {L10N_REF(Ui0x20000000), L10N_REF(Ui0x201EA8D8), L10N_REF(Ui0x284EE9D5), L10N_REF(UiCustom)};
void rolling_flaws_setting_fix_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_fix_names, &app->model->fix_index);
}
uint32_t rolling_flaws_setting_fix_get(RollingFlawsModel* model) {
    if(model->fix_index == COUNT_OF(setting_fix_values) - 1) {
        return model->custom_fix;
    }
    return setting_fix_values[model->fix_index];
}
const char* rolling_flaws_setting_fix_display_name_get(RollingFlawsModel* model) {
    return locale_resource_text(setting_fix_names[model->fix_index]);
}

char* setting_protocol_values_mf_name[] = {"DoorHan", "*", "Custom"};
char* setting_protocol_values_base_name[] = {"KeeLoq 64bit", "KeeLoq 64bit", "KeeLoq 64bit"};
const LocaleResource setting_protocol_names[] = {L10N_REF(UiKLDH), L10N_REF(UiKLAll), L10N_REF(UiKLCustom)};
void rolling_flaws_setting_protocol_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_protocol_names, &app->model->protocol_index);
}
char* rolling_flaws_setting_protocol_base_name_get(RollingFlawsModel* model) {
    return setting_protocol_values_base_name[model->protocol_index];
}
const char* rolling_flaws_setting_protocol_display_name_get(RollingFlawsModel* model) {
    return locale_resource_text(setting_protocol_names[model->protocol_index]);
}
const char* rolling_flaws_setting_protocol_mf_name_get(RollingFlawsModel* model) {
    if(model->protocol_index == COUNT_OF(setting_protocol_values_mf_name) - 1) {
        return furi_string_get_cstr(model->custom_mf);
    }
    return setting_protocol_values_mf_name[model->protocol_index];
}
void rolling_flaws_setting_protocol_custom_mf_set(RollingFlawsModel* model, FuriString* mf) {
    model->protocol_index = COUNT_OF(setting_protocol_values_mf_name) - 1;
    variable_item_set_current_value_index(model->variable_item_protocol, model->protocol_index);
    variable_item_set_current_value_ref(model->variable_item_protocol, setting_protocol_names[model->protocol_index]);

    model->fix_index = COUNT_OF(setting_fix_values) - 1;
    variable_item_set_current_value_index(model->variable_item_fix, model->fix_index);
    variable_item_set_current_value_ref(model->variable_item_fix, setting_fix_names[model->fix_index]);

    furi_string_set(model->custom_mf, furi_string_get_cstr(mf));
}

bool setting_replay_values[] = {false, true};
const LocaleResource setting_replay_names[] = {L10N_REF(UiNo), L10N_REF(UiYes)};
void rolling_flaws_setting_replay_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_replay_names, &app->model->replay_index);
}
bool rolling_flaws_setting_replay_get(RollingFlawsModel* model) {
    return setting_replay_values[model->replay_index];
}

/// @brief The window_next_values have precedence over past/future values.
uint32_t setting_window_next_values[] = {4, 8, 16, 256, 16384, 32768, 65536};
const LocaleResource setting_window_next_names[] = {L10N_REF(Ui4), L10N_REF(Ui8), L10N_REF(Ui16), L10N_REF(Ui256), L10N_REF(Ui16384), L10N_REF(Ui32768), L10N_REF(UiAll)};
void rolling_flaws_setting_window_next_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_window_next_names, &app->model->window_next_index);
}
uint32_t rolling_flaws_setting_window_next_get(RollingFlawsModel* model) {
    return setting_window_next_values[model->window_next_index];
}

uint32_t setting_window_future_values[] = {1, 8, 16, 256, 16384, 32768, 65536};
const LocaleResource setting_window_future_names[] = {L10N_REF(Ui1), L10N_REF(Ui8), L10N_REF(Ui16), L10N_REF(Ui256), L10N_REF(Ui16384), L10N_REF(Ui32768), L10N_REF(UiAll)};
void rolling_flaws_setting_window_future_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(
        item, setting_window_future_names, &app->model->window_future_index);
}
uint32_t rolling_flaws_setting_window_future_get(RollingFlawsModel* model) {
    return setting_window_future_values[model->window_future_index];
}

uint32_t setting_window_future_gap_values[] = {1, 2, 3, 4};
const LocaleResource setting_window_future_gap_names[] = {L10N_REF(Ui1), L10N_REF(Ui2), L10N_REF(Ui3), L10N_REF(Ui4)};
void rolling_flaws_setting_window_future_gap_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(
        item, setting_window_future_gap_names, &app->model->window_future_gap_index);
}
uint32_t rolling_flaws_setting_window_future_gap_get(RollingFlawsModel* model) {
    return setting_window_future_gap_values[model->window_future_gap_index];
}

bool setting_sn_zero_values[] = {false, true};
const LocaleResource setting_sn_zero_names[] = {L10N_REF(UiNo), L10N_REF(UiYes)};
void rolling_flaws_setting_sn_zero_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_sn_zero_names, &app->model->sn_zero_index);
}
bool rolling_flaws_setting_sn_zero_get(RollingFlawsModel* model) {
    return setting_sn_zero_values[model->sn_zero_index];
}

// HCS300 uses 10 bits in discriminator, HCS200 uses 8 bits
uint8_t setting_sn_bits_values[] = {8, 10};
const LocaleResource setting_sn_bits_names[] = {L10N_REF(Ui8), L10N_REF(Ui10Dec)};
void rolling_flaws_setting_sn_bits_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_sn_bits_names, &app->model->sn_bits_index);
}
uint8_t rolling_flaws_setting_sn_bits_get(RollingFlawsModel* model) {
    return setting_sn_bits_values[model->sn_bits_index];
}

bool setting_count_zero_values[] = {false, true};
const LocaleResource setting_count_zero_names[] = {L10N_REF(UiNo), L10N_REF(UiYes)};
void rolling_flaws_setting_count_zero_change(VariableItem* item) {
    RollingFlaws* app = variable_item_get_context(item);
    rolling_flaws_setting_change(item, setting_sn_zero_names, &app->model->count_zero_index);
}
bool rolling_flaws_setting_count_zero_get(RollingFlawsModel* model) {
    return setting_count_zero_values[model->count_zero_index];
}

void rolling_flaw_populate_variable_item_list(RollingFlaws* app) {
    app->variable_item_list_config = variable_item_list_alloc();
    variable_item_list_reset(app->variable_item_list_config);

    VariableItem* item;
    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiFrequency), COUNT_OF(setting_frequency_names), rolling_flaws_setting_frequency_change, app);
    app->model->frequency_index = 4; // 433.92
    variable_item_set_current_value_index(item, app->model->frequency_index);
    variable_item_set_current_value_ref(item, setting_frequency_names[app->model->frequency_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiProtocol), COUNT_OF(setting_protocol_names), rolling_flaws_setting_protocol_change, app);
    app->model->protocol_index = 0; // KeeLoq (DoorHan)
    variable_item_set_current_value_index(item, app->model->protocol_index);
    variable_item_set_current_value_ref(item, setting_protocol_names[app->model->protocol_index]);
    app->model->variable_item_protocol = item;

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiFixBtnSN), COUNT_OF(setting_fix_names), rolling_flaws_setting_fix_change, app);
    app->model->fix_index = 2; // 0x284EE9D5
    variable_item_set_current_value_index(item, app->model->fix_index);
    variable_item_set_current_value_ref(item, setting_fix_names[app->model->fix_index]);
    app->model->variable_item_fix = item;

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiReplayAttack), COUNT_OF(setting_replay_names), rolling_flaws_setting_replay_change, app);
    app->model->replay_index = 0; // Disabled
    variable_item_set_current_value_index(item, app->model->replay_index);
    variable_item_set_current_value_ref(item, setting_replay_names[app->model->replay_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiWindowNext), COUNT_OF(setting_window_next_names), rolling_flaws_setting_window_next_change, app);
    app->model->window_next_index = 2; // 16 codes.
    variable_item_set_current_value_index(item, app->model->window_next_index);
    variable_item_set_current_value_ref(item, setting_window_next_names[app->model->window_next_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiWindowFuture), COUNT_OF(setting_window_future_names), rolling_flaws_setting_window_future_change, app);
    app->model->window_future_index = 5; // 32768 codes.
    variable_item_set_current_value_index(item, app->model->window_future_index);
    variable_item_set_current_value_ref(item, setting_window_future_names[app->model->window_future_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiWindowGap), COUNT_OF(setting_window_future_gap_names), rolling_flaws_setting_window_future_gap_change, app);
    app->model->window_future_gap_index = 1; // 2 codes.
    variable_item_set_current_value_index(item, app->model->window_future_gap_index);
    variable_item_set_current_value_ref(item, setting_window_future_gap_names[app->model->window_future_gap_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiSN00Cfw), COUNT_OF(setting_sn_zero_names), rolling_flaws_setting_sn_zero_change, app);
    app->model->sn_zero_index = 0; // Disabled
    variable_item_set_current_value_index(item, app->model->sn_zero_index);
    variable_item_set_current_value_ref(item, setting_sn_zero_names[app->model->sn_zero_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiSNBitsCfw), COUNT_OF(setting_sn_bits_names), rolling_flaws_setting_sn_bits_change, app);
    app->model->sn_bits_index = 0; // 8-bits
    variable_item_set_current_value_index(item, app->model->sn_bits_index);
    variable_item_set_current_value_ref(item, setting_sn_bits_names[app->model->sn_bits_index]);

    item = variable_item_list_add_ref(app->variable_item_list_config, L10N_REF(UiCount0Opens), COUNT_OF(setting_count_zero_names), rolling_flaws_setting_count_zero_change, app);
    app->model->count_zero_index = 0; // No - count of 0 is not an open.
    variable_item_set_current_value_index(item, app->model->count_zero_index);
    variable_item_set_current_value_ref(item, setting_count_zero_names[app->model->count_zero_index]);
}
