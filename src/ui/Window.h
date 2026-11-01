#pragma once

#include "audio.h"

#define Uses_TButton
#define Uses_TDialog
#define Uses_Rect
#include <tvision/tv.h>

#include "Button.h"
#include "Label.h"
#include "Location.h"
#include "Toggle.h"


class ControlWindow : public TDialog {
    public:
        PlayPauseButton* playPauseButton;

        TButton* bandButton;
        TextIndicator* bandLabel;

        TextIndicator* yearLabel;
        TextIndicator* songLabel;

        TButton* albumButton;
        TextIndicator* albumLabel;

        ShuffleSequentialToggle* shuffleSwitch;

        LocationGroup* location;

        ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api);
        ~ControlWindow();
};
