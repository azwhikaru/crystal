#include <locale/locale_strings.h>
#include "../nfc_playlist.h"

typedef enum {
   NfcPlaylistSettings_Timeout,
   NfcPlaylistSettings_Delay,
   NfcPlaylistSettings_LedIndicator,
   NfcPlaylistSettings_SkipError,
   NfcPlaylistSettings_Loop,
   NfcPlaylistSettings_TimeControls,
   NfcPlaylistSettings_UserControls,
   NfcPlaylistSettings_Reset,
   NfcPlaylistSettings_SaveSettings,
   NfcPlaylistSettings_ReloadSettings,
   NfcPlaylistSettings_DeleteSettings,
} NfcPlaylistSettingsMenuSelection;

static void nfc_playlist_settings_scene_lock_state_check(void* context) {
   furi_assert(context);
   NfcPlaylist* nfc_playlist = context;

   variable_item_set_locked_ref(variable_item_list_get(nfc_playlist->views.variable_item_list, NfcPlaylistSettings_Timeout), !nfc_playlist->worker_info.settings->time_controls, L10N_REF(UiTimeControlsDisabled));

   variable_item_set_locked_ref(variable_item_list_get(nfc_playlist->views.variable_item_list, NfcPlaylistSettings_Delay), !nfc_playlist->worker_info.settings->time_controls, L10N_REF(UiTimeControlsDisabled));

   variable_item_set_locked_ref(variable_item_list_get(
         nfc_playlist->views.variable_item_list, NfcPlaylistSettings_TimeControls), !nfc_playlist->worker_info.settings->user_controls, L10N_REF(UiUserControlsDisabled));

   variable_item_set_locked_ref(variable_item_list_get(
         nfc_playlist->views.variable_item_list, NfcPlaylistSettings_UserControls), !nfc_playlist->worker_info.settings->time_controls, L10N_REF(UiTimeControlsDisabled));
}

static void nfc_playlist_settings_scene_menu_callback(void* context, uint32_t index) {
   furi_assert(context);
   NfcPlaylist* nfc_playlist = context;
   scene_manager_handle_custom_event(nfc_playlist->scene_manager, index);
}

static void nfc_playlist_settings_scene_options_change_callback(VariableItem* item) {
   furi_assert(item);
   NfcPlaylist* nfc_playlist = variable_item_get_context(item);

   uint8_t current_option =
      variable_item_list_get_selected_item_index(nfc_playlist->views.variable_item_list);
   uint8_t option_value_index = variable_item_get_current_value_index(item);

   switch(current_option) {
   case NfcPlaylistSettings_Timeout: {
      nfc_playlist->worker_info.settings->emulate_timeout = option_value_index;
      FuriString* tmp_str = furi_string_alloc_printf(
         "%ds", options_emulate_timeout[nfc_playlist->worker_info.settings->emulate_timeout]);
      variable_item_set_current_value_text(item, furi_string_get_cstr(tmp_str));
      furi_string_free(tmp_str);
      break;
   }
   case NfcPlaylistSettings_Delay: {
      nfc_playlist->worker_info.settings->emulate_delay = option_value_index;
      FuriString* tmp_str = furi_string_alloc_printf(
         "%ds", options_emulate_delay[nfc_playlist->worker_info.settings->emulate_delay]);
      variable_item_set_current_value_text(item, furi_string_get_cstr(tmp_str));
      furi_string_free(tmp_str);
      break;
   }
   case NfcPlaylistSettings_LedIndicator:
      nfc_playlist->worker_info.settings->emulate_led_indicator = option_value_index;
      variable_item_set_current_value_ref(item, nfc_playlist->worker_info.settings->emulate_led_indicator ? L10N_REF(UiON) : L10N_REF(UiOFF));
      break;
   case NfcPlaylistSettings_SkipError:
      nfc_playlist->worker_info.settings->skip_error = option_value_index;
      variable_item_set_current_value_ref(item, nfc_playlist->worker_info.settings->skip_error ? L10N_REF(UiON) : L10N_REF(UiOFF));
      break;
   case NfcPlaylistSettings_Loop:
      nfc_playlist->worker_info.settings->loop = option_value_index;
      variable_item_set_current_value_ref(item, nfc_playlist->worker_info.settings->loop ? L10N_REF(UiON) : L10N_REF(UiOFF));
      break;
   case NfcPlaylistSettings_TimeControls:
      nfc_playlist->worker_info.settings->time_controls = option_value_index;
      variable_item_set_current_value_ref(item, nfc_playlist->worker_info.settings->time_controls ? L10N_REF(UiON) : L10N_REF(UiOFF));

      break;
   case NfcPlaylistSettings_UserControls:
      nfc_playlist->worker_info.settings->user_controls = option_value_index;
      variable_item_set_current_value_ref(item, nfc_playlist->worker_info.settings->user_controls ? L10N_REF(UiON) : L10N_REF(UiOFF));
      break;
   default:
      break;
   }
   nfc_playlist_settings_scene_lock_state_check(nfc_playlist);
}

