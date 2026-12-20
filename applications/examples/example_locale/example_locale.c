#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <locale/locale_strings.h>

static uint32_t example_locale_back(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

int32_t example_locale_app(void* context) {
    UNUSED(context);
    Gui* gui = furi_record_open(RECORD_GUI);
    ViewDispatcher* dispatcher = view_dispatcher_alloc();
    Submenu* submenu = submenu_alloc();

    // A persistent model retains the ID and resolves it whenever it is drawn.
    submenu_set_header_ref(submenu, L10N_REF(ExampleTitle));
    submenu_add_item_ref(submenu, L10N_REF(ExampleGreeting), 0, NULL, NULL);
    submenu_add_item_ref(submenu, L10N_REF(ExampleFallback), 1, NULL, NULL);

    // Formatted or dynamic text is owned by the application. Submenu copies it.
    char tag[LOCALE_TAG_SIZE];
    locale_get_tag(tag);
    FuriString* label = furi_string_alloc_printf(L10N(ExampleActiveLanguage), tag);
    submenu_add_item(submenu, furi_string_get_cstr(label), 2, NULL, NULL);
    furi_string_free(label);

    view_set_previous_callback(submenu_get_view(submenu), example_locale_back);
    view_dispatcher_add_view(dispatcher, 0, submenu_get_view(submenu));
    view_dispatcher_attach_to_gui(dispatcher, gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(dispatcher, 0);
    view_dispatcher_run(dispatcher);

    view_dispatcher_remove_view(dispatcher, 0);
    submenu_free(submenu);
    view_dispatcher_free(dispatcher);
    furi_record_close(RECORD_GUI);
    return 0;
}
