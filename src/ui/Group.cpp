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

class SelectionListViewer: public TListViewer {
    int command;
    std::vector<PropValue> values;
    PropertyGroup* group;
    protected:
        virtual TEvent generateEventForSelection(const PropValue& selectedValue);

    public:
        SelectionListViewer(const TRect& r, std::vector<PropValue> potentialValues, std::optional<PropValue> currentValue, int commandId, TScrollBar* hsb, TScrollBar* vsb, PropertyGroup* group);
        void getText(char* dest, short item, short maxChars);
        void handleEvent(TEvent& event);
        virtual TColorAttr mapColor( uchar ) noexcept;
};

class SelectionWindow: public TWindow {
    public:
        SelectionWindow(const TRect& bounds, const std::vector<PropValue>& potentialValues, std::optional<PropValue> currentValue, int commandId, PropertyGroup* group);
        void handleEvent(TEvent& event);
};


SimplePropertyGroup::SimplePropertyGroup(const TRect& bounds, int commandId):
    PropertyGroup(bounds.a.x, bounds.a.y, bounds.b.x, true),
    command(commandId) {
        enableLocking(false);
        enableSelection(false);
}

void SimplePropertyGroup::setValue(const std::optional<PropValue> value) {
    currentValue = value;

    if (value) {
        setText(value->text);
    } else {
        setText(""_us);
    }


    potentialValues = getPotentialValues();
    enableSelection(potentialValues.size() > 1);

    enableLocking(currentValue.has_value());
    drawView();
}

TWindow* SimplePropertyGroup::newSelectionWindow(const TRect& r) {
    return new SelectionWindow(r, potentialValues, currentValue, command, this);
}

TEvent _ev(int commandId, int valueId) {
    TEvent e;
    e.what = evCommand;
    e.message.command = commandId;
    e.message.infoLong = valueId;
    return e;
}

TEvent SimplePropertyGroup::getEventForSelectedItem(const PropValue& item) {
    return _ev(command, item.id);
}



void SimplePropertyGroup::onLockToggleRequest() {
    int valueId = 0;
    if (!isLocked()) {
        if (currentValue) {
            valueId = currentValue->id;
        }
    }
    auto e = _ev(command, valueId);
    putEvent(e);
}

TEvent SelectionListViewer::generateEventForSelection(const PropValue& selectedValue) {
    return _ev(command, selectedValue.id);
}


SelectionListViewer::SelectionListViewer(const TRect& r, std::vector<PropValue> potentialValues, std::optional<PropValue> currentValue, int commandId, TScrollBar* hsb, TScrollBar* vsb, PropertyGroup* group) :
    TListViewer(r, 1, hsb, vsb),
    command(commandId),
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

void SelectionListViewer::getText(char* dest, short item, short maxChars) {
    strncpy(dest, values[item].text.to_utf8_string().c_str(), maxChars);
}

