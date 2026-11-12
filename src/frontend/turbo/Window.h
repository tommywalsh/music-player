#pragma once

#include "backend/backend.h"
#include "Label.h"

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

        ControlWindow(const TRect& r, std::shared_ptr<AudioApi> api, std::shared_ptr<CollectionApi> collection);
        ~ControlWindow();

        void onIsPlayingChange(bool isPlaying);
        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};
