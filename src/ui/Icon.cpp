#include "Icon.h"

#define Uses_TDrawBuffer
#define Uses_TKeys
#include <tvision/tv.h>




ActionIcon::ActionIcon(const TRect& bounds, const UnicodeString& glyph): TView(bounds), iconGlyph(glyph), isEnabled(true) {
    options |= ofPostProcess;
    eventMask |= evBroadcast;
}

void ActionIcon::draw() {
    TDrawBuffer b;
    b.moveCStr(0, iconGlyph.to_utf8_string(), getColor(0x0102));
    writeLine(0, 0, size.x, size.y, b);
}

void ActionIcon::enable(bool shouldEnable) {
    isEnabled = shouldEnable;
}

void ActionIcon::handleEvent(TEvent& event) {
    if (isEnabled) {
        if( event.what == evMouseDown ||
            (event.what == evKeyDown && ctrlToArrow(event.keyDown.keyCode) ==  kbDown)) {
                doAction();
        }
    }
}
