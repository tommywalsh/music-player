#include "Window.h"

#include "Group.h"
#include "Label.h"

ControlWindow::ControlWindow(const TRect& r, std::shared_ptr<AudioApi> api, std::shared_ptr<CollectionApi> collection):
      TWindow(r, "Controls", wnNoNumber), TWindowInit(&newFrame) {

    flags &= (~wfClose);

    auto w = r.b.x - r.a.x;


    auto bandGroup = new BandGroup(TRect(3, 4, w-3, 0), collection);
    bandGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(bandGroup);
    insert(bandGroup);

    auto songGroup = new SongGroup(TRect(3, 6, w-3, 0), collection);
    songGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(songGroup);
    insert(songGroup);

    auto albumGroup = new AlbumGroup(TRect(3, 8, w-3, 0), collection);
    albumGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(albumGroup);
    insert(albumGroup);

    auto specialModeGroup = new SpecialModeGroup(TRect(3, 10, w-3, 11), collection);
    specialModeGroup->growMode = gfGrowHiX;
    specialModeGroup->hide();
    propertyGroups.push_back(specialModeGroup);
    insert(specialModeGroup);

    auto yearGroup = new YearGroup(TRect(3, 12, w-3, 0), collection);
    yearGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(yearGroup);
    insert(yearGroup);

    auto location = new LocationGroup(TRect(3, 14, w-3, 0), collection);
    location->growMode = gfGrowHiX;
    propertyGroups.push_back(location);
    insert(location);

    controlGroup = new ControlGroup(TRect(1, 18, w-2, 20));
    controlGroup->growMode = gfGrowHiX;
    insert(controlGroup);
}

ControlWindow::~ControlWindow() {
}

void ControlWindow::onSongChange(const SongInfo& song) {
    for (auto pg: propertyGroups) {
        pg->onSongChange(song);
    }
}
void ControlWindow::onModeChange(const PlayMode& mode) {
    for (auto pg: propertyGroups) {
        pg->onModeChange(mode);
    }
    controlGroup->onModeChange(mode);
}

void ControlWindow::onIsPlayingChange(bool isPlaying) {
    controlGroup->onIsPlayingChange(isPlaying);
}
