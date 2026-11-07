#include "Commands.h"

#define Uses_TEvent
#define Uses_TView
#include <tvision/tv.h>


TEvent createEvent(int command, int param) {
    TEvent e;
    e.what = evCommand;
    e.message.command = command;
    e.message.infoLong = param;
    return e;
}

void putEvent(TView* view, int command, int param=0) {
    auto event = createEvent(command, param);
    view->putEvent(event);
}

void Command::request_song(TView* view, int songId) {
    putEvent(view, cmSongPlayRequest, songId);
}

void Command::request_album(TView* view, int albumId) {
    putEvent(view, cmAlbumPlayRequest, albumId);
}

void Command::request_band(TView* view, int bandId) {
    putEvent(view, cmBandPlayRequest, bandId);
}

void Command::request_year(TView* view, int yearId) {
    putEvent(view, cmYearPlayRequest, yearId);
}

void Command::request_location(TView* view, int locationId) {
    putEvent(view, cmLocationPlayRequest, locationId);
}

void Command::toggle_song_lock(TView* view) {
    putEvent(view, cmToggleSongLock);
}

void Command::toggle_album_lock(TView* view) {
    putEvent(view, cmToggleAlbumLock);
}

void Command::toggle_band_lock(TView* view) {
    putEvent(view, cmToggleBandLock);
}

void Command::toggle_year_lock(TView* view) {
    putEvent(view, cmToggleYearLock);
}

void Command::toggle_location_lock(TView* view) {
    putEvent(view, cmToggleLocationLock);
}
