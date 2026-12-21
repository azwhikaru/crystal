#include <locale/locale_strings.h>
#include "../metroflip_i.h"
#include <dolphin/dolphin.h>
#include "../api/metroflip/metroflip_api.h"

#define TAG "Metroflip:Scene:SupportedCards"

void metroflip_scene_supported_on_enter(void* context) {
    Metroflip* app = context;
    Widget* widget = app->widget;

    dolphin_deed(DolphinDeedNfcReadSuccess);
    furi_string_reset(app->text_box_store);

    FuriString* str = furi_string_alloc();

    furi_string_printf(str, "%s", L10N(UiSupportedCards_d92f24cd));
    furi_string_cat_printf(
        str, "%s", L10N(UiBipSantiagoDeChileChileProtocolMIFARE));
    furi_string_cat_printf(str, "%s", L10N(UiCharliecardBostonMAUSAProtocolMIFAREClassic));
    furi_string_cat_printf(
        str, "%s", L10N(UiClipperSanFranciscoCAUSAProtocolMIFARE));
    furi_string_cat_printf(str, "%s", L10N(UiITSOUnitedKingdomProtocolMIFAREDESFire));
    furi_string_cat_printf(str, "%s", L10N(UiInterticFranceProtocolST25TB));
    furi_string_cat_printf(str, "%s", L10N(UiMetromoneyTbilisiGeorgiaProtocolMIFAREClassic));
    furi_string_cat_printf(
        str, "%s", L10N(UiMykiMelbourneAndSurroundsVICAustraliaProtocol));
    furi_string_cat_printf(str, "%s", L10N(UiNavigoParisFranceProtocolCalypso));
    furi_string_cat_printf(
        str, "%s", L10N(UiOpalSydneyAndSurroundsNSWAustraliaProtocol));
    furi_string_cat_printf(str, "%s", L10N(UiOpusMontrealQCCanadaProtocolCalypso));
    furi_string_cat_printf(str, "%s", L10N(UiRavKavIsraelProtocolCalypso));
    furi_string_cat_printf(
        str, "%s", L10N(UiSmartRiderPerthWAAustraliaProtocolMIFAREClassic));
    furi_string_cat_printf(str, "%s", L10N(UiTroikaMoscowRussiaProtocolMIFAREClassic));
    furi_string_cat_printf(str, "%s", L10N(UiTRTTianjinChinaProtocolMIFAREUltralight));
    furi_string_cat_printf(str, "%s", L10N(UiSuicaJapanProtocolFeliCa));
    

    widget_add_text_scroll_element(widget, 0, 0, 128, 64, furi_string_get_cstr(str));

    widget_add_button_element_ref(widget, GuiButtonTypeRight, L10N_REF(UiExit), metroflip_exit_widget_callback, app);

    furi_string_free(str);
    view_dispatcher_switch_to_view(app->view_dispatcher, MetroflipViewWidget);
}

bool metroflip_scene_supported_on_event(void* context, SceneManagerEvent event) {
    Metroflip* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == GuiButtonTypeLeft) {
            consumed = scene_manager_previous_scene(app->scene_manager);
        }
    } else if(event.type == SceneManagerEventTypeBack) {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, MetroflipSceneStart);
        consumed = true;
    }
    return consumed;
}

void metroflip_scene_supported_on_exit(void* context) {
    Metroflip* app = context;
    widget_reset(app->widget);
    UNUSED(context);
}
