#include "Icon.h"

#include "Appearance.h"

#define Uses_TDrawBuffer
#define Uses_TKeys
#include <tvision/tv.h>




ActionIcon::ActionIcon(const TRect& bounds, const UnicodeString& glyph): TView(bounds), iconGlyph(glyph), isEnabled(true) {
    options = ofFirstClick | ofSelectable | ofPreProcess | ofPostProcess;
    eventMask = evBroadcast;
}

void ActionIcon::draw() {
    TDrawBuffer b;
    auto style = get_appearance_for_type(NORMAL);
    b.moveCStr(0, iconGlyph.to_utf8_string() + " ", style);
    writeLine(0, 0, size.x, size.y, b);
}

void ActionIcon::enable(bool shouldEnable) {
    isEnabled = shouldEnable;
    if (shouldEnable) {
        show();
    } else {
        hide();
    }
    drawView();
}

void ActionIcon::handleEvent(TEvent& event) {
    log() << "Here's an icon event\n";
    if (isEnabled) {
        if( event.what == evMouseDown ||
            (event.what == evKeyDown && ctrlToArrow(event.keyDown.keyCode) ==  kbDown)) {
                doAction();
        }
    }
}