void nfc_playlist_settings_scene_on_enter(void* context) {
   NfcPlaylist* nfc_playlist = context;
   FuriString* tmp_str = furi_string_alloc();

   variable_item_list_set_header_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiSettings));

   VariableItem* emulation_timeout_setting = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiEmulateTime), (sizeof(options_emulate_timeout) / sizeof(options_emulate_timeout[0])), nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(
      emulation_timeout_setting, nfc_playlist->worker_info.settings->emulate_timeout);
   furi_string_printf(
      tmp_str,
      "%ds",
      options_emulate_timeout[nfc_playlist->worker_info.settings->emulate_timeout]);
   variable_item_set_current_value_text(emulation_timeout_setting, furi_string_get_cstr(tmp_str));

   VariableItem* emulation_delay_setting = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiDelayTime), (sizeof(options_emulate_delay) / sizeof(options_emulate_delay[0])), nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(
      emulation_delay_setting, nfc_playlist->worker_info.settings->emulate_delay);
   furi_string_printf(
      tmp_str, "%ds", options_emulate_delay[nfc_playlist->worker_info.settings->emulate_delay]);
   variable_item_set_current_value_text(emulation_delay_setting, furi_string_get_cstr(tmp_str));

   furi_string_free(tmp_str);

   VariableItem* emulation_led_indicator_setting = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiLEDIndicator), 2, nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(
      emulation_led_indicator_setting, nfc_playlist->worker_info.settings->emulate_led_indicator);
   variable_item_set_current_value_ref(emulation_led_indicator_setting, nfc_playlist->worker_info.settings->emulate_led_indicator ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* emulation_skip_error_setting = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiSkipError), 2, nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(
      emulation_skip_error_setting, nfc_playlist->worker_info.settings->skip_error);
   variable_item_set_current_value_ref(emulation_skip_error_setting, nfc_playlist->worker_info.settings->skip_error ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* loop_setting = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiLoop), 2, nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(loop_setting, nfc_playlist->worker_info.settings->loop);
   variable_item_set_current_value_ref(loop_setting, nfc_playlist->worker_info.settings->loop ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* time_controls_settings = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiTimeControls), 2, nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(
      time_controls_settings, nfc_playlist->worker_info.settings->time_controls);
   variable_item_set_current_value_ref(time_controls_settings, nfc_playlist->worker_info.settings->time_controls ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* user_controls_setting = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiUserControls), 2, nfc_playlist_settings_scene_options_change_callback, nfc_playlist);
   variable_item_set_current_value_index(
      user_controls_setting, nfc_playlist->worker_info.settings->user_controls);
   variable_item_set_current_value_ref(user_controls_setting, nfc_playlist->worker_info.settings->user_controls ? L10N_REF(UiON) : L10N_REF(UiOFF));

   variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiBackToDefaults), 0, NULL, NULL);

   variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiSaveSettings), 0, NULL, NULL);

   variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiReloadSettings), 0, NULL, NULL);

   variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiDeleteSavedSettings), 0, NULL, NULL);

   VariableItem* credits = variable_item_list_add_ref(nfc_playlist->views.variable_item_list, L10N_REF(UiAcegoal07XtruanWillyJL), 1, NULL, NULL);
   variable_item_set_current_value_ref(credits, L10N_REF(UiCredits));

   variable_item_list_set_enter_callback(
      nfc_playlist->views.variable_item_list,
      nfc_playlist_settings_scene_menu_callback,
      nfc_playlist);

   nfc_playlist_settings_scene_lock_state_check(nfc_playlist);

   view_dispatcher_switch_to_view(nfc_playlist->view_dispatcher, NfcPlaylistView_VariableItemList);
}

