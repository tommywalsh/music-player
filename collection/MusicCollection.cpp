#include "collection.h"
#include "MusicDatabase.h"
#include "Scanner.h"

#include <memory>
#include <cassert>
#include <random>

MusicCollection::MusicCollection() {
    // We always begin with a read-only database connection.
    // We might need to make another connection later, if we need to build it from scratch.
    db = std::make_shared<MusicDatabase>();
}

bool MusicCollection::is_initialized() {
    return db->is_connected();
}

void scan_files_into_new_database() {
    WritableMusicDatabase wdb;
    assert(wdb.is_connected());

    wdb.initialize();

    scan_mcotp(&wdb);
}

void MusicCollection::initialize() {
    assert(!db->is_connected());

    scan_files_into_new_database();

    // Now, we have a database to connect to, so swap in a new connection
    db = std::make_shared<MusicDatabase>();
    assert(db->is_connected());
}

namespace {
    std::random_device rd;  // a seed source for the random number engine
    std::mt19937 gen(rd());
}

int random_integer(int smallest, int largest) {
    std::uniform_int_distribution<int> dist{0, largest+1};
    return smallest + dist(gen);
}


SongInfo MusicCollection::get_random_song() {
    SongInfo songInfo;
    DBSong dbSong;
    switch (random_integer(0,3)) {
        case 1:
            // 25% chance of choosing by album
            dbSong = db->get_random_song_for_album(db->get_random_album().id);
            break;
        case 2:
            // 25% chance of choosing by band
            dbSong = db->get_random_song_for_band(db->get_random_band().id);
            break;
        default:
            // 50% chance of choosing from entire collection
            dbSong = db->get_random_song_from_entire_database();
    }

    auto dbBand = db->get_band(dbSong.bandId);
    songInfo.name = dbSong.name;
    songInfo.uri = "file://" + dbSong.path;
    songInfo.bandName = dbBand.name;
    songInfo.year = dbSong.year;
    if (dbSong.albumId) {
        auto dbAlbum = db->get_album(*dbSong.albumId);
        AlbumSongInfo albumInfo;
        albumInfo.albumName = dbAlbum.name;
        if (dbSong.trackIndex) {
            albumInfo.trackNumber = *dbSong.trackIndex;
        }
        songInfo.albumInfo = albumInfo;
    }

    return songInfo;
}
