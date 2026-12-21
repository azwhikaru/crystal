#pragma once

#include <locale/locale_strings.h>
#include "lib/String.hpp"
#include "lib/ui/view/UiView.hpp"
#include "lib/ui/view/ProgressbarPopupUiView.hpp"

class BatchTransmissionScreen {
private:
    ProgressbarPopupUiView* popup;
    String statusStr;

public:
    BatchTransmissionScreen(int pagersTotal) {
        popup = new ProgressbarPopupUiView(L10N_REF(UiTransmitting));
        SetProgress(0, pagersTotal);
        popup->SetOnDestroyHandler(HANDLER(&BatchTransmissionScreen::destroy));
    }

    void SetProgress(int pagerNum, int pagersTotal) {
        float progressValue = (float)pagerNum / pagersTotal;
        popup->SetProgress(statusStr.format(L10N(UiPager), pagerNum, pagersTotal), progressValue);
    }

private:
    void destroy() {
        delete this;
    }

public:
    UiView* GetView() {
        return popup;
    }
};
