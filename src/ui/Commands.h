#pragma once


/*
 * TurboVision has a system for passing "events" from one component to another.
 * One type of event is a command, and commands are identified by integer ID number.
 *
 * TV reserves ID numbers 0-99 and 256-999 for its own internal use, so we have to avoid these
 * ranges for the following custom definitions.
 *
 * These numbers do not have to stay consistent from build to build, but they do all need to be distinct.
 */

// Player controls
const int cmPlayPause = 100;
const int cmNextSong = 101;

// Lock on a specific band, album, ...
const int cmYearLock = 110;
const int cmLocationLock = 111;
const int cmAlbumLock = 112;
const int cmSongLock = 113;
const int cmBandLock = 114;

// Toggle whatever is currently locked (should be changed)
const int cmFull = 120;
const int cmBand = 121;
const int cmAlbum = 122;
const int cmShuffleSequential = 124;

// Other commands
const int cmDoNothing = 130;
const int cmAlbumLockFromSong = 131;
const int cmUpdatePlayMode = 132;
const int cmExplore = 133;

// Commands send by functions defined below
const int cmSongPlayRequest = 140;
const int cmAlbumPlayRequest = 141;
const int cmBandPlayRequest = 142;
const int cmYearPlayRequest = 143;
const int cmLocationPlayRequest = 144;

const int cmToggleSongLock = 150;
const int cmToggleAlbumLock = 151;
const int cmToggleBandLock = 152;
const int cmToggleYearLock = 153;
const int cmToggleLocationLock = 154;

class TView;

namespace Command {
    void request_song(TView* view, int songId);
    void request_album(TView* view, int albumId);
    void request_band(TView* view, int bandId);
    void request_year(TView* view, int yearId);
    void request_location(TView* view, int locationId);

    void toggle_song_lock(TView*);
    void toggle_album_lock(TView*);
    void toggle_band_lock(TView*);
    void toggle_year_lock(TView*);
    void toggle_location_lock(TView*);
}
