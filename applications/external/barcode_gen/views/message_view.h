#pragma once

#include <gui/view.h>
#include <locale/locale_resource.h>

typedef struct BarcodeApp BarcodeApp;

typedef struct {
    View* view;
    BarcodeApp* barcode_app;
} MessageView;

typedef struct {
    LocaleResource message;
    uint32_t return_view;
} MessageViewModel;

MessageView* message_view_allocate(BarcodeApp* barcode_app);

void message_view_free_model(MessageView* message_view_object);

void message_view_free(MessageView* message_view_object);

View* message_get_view(MessageView* message_view_object);
