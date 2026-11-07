#pragma once

#include "audio.h"

#define Uses_TButton
#define Uses_Rect
#define Uses_TWindow
#include <tvision/tv.h>

#include "Button.h"
#include "Label.h"
#include "Group.h"

#include <vector>

class ControlWindow : public TWindow {
    private:
        // std::vector<PropertyGroup*> propertyGroups;
        std::vector<PropertyGroup*> propertyGroups;
        ShuffleSequentialButton* shuffleButton;
    public:
        PlayPauseButton* playPauseButton;

        ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api, std::shared_ptr<MusicCollection> collection);
        ~ControlWindow();

        void onSongChange(const SongInfo& song);
        void onModeChange(const ProviderMode& mode);
};
