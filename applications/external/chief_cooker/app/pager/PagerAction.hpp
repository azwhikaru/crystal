#include <locale/locale_strings.h>
#pragma once

enum PagerAction {
    UNKNOWN,
    RING,
    MUTE,
    DESYNC,
    TURN_OFF_ALL,

    PagerActionCount,
};

class PagerActions {
public:
    static const char* GetDescription(PagerAction action) {
        switch(action) {
        case UNKNOWN:
            return "?";
        case RING:
            return L10N(UiRING);
        case MUTE:
            return L10N(UiMUTE);
        case DESYNC:
            return L10N(UiDESYNCALL);
        case TURN_OFF_ALL:
            return L10N(UiALLOFF);
        default:
            return "";
        }
    }

    static bool IsPagerActionSpecial(PagerAction action) {
        switch(action) {
        case DESYNC:
        case TURN_OFF_ALL:
            return true;

        default:
            return false;
        }
    }
};
