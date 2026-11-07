#include "Group.h"

#include "Appearance.h"
#include "Basics.h"
#include "Commands.h"

#include <cstdint>
#include <set>
#include <string>
#include <cassert>

#define Uses_TKeys
#include <tvision/tv.h>

int width(const TRect& r) {
    return r.b.x - r.a.x;
}

int height(const TRect& r) {
    return r.b.y - r.a.y;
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


class SelectionListViewer: public ListViewer {
    std::vector<PropValue> values;
    PropertyGroup* group;

    public:
        SelectionListViewer(const TRect& r, std::vector<PropValue> potentialValues, std::optional<PropValue> currentValue, TScrollBar* vsb, PropertyGroup* group);

        UnicodeString getItemDisplayText(int itemNumber) override;
        virtual void onItemChosen() override;
        virtual bool onCancel() override;
};

class SelectionWindow: public TWindow {
    public:
        SelectionWindow(const TRect& bounds, const std::vector<PropValue>& potentialValues, std::optional<PropValue> currentValue, PropertyGroup* group);
        void handleEvent(TEvent& event);
};


void PropertyGroup::onSelectRequest() {
    auto ext = getBounds();
    TRect r(ext.a.x+3, ext.a.y, ext.b.x-4, ext.a.y+9);
    auto popup = new SelectionWindow(r, potentialValues, currentValue, this);
    if (popup) {
        owner->execView(popup);
        destroy(popup);
    }
}


PropertyGroup::PropertyGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    TGroup(TRect(bounds.a.x, bounds.a.y, bounds.b.x, bounds.a.y+1)),
    collection(collection) {
        options |= ofFirstClick;

        auto w = bounds.b.x - bounds.a.x;

        auto bg = new Background(TRect(0, 0, w, 1));
        insert(bg);

        auto mainLabelExt = TRect(3, 0, w-4, 1);
        mainLabel = new TextIndicator(mainLabelExt, ""_us);
        mainLabel->growMode = gfGrowHiX;
        insert(mainLabel);

        auto lockExt = TRect(0, 0, 2, 1);
        lockIcon = new PropertyLockIcon(lockExt, this);
        lockIcon->enable(false);
        insert(lockIcon);

        auto srExt = TRect(w-3, 0, w-1, 1);
        selectRequestIcon = new SelectRequestIcon(srExt, this);
        selectRequestIcon->growMode = gfGrowLoX | gfGrowHiX;
        selectRequestIcon->enable(false);
        insert(selectRequestIcon);
}

void PropertyGroup::setValue(const std::optional<PropValue> value) {
    currentValue = value;
    mainLabel->setText((value) ? (value->text) : (""_us));
    lockIcon->enable(currentValue.has_value());
    drawView();
}

void PropertyGroup::setLocked(bool isLocked) {
    mainLabel->setLocked(isLocked);
}

void PropertyGroup::enableLocking(bool canLock) {
    lockIcon->enable(canLock);
}

bool PropertyGroup::isLocked() {
    return mainLabel->isLocked();
}



void PropertyGroup::setPotentialValues(const std::vector<PropValue>& values) {
    potentialValues = values;
    selectRequestIcon->enable(potentialValues.size() > 1);
    drawView();
}

SelectionListViewer::SelectionListViewer(const TRect& r, std::vector<PropValue> potentialValues, std::optional<PropValue> currentValue, TScrollBar* vsb, PropertyGroup* group) :
    ListViewer(r, vsb),
    group(group),
    values(potentialValues) {
        setRange(values.size());
        if (currentValue) {
            int ix = 0;
            for (auto val: values) {
                if (val.id == currentValue->id) {
                    focusItem(ix);
                    break;
                }
                ++ix;
            }
    }
}

UnicodeString SelectionListViewer::getItemDisplayText(int itemNumber) {
    return values[itemNumber].text;
}

void SelectionListViewer::onItemChosen() {
    group->onAlternateValueChosen(values[focused]);
    endModal( cmOK );
}

bool SelectionListViewer::onCancel() {
    endModal( cmCancel );
    return true;
}

SelectionWindow::SelectionWindow(const TRect& bounds, const std::vector<PropValue>& potentialValues, std::optional<PropValue> currentValue, PropertyGroup* group) :
    TWindowInit(&newFrame),
    TWindow(bounds, 0, wnNoNumber)
{
    flags = wfClose;

    auto ext = getExtent();

    auto vsb = new ScrollBar(TRect(ext.b.x-1, ext.a.y+2, ext.b.x, ext.b.y-2));
    insert(vsb);

    ext.grow(-1, -1);
    auto listViewer = new SelectionListViewer(ext, potentialValues, currentValue, vsb, group);
    insert(listViewer);
}

void SelectionWindow::handleEvent(TEvent& event) {
    TWindow::handleEvent(event);
    if (event.what == evMouseDown && !mouseInView(event.mouse.where)) {
        endModal(cmCancel);
        clearEvent(event);
    } else if (event.what == evCommand && event.message.command == cmCancel) {
        endModal(cmCancel);
        clearEvent(event);
    }
}


YearGroup::YearGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection)
    {
        // TODO: This should likely be a list of all years for the current band only!
        setPotentialValues(collection->get_all_years());
    }

