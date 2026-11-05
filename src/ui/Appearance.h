#pragma once

#define Uses_TColorAttr
#include <tvision/tv.h>


enum AppearanceType {
    NORMAL,
    SELECTED,
    LOCKED,
    HIGHLIGHTED,
    CONTROL,
    DISABLED,
    OBSCURED
};

TColorAttr get_appearance_for_type(AppearanceType type);
