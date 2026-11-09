#pragma once

#include "audio/audio.h"
#include "ui/Label.h"

#define Uses_Rect
#define Uses_TWindow
#include <tvision/tv.h>

#include "Group.h"

#include <vector>

class ControlWindow : public TWindow {
    private:
        std::vector<PropertyGroup*> propertyGroups;
        ControlGroup* controlGroup;
    public:

        ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api, std::shared_ptr<MusicCollection> collection);
        ~ControlWindow();

        void onIsPlayingChange(bool isPlaying);
        void onSongChange(const SongInfo& song);
        void onModeChange(const ProviderMode& mode);
};
