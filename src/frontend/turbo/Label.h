#pragma once

#include "common/utils/utils.h"

#define Uses_TRect
#define Uses_TView
#include <tvision/tv.h>

class TextIndicator : public TView {
        UnicodeString text;
        bool _isLocked = false;
    public:
        TextIndicator(const TRect& bounds, const UnicodeString& initialText);
        void setLocked(bool locked);
        bool isLocked() {return _isLocked;}
        void draw();
        void setText(const UnicodeString& newText);
};
