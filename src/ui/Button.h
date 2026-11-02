#pragma once

#include "Basics.h"

class PlayPauseButton : public Button {
        bool isPlaying;
    public:
        PlayPauseButton(const TRect& r, bool alreadyPlaying = false);
        void updateMode(bool currentlyPlaying);
};
