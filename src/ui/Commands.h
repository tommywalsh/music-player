#pragma once

/*
 * TurboVision has a system for passing "events" from one component to another.
 * One type of event is a command, and commands are identified by integer ID number.
 *
 * TV reserves ID numbers 0-99 and 256-999 for its own internal use, so we have to avoid these
 * ranges for the following custom definitions.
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
