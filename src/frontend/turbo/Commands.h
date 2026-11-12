#pragma once


/*
 * TurboVision has a system for passing "events" from one component to another.
 * One type of event is a command, and commands are identified by integer ID number.
 *
 * The most common use case for this is for a UI component to make a request to the Application object.
 * The most common type of request is one that the Application should forward to the Audio subsystem.
 *
 * TV reserves ID numbers 0-99 and 256-999 for its own internal use, so we have to avoid these
 * ranges for the following custom definitions.
 *
 * These numbers do not have to stay consistent from build to build, but they do all need to be distinct.
 */

// Internal-to-UI commands
const int cmDoNothing = 100;
const int cmExplore = 101;

// Player controls
const int cmPlayPause = 150;
const int cmNextSong = 151;
const int cmRestartSong = 152;
const int cmRestartSelection = 153;

// Change song selection criteria
const int cmSongPlayRequest = 200;
const int cmAlbumPlayRequest = 201;
const int cmBandPlayRequest = 202;
const int cmYearPlayRequest = 203;
const int cmLocationPlayRequest = 204;
const int cmDoubleShotRequest = 205;
const int cmBlockPartyRequest = 206;
const int cmFullShuffleRequest = 207;

const int cmToggleSongLock = 220;
const int cmToggleAlbumLock = 221;
const int cmToggleBandLock = 222;
const int cmToggleYearLock = 223;
const int cmToggleLocationLock = 224;

const int cmShuffleSequential = 240;


class TView;

namespace Command {
    void send(TView* view, int commandId);
    void sendWithId(TView* view, int commandId, int valueId);
}
