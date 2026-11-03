#include "Group.h"

#include "Appearance.h"
#include "Basics.h"
#include "Commands.h"

#include <set>

#define Uses_TKeys
#include <tvision/tv.h>


class LocationTrailViewer: public TListViewer {
    std::vector<LocationInfo> locations;
    public:
        LocationTrailViewer(const TRect& r, std::vector<std::vector<LocationInfo>> trails, TScrollBar* hsb, TScrollBar* vsb);
        void getText(char* dest, short item, short maxChars);
        void handleEvent(TEvent& event);
        virtual TColorAttr mapColor( uchar ) noexcept;
};

class LocationChooser: public TWindow {
        LocationTrailViewer* trailViewer;
    public:
        LocationChooser(const TRect& bounds, const std::vector<std::vector<LocationInfo>>& locationTrails);
        void handleEvent(TEvent& event);
};


int width(const TRect& r) {
    return r.b.x - r.a.x;
}

int height(const TRect& r) {
    return r.b.y - r.a.y;
}


LocationTrailViewer::LocationTrailViewer(const TRect& r, std::vector<std::vector<LocationInfo>> trails, TScrollBar* hsb, TScrollBar* vsb) :
    TListViewer(r, 1, hsb, vsb) {
        std::set<int> alreadyInserted;
        for (auto trail: trails) {
            for (auto loc: trail) {
                auto id = loc.id;
                if (!alreadyInserted.contains(id)) {
                    locations.push_back(loc);
                    alreadyInserted.insert(id);
                }
            }
        }
        setRange(locations.size());
        focusItem(locations.size() - 1);
    }

void LocationTrailViewer::getText(char* dest, short item, short maxChars) {
    strncpy(dest, locations[item].name.to_utf8_string().c_str(), maxChars);
}

void LocationTrailViewer::handleEvent(TEvent& event) {
    if((event.what == evMouseDown && (event.mouse.eventFlags & meDoubleClick)) ||
        (event.what == evKeyDown && event.keyDown.keyCode == kbEnter)) {
            auto item = locations[focused];
            TEvent e;
            e.what = evCommand;
            e.message.command = cmLockLocation;
            e.message.infoLong = item.id;
            putEvent(e);
            endModal( cmOK );
            clearEvent( event );
    } else if((event.what == evKeyDown && event.keyDown.keyCode == kbEsc) ||
                (event.what == evCommand && event.message.command == cmCancel)) {
        endModal( cmCancel );
        clearEvent( event );
    } else {
        TListViewer::handleEvent(event);
    }
}

TColorAttr LocationTrailViewer::mapColor(uchar styleNum) noexcept {
    // TV documentation describes TListViewer color/attr numbers as:
    // 1: Active, 2: inactive, 3: focused, 4: selected, 5: Divider
    switch (styleNum) {
        case 1:
        case 2:
        case 5:
            return get_appearance_for_type(NORMAL);
        case 3:
        case 4:
            return get_appearance_for_type(SELECTED);
    }
    return TColorAttr();
}


LocationChooser::LocationChooser(const TRect& bounds, const std::vector<std::vector<LocationInfo>>& locationTrails) :
    TWindowInit(&newFrame),
    TWindow(bounds, 0, wnNoNumber)
{
    flags = wfClose;

    auto ext = getExtent();

    auto vsb = new ScrollBar(TRect(ext.b.x-1, ext.a.y+2, ext.b.x, ext.b.y-2));
    insert(vsb);

    ext.grow(-1, -1);
    auto trailViewer = new LocationTrailViewer(ext, locationTrails, nullptr, vsb);
    insert(trailViewer);
}

void LocationChooser::handleEvent(TEvent& event) {
    TWindow::handleEvent(event);
    if (event.what == evMouseDown && !mouseInView(event.mouse.where)) {
        endModal(cmCancel);
        clearEvent(event);
    } else if (event.what == evCommand && event.message.command == cmCancel) {
        endModal(cmCancel);
        clearEvent(event);
    }
}


class SelectRequestIcon: public ActionIcon {
    PropertyGroup* parent;
    public:
        SelectRequestIcon(const TRect& bounds, PropertyGroup* parent): ActionIcon(bounds, "┅"_us), parent(parent) {}
        void doAction() {
            parent->onSelectRequest();
        }
};

class PropertyLockIcon: public ActionIcon {
        PropertyGroup* parent;
    public:
        PropertyLockIcon(const TRect& bounds, PropertyGroup* parent): ActionIcon(bounds, "🗝"_us), parent(parent) {}
        void doAction() {
            parent->onLockToggleRequest();
        }
};


namespace {
    auto UNKNOWN_LOCATION = "<unknown location>"_us;
}

