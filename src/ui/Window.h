#pragma once

#include "audio.h"

#define Uses_TButton
#define Uses_TDialog
#define Uses_Rect
#include <tvision/tv.h>

#include "Button.h"
#include "Label.h"
#include "Group.h"

#include <vector>

class ControlWindow : public TDialog {
    private:
        std::vector<PropertyGroup*> propertyGroups;
        ShuffleSequentialButton* shuffleButton;
    public:
        PlayPauseButton* playPauseButton;

        ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api);
        ~ControlWindow();

        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};
