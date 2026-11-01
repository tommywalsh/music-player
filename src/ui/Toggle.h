#pragma once

#include "audio.h"
#include <memory>

#define Uses_TView
#define Uses_TRect
#include <tvision/tv.h>


class ToggleSwitch: public TView {
    private:
        UnicodeString offText;
        UnicodeString onText;
        bool on = false;
        bool isEnabled = true;
    public:
        ToggleSwitch(const TRect& r, const UnicodeString& offText, const UnicodeString& onText);
        void draw();
        void handleEvent(TEvent& event);
        void setOn(bool newOn);
        void setEnabled(bool enabled);
        virtual void onUserToggle(bool isOn) = 0;
};

class ShuffleSequentialToggle: public ToggleSwitch {
    std::shared_ptr<AudioController::API> api;
    public:
        ShuffleSequentialToggle(const TRect& r, std::shared_ptr<AudioController::API> api);
        void onUserToggle(bool isOn);
};
