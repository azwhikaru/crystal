#include <locale/locale_strings.h>
#include "../metroflip_i.h"
#include <dolphin/dolphin.h>
#include "../api/metroflip/metroflip_api.h"

#define TAG "Metroflip:Scene:Credits"

void metroflip_scene_credits_on_enter(void* context) {
    Metroflip* app = context;
    Widget* widget = app->widget;

    dolphin_deed(DolphinDeedNfcReadSuccess);
    furi_string_reset(app->text_box_store);

    FuriString* str = furi_string_alloc();

    furi_string_printf(str, "%s", L10N(UiCredits));
    furi_string_cat_printf(str, "%s", L10N(UiCreatedByLuu176));
    furi_string_cat_printf(str, "%s", L10N(UiInspiredByMetrodroid));
    furi_string_cat_printf(str, "%s", L10N(UiSpecialThanksWillyJL));
    furi_string_cat_printf(str, "%s", L10N(UiInfoSlavesEquipterTheDingo8MyBabyRy4000WillyJL));
    furi_string_cat_printf(str, "%s", L10N(UiParserCredits));
    furi_string_cat_printf(str, "%s", L10N(UiBipParserRbasoaltoGornekich));
    furi_string_cat_printf(str, "%s", L10N(UiCharlieCardParserZacharyweiss));
    furi_string_cat_printf(str, "%s", L10N(UiClipperParserKe6jjj));
    furi_string_cat_printf(str, "%s", L10N(UiITSOParserGsp8181HedgerGornekich));
    furi_string_cat_printf(str, "%s", L10N(UiInterticParserLuu176));
    furi_string_cat_printf(str, "%s", L10N(UiMetromoneyParserLeptopt1los));
    furi_string_cat_printf(str, "%s", L10N(UiMykiParserGornekich));
    furi_string_cat_printf(str, "%s", L10N(UiNavigoParserLuu176DocSystem));
    furi_string_cat_printf(str, "%s", L10N(UiOpalParserGornekich));
    furi_string_cat_printf(str, "%s", L10N(UiOpusParserDocSystem));
    furi_string_cat_printf(str, "%s", L10N(UiRavKavParserLuu176));
    furi_string_cat_printf(str, "%s", L10N(UiRENFEParserBocamoCM));
    furi_string_cat_printf(str, "%s", L10N(UiJapanTransitICParserZinongli));
    furi_string_cat_printf(str, "%s", L10N(UiTroikaParserGornekich));
    furi_string_cat_printf(str, "%s", L10N(UiTRTParserLuu176Zinongli));
    furi_string_cat_printf(str, "%s", L10N(UiOctopusParserZinongli));
    furi_string_cat_printf(str, "%s", L10N(UiNolParserZinongli));

    widget_add_text_scroll_element(widget, 0, 0, 128, 64, furi_string_get_cstr(str));

    widget_add_button_element_ref(widget, GuiButtonTypeRight, L10N_REF(UiExit), metroflip_exit_widget_callback, app);

    furi_string_free(str);
    view_dispatcher_switch_to_view(app->view_dispatcher, MetroflipViewWidget);
}

bool metroflip_scene_credits_on_event(void* context, SceneManagerEvent event) {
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

void metroflip_scene_credits_on_exit(void* context) {
    Metroflip* app = context;
    widget_reset(app->widget);
    UNUSED(context);
}
