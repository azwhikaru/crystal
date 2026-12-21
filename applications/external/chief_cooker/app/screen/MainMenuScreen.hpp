#pragma once

#include <locale/locale_strings.h>
#include "app/AppConfig.hpp"

#include "lib/ui/view/UiView.hpp"
#include "lib/ui/view/SubMenuUiView.hpp"
#include "lib/ui/UiManager.hpp"

#include "app/AppNotifications.hpp"

#include "SelectCategoryScreen.hpp"
#include "ScanStationsScreen.hpp"

class MainMenuScreen {
private:
    AppConfig* config;
    SubMenuUiView* menuView;

public:
    MainMenuScreen(AppConfig* config) {
        this->config = config;

        menuView = new SubMenuUiView(L10N_REF(UiChiefCooker));
        menuView->AddItem(L10N_REF(UiScanForStationSignals), HANDLER_1ARG(&MainMenuScreen::scanStationsMenuPressed));
        menuView->AddItem(L10N_REF(UiSavedStationsDatabase), HANDLER_1ARG(&MainMenuScreen::stationDatabasePressed));
        menuView->AddItem(L10N_REF(UiAboutManual), HANDLER_1ARG(&MainMenuScreen::aboutPressed));
        menuView->SetOnDestroyHandler(HANDLER(&MainMenuScreen::destroy));
    }

    UiView* GetView() {
        return menuView;
    }

private:
    void scanStationsMenuPressed(uint32_t) {
        UiManager::GetInstance()->ShowLoading();
        UiManager::GetInstance()->PushView((new ScanStationsScreen(config))->GetView());
    }

    void stationDatabasePressed(uint32_t) {
        SubMenuUiView* savedMenuView = new SubMenuUiView(L10N_REF(UiSelectDatabase));
        savedMenuView->AddItem(L10N_REF(UiSavedByYou), HANDLER_1ARG(&MainMenuScreen::savedStationsPressed));
        savedMenuView->AddItem(L10N_REF(UiAutosaved), HANDLER_1ARG(&MainMenuScreen::autosavedStationsPressed));
        UiManager::GetInstance()->PushView(savedMenuView);
    }

    void savedStationsPressed(uint32_t) {
        UiManager::GetInstance()->ShowLoading();
        UiManager::GetInstance()->PushView(
            (new SelectCategoryScreen(false, User, HANDLER_2ARG(&MainMenuScreen::categorySelected)))->GetView()
        );
    }

    void autosavedStationsPressed(uint32_t) {
        UiManager::GetInstance()->ShowLoading();
        UiManager::GetInstance()->PushView(
            (new SelectCategoryScreen(false, Autosaved, HANDLER_2ARG(&MainMenuScreen::categorySelected)))->GetView()
        );
    }

    void categorySelected(CategoryType categoryType, const char* category) {
        UiManager::GetInstance()->ShowLoading();
        UiManager::GetInstance()->PushView((new ScanStationsScreen(config, categoryType, category))->GetView());
    }

    void aboutPressed(uint32_t index) {
        UNUSED(index);

        Notification::Play(&NOTIFICATION_PAGER_RECEIVE);
        menuView->SetItemLabel(index, L10N(UiDevelopedByDenr01));
    }

    void destroy() {
        delete this;
    }
};