static void nfc_playlist_settings_update_view(void* context) {
   furi_assert(context);
   NfcPlaylist* nfc_playlist = context;

   FuriString* tmp_str = furi_string_alloc();

   VariableItem* emulation_timeout_setting =
      variable_item_list_get(nfc_playlist->views.variable_item_list, NfcPlaylistSettings_Timeout);
   variable_item_set_current_value_index(
      emulation_timeout_setting, nfc_playlist->worker_info.settings->emulate_timeout);
   furi_string_printf(
      tmp_str,
      "%ds",
      options_emulate_timeout[nfc_playlist->worker_info.settings->emulate_timeout]);
   variable_item_set_current_value_text(emulation_timeout_setting, furi_string_get_cstr(tmp_str));

   VariableItem* emulation_delay_setting =
      variable_item_list_get(nfc_playlist->views.variable_item_list, NfcPlaylistSettings_Delay);
   variable_item_set_current_value_index(
      emulation_delay_setting, nfc_playlist->worker_info.settings->emulate_delay);
   furi_string_printf(
      tmp_str, "%ds", options_emulate_delay[nfc_playlist->worker_info.settings->emulate_delay]);
   variable_item_set_current_value_text(emulation_delay_setting, furi_string_get_cstr(tmp_str));

   furi_string_free(tmp_str);

   VariableItem* emulation_led_indicator_setting = variable_item_list_get(
      nfc_playlist->views.variable_item_list, NfcPlaylistSettings_LedIndicator);
   variable_item_set_current_value_index(
      emulation_led_indicator_setting, nfc_playlist->worker_info.settings->emulate_led_indicator);
   variable_item_set_current_value_ref(emulation_led_indicator_setting, nfc_playlist->worker_info.settings->emulate_led_indicator ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* emulation_skip_error_setting = variable_item_list_get(
      nfc_playlist->views.variable_item_list, NfcPlaylistSettings_SkipError);
   variable_item_set_current_value_index(
      emulation_skip_error_setting, nfc_playlist->worker_info.settings->skip_error);
   variable_item_set_current_value_ref(emulation_skip_error_setting, nfc_playlist->worker_info.settings->skip_error ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* loop_setting =
      variable_item_list_get(nfc_playlist->views.variable_item_list, NfcPlaylistSettings_Loop);
   variable_item_set_current_value_index(loop_setting, nfc_playlist->worker_info.settings->loop);
   variable_item_set_current_value_ref(loop_setting, nfc_playlist->worker_info.settings->loop ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* time_controls_setting = variable_item_list_get(
      nfc_playlist->views.variable_item_list, NfcPlaylistSettings_TimeControls);
   variable_item_set_current_value_index(
      time_controls_setting, nfc_playlist->worker_info.settings->time_controls);
   variable_item_set_current_value_ref(time_controls_setting, nfc_playlist->worker_info.settings->time_controls ? L10N_REF(UiON) : L10N_REF(UiOFF));

   VariableItem* user_controls_setting = variable_item_list_get(
      nfc_playlist->views.variable_item_list, NfcPlaylistSettings_UserControls);
   variable_item_set_current_value_index(
      user_controls_setting, nfc_playlist->worker_info.settings->user_controls);
   variable_item_set_current_value_ref(user_controls_setting, nfc_playlist->worker_info.settings->user_controls ? L10N_REF(UiON) : L10N_REF(UiOFF));

   nfc_playlist_settings_scene_lock_state_check(nfc_playlist);
}

bool nfc_playlist_settings_scene_on_event(void* context, SceneManagerEvent event) {
   furi_assert(context);
   NfcPlaylist* nfc_playlist = context;
   bool consumed = false;
   if(event.type == SceneManagerEventTypeCustom) {
      switch(event.event) {
      case NfcPlaylistSettings_SaveSettings: {
         nfc_playlist_save_settings(nfc_playlist);
         consumed = true;
         break;
      }
      case NfcPlaylistSettings_ReloadSettings: {
         nfc_playlist_load_settings(nfc_playlist);
         nfc_playlist_settings_update_view(nfc_playlist);
         consumed = true;
         break;
      }
      case NfcPlaylistSettings_DeleteSettings: {
         nfc_playlist_delete_settings(nfc_playlist);
         nfc_playlist_settings_update_view(nfc_playlist);
         consumed = true;
         break;
      }
      case NfcPlaylistSettings_Reset: {
         nfc_playlist->worker_info.settings->emulate_timeout = default_emulate_timeout;
         nfc_playlist->worker_info.settings->emulate_delay = default_emulate_delay;
         nfc_playlist->worker_info.settings->emulate_led_indicator = default_emulate_led_indicator;
         nfc_playlist->worker_info.settings->skip_error = default_skip_error;
         nfc_playlist->worker_info.settings->loop = default_loop;
         nfc_playlist->worker_info.settings->time_controls = default_time_controls;
         nfc_playlist->worker_info.settings->user_controls = default_user_controls;

         nfc_playlist_settings_update_view(nfc_playlist);

         consumed = true;
         break;
      }
      default:
         break;
      }
   }
   return consumed;
}

void nfc_playlist_settings_scene_on_exit(void* context) {
   furi_assert(context);
   NfcPlaylist* nfc_playlist = context;
   variable_item_list_reset(nfc_playlist->views.variable_item_list);
}
