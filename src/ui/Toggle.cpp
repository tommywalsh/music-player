#include "utils.h"
#include "Toggle.h"

#define Uses_TColorAttr
#define Uses_TDrawBuffer
#define Uses_TEvent
#define Uses_TRect
#include <tvision/tv.h>

#include <cassert>

UnicodeString repeated_string(const UnicodeString& strToRepeat, std::size_t count) {
    UnicodeString result;
    for (auto i = 0; i < count; ++i) {
        result += strToRepeat;
    }
    return result;
}

class BufferBuilder {
        TDrawBuffer& buffer;
        TColorAttr style;
        int position = 0;
    public:
        BufferBuilder(TDrawBuffer& buffer): buffer(buffer) {}

        void setStyle(const TColorAttr& style) {
            this->style = style;
        }

        void addFullString(const UnicodeString& strToAdd) {
            position += buffer.moveStr(position, strToAdd.to_utf8_string(), style);
        }

        int getLength() {
            return position;
        }
};

ToggleSwitch::ToggleSwitch(const TRect& r, const UnicodeString& offText, const UnicodeString& onText): TView(r), offText(offText), onText(onText) {
    // The incoming strings can have more than one BYTE. But, they must only contain one CHARACTER (i.e. it must fit in one text cell)
    assert(offText.glyph_length() == 1);
    assert(onText.glyph_length() == 1);
}

void ToggleSwitch::draw() {
    const int normalTextPaletteIndex = 0x01;
    const int disabledTextPaletteIndex = 0x02;
    auto style = mapColor(isEnabled ? normalTextPaletteIndex : disabledTextPaletteIndex);

    // This is meant to look like a small knob that slides in a horizontal slot
    // offtext + space + button + slot + space + onText
    const int minLength = 1 + 1 + 1 + 2 + 1 + 1;
    auto extent = getExtent();
    auto availableWidth = extent.b.x - extent.a.x + 1;

    // Any extra available space will mean a bigger slot
    auto slotWidth = max(1, availableWidth - minLength + 1);
    auto slotString = repeated_string("─"_us, slotWidth);

    TDrawBuffer buffer;
    BufferBuilder builder(buffer);
    builder.setStyle(style);
    builder.addFullString(offText);
    if (on) {
        builder.addFullString(" "_us);
        builder.addFullString(slotString);
        builder.addFullString("▣ "_us);
    } else {
        builder.addFullString(" ▣"_us);
        builder.addFullString(slotString);
        builder.addFullString(" "_us);
    }
    builder.addFullString(onText);
    writeLine(0, 0, builder.getLength(), 1, buffer);
}

void ToggleSwitch::handleEvent(TEvent& event) {
    TView::handleEvent(event);
    if (isEnabled && event.what == evMouseDown) {
        onUserToggle(!on);
    }
    drawView();
}

void ToggleSwitch::setOn(bool newOn) {
    on = newOn;
    drawView();
}

void ToggleSwitch::setEnabled(bool enabled) {
    isEnabled = enabled;
}



ShuffleSequentialToggle::ShuffleSequentialToggle(const TRect& r, std::shared_ptr<AudioController::API> api) : ToggleSwitch(r, "→"_us, "⤨"_us), api(api) {}

void ShuffleSequentialToggle::onUserToggle(bool isOn) {
    api->change_minor_mode(isOn ? SHUFFLE : SEQUENTIAL);
}
