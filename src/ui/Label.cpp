#include "Label.h"

TextIndicator::TextIndicator(const TRect& bounds, const UnicodeString& initialText) : TView(bounds), text(initialText) {
    growMode = gfGrowHiX;
}

void TextIndicator::setLocked(bool locked) {
    if (locked != _isLocked) {
        _isLocked = locked;
        drawView();
    }
}

void TextIndicator::draw() {
    const int normalTextPaletteIndex = 0x01;
    const int lockedTextPaletteIndex = 0x03;
    auto colorIndex = _isLocked ? lockedTextPaletteIndex : normalTextPaletteIndex;
    auto style = reverseAttribute(mapColor(colorIndex));

    auto extent = getExtent();
    auto widgetWidth = extent.b.x - extent.a.x;

    std::string utf8String = text.to_utf8_string();
    auto stringWidth = text.glyph_length();

    TDrawBuffer b;
    if (stringWidth >= widgetWidth) {
        // Our text takes up the full width
        b.moveStr(0, utf8String, style, stringWidth);
    } else {
        // We need to add padding
        auto leftPadLength = (widgetWidth - stringWidth) / 2;
        auto padding = std::string(leftPadLength, ' ');
        b.moveStr(0, padding, style);
        b.moveStr(leftPadLength, utf8String, style);
        auto rightPadLength = widgetWidth - stringWidth - leftPadLength;
        padding = std::string(rightPadLength, ' ');
        b.moveStr(leftPadLength + stringWidth, padding, style);
    }

    writeLine(0, 0, widgetWidth, 1, b);
};

void TextIndicator::setText(const UnicodeString& newText) {
    text = newText;
    drawView();
}
