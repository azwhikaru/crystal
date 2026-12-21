#include <furi.h>
#include <dialogs/dialogs.h>
#include <gui/gui.h>
#include <locale/locale_strings.h>
#include <storage/storage.h>

#include <array>
#include <image_viewer_icons.h>

namespace {
constexpr size_t width = 128;
constexpr size_t height = 64;
using Bitmap = std::array<uint8_t, width * height / 8>;

uint8_t reverse_bits(uint8_t byte) {
    byte = ((byte & 0xF0U) >> 4) | ((byte & 0x0FU) << 4);
    byte = ((byte & 0xCCU) >> 2) | ((byte & 0x33U) << 2);
    return ((byte & 0xAAU) >> 1) | ((byte & 0x55U) << 1);
}

bool load_bitmap(const char* path, Bitmap& bitmap) {
    auto* storage = static_cast<Storage*>(furi_record_open(RECORD_STORAGE));
    File* file = storage_file_alloc(storage);
    uint8_t mode = 0;
    const bool readable =
        storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING) &&
        storage_file_size(file) == bitmap.size() + sizeof(mode) &&
        storage_file_read(file, &mode, sizeof(mode)) == sizeof(mode) && mode == 0 &&
        storage_file_read(file, bitmap.data(), bitmap.size()) == bitmap.size();
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);

    if(readable) {
        for(auto& byte : bitmap) byte = reverse_bits(byte);
    }
    return readable;
}

void draw_callback(Canvas* canvas, void* context) {
    const auto* bitmap = static_cast<const Bitmap*>(context);
    canvas_clear(canvas);
    canvas_draw_xbm(canvas, 0, 0, width, height, bitmap->data());
}

void input_callback(InputEvent* event, void* context) {
    auto* queue = static_cast<FuriMessageQueue*>(context);
    furi_message_queue_put(queue, event, FuriWaitForever);
}
}

extern "C" int32_t image_viewer_main(void* parameter) {
    UNUSED(parameter);

    auto* dialogs = static_cast<DialogsApp*>(furi_record_open(RECORD_DIALOGS));
    DialogsFileBrowserOptions options;
    dialog_file_browser_set_basic_options(&options, ".bm", &I_icon);
    options.hide_ext = false;

    Bitmap bitmap{};
    FuriString* path = furi_string_alloc_set_str(EXT_PATH(""));
    const bool selected = dialog_file_browser_show(dialogs, path, path, &options);
    const bool readable = selected && load_bitmap(furi_string_get_cstr(path), bitmap);
    furi_string_free(path);

    if(selected && !readable) {
        DialogMessage* message = dialog_message_alloc();
        dialog_message_set_header_ref(message, L10N_REF(OpenError), 64, 3, AlignCenter, AlignTop);
        dialog_message_set_text_ref(message, L10N_REF(FormatHint), 64, 19, AlignCenter, AlignTop);
        dialog_message_set_buttons_ref(message, {}, L10N_REF(OK), {});
        dialog_message_show(dialogs, message);
        dialog_message_free(message);
    }
    furi_record_close(RECORD_DIALOGS);
    if(!readable) return 0;

    FuriMessageQueue* queue = furi_message_queue_alloc(8, sizeof(InputEvent));
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, draw_callback, &bitmap);
    view_port_input_callback_set(view_port, input_callback, queue);

    auto* gui = static_cast<Gui*>(furi_record_open(RECORD_GUI));
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    InputEvent event;
    while(furi_message_queue_get(queue, &event, FuriWaitForever) == FuriStatusOk) {
        if(event.key == InputKeyBack && event.type == InputTypeShort) break;
    }

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_message_queue_free(queue);
    furi_record_close(RECORD_GUI);
    return 0;
}