void YearGroup::onSongChange(const SongInfo& song) {
    enableLocking(song.year.has_value());
    setValue(song.year);
    setPotentialValues(collection->get_years_for_band(song.bandInfo.band.id));
}

void YearGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.major == YEAR);
}

void YearGroup::onLockToggleRequest() {
    Command::toggle_year_lock(this);
}

void YearGroup::onAlternateValueChosen(const PropValue& value) {
    Command::request_year(this, value.id);
}


LocationGroup::LocationGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection)
    {}


void LocationGroup::onSongChange(const SongInfo& song) {
    if (!isLocked()) {
        if (song.bandInfo.primaryLocation) {
            setValue(*song.bandInfo.primaryLocation);
            enableLocking(true);
        } else {
            setValue(std::nullopt);
            enableLocking(false);
        }
    }
    setPotentialValues(collection->get_locations_for_band(song.bandInfo.band.id));
}


void LocationGroup::onModeChange(const ProviderMode& mode) {
    if (mode.major == LOCATION) {
        enableLocking(true);
        setLocked(true);
        setValue(mode.lockItem);
    } else {
        setLocked(false);
    }
}

void LocationGroup::onLockToggleRequest() {
    Command::toggle_location_lock(this);
}

void LocationGroup::onAlternateValueChosen(const PropValue& value) {
    Command::request_location(this, value.id);
}


AlbumGroup::AlbumGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection)
    {}

void AlbumGroup::onSongChange(const SongInfo& song) {
    if (song.albumInfo) {
        setValue(song.albumInfo->album);
    } else {
        setValue(std::nullopt);
    }
    setPotentialValues(collection->get_albums_for_band(song.bandInfo.band.id));
}

void AlbumGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.major == ALBUM);
}

void AlbumGroup::onLockToggleRequest() {
    Command::toggle_album_lock(this);
}

void AlbumGroup::onAlternateValueChosen(const PropValue& value) {
    Command::request_album(this, value.id);
}



BandGroup::BandGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection) {
        setPotentialValues(std::vector<PropValue>());
}

void BandGroup::onSongChange(const SongInfo& song) {
    setValue(song.bandInfo.band);
}

void BandGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.major == BAND);
}

void BandGroup::onLockToggleRequest() {
    Command::toggle_band_lock(this);
}

void BandGroup::onAlternateValueChosen(const PropValue& value) {
    // Not allowed
}


// Can be latized?
std::vector<PropValue> pv(const std::vector<SongInfo>& svs) {
    std::vector<PropValue> values;
    for (auto sv: svs) {
        values.push_back(sv.song);
    }
    return values;
}

SongGroup::SongGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection)
    {}


void SongGroup::onSongChange(const SongInfo& song) {
    setValue(song.song);
    if (song.albumInfo) {
        setPotentialValues(pv(collection->get_ordered_songs_for_album(song.albumInfo->album.id)));
    }
}

void SongGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.major == SONG);
}

void SongGroup::onLockToggleRequest() {
    Command::toggle_song_lock(this);
}

void SongGroup::onAlternateValueChosen(const PropValue& value) {
    Command::request_song(this, value.id);
}
