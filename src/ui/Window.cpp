#include "Window.h"

#include "Basics.h"

ControlWindow::ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api):
    TDialog(r, "Controls"), TWindowInit(&newFrame) {

    auto w = r.b.x - r.a.x;

    auto bandGroup = new BandGroup(3, 4, w-3);
    bandGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(bandGroup);
    insert(bandGroup);

    auto songGroup = new SongGroup(3, 6, w-3);
    songGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(songGroup);
    insert(songGroup);

    auto albumGroup = new AlbumGroup(3, 8, w-3);
    albumGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(albumGroup);
    insert(albumGroup);

    auto yearGroup = new YearGroup(3, 12, w-3);
    yearGroup->growMode = gfGrowHiX;
    propertyGroups.push_back(yearGroup);
    insert(yearGroup);

    location = new LocationGroup(3, 14, w-3);
    location->growMode = gfGrowHiX;
    propertyGroups.push_back(location);
    insert(location);

    playPauseButton = new PlayPauseButton(TRect(15, 18, 24, 20));
    insert(playPauseButton);
    auto nextButton = new Button(TRect(35, 18, 44, 20), "⏭", cmNextSong, bfNormal);
    insert(nextButton);

    shuffleSwitch = new ShuffleSequentialToggle(TRect(18, 21, 38, 22), api);
    shuffleSwitch->setOn(true);
    shuffleSwitch->setEnabled(false);
    insert(shuffleSwitch);

}

ControlWindow::~ControlWindow() {
    delete location;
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
}