void SelectionListViewer::handleEvent(TEvent& event) {
    if((event.what == evMouseDown && (event.mouse.eventFlags & meDoubleClick)) ||
        (event.what == evKeyDown && event.keyDown.keyCode == kbEnter)) {
            auto event = group->getEventForSelectedItem(values[focused]);
            putEvent(event);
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

TColorAttr SelectionListViewer::mapColor(uchar styleNum) noexcept {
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


SelectionWindow::SelectionWindow(const TRect& bounds, const std::vector<PropValue>& potentialValues, std::optional<PropValue> currentValue, int commandId, PropertyGroup* group) :
    TWindowInit(&newFrame),
    TWindow(bounds, 0, wnNoNumber)
{
    flags = wfClose;

    auto ext = getExtent();

    auto vsb = new ScrollBar(TRect(ext.b.x-1, ext.a.y+2, ext.b.x, ext.b.y-2));
    insert(vsb);

    ext.grow(-1, -1);
    auto listViewer = new SelectionListViewer(ext, potentialValues, currentValue, commandId, nullptr, vsb, group);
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
    SimplePropertyGroup(bounds, cmYearLock),
    collection(collection)
    {
        enableSelection(true);
    }

std::vector<PropValue> YearGroup::getPotentialValues() {
    static auto yearStrings = collection->get_all_years();
    std::vector<PropValue> values;
    for (auto yearString: yearStrings) {
        auto yearInt = std::stoi(yearString.to_utf8_string());
        values.push_back(PropValue(yearInt, yearString));
    }
    return values;
}

void YearGroup::onSongChange(const SongInfo& song) {
    enableLocking(song.year.has_value());
    setValue(song.year);
}

void YearGroup::onModeChange(const PlayMode& mode) {
    setLocked(mode.major == YEAR);
}


LocationGroup::LocationGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    SimplePropertyGroup(bounds, cmLocationLock),
    collection(collection)
    {}


std::vector<PropValue> LocationGroup::getPotentialValues() {
    std::vector<PropValue> values;
    for (auto loc: collection->get_locations_for_band(currentBand)) {
        values.push_back(loc);
    }
    return values;
}

void LocationGroup::onSongChange(const SongInfo& song) {
    currentBand = song.band.id;
    if (!isLocked()) {
        if (song.primaryLocation) {
            setValue(*song.primaryLocation);
            enableLocking(true);
        } else {
            setValue(std::optional<PropValue>());
            enableLocking(false);
        }
    }
}

void LocationGroup::onModeChange(const PlayMode& mode) {
    if (mode.major == LOCATION) {
        setLocked(true);
        setValue(mode.lockItem);
        enableLocking(true);
    } else {
        setLocked(false);
    }
}

AlbumGroup::AlbumGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    SimplePropertyGroup(bounds, cmAlbumLock),
    collection(collection)
    {}

std::vector<PropValue> AlbumGroup::getPotentialValues() {
    return collection->get_albums_for_band(currentBand);
}

void AlbumGroup::onSongChange(const SongInfo& song) {
    currentBand = song.band.id;
    if (song.albumInfo) {
        setValue(song.albumInfo->album);
    } else {
        setValue(std::optional<PropValue>());
    }
}

void AlbumGroup::onModeChange(const PlayMode& mode) {
    setLocked(mode.major == ALBUM);
}

BandGroup::BandGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    SimplePropertyGroup(bounds, cmBandLock),
    collection(collection)
    {
        enableSelection(false);
    }

std::vector<PropValue> BandGroup::getPotentialValues() {
    return std::vector<PropValue>();
}

void BandGroup::onSongChange(const SongInfo& song) {
    setValue(song.band);
}

void BandGroup::onModeChange(const PlayMode& mode) {
    setLocked(mode.major == BAND);
}


// Can be templatized?
std::vector<PropValue> pv(const std::vector<SongInfo>& svs) {
    std::vector<PropValue> values;
    for (auto sv: svs) {
        values.push_back(sv.song);
    }
    return values;
}

SongGroup::SongGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    SimplePropertyGroup(bounds, cmSongLock),
    collection(collection)
    {}

std::vector<PropValue> SongGroup::getPotentialValues() {
    if (currentAlbum) {
        return pv(collection->get_ordered_songs_for_album(*currentAlbum));
    } else {
        return std::vector<PropValue>();
    }
}

TEvent SongGroup::getEventForSelectedItem(const PropValue& item) {

    TEvent e;
    e.what = evCommand;
    e.message.command = currentAlbum ? cmAlbumLockFromSong : cmDoNothing;

    if (currentAlbum) {
        // Some trickery to force two IDs into a single TEvent by hihacking a void pointer
        int songId = item.id;
        assert(songId >=0 && songId <= 0xffffffff);
        assert(*currentAlbum >=0 && songId <= 0xffffffff);
        auto album64 = static_cast<uint64_t>(*currentAlbum);
        auto song64 = static_cast<uint64_t>(songId);
        auto both64 = (album64 << 32) | song64;

        e.message.infoPtr = reinterpret_cast<void*>(both64);
    }
    return e;
}


void SongGroup::onSongChange(const SongInfo& song) {
    currentAlbum = (song.albumInfo) ? std::make_optional(song.albumInfo->album.id) : std::nullopt;
    setValue(song.song);
}

void SongGroup::onModeChange(const PlayMode& mode) {
    setLocked(mode.major == SONG);
}

/*
TWindow* SongGroup::newSelectionWindow(const TRect& bounds) {
    auto vsb = new ScrollBar(TRect(bounds.b.x-1, bounds.a.y+2, bounds.b.x, bounds.b.y-2));
    return new SongListViewer(bounds, *currentAlbum, potentialValues, currentValue, nullptr, vsb);
    }*/
