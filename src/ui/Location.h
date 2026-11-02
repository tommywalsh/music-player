#pragma once

#include "collection.h"
#include "audio.h"

#include "Commands.h"
#include "Icon.h"
#include "Label.h"

#define Uses_TColorAttr
#define Uses_TListViewer
#define Uses_TEvent
#define Uses_TGroup
#define Uses_TRect
#define Uses_TWindow
#include <tvision/tv.h>

#include <vector>
#include <optional>

class LocationTrailViewer: public TListViewer {
    std::vector<LocationInfo> trail;
    public:
        LocationTrailViewer(const TRect& r, const std::vector<LocationInfo>& trail);
        void getText(char* dest, short item, short maxChars);
        void handleEvent(TEvent& event);
        virtual TColorAttr mapColor( uchar ) noexcept;
};

class LocationChooser: public TWindow {
        LocationTrailViewer* trailViewer;
    public:
        LocationChooser(const TRect& bounds, const std::vector<LocationInfo>& locationTrail);
        void handleEvent(TEvent& event);
};

class LocationPopupIcon;
class LocationLockIcon;

struct LocationGroup: TGroup {
    std::vector<LocationInfo> locationTrail;
    std::optional<LocationInfo> currentLocation;
    bool isLocked;
    public:
        // TODO: Make private?
        TextIndicator* mainText;
        LocationLockIcon* lockRequest;
        LocationPopupIcon* selectRequest;

        LocationGroup(const TRect& r);

        void onLocationChooseRequest();
        void onLockToggleRequest();

        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};

class LocationPopupIcon: public ActionIcon {
        LocationGroup* parent;
    public:
        LocationPopupIcon(const TRect& bounds, LocationGroup* parent);
        void doAction();
};

class LocationLockIcon: public ActionIcon {
        LocationGroup* parent;
    public:
        LocationLockIcon(const TRect& bounds, LocationGroup* parent);
        void doAction();
};
