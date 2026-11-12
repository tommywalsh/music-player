#pragma once

#include "common/utils/utils.h"
#include "Appearance.h"

#define Uses_TBackground
#define Uses_TButton
#define Uses_TEvent
#define Uses_TFrame
#define Uses_TKeys
#define Uses_TListViewer
#define Uses_TRect
#define Uses_TScrollBar
#include <tvision/tv.h>

/*
 * This file holds very simple customizations of Turbo Vision's classes.
 *
 * Turbo Vision uses a cumbersome palette system, where each kind of object defines it's colors/styles in terms of
 * its parent's styles/colors. This is not a bad idea! Unfortunately, the implementation is too rigid to work
 * correctly out-of-the-box. For example, some widgets assume that they will always be inside a TDialog, and so if you
 * try to use such a widget anywhere else, the colors will look bad.
 *
 * These classes modify this behavior so that it's easier to get colors to look consistent, regardless of which types
 * of widgets are nested in which types of containers. This simple system is not very flexible! However, we don't
 * really need style flexibility in this app!
 */

class Frame: public TFrame {
    public:
        Frame(const TRect& r) : TFrame(r) {}
        virtual TColorAttr mapColor(uchar) noexcept;
};

TFrame* newFrame(TRect r);

class Button: public TButton {
        bool isEnabled;
    public:
        Button(const TRect& r, TStringView title, ushort command, ushort flags);
        virtual TColorAttr mapColor(uchar) noexcept;
        void setEnabled(bool);
};

class Background: public TBackground {
    public:
        Background(const TRect& r, char c = ' '): TBackground(r, c) {}
        virtual TColorAttr mapColor(uchar) noexcept {return get_appearance_for_type(NORMAL);}
};

TBackground* newBackground(TRect r);

class ScrollBar : public TScrollBar {
    public:
        ScrollBar(const TRect& r);
        virtual TColorAttr mapColor(uchar) noexcept;
};

class ListViewer: public TListViewer {
    public:
        ListViewer(const TRect& r, TScrollBar* vsb);

        TColorAttr mapColor(uchar) noexcept final;
        void focusItem(short item) final;
        void getText(char* dest, short item, short maxChars) final;
        void handleEvent(TEvent& event) final;


        virtual UnicodeString getItemDisplayText(int itemNumber) = 0;
        virtual void onItemHighlighted(int itemIndex) {}
        virtual void onItemChosen() {}
        virtual bool onCancel() {return false;}
};
