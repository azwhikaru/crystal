#include <locale/locale_strings.h>
#include "../spi_mem_app_i.h"
#include "../lib/spi/spi_mem_chip.h"

#define SPI_MEM_VERSION_APP FAP_VERSION
#define SPI_MEM_DEVELOPER   "DrunkBatya"
#define SPI_MEM_GITHUB      "https://github.com/flipperdevices/flipperzero-good-faps"
#define SPI_MEM_NAME        "\e#\e!       SPI Mem Manager        \e!\n"
#define SPI_MEM_BLANK_INV   "\e#\e!                                                      \e!\n"

void spi_mem_scene_about_on_enter(void* context) {
    SPIMemApp* app = context;
    FuriString* tmp_string = furi_string_alloc();

    widget_add_text_box_element(
        app->widget, 0, 0, 128, 14, AlignCenter, AlignBottom, SPI_MEM_BLANK_INV, false);
    widget_add_text_box_element(
        app->widget, 0, 2, 128, 14, AlignCenter, AlignBottom, SPI_MEM_NAME, false);
    furi_string_printf(tmp_string, "\e#%s\n", L10N(UiInformation));
    furi_string_cat_printf(tmp_string, L10N(UiVersion), SPI_MEM_VERSION_APP);
    furi_string_cat_printf(tmp_string, L10N(UiDevelopedBy), SPI_MEM_DEVELOPER);
    furi_string_cat_printf(tmp_string, L10N(UiGithub), SPI_MEM_GITHUB);
    furi_string_cat_printf(tmp_string, "\e#%s\n", L10N(UiDescription));
    furi_string_cat_printf(
        tmp_string,
        "%s", L10N(UiSPIMemoryDumperOriginallyWrittenByHedger));
    widget_add_text_scroll_element(app->widget, 0, 16, 128, 50, furi_string_get_cstr(tmp_string));

    furi_string_free(tmp_string);
    view_dispatcher_switch_to_view(app->view_dispatcher, SPIMemViewWidget);
}

bool spi_mem_scene_about_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}
void spi_mem_scene_about_on_exit(void* context) {
    SPIMemApp* app = context;
    widget_reset(app->widget);
}
