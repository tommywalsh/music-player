#pragma once

#include "utils.h"

#define Uses_TDrawBuffer
#define Uses_TEvent
#define Uses_TRect
#define Uses_TView
#include <tvision/tv.h>

class ActionIcon: public TView {
        UnicodeString iconGlyph;
        bool isEnabled; // TODO: use tv flags instead
    public:
        ActionIcon(const TRect& bounds, const UnicodeString& glyph);
        void draw();
        void enable(bool shouldEnable = true);
        void handleEvent(TEvent& event);
        virtual void doAction() = 0;
};
