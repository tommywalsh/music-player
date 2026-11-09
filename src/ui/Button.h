#pragma once

#include "audio/audio.h"
#include "Basics.h"


class PlayPauseButton : public Button {
        bool isPlaying;
    public:
        PlayPauseButton(const TRect& r, bool alreadyPlaying = false);
        void updateMode(bool currentlyPlaying);
};

class ShuffleSequentialButton : public Button {
        bool isShuffling;
        bool isEnabled;
    public:
        ShuffleSequentialButton(const TRect& r);
        void onModeChange(const ProviderMode& mode);
};

class RestartSelectionButton: public Button {
    public:
        RestartSelectionButton(const TRect& r);
        void onModeChange(const ProviderMode& mode);
};
