#include "Window.h"

#include "Basics.h"
#include "Button.h"

ControlWindow::ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api):
    TDialog(r, "Music Player Of The People"), TWindowInit(&newFrame) {

    flags &= (~wfClose);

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

    auto location = new LocationGroup(3, 14, w-3);
    location->growMode = gfGrowHiX;
    propertyGroups.push_back(location);
    insert(location);

    playPauseButton = new PlayPauseButton(TRect(10, 18, 19, 20));
    insert(playPauseButton);

    auto nextButton = new Button(TRect(30, 18, 39, 20), "⏭", cmNextSong, bfNormal);
    insert(nextButton);

    shuffleButton = new ShuffleSequentialButton(TRect(50, 18, 59, 20));
    insert(shuffleButton);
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
    shuffleButton->onModeChange(mode);
}
