#pragma once

#include <locale/locale_strings.h>
#include <gui/modules/dialog_ex.h>
#include "lib/ui/UiManager.hpp"

#include "UiView.hpp"

class DialogUiView : public UiView {
private:
    DialogEx* dialog;
    function<void(DialogExResult)> resultHandler;

    static void resultCallback(DialogExResult result, void* context) {
        DialogUiView* dialog = (DialogUiView*)context;
        if(dialog->resultHandler != NULL) {
            dialog->resultHandler(result);
        }
        UiManager::GetInstance()->PopView(false);
    }

public:
    DialogUiView(LocaleResource header, LocaleResource text) {
        dialog = dialog_ex_alloc();
        dialog_ex_set_header_ref(dialog, header, 128 / 2, 64 / 4, AlignCenter, AlignCenter);
        dialog_ex_set_text_ref(dialog, text, 128 / 2, 64 / 2, AlignCenter, AlignCenter);
    }

    void AddLeftButton(LocaleResource label) {
        dialog_ex_set_left_button_text_ref(dialog, label);
    }

    void AddRightButton(LocaleResource label) {
        dialog_ex_set_right_button_text_ref(dialog, label);
    }

    void AddCenterButton(LocaleResource label) {
        dialog_ex_set_center_button_text_ref(dialog, label);
    }

    void SetResultHandler(function<void(DialogExResult)> handler) {
        resultHandler = handler;
        dialog_ex_set_context(dialog, this);
        dialog_ex_set_result_callback(dialog, resultCallback);
    }

    View* GetNativeView() {
        return dialog_ex_get_view(dialog);
    }

    ~DialogUiView() {
        OnDestory();
        dialog_ex_free(dialog);
    }
};
