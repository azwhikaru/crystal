#include "video_player.h"
#include "video_player_hal.h"

#include <dialogs/dialogs.h>
#include <furi_hal.h>
#include <locale/locale_strings.h>
#include <notification/notification_messages.h>
#include <video_player_icons.h>

#define VIDEO_PLAYER_FOLDER EXT_PATH("apps_data/video_player")

typedef enum {
    VideoReady,
    VideoCancelled,
    VideoOpenFailed,
    VideoInvalid,
    VideoNoMemory,
    VideoSpeakerBusy,
    VideoReadFailed,
} VideoStatus;

static void video_show_error(DialogsApp* dialogs, LocaleResource title, LocaleResource body) {
    DialogMessage* message = dialog_message_alloc();
    const bool has_body = locale_resource_valid(body);
    dialog_message_set_header_ref(message, title, 64, has_body ? 5 : 17, AlignCenter, AlignTop);
    if(has_body) {
        dialog_message_set_text_ref(message, body, 64, 23, AlignCenter, AlignTop);
    }
    dialog_message_set_buttons_ref(
        message, (LocaleResource){0}, L10N_REF(Okay), (LocaleResource){0});
    dialog_message_show(dialogs, message);
    dialog_message_free(message);
}

static VideoStatus video_open_file(DialogsApp* dialogs, Stream* stream) {
    FuriString* path = furi_string_alloc_set(VIDEO_PLAYER_FOLDER);
    DialogsFileBrowserOptions options;
    dialog_file_browser_set_basic_options(&options, ".bnd", &I_vid_logo);
    options.base_path = VIDEO_PLAYER_FOLDER;
    options.hide_ext = false;
    const bool selected = dialog_file_browser_show(dialogs, path, path, &options);
    VideoStatus status = VideoCancelled;
    if(selected) {
        status = file_stream_open(stream, furi_string_get_cstr(path), FSAM_READ, FSOM_OPEN_EXISTING) ?
                     VideoReady :
                     VideoOpenFailed;
    }
    furi_string_free(path);
    return status;
}

static VideoStatus video_prepare(VideoPlayerApp* player) {
    uint8_t header[16];
    if(stream_read(player->stream, header, sizeof(header)) != sizeof(header) ||
       memcmp(header, "BND!VID", 7) != 0) {
        return VideoInvalid;
    }

    memcpy(&player->num_frames, header + 8, sizeof(player->num_frames));
    memcpy(&player->audio_chunk_size, header + 12, sizeof(player->audio_chunk_size));
    /*
     * The fixed header also contains the rate and dimensions. Read these
     * separately to preserve the byte layout used by existing BND files.
     */
    memcpy(&player->sample_rate, header + 14, sizeof(player->sample_rate));
    uint8_t dimensions[2];
    if(stream_read(player->stream, dimensions, sizeof(dimensions)) != sizeof(dimensions)) {
        return VideoInvalid;
    }
    player->height = dimensions[0];
    player->width = dimensions[1];

    if(!player->num_frames || !player->width || player->width > 128 || player->width % 8 ||
       !player->height || player->height > 64 || !player->sample_rate ||
       !player->audio_chunk_size || player->audio_chunk_size > UINT16_MAX / 2) {
        return VideoInvalid;
    }

    player->header_size = sizeof(header) + sizeof(dimensions);
    player->image_size = player->width / 8 * player->height;
    player->frame_size = player->image_size + player->audio_chunk_size;
    const size_t file_size = stream_size(player->stream);
    const uint64_t required = player->header_size + (uint64_t)player->frame_size * player->num_frames;
    if(required > file_size || required > INT32_MAX) return VideoInvalid;

    const size_t buffer_size = player->image_size + 2u * player->audio_chunk_size;
    if(buffer_size >= memmgr_heap_get_max_free_block()) return VideoNoMemory;

    player->image_buffer = malloc(buffer_size);
    memset(player->image_buffer, 0, buffer_size);
    player->audio_buffer = player->image_buffer + player->image_size;
    return VideoReady;
}

static void video_input(const void* value, void* context) {
    const InputEvent* input = value;
    if(input->type != InputTypePress && input->type != InputTypeRepeat &&
       input->type != InputTypeRelease && input->type != InputTypeShort) {
        return;
    }
    VideoPlayerApp* player = context;
    const VideoPlayerEvent event = {.type = EventTypeInput, .input = *input};
    furi_message_queue_put(player->event_queue, &event, 0);
}

static void video_draw(VideoPlayerApp* player) {
    Canvas* canvas = player->canvas;
    canvas_reset(canvas);
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_xbm(
        canvas, (128 - player->width) / 2, 0,
        player->width, player->height, player->image_buffer);

    if(player->seeking) {
        const uint32_t progress = 126u * player->next_frame / player->num_frames;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, 0, 57, 128, 7);
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_frame(canvas, 0, 58, 128, 6);
        canvas_draw_box(canvas, 1, 59, progress, 4);
    }
    if(player->changing_volume) {
        const uint8_t volume = player->volume / 4;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, 122, 0, 6, 64);
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_frame(canvas, 123, 0, 5, 64);
        canvas_draw_box(canvas, 124, 63 - volume, 3, volume);
    }
    if(!player->playing) {
        canvas_set_font(canvas, FontCompact);
        const char* label = L10N(Paused);
        const int32_t width = canvas_string_width(canvas, label) + 8;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, (128 - width) / 2, 1, width, 15);
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_frame(canvas, (128 - width) / 2, 1, width, 15);
        canvas_draw_str_aligned(canvas, 64, 2, AlignCenter, AlignTop, label);
    }

    canvas_commit(canvas);
}