PropertyGroup::PropertyGroup(int left, int top, int right, bool canSelect):  TGroup(TRect(left, top, right, top+1)) {
    auto w = right - left;

    auto bg = new Background(TRect(0, 0, w, 1));
    insert(bg);

    auto mainTextExt = TRect(3, 0, w-4, 1);
    mainText = new TextIndicator(mainTextExt, ""_us);
    mainText->growMode = gfGrowHiX;
    insert(mainText);

    auto lockExt = TRect(0, 0, 2, 1);
    lockRequest = new PropertyLockIcon(lockExt, this);
    insert(lockRequest);

    if (canSelect) {
        auto srExt = TRect(w-3, 0, w-1, 1);
        selectRequest = new SelectRequestIcon(srExt, this);
        selectRequest->growMode = gfGrowLoX | gfGrowHiX;
        insert(selectRequest);
    }
}

void PropertyGroup::onSelectRequest() {
    auto ext = getBounds();
    TRect r(ext.a.x+3, ext.a.y, ext.b.x-4, ext.a.y+9); // TODO: Why 9?
    auto popup = newSelectionWindow(r);
    if (popup) {
        owner->execView(popup);
        destroy(popup);
    }
}

void PropertyGroup::setLocked(bool shouldLock) {
    mainText->setLocked(shouldLock);
}

void PropertyGroup::enableLocking(bool shouldEnable) {
    lockRequest->enable(shouldEnable);
}

void PropertyGroup::enableSelection(bool shouldEnable) {
    if (selectRequest) {
        selectRequest->enable(shouldEnable);
    }
}


bool PropertyGroup::isLocked() {
    return mainText->isLocked();
}

void PropertyGroup::setText(const UnicodeString& text) {
    mainText->setText(text);
}


LocationGroup::LocationGroup(int left, int top, int right): PropertyGroup(left, top, right, true) {
}


void LocationGroup::onLockToggleRequest() {
    TEvent e;
    e.what = evCommand;
    if (isLocked()) {
        e.message.command = cmFull;
    } else if (currentLocation) {
        e.message.command = cmLockLocation;
        e.message.infoLong = currentLocation->id;
    }
    putEvent(e);
}

TWindow* LocationGroup::newSelectionWindow(const TRect& r) {
    return new LocationChooser(r, locationTrails);
}


bool hasMultipleLocations(const std::vector<std::vector<LocationInfo>>& locationTrails) {
    int count = 0;
    for (auto trail: locationTrails) {
        for (auto item: trail) {
            ++count;
            if (count > 1) return true;
        }
    }
    return false;
}

void LocationGroup::onSongChange(const SongInfo& song) {
    locationTrails = song.locationTrails;
    if (!isLocked()) {
        // Figure out the preferred "current location" based on the song
        if (locationTrails.empty()) {
            currentLocation = std::optional<LocationInfo>();
            enableLocking(false);
            setText(UNKNOWN_LOCATION);
        } else {
            currentLocation = locationTrails.front().back();
            enableLocking(true);
            setText(currentLocation->name);
        }
    } else {
        // If we're locked, we do not change the "current location"
        enableLocking(true);
    }

    // Only enable the picklist if the band has more than one location to choose from
    enableSelection(hasMultipleLocations(locationTrails));
}

void LocationGroup::onModeChange(const PlayMode& mode) {
    if (mode.major == LOCATION) {
        setLocked(true);
        currentLocation = std::any_cast<LocationInfo>(mode.info);
        setText(currentLocation->name);
        enableLocking(true);
    } else {
        setLocked(false);
    }
}


ModeTogglePropertyGroup::ModeTogglePropertyGroup(int left, int top, int right, MajorMode mode, int toggleCommand) :
    PropertyGroup(left, top, right, false), mode(mode), command(toggleCommand)
    {}

void ModeTogglePropertyGroup::onLockToggleRequest() {
    TEvent e;
    e.what = evCommand;
    if (isLocked()) {
        e.message.command = cmFull;
    } else {
        e.message.command = command;
    }
    putEvent(e);
}

void ModeTogglePropertyGroup::onSongChange(const SongInfo& song) {
    setText(getPropertyText(song));
}

void ModeTogglePropertyGroup::onModeChange(const PlayMode& newMode) {
    setLocked(newMode.major == mode);
}


UnicodeString AlbumGroup::getPropertyText(const SongInfo& song) {
    static const UnicodeString unknown = "<unknown album>"_us;
    if (song.albumInfo) {
        return song.albumInfo->albumName;
    }
    return unknown;
}

UnicodeString YearGroup::getPropertyText(const SongInfo& song) {
    static const UnicodeString unknown = "<unknown year>"_us;
    if (song.year) {
        return *song.year;
    }
    return unknown;
}
