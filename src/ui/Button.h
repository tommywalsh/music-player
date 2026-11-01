#pragma once

#define Uses_TButton
#include <tvision/tv.h>

class PlayPauseButton : public TButton {
        bool isPlaying;
    public:
        PlayPauseButton(const TRect& r, bool alreadyPlaying = false);
        void updateMode(bool currentlyPlaying);
};
