#include "Basics.h"

#include "Appearance.h"

TColorAttr Frame::mapColor(uchar styleNum) noexcept {
    // TV documentation describes TListViewer color/attr numbers as:
    // 1: passive frame, 2: passive title, 3: active frame, 4: active title, 5: icons
    return get_appearance_for_type(NORMAL);
}

TFrame* newFrame(TRect r) {
    return new Frame(r);
}

Button::Button(const TRect& r, TStringView title, ushort command, ushort flags):
    TButton(r, title, command, flags), isEnabled(true) {}


TColorAttr Button::mapColor(uchar styleNum) noexcept {
    // Button pallete is:  1) Normal text, 2) Default text, 3) Selected text, 4) Disabled text
    //                     5) Normal shortcut, 6) Default shortcut, 7) Selected shortcut, 8) Shadow
    auto unpressed = get_appearance_for_type(CONTROL);
    if (!isEnabled) {
        unpressed = reverseAttribute(get_appearance_for_type(DISABLED));
    }
    switch(styleNum) {
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
            return unpressed;
        case 4:
            return get_appearance_for_type(DISABLED);
        case 8:
            return get_appearance_for_type(OBSCURED);
    }
    return TColorAttr();
}

void Button::setEnabled(bool shouldEnable) {
    isEnabled = shouldEnable;
    drawView();
}


TBackground* newBackground(TRect r) {
    return new Background(r);
}

ScrollBar::ScrollBar(const TRect& r): TScrollBar(r) {
    options |= ofPostProcess; // for keyboard handling
}


TColorAttr ScrollBar::mapColor(uchar styleNum) noexcept {
    // Palette: 1) page areas, 2) arrows, 3) indicator
    if (styleNum == 3) {
        return get_appearance_for_type(HIGHLIGHTED);
    } else {
        return get_appearance_for_type(NORMAL);
    }
}



ListViewer::ListViewer(const TRect& r, TScrollBar* vsb): TListViewer(r, 1, nullptr, vsb) {}

TColorAttr ListViewer::mapColor(uchar styleNum) noexcept {
    // TV documentation describes TListViewer color/attr numbers as:
    // 1: Active, 2: inactive, 3: focused, 4: selected, 5: Divider
    switch (styleNum) {
        case 1:
        case 2:
        case 5:
            return get_appearance_for_type(NORMAL);
        case 3:
        case 4:
            return get_appearance_for_type(SELECTED);
    }
    return TColorAttr();
}

void ListViewer::focusItem(short item) {
    TListViewer::focusItem(item);
    onItemHighlighted(item);
}

void ListViewer::getText(char* dest, short item, short maxChars) {
    auto displayText = getItemDisplayText(item);
    strncpy(dest, displayText.to_utf8_string().c_str(), maxChars);
}

void ListViewer::handleEvent(TEvent& event) {
    if((event.what == evMouseDown && (event.mouse.eventFlags & meDoubleClick)) ||
       (event.what == evKeyDown && event.keyDown.keyCode == kbEnter)) {
            onItemChosen();
    } else if((event.what == evKeyDown && event.keyDown.keyCode == kbEsc) ||
              (event.what == evCommand && event.message.command == cmCancel)) {
            bool shouldCancel = onCancel();
            if (shouldCancel) {
                clearEvent( event );
            } else {
                TListViewer::handleEvent(event);
            }
    } else {
        TListViewer::handleEvent(event);
    }
}
