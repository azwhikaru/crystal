#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <toolbox/stream/file_stream.h>

typedef enum {
    EventTypeInput,
    EventType1stHalf,
    EventType2ndHalf,
} EventType;

typedef struct {
    EventType type;
    InputEvent input;
} VideoPlayerEvent;

typedef struct {
    FuriMessageQueue* event_queue;
    Stream* stream;
    Canvas* canvas;

    uint8_t* image_buffer;
    uint8_t* audio_buffer;
    uint32_t num_frames;
    uint32_t next_frame;
    uint16_t audio_chunk_size;
    uint16_t sample_rate;
    uint16_t image_size;
    uint8_t height;
    uint8_t width;
    int32_t frame_size;
    int32_t header_size;

    uint8_t volume;
    bool playing;
    bool seeking;
    bool changing_volume;
    bool silent;
} VideoPlayerApp;