static bool video_read_frame(VideoPlayerApp* player, uint8_t* audio) {
    if(stream_read(player->stream, player->image_buffer, player->image_size) != player->image_size ||
       stream_read(player->stream, audio, player->audio_chunk_size) != player->audio_chunk_size) {
        return false;
    }
    for(size_t i = 0; i < player->audio_chunk_size; i++) {
        audio[i] = player->silent ? 0 : (uint16_t)audio[i] * player->volume / UINT8_MAX;
    }
    player->next_frame++;
    return true;
}

static bool video_seek(VideoPlayerApp* player, bool forward) {
    const uint32_t step = MAX(1u, player->num_frames / 126);
    const uint32_t current = player->next_frame ? player->next_frame - 1 : 0;
    const uint32_t frame = forward ? MIN(current + step, player->num_frames - 1) :
                                     current - MIN(current, step);
    const int32_t offset = player->header_size + (int32_t)frame * player->frame_size;
    if(!stream_seek(player->stream, offset, StreamOffsetFromStart)) return false;
    player->next_frame = frame;
    return true;
}

static VideoStatus video_play(VideoPlayerApp* player) {
    if(!furi_hal_speaker_acquire(1000)) return VideoSpeakerBusy;

    player->event_queue = furi_message_queue_alloc(16, sizeof(VideoPlayerEvent));
    player->silent = furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode);
    player->playing = true;
    player->volume = UINT8_MAX;

    Gui* gui = furi_record_open(RECORD_GUI);
    FuriPubSub* inputs = furi_record_open(RECORD_INPUT_EVENTS);
    player->canvas = gui_direct_draw_acquire(gui);
    FuriPubSubSubscription* subscription = furi_pubsub_subscribe(inputs, video_input, player);

    VideoStatus status = VideoReady;
    if(!video_read_frame(player, player->audio_buffer)) {
        furi_hal_speaker_release();
        status = VideoReadFailed;
    } else {
        video_draw(player);
        player_init_hardware_and_play(player);
        VideoPlayerEvent event;
        while(furi_message_queue_get(player->event_queue, &event, FuriWaitForever) == FuriStatusOk) {
            if(event.type != EventTypeInput) {
                if(!player->playing) continue;
                if(player->next_frame >= player->num_frames) break;
                uint8_t* audio = player->audio_buffer;
                if(event.type == EventType2ndHalf) audio += player->audio_chunk_size;
                if(!video_read_frame(player, audio)) {
                    status = VideoReadFailed;
                    break;
                }
                video_draw(player);
                continue;
            }

            const InputKey key = event.input.key;
            const InputType type = event.input.type;
            const bool active = type == InputTypePress || type == InputTypeRepeat;
            if(key == InputKeyBack && type == InputTypeShort) {
                break;
            } else if(key == InputKeyOk && type == InputTypeShort) {
                player->playing = !player->playing;
                if(player->playing) {
                    player_start();
                } else {
                    player_stop();
                }
            } else if(key == InputKeyLeft || key == InputKeyRight) {
                if(type == InputTypeShort) continue;
                player->seeking = active;
                if(active && (!video_seek(player, key == InputKeyRight) ||
                               !video_read_frame(player, player->audio_buffer))) {
                    status = VideoReadFailed;
                    break;
                }
            } else if(key == InputKeyUp || key == InputKeyDown) {
                if(type == InputTypeShort) continue;
                player->changing_volume = active;
                if(active) {
                    const int delta = key == InputKeyUp ? 4 : -4;
                    player->volume = CLAMP((int)player->volume + delta, UINT8_MAX, 0);
                }
            } else {
                continue;
            }
            video_draw(player);
        }
        player_deinit_hardware();
    }

    furi_pubsub_unsubscribe(inputs, subscription);
    gui_direct_draw_release(gui);
    furi_record_close(RECORD_INPUT_EVENTS);
    furi_record_close(RECORD_GUI);
    furi_message_queue_free(player->event_queue);
    return status;
}

int32_t video_player_app(void* context) {
    UNUSED(context);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    storage_simply_mkdir(storage, EXT_PATH("apps_data"));
    storage_simply_mkdir(storage, VIDEO_PLAYER_FOLDER);
    DialogsApp* dialogs = furi_record_open(RECORD_DIALOGS);
    NotificationApp* notification = furi_record_open(RECORD_NOTIFICATION);
    notification_message(notification, &sequence_display_backlight_enforce_on);

    Stream* stream = file_stream_alloc(storage);
    for(;;) {
        VideoPlayerApp player = {.stream = stream};
        VideoStatus status = video_open_file(dialogs, stream);
        if(status == VideoCancelled) break;
        if(status == VideoReady) {
            status = video_prepare(&player);
            if(status == VideoReady) status = video_play(&player);
            file_stream_close(stream);
            free(player.image_buffer);
        }

        switch(status) {
        case VideoOpenFailed:
            video_show_error(dialogs, L10N_REF(OpenFailed), (LocaleResource){0});
            break;
        case VideoInvalid:
            video_show_error(dialogs, L10N_REF(InvalidVideo), L10N_REF(InvalidVideoHelp));
            break;
        case VideoReadFailed:
            video_show_error(dialogs, L10N_REF(ReadFailed), L10N_REF(ReadFailedHelp));
            break;
        case VideoNoMemory:
            video_show_error(dialogs, L10N_REF(NoMemory), (LocaleResource){0});
            break;
        case VideoSpeakerBusy:
            video_show_error(dialogs, L10N_REF(Busy), (LocaleResource){0});
            break;
        default:
            break;
        }
    }

    stream_free(stream);
    notification_message(notification, &sequence_display_backlight_enforce_auto);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_STORAGE);
    return 0;
}
