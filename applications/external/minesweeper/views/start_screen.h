#pragma once

#include <gui/view.h>

typedef struct StartScreen StartScreen;
typedef bool (*StartScreenInputCallback)(InputEvent* event, void* context);

StartScreen* start_screen_alloc(const Icon* animation);
void start_screen_free(StartScreen* instance);
View* start_screen_get_view(StartScreen* instance);
void start_screen_set_input_callback(
    StartScreen* instance,
    StartScreenInputCallback callback,
    void* context);
