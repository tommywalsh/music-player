#include "Location.h"

#include "Appearance.h"
#include "Basics.h"
#include "Commands.h"

#define Uses_TKeys
#include <tvision/tv.h>


int width(const TRect& r) {
    return r.b.x - r.a.x;
}

int height(const TRect& r) {
    return r.b.y - r.a.y;
}


LocationTrailViewer::LocationTrailViewer(const TRect& r, const std::vector<LocationInfo>& trail) :
    TListViewer(r, 1, nullptr, nullptr),
    trail(trail) {
        setRange(trail.size());
        focusItem(trail.size() - 1);
        std::size_t maxSize = 1;
        for (auto item: trail) {
            maxSize = std::max(maxSize, item.name.glyph_length());
        }
    }

void LocationTrailViewer::getText(char* dest, short item, short maxChars) {
    strncpy(dest, trail[item].name.to_utf8_string().c_str(), maxChars);
}

void LocationTrailViewer::handleEvent(TEvent& event) {
    if((event.what == evMouseDown && (event.mouse.eventFlags & meDoubleClick)) ||
        (event.what == evKeyDown && event.keyDown.keyCode == kbEnter)) {
            auto item = trail[focused];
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


LocationChooser::LocationChooser(const TRect& bounds, const std::vector<LocationInfo>& locationTrail) :
    TWindowInit(&newFrame),
    TWindow(bounds, 0, wnNoNumber)
{
    flags = wfClose;

    auto ext = getExtent();
    ext.grow(-1, -1);
    auto trailViewer = new LocationTrailViewer(ext, locationTrail);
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

LocationPopupIcon::LocationPopupIcon(const TRect& bounds, LocationGroup* parent): ActionIcon(bounds, "↓"_us), parent(parent) {}

namespace {
    auto UNKNOWN_LOCATION = "<unknown location>"_us;
}

LocationGroup::LocationGroup(const TRect& r): TGroup(r), isLocked(false) {
    auto w = width(r);

    auto bg = new Background(TRect(0, 0, w, height(r)));
    insert(bg);

    auto mainTextExt = TRect(2, 0, w-1, 1);
    mainText = new TextIndicator(mainTextExt, UNKNOWN_LOCATION);
    insert(mainText);

    auto lockExt = TRect(0, 0, 2, 1);
    lockRequest = new LocationLockIcon(lockExt, this);
    insert(lockRequest);

    auto srExt = TRect(width(r)-1, 0, w, 1);
    selectRequest = new LocationPopupIcon(srExt, this);
    insert(selectRequest);
}

void LocationGroup::onLocationChooseRequest() {
    auto ext = getBounds();
    TRect r(ext.a.x, ext.a.y, ext.b.x, ext.a.y+9);
    auto popup = new LocationChooser(r, locationTrail);
    owner->execView(popup);
    destroy(popup);
}

void LocationGroup::onLockToggleRequest() {
    TEvent e;
    e.what = evCommand;
    if (mainText->isLocked()) {
        e.message.command = cmFull;
    } else if (currentLocation) {
        e.message.command = cmLockLocation;
        e.message.infoLong = currentLocation->id;
    }
    putEvent(e);
}

void LocationGroup::onSongChange(const SongInfo& song) {
    locationTrail = song.locationTrail;
    if (!isLocked) {
        // Figure out the preferred "current location" based on the song
        if (locationTrail.empty()) {
            currentLocation = std::optional<LocationInfo>();
            lockRequest->enable(false);
            mainText->setText(UNKNOWN_LOCATION);
        } else {
            currentLocation = locationTrail.back();
            lockRequest->enable(true);
            mainText->setText(currentLocation->name);
        }
    } else {
        // If we're locked, we do not change the "current location"
        lockRequest->enable(true);
    }

    // Only enable the picklist if the band has more than one location to choose from
    selectRequest->enable(locationTrail.size() > 1);
}

void LocationGroup::onModeChange(const PlayMode& mode) {
    if (mode.major == LOCATION) {
        isLocked = true;
        currentLocation = std::any_cast<LocationInfo>(mode.info);
        mainText->setText(currentLocation->name);
        lockRequest->enable(true);
    } else {
        isLocked = false;
    }
    mainText->setLocked(isLocked);

}

void LocationPopupIcon::doAction() {
    parent->onLocationChooseRequest();
}


LocationLockIcon::LocationLockIcon(const TRect& r, LocationGroup* parent) : ActionIcon(r, "🔒"_us), parent(parent) {}

void LocationLockIcon::doAction() {
    parent->onLockToggleRequest();
}
