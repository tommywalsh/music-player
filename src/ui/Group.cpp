#include "Group.h"

#include "Appearance.h"
#include "Basics.h"
#include "Commands.h"
#include "audio/audio.h"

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


PropertyGroup::PropertyGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection, int toggleCommand, int selectCommand):
    TGroup(TRect(bounds.a.x, bounds.a.y, bounds.b.x, bounds.a.y+1)),
    collection(collection),
    toggleCommand(toggleCommand),
    selectCommand(selectCommand) {
        options |= ofFirstClick;

        auto w = bounds.b.x - bounds.a.x;

        auto bg = new Background(TRect(0, 0, w, 1));
        bg->growMode = gfGrowLoX | gfGrowHiX;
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

void PropertyGroup::onLockToggleRequest() {
    Command::send(this, toggleCommand);
}

void PropertyGroup::onAlternateValueChosen(const PropValue& value) {
    Command::sendWithId(this, selectCommand, value.id);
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
    PropertyGroup(bounds, collection, cmToggleYearLock, cmYearPlayRequest)
    {
        setPotentialValues(collection->get_all_years());
    }

void YearGroup::onSongChange(const SongInfo& song) {
    enableLocking(song.year.has_value());
    setValue(song.year);
    setPotentialValues(collection->get_years_for_band(song.bandInfo.band.id));
}

void YearGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.lockType == YEAR);
}


LocationGroup::LocationGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection, cmToggleLocationLock, cmLocationPlayRequest)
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
    if (mode.lockType == LOCATION) {
        enableLocking(true);
        setLocked(true);
        setValue(mode.lockItem);
    } else {
        setLocked(false);
    }
}



AlbumGroup::AlbumGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection, cmToggleAlbumLock, cmAlbumPlayRequest),
    toggleCommand(cmToggleAlbumLock),
    selectCommand(cmAlbumPlayRequest)
    {}

void AlbumGroup::onSongChange(const SongInfo& song) {
    if (song.albumInfo) {
        setValue(song.albumInfo->album);
    } else {
        setValue(std::nullopt);
    }
    setPotentialValues(collection->get_ordered_albums_for_band(song.bandInfo.band.id));
}

void AlbumGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.lockType == ALBUM);
}



BandGroup::BandGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection, cmToggleBandLock, cmBandPlayRequest) {
        setPotentialValues(std::vector<PropValue>());
}

void BandGroup::onSongChange(const SongInfo& song) {
    setValue(song.bandInfo.band);
}

void BandGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.lockType == BAND);
}


std::vector<PropValue> pv(const std::vector<SongInfo>& svs) {
    std::vector<PropValue> values;
    for (auto sv: svs) {
        values.push_back(sv.song);
    }
    return values;
}

SongGroup::SongGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection, cmToggleSongLock, cmSongPlayRequest)
    {}


void SongGroup::onSongChange(const SongInfo& song) {
    setValue(song.song);
    if (song.albumInfo) {
        setPotentialValues(pv(collection->get_ordered_songs_for_album(song.albumInfo->album.id)));
    }
}

void SongGroup::onModeChange(const ProviderMode& mode) {
    setLocked(mode.lockType == SONG);
}


SpecialModeGroup::SpecialModeGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection):
    PropertyGroup(bounds, collection, cmFullShuffleRequest, cmDoNothing)
    {
        setPotentialValues(std::vector<PropValue>());
        enableLocking(true);
        setLocked(true);
    }


void SpecialModeGroup::onModeChange(const ProviderMode& mode) {
    if (mode.lockType == SPECIAL) {
        setValue(mode.lockItem);
        show();
    } else {
        hide();
    }
}


namespace {
    const int buttonWidth = 9;
    const int buttonBuffer = 6;

}

ControlGroup::ControlGroup(const TRect& r):
    TGroup(r)
{
    background = new Background(TRect(0, 0, r.b.x-r.a.x, r.b.y-r.a.y));
    background->growMode = gfGrowLoX | gfGrowHiX;
    insert(background);

    restartSelectionButton = new RestartSelectionButton(TRect(5, 0, 14, 2));
    insert(restartSelectionButton);

    restartSongButton = new Button(TRect(20, 0, 29, 2), "⏮", cmRestartSong, bfNormal);
    insert(restartSongButton);

    playPauseButton = new PlayPauseButton(TRect(35, 0, 44, 2));
    insert(playPauseButton);

    nextButton = new Button(TRect(50, 0, 59, 2), "⏭", cmNextSong, bfNormal);
    insert(nextButton);

    shuffleButton = new ShuffleSequentialButton(TRect(65, 0, 74, 2));
    insert(shuffleButton);

    arrangeContents(r);
}

void ControlGroup::arrangeContents(TRect bounds) {
    auto actualWidth = bounds.b.x - bounds.a.x;
    auto desiredWidth = (buttonWidth * 5) + (buttonBuffer * 4);
    auto extraWidth = std::max(0, actualWidth - desiredWidth);
    TRect extent{0, 0, actualWidth, bounds.b.y-bounds.a.y};
    background->locate(extent);

    TRect buttonRect{0, 0, buttonWidth, 2};
    buttonRect.move(extraWidth/2, 0);
    restartSelectionButton->locate(buttonRect);
    buttonRect.move(buttonWidth + buttonBuffer, 0);
    restartSongButton->locate(buttonRect);
    buttonRect.move(buttonWidth + buttonBuffer, 0);
    playPauseButton->locate(buttonRect);
    buttonRect.move(buttonWidth + buttonBuffer, 0);
    nextButton->locate(buttonRect);
    buttonRect.move(buttonWidth + buttonBuffer, 0);
    shuffleButton->locate(buttonRect);
}

void ControlGroup::onIsPlayingChange(bool isPlaying) {
    playPauseButton->updateMode(isPlaying);
}

void ControlGroup::onModeChange(const ProviderMode& mode) {
    shuffleButton->onModeChange(mode);
    restartSelectionButton->onModeChange(mode);
}

void ControlGroup::calcBounds(TRect& bounds, TPoint delta) {
    // The default implementation will calculate new bounds...
    TView::calcBounds(bounds, delta);
    arrangeContents(bounds);
}
