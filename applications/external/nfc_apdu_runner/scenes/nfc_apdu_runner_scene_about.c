/*
 * @Author: SpenserCai
 * @Date: 2025-03-07 16:32:13
 * @version: 
 * @LastEditors: SpenserCai
 * @LastEditTime: 2025-03-13 13:07:05
 * @Description: file content
 */
#include <locale/locale_strings.h>
#include "../nfc_apdu_runner.h"
#include "nfc_apdu_runner_scene.h"

// 关于场景进入回调
void nfc_apdu_runner_scene_about_on_enter(void* context) {
    NfcApduRunner* app = context;
    TextBox* text_box = app->text_box;

    text_box_reset(text_box);
    text_box_set_font(text_box, TextBoxFontText);

    furi_string_printf(app->text_box_store, L10N(UiNFCAPDURunnerVersion03Author), APP_DIRECTORY_PATH);
    text_box_set_text(text_box, furi_string_get_cstr(app->text_box_store));

    view_dispatcher_switch_to_view(app->view_dispatcher, NfcApduRunnerViewTextBox);
}

// 关于场景事件回调
bool nfc_apdu_runner_scene_about_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

// 关于场景退出回调
void nfc_apdu_runner_scene_about_on_exit(void* context) {
    NfcApduRunner* app = context;
    text_box_reset(app->text_box);
}
