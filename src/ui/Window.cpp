#include "Window.h"

ControlWindow::ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api):
    TDialog(r, "Controls"), TWindowInit(&ControlWindow::initFrame) {
    // TODO: Fix layout to look nicer
    palette = dpBlueDialog;

    bandButton = new TButton(TRect(r.a.x+3, r.a.y+4, r.a.x+11, r.a.y+6), "🔒", cmBand, bfNormal);
    insert(bandButton);
    bandLabel = new TextIndicator(TRect(r.a.x+12, r.a.y+4, r.b.x-4, r.a.y+5), "band"_us);
    insert(bandLabel);

    yearLabel = new TextIndicator(TRect(r.a.x+4, r.a.y+6, r.a.x+10, r.a.y+7), "year"_us);
    insert(yearLabel);
    songLabel = new TextIndicator(TRect(r.a.x+12, r.a.y+6, r.b.x-4, r.a.y+7), "song"_us);
    insert(songLabel);

    albumButton = new TButton(TRect(r.a.x+3, r.a.y+8, r.a.x+11, r.a.y+10), "🔒", cmAlbum, bfNormal);
    insert(albumButton);
    albumLabel = new TextIndicator(TRect(r.a.x+12, r.a.y+8, r.b.x-4, r.a.y+9), "album"_us);
    insert(albumLabel);

    playPauseButton = new PlayPauseButton(TRect(15, 12, 24, 14));
    insert(playPauseButton);
    auto nextButton = new TButton(TRect(35, 12, 44, 14), "⏭", cmNextSong, bfNormal);
    insert(nextButton);

    shuffleSwitch = new ShuffleSequentialToggle(TRect(18, 15, 38, 16), api);
    shuffleSwitch->setOn(true);
    shuffleSwitch->setEnabled(false);
    insert(shuffleSwitch);

    location = new LocationGroup(TRect(3, 19, 32, 22));
    insert(location);
}

ControlWindow::~ControlWindow() {
    delete location;
}
